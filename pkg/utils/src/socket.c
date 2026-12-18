#include <fudge.h>
#include <net.h>
#include <abi.h>
#include <socket.h>
#include "tls.h"

static struct socket local;
static struct socket remote;
static struct socket gateway;
static struct mtwist_state state;
static unsigned int requester;

static void settimeout(unsigned int timer, unsigned int ms)
{

    struct message_timerrequest timerrequest;

    timerrequest.id = 0;
    timerrequest.ms = ms;
    timerrequest.repeat = 0;

    channel_send(timer, MESSAGE_TYPE_TIMERREQUEST, sizeof (struct message_timerrequest), &timerrequest);

}

static unsigned int getticks(char *service)
{

    unsigned int timer = channel_lookup(service);

    if (timer)
    {

        struct message_timerinfo timerinfo;

        if (channel_request(timer, MESSAGE_TYPE_INFO, 0, 0, MESSAGE_TYPE_TIMERINFO, sizeof (struct message_timerinfo), &timerinfo))
            return timerinfo.counter;

    }

    return 0;

}

static void ontlsdata(unsigned int count, void *data)
{

    unsigned char *buffer = data;
    unsigned int timer = channel_lookup(config_getstring("timer-service"));
    unsigned int offset;

    for (offset = 0; offset < count; offset += MESSAGE_SIZE)
        channel_send(requester, MESSAGE_TYPE_DATA, (count - offset < MESSAGE_SIZE) ? count - offset : MESSAGE_SIZE, buffer + offset);

    if (timer)
        settimeout(timer, config_getdecimal("timeout"));

}

static void requesttls(unsigned int ethernet, struct message *message)
{

    struct tls_connection connection;
    unsigned int error;
    unsigned int i;

    connection.ethernet = ethernet;
    connection.local = &local;
    connection.remote = &remote;
    connection.gateway = &gateway;
    connection.servername = config_getstring("server-name");
    connection.unixtime = system_unixtime(config_getstring("clock-service"));
    connection.ondata = ontlsdata;

    for (i = 0; i < TLS_SEEDSIZE; i += 4)
    {

        unsigned int value = mtwist_rand(&state) ^ getticks(config_getstring("timer-service"));

        connection.seed[i] = value;
        connection.seed[i + 1] = value >> 8;
        connection.seed[i + 2] = value >> 16;
        connection.seed[i + 3] = value >> 24;

    }

    error = tls_request(&connection, message->length, message->data);

    if (error)
        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "TLS error %u\n", &error);

}

static void ontimerexpire(struct message *message)
{

    channel_close();

}

static void onqueryrequest(struct message *message)
{

    unsigned int ethernet = channel_lookup(config_getstring("ethernet-service"));

    if (ethernet)
    {

        unsigned int timer = channel_lookup(config_getstring("timer-service"));
        unsigned int timeout = config_getdecimal("timeout");
        char *optmode = config_getstring("mode");
        unsigned char buffer[MESSAGE_SIZE];
        unsigned int count;
        unsigned int filled;

        requester = message->source;

        if (cstring_match(optmode, "tls") && !tls_loadanchors(message->source, config_getstring("certificates")))
        {

            channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "No certificates in %s\n", config_getstring("certificates"));
            channel_close();

            return;

        }

        if (timer)
            settimeout(timer, timeout);

        socket_resolveremote(ethernet, &local, &gateway);

        if (cstring_match(optmode, "tcp"))
        {

            socket_connect_tcp(ethernet, &local, &remote, &gateway);
            socket_send_tcp(ethernet, &local, &remote, &gateway, message->length, message->data);

            filled = 0;

            while (remote.info.tcp.state == TCP_STATE_ESTABLISHED && (count = socket_receive(ethernet, &local, &remote, 1, &gateway, buffer + filled, MESSAGE_SIZE - filled)))
            {

                filled += count;

                if (MESSAGE_SIZE - filled < SOCKET_MTUSIZE)
                {

                    channel_send(message->source, MESSAGE_TYPE_DATA, filled, buffer);

                    filled = 0;

                }

                if (timer)
                    settimeout(timer, timeout);

            }

            if (filled)
                channel_send(message->source, MESSAGE_TYPE_DATA, filled, buffer);

        }

        if (cstring_match(optmode, "tls"))
        {

            socket_connect_tcp(ethernet, &local, &remote, &gateway);
            requesttls(ethernet, message);

        }

        if (cstring_match(optmode, "udp"))
        {

            socket_send_udp(ethernet, &local, &remote, &gateway, message->length, message->data);

            count = socket_receive(ethernet, &local, &remote, 1, &gateway, buffer, MESSAGE_SIZE);

            channel_send(message->source, MESSAGE_TYPE_DATA, count, buffer);

        }

        if (timer)
            settimeout(timer, 0);

    }

    channel_close();

}

static void onmain(struct message *message)
{

    unsigned int ethernet = channel_lookup(config_getstring("ethernet-service"));

    if (ethernet)
    {

        char address[32];

        mtwist_seed1(&state, system_unixtime(config_getstring("clock-service")) ^ getticks(config_getstring("timer-service")));
        socket_bind_ipv4s(&local, system_address(config_getstring("ethernet-service"), config_getstring("local-address"), "address", address, 32));
        socket_bind_tcpv(&local, mtwist_rand(&state), mtwist_rand(&state), mtwist_rand(&state));
        socket_bind_ipv4s(&remote, config_getstring("remote-address"));
        socket_bind_tcpv(&remote, config_getdecimal("remote-port"), mtwist_rand(&state), mtwist_rand(&state));
        socket_bind_ipv4s(&gateway, system_address(config_getstring("ethernet-service"), config_getstring("gateway-address"), "gateway", address, 32));
        socket_resolvelocal(ethernet, &local);
        channel_send(ethernet, MESSAGE_TYPE_LINK, 0, 0);
        channel_send(message->source, MESSAGE_TYPE_READY, 0, 0);
        channel_hold();
        channel_send(ethernet, MESSAGE_TYPE_UNLINK, 0, 0);

    }

    else
    {

        channel_close();

    }

}

void init(void)
{

    socket_init(&local);
    socket_init(&remote);
    socket_init(&gateway);
    channel_bind(MESSAGE_TYPE_QUERYREQUEST, onqueryrequest);
    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_TIMEREXPIRE, ontimerexpire);

}

