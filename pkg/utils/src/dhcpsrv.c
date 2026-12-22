#include <fudge.h>
#include <net.h>
#include <abi.h>
#include <socket.h>

#define PARAMETERS                      3
#define REQUESTSIZE                     512
#define RECEIVESIZE                     4096
#define RESEND                          2000
#define DEVICES                         8
#define DEVICESIZE                      64
#define TYPESIZE                        16

struct lease
{

    unsigned int xid;
    unsigned char address[IPV4_ADDRSIZE];
    unsigned char netmask[IPV4_ADDRSIZE];
    unsigned char gateway[IPV4_ADDRSIZE];
    unsigned char dns[IPV4_ADDRSIZE];
    unsigned char server[IPV4_ADDRSIZE];

};

struct device
{

    unsigned int ethernet;
    unsigned int dynamic;
    unsigned int leased;

};

static struct device devices[DEVICES];
static struct socket local;
static struct socket server;
static struct socket broadcast;
static unsigned int changed;

static void settimeout(unsigned int timer, unsigned int ms)
{

    struct message_timerrequest timerrequest;

    timerrequest.id = 0;
    timerrequest.ms = ms;
    timerrequest.repeat = 0;

    channel_send(timer, MESSAGE_TYPE_TIMERREQUEST, sizeof (struct message_timerrequest), &timerrequest);

}

static unsigned int putoption(void *buffer, unsigned int count, unsigned int offset, unsigned char code, unsigned char length, void *data)
{

    unsigned char header[2];

    header[0] = code;
    header[1] = length;

    return buffer_write(buffer, count, header, 2, offset) + buffer_write(buffer, count, data, length, offset + 2);

}

static unsigned int buildmessage(void *buffer, unsigned int count, unsigned char type, struct lease *lease)
{

    unsigned char parameters[PARAMETERS];
    unsigned char end = DHCP_OPTION_END;
    struct dhcp_header header;
    unsigned int offset = 0;

    parameters[0] = DHCP_OPTION_NETMASK;
    parameters[1] = DHCP_OPTION_ROUTER;
    parameters[2] = DHCP_OPTION_DNS;

    buffer_clear(&header, sizeof (struct dhcp_header));
    net_save8(header.op, DHCP_OP_REQUEST);
    net_save8(header.htype, 1);
    net_save8(header.hlen, ETHERNET_ADDRSIZE);
    net_save32(header.xid, lease->xid);
    net_save16(header.flags, DHCP_FLAGS_BROADCAST);
    buffer_copy(header.chaddr, local.haddress, ETHERNET_ADDRSIZE);
    net_save32(header.magic, DHCP_MAGIC);

    offset += buffer_write(buffer, count, &header, sizeof (struct dhcp_header), offset);
    offset += putoption(buffer, count, offset, DHCP_OPTION_TYPE, 1, &type);

    if (type == DHCP_REQUEST)
    {

        offset += putoption(buffer, count, offset, DHCP_OPTION_REQUESTEDADDRESS, IPV4_ADDRSIZE, lease->address);
        offset += putoption(buffer, count, offset, DHCP_OPTION_SERVER, IPV4_ADDRSIZE, lease->server);

    }

    offset += putoption(buffer, count, offset, DHCP_OPTION_PARAMETERS, PARAMETERS, parameters);
    offset += buffer_write(buffer, count, &end, 1, offset);

    if (offset < DHCP_MINSIZE && DHCP_MINSIZE <= count)
    {

        buffer_clear((unsigned char *)buffer + offset, DHCP_MINSIZE - offset);

        offset = DHCP_MINSIZE;

    }

    return offset;

}

