#include <fudge.h>
#include <net.h>
#include <abi.h>
#include <socket.h>

static struct socket gateway;
static struct socket local;
static struct socket remotes[64];
static unsigned int armed;
static char inputdata[4096];
static struct ring input;
static char request[128];

static void sendresponse(unsigned int ethernet, unsigned int source, struct socket *remote)
{

    unsigned int target = fs_auth("root:");
    unsigned int root = fs_walk(target, 0, "data/html");
    unsigned int id;
    struct record record;
    char buffer[4096];
    unsigned int count = 0;

    if (cstring_length(request) == 1 && request[0] == '/')
        cstring_write_zero(request, 128, cstring_write(request, 128, "/index.html", 0));

    id = fs_walk(target, root, request + 1);

    if (id && fs_stat(target, id, &record))
    {

        unsigned int offset;

        count += cstring_write(buffer, 4096, "HTTP/1.1 200 OK\r\n", count);
        count += cstring_write(buffer, 4096, "Server: Webs/1.0.0 (Fudge)\r\n", count);
        count += cstring_write(buffer, 4096, "Content-Type: text/html\r\n", count);
        count += cstring_write_fmt(buffer, 4096, count, "Content-Length: %u\r\n\r\n", &record.size);

        socket_send_tcp(ethernet, &local, remote, &gateway, count, buffer);

        for (offset = 0; (count = fs_read(target, id, buffer, 4096, offset)); offset += count)
            socket_send_tcp(ethernet, &local, remote, &gateway, count, buffer);

    }

    else
    {

        count += cstring_write(buffer, 4096, "HTTP/1.1 404 Not Found\r\n", count);
        count += cstring_write(buffer, 4096, "Server: Webs/1.0.0 (Fudge)\r\n", count);
        count += cstring_write(buffer, 4096, "Content-Length: 0\r\n\r\n", count);

        socket_send_tcp(ethernet, &local, remote, &gateway, count, buffer);

    }

}

static void handlehttppacket(unsigned int ethernet, unsigned int source, struct socket *remote)
{

    unsigned int newline;

    while ((newline = ring_each(&input, '\n')))
    {

        char buffer[4096];
        unsigned int count = ring_read(&input, buffer, newline);

        channel_send(source, MESSAGE_TYPE_DATA, count, buffer);

        if (count > 4 && buffer_match(buffer, "GET ", 4))
        {

            unsigned int end = buffer_lastbyte(buffer, count, ' ');

            cstring_write_zero(request, 128, buffer_write(request, 128, buffer + 4, end - 4 - 1, 0));

        }

        if (count == 2 && buffer[0] == '\r' && buffer[1] == '\n')
            sendresponse(ethernet, source, remote);

    }

}

static void settimeout(unsigned int timer, unsigned int ms)
{

    struct message_timerrequest timerrequest;

    timerrequest.id = 0;
    timerrequest.ms = ms;
    timerrequest.repeat = 0;
    armed = (ms) ? 1 : 0;

    channel_send(timer, MESSAGE_TYPE_TIMERREQUEST, sizeof (struct message_timerrequest), &timerrequest);

}

static void ontimerexpire(struct message *message)
{

    if (armed)
        channel_close();

}

static void onmain(struct message *message)
{

    unsigned int ethernet = channel_lookup(option_getstring("ethernet-service"));

    if (ethernet)
    {

        unsigned int timer = channel_lookup(option_getstring("timer-service"));
        char address[32];
        struct mtwist_state state;
        struct message *m;

        mtwist_seed1(&state, system_unixtime(option_getstring("clock-service")));
        socket_bind_ipv4s(&gateway, system_address(option_getstring("ethernet-service"), "gateway-address", "gateway", address, 32));
        socket_bind_ipv4s(&local, system_address(option_getstring("ethernet-service"), "local-address", "address", address, 32));
        socket_bind_tcpv(&local, option_getdecimal("local-port"), mtwist_rand(&state), mtwist_rand(&state));
        socket_resolvelocal(ethernet, &local);
        channel_send(ethernet, MESSAGE_TYPE_LINK, 0, 0);

        if (timer)
            settimeout(timer, option_getdecimal("timeout"));

        socket_resolveremote(ethernet, &local, &gateway);

        if (timer)
            settimeout(timer, 0);

        if (gateway.resolved)
        {

            socket_listen_tcp(ethernet, &local, remotes, 64, &gateway);

            while ((m = channel_poll(ethernet, MESSAGE_TYPE_DATA)))
            {

                struct socket *remote;

                remote = socket_accept_arp(&local, remotes, 64, m->length, m->data);

                if (remote)
                {

                    socket_handle_arp(ethernet, &local, remote, m->length, m->data);

                }

                remote = socket_accept_tcp(&local, remotes, 64, m->length, m->data);

                if (remote)
                {

                    unsigned char buffer[4096];
                    unsigned int count = socket_handle_tcp(ethernet, &local, remote, &gateway, m->length, m->data, 4096, buffer);

                    if (count)
                    {

                        if (ring_write(&input, buffer, count))
                            handlehttppacket(ethernet, message->source, remote);

                    }

                }

            }

        }

        else
        {

            channel_send_fmt(message->source, MESSAGE_TYPE_ERROR, "No answer from the gateway\n");

        }

        channel_send(ethernet, MESSAGE_TYPE_UNLINK, 0, 0);

    }

}

void init(void)
{

    unsigned int i;

    ring_init(&input, 4096, inputdata);
    socket_init(&gateway);
    socket_init(&local);

    for (i = 0; i < 64; i++)
        socket_init(&remotes[i]);

    option_add("clock-service", "clock/0");
    option_add("ethernet-service", "ethernet/0");
    option_add("local-address", "");
    option_add("local-port", "80");
    option_add("gateway-address", "");
    option_add("timer-service", "timer/0");
    option_add("timeout", "5000");
    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_TIMEREXPIRE, ontimerexpire);

}