static unsigned int parsemessage(struct lease *lease, unsigned char *data, unsigned int count)
{

    struct dhcp_header *header = (struct dhcp_header *)data;
    unsigned int offset = sizeof (struct dhcp_header);
    unsigned int type = 0;

    if (count >= offset)
    {

        if (net_load8(header->op) == DHCP_OP_REPLY && net_load32(header->xid) == lease->xid && net_load32(header->magic) == DHCP_MAGIC)
        {

            buffer_copy(lease->address, header->yiaddr, IPV4_ADDRSIZE);

            while (offset < count)
            {

                unsigned char code = net_load8(data + offset);
                unsigned char *value = data + offset + 2;
                unsigned char length;

                if (code == DHCP_OPTION_END)
                    break;

                if (code == DHCP_OPTION_PAD)
                {

                    offset++;

                    continue;

                }

                if (offset + 2 > count)
                    break;

                length = net_load8(data + offset + 1);

                if (offset + 2 + length > count)
                    break;

                switch (code)
                {

                case DHCP_OPTION_TYPE:
                    if (length == 1)
                        type = net_load8(value);

                    break;

                case DHCP_OPTION_NETMASK:
                    if (length >= IPV4_ADDRSIZE)
                        buffer_copy(lease->netmask, value, IPV4_ADDRSIZE);

                    break;

                case DHCP_OPTION_ROUTER:
                    if (length >= IPV4_ADDRSIZE)
                        buffer_copy(lease->gateway, value, IPV4_ADDRSIZE);

                    break;

                case DHCP_OPTION_DNS:
                    if (length >= IPV4_ADDRSIZE)
                        buffer_copy(lease->dns, value, IPV4_ADDRSIZE);

                    break;

                case DHCP_OPTION_SERVER:
                    if (length >= IPV4_ADDRSIZE)
                        buffer_copy(lease->server, value, IPV4_ADDRSIZE);

                    break;

                }

                offset += 2 + length;

            }

        }

        else
        {

            return 0;

        }

    }

    else
    {

        return 0;

    }

    return type;

}

static unsigned int receive(unsigned int ethernet, struct lease *lease, struct message *message, unsigned char *buffer, unsigned int count)
{

    struct socket *remote;

    socket_init(&server);

    remote = socket_accept_udp(&local, &server, 1, message->length, message->data);

    if (remote)
    {

        count = socket_handle_udp(ethernet, &local, remote, &broadcast, message->length, message->data, count, buffer);

    }

    else
    {

        return 0;

    }

    return (count) ? parsemessage(lease, buffer, count) : 0;

}

static unsigned int exchange(unsigned int ethernet, unsigned int timer, unsigned char type, struct lease *lease)
{

    unsigned char request[REQUESTSIZE];
    unsigned char buffer[RECEIVESIZE];
    unsigned int length = buildmessage(request, REQUESTSIZE, type, lease);
    unsigned int timeout = config_getdecimal("timeout");
    unsigned int waited = 0;
    struct message *message;

    socket_send_udp(ethernet, &local, &broadcast, &broadcast, length, request);

    if (timer)
        settimeout(timer, RESEND);

    while ((message = channel_poll(0, 0)))
    {

        if (message->type == MESSAGE_TYPE_TIMEREXPIRE)
        {

            waited += RESEND;

            if (waited >= timeout)
                return 0;

            socket_send_udp(ethernet, &local, &broadcast, &broadcast, length, request);
            settimeout(timer, RESEND);

        }

        else if (message->type == MESSAGE_TYPE_CHANGE)
        {

            changed = 1;

        }

        else if (message->source == ethernet && message->type == MESSAGE_TYPE_DATA)
        {

            unsigned int reply = receive(ethernet, lease, message, buffer, RECEIVESIZE);

            if (reply)
                return reply;

        }

    }

    return 0;

}

static unsigned int writeaddress(char *data, unsigned int size, unsigned int count, char *key, unsigned char address[IPV4_ADDRSIZE])
{

    return cstring_write_fmt(data, size, count, "        %s \"%c.%c.%c.%c\"\n", key, &address[0], &address[1], &address[2], &address[3]);

}

static unsigned int writelease(char *data, unsigned int size, char *device, struct lease *lease)
{

    unsigned int count = 0;

    count += cstring_write_fmt(data, size, count, "{\n  network {\n    networks [\n      {\n        device \"%s\"\n        type \"dynamic\"\n", device);
    count += writeaddress(data, size, count, "address", lease->address);
    count += writeaddress(data, size, count, "gateway", lease->gateway);
    count += writeaddress(data, size, count, "netmask", lease->netmask);
    count += writeaddress(data, size, count, "dns", lease->dns);
    count += cstring_write_fmt(data, size, count, "      }\n    ]\n  }\n}\n");

    return count;

}

static void waitservice(char *name)
{

    unsigned int namesrv = channel_lookup("namesrv");

    channel_send(namesrv, MESSAGE_TYPE_LINK, 0, 0);

    while (!channel_lookup(name) && channel_poll(namesrv, MESSAGE_TYPE_CHANGE));

    channel_send(namesrv, MESSAGE_TYPE_UNLINK, 0, 0);

}

static unsigned int isdynamic(char *path)
{

    char type[TYPESIZE];

    waitservice(config_getstring("config-service"));

    return cstring_match(system_address(path, "", "type", type, TYPESIZE), "dynamic");

}

static unsigned int isconnected(unsigned int ethernet)
{

    struct message_ethernetinfo ethernetinfo;

    return channel_request(ethernet, MESSAGE_TYPE_INFO, 0, 0, MESSAGE_TYPE_ETHERNETINFO, sizeof (struct message_ethernetinfo), &ethernetinfo) && ethernetinfo.connected;

}

static unsigned int getlease(unsigned int ethernet, char *device)
{

    unsigned int timer = channel_lookup(config_getstring("timer-service"));
    struct mtwist_state state;
    struct lease lease;
    unsigned int reply;

    buffer_clear(&lease, sizeof (struct lease));
    mtwist_seed1(&state, system_unixtime(config_getstring("clock-service")));

    lease.xid = mtwist_rand(&state);

    socket_resolvelocal(ethernet, &local);

    reply = exchange(ethernet, timer, DHCP_DISCOVER, &lease);

    if (reply == DHCP_OFFER)
        reply = exchange(ethernet, timer, DHCP_REQUEST, &lease);

    if (timer)
        settimeout(timer, 0);

    if (reply == DHCP_ACK)
    {

        unsigned int config = channel_lookup(config_getstring("config-service"));
        char data[512];

        if (config && channel_send(config, MESSAGE_TYPE_CONFIG, writelease(data, 512, device, &lease), data))
            channel_notify(0, MESSAGE_NOTIFY_INFO, "Lease %s: %c.%c.%c.%c\n", device, &lease.address[0], &lease.address[1], &lease.address[2], &lease.address[3]);
        else
            channel_notify(0, MESSAGE_NOTIFY_ERROR, "Could not store lease: %s\n", device);

        return 1;

    }

    channel_notify(0, MESSAGE_NOTIFY_ERROR, "No lease for %s\n", device);

    return 0;

}

static void update(struct device *device, char *path)
{

    unsigned int ethernet = channel_lookup(path);

    if (ethernet != device->ethernet)
    {

        device->ethernet = ethernet;
        device->dynamic = ethernet && isdynamic(path);
        device->leased = 0;

        if (device->dynamic)
            channel_send(ethernet, MESSAGE_TYPE_LINK, 0, 0);

    }

    if (device->dynamic)
    {

        if (!isconnected(ethernet))
            device->leased = 0;
        else if (!device->leased)
            device->leased = getlease(ethernet, path);

    }

}

static void onchange(struct message *message)
{

    changed = 1;

}

static void onmain(struct message *message)
{

    char *service = config_getstring("ethernet-service");
    unsigned int unit = channel_lookup(service);

    if (unit)
    {

        unsigned char haddress[ETHERNET_ADDRSIZE] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

        socket_bind_ipv4s(&local, "0.0.0.0");
        socket_bind_udpv(&local, DHCP_CLIENTPORT);
        socket_bind_ipv4s(&broadcast, "255.255.255.255");
        socket_bind_udpv(&broadcast, DHCP_SERVERPORT);
        buffer_copy(broadcast.haddress, haddress, ETHERNET_ADDRSIZE);
        channel_send(unit, MESSAGE_TYPE_LINK, 0, 0);

        do
        {

            unsigned int i;

            changed = 0;

            for (i = 0; i < DEVICES; i++)
            {

                char path[DEVICESIZE];

                cstring_write_fmt(path, DEVICESIZE, 0, "%s/%u\\0", service, &i);
                update(&devices[i], path);

            }

        } while (changed || channel_poll(0, MESSAGE_TYPE_CHANGE));

        channel_send(unit, MESSAGE_TYPE_UNLINK, 0, 0);

    }

    else
    {

        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Service not found: %s\n", service);

    }

}

void init(void)
{

    socket_init(&local);
    socket_init(&server);
    socket_init(&broadcast);
    channel_bind(MESSAGE_TYPE_CHANGE, onchange);
    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

