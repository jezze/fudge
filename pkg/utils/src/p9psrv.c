#include <fudge.h>
#include <net.h>
#include <abi.h>
#include <socket.h>

#define MSIZE                           8192
#define IOHEADER                        24
#define STREAMSIZE                      (MSIZE * 2)
#define TAG                             0
#define NOTAG                           0xFFFF
#define NOFID                           0xFFFFFFFF
#define ROOTFID                         1
#define FID                             2
#define NODES                           512
#define ROOT                            1
#define PATHSIZE                        MESSAGE_PATHSIZE
#define WALKNAMES                       16
#define REQUESTS                        32
#define ADDRESSSIZE                     32
#define MODE_READ                       0
#define MODE_WRITE                      1
#define PERMISSION                      0644
#define PERMISSION_DIRECTORY            0x800001ED
#define DMDIR                           0x80000000
#define QTDIR                           0x80
#define OFFSET_ROPEN_QIDTYPE            7
#define OFFSET_RWALK_COUNT              7
#define OFFSET_RVERSION_MSIZE           7
#define OFFSET_RVERSION_VERSION         11
#define OFFSET_RREAD_COUNT              7
#define OFFSET_RREAD_DATA               11
#define OFFSET_RWRITE_COUNT             7
#define OFFSET_RSTAT_STAT               9
#define OFFSET_STAT_QIDTYPE             8
#define OFFSET_STAT_MODE                21
#define OFFSET_STAT_LENGTH              33
#define OFFSET_STAT_NAME                41

struct node
{

    unsigned int used;
    char path[PATHSIZE];

};

struct entry
{

    unsigned int type;
    unsigned int size;
    unsigned int length;
    char *name;
    unsigned int next;

};

struct request
{

    unsigned int type;
    unsigned int source;
    unsigned int length;
    unsigned char data[MESSAGE_CONTROLSIZE];

};

static struct socket local;
static struct socket remote;
static struct socket gateway;
static unsigned int ethernet;
static unsigned int connected;
static unsigned int armed;
static unsigned int msize = MSIZE;
static unsigned char received[MSIZE];
static unsigned char stream[STREAMSIZE];
static unsigned int streamcount;
static unsigned char transfer[MSIZE];
static unsigned int replied;
static struct node nodes[NODES];
static unsigned int nextnode;
static struct request requests[REQUESTS];
static unsigned int requestfirst;
static unsigned int requestcount;
static unsigned int busy;
static unsigned int refusing;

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

static void pump(void)
{

    unsigned int count = socket_receive(ethernet, &local, &remote, 1, &gateway, received, MSIZE);

    if (count && streamcount + count <= STREAMSIZE)
    {

        unsigned int i;

        streamcount += buffer_write(stream, STREAMSIZE, received, count, streamcount);

        while (streamcount >= sizeof (struct p9p_header))
        {

            unsigned int size = p9p_read4(stream, P9P_OFFSET_SIZE);

            if (size < sizeof (struct p9p_header) || size > msize)
            {

                connected = 0;

                return;

            }

            if (streamcount < size)
                break;

            buffer_copy(transfer, stream, size);

            replied = 1;
            streamcount -= size;

            for (i = 0; i < streamcount; i++)
                stream[i] = stream[i + size];

        }

    }

    else
    {

        connected = 0;

    }

}

static unsigned int exchange(unsigned int count)
{

    replied = 0;

    if (connected && socket_send_tcp(ethernet, &local, &remote, &gateway, count, transfer))
    {

        while (connected && !replied)
            pump();

    }

    else
    {

        return 0;

    }

    return (replied) ? p9p_read1(transfer, P9P_OFFSET_TYPE) : 0;

}

static void clunk(void)
{

    exchange(p9p_mktclunk(transfer, TAG, FID));

}

static unsigned int walkpath(char *path)
{

    unsigned int length = cstring_length(path);
    unsigned int from = ROOTFID;

    if (!refusing && length < PATHSIZE)
    {

        unsigned int offset = 0;
        char names[PATHSIZE];
        char *wname[WALKNAMES];

        buffer_write(names, PATHSIZE, path, length + 1, 0);

        do
        {

            unsigned int count = 0;

            while (offset < length && count < WALKNAMES)
            {

                unsigned int end = offset + buffer_findbyte(names + offset, length - offset, '/');

                names[end] = '\0';
                wname[count] = names + offset;
                offset = end + 1;
                count++;

            }

            if (exchange(p9p_mktwalk(transfer, TAG, from, FID, count, wname)) != P9P_RWALK || p9p_read2(transfer, OFFSET_RWALK_COUNT) != count)
            {

                if (from == FID)
                    clunk();

                return 0;

            }

            from = FID;

        } while (offset < length);

    }

    else
    {

        return 0;

    }

    return 1;

}

static unsigned int joinpath(char *out, char *base, char *path, unsigned int length)
{

    unsigned int count = buffer_write(out, PATHSIZE, base, cstring_length(base), 0);
    unsigned int offset = 0;

    while (offset < length)
    {

        unsigned int namelength = buffer_findbyte(path + offset, length - offset, '/');
        char *name = path + offset;

        if (namelength == 2 && name[0] == '.' && name[1] == '.')
        {

            while (count && out[count - 1] != '/')
                count--;

            if (count)
                count--;

        }

        else if (namelength && (namelength != 1 || name[0] != '.'))
        {

            if (count + namelength + 2 > PATHSIZE)
                return 0;

            if (count)
                out[count++] = '/';

            count += buffer_write(out, PATHSIZE, name, namelength, count);

        }

        offset += namelength + 1;

    }

    out[count] = '\0';

    return 1;

}

static char *getpath(unsigned int id)
{

    return (id && id <= NODES && nodes[id - 1].used) ? nodes[id - 1].path : 0;

}

static unsigned int addnode(char *path)
{

    unsigned int i;

    for (i = 0; i < NODES; i++)
    {

        if (nodes[i].used && cstring_match(nodes[i].path, path))
            return i + 1;

    }

    for (i = 1; i < NODES && nodes[nextnode].used; i++)
        nextnode = (nextnode + 1 < NODES) ? nextnode + 1 : 1;

    nodes[nextnode].used = 1;

    cstring_write_fmt(nodes[nextnode].path, PATHSIZE, 0, "%s\\0", path);

    i = nextnode + 1;
    nextnode = (nextnode + 1 < NODES) ? nextnode + 1 : 1;

    return i;

}

static unsigned int addparent(char *path)
{

    char parent[PATHSIZE];

    return (joinpath(parent, path, "..", 2)) ? addnode(parent) : ROOT;

}

static struct entry readentry(unsigned int offset)
{

    struct entry entry;
    unsigned int mode = p9p_read4(transfer, offset + OFFSET_STAT_MODE);

    entry.type = ((mode & DMDIR) || (p9p_read1(transfer, offset + OFFSET_STAT_QIDTYPE) & QTDIR)) ? RECORD_TYPE_DIRECTORY : RECORD_TYPE_NORMAL;
    entry.size = (p9p_read4(transfer, offset + OFFSET_STAT_LENGTH + 4)) ? 0xFFFFFFFF : p9p_read4(transfer, offset + OFFSET_STAT_LENGTH);
    entry.length = p9p_readstringlength(transfer, offset + OFFSET_STAT_NAME);
    entry.name = p9p_readstringdata(transfer, offset + OFFSET_STAT_NAME);
    entry.next = p9p_read2(transfer, offset) + 2;

    return entry;

}

static unsigned int readfile(unsigned int offset, unsigned int count, void *data)
{

    unsigned int total = 0;

    while (total < count)
    {

        unsigned int chunk = (count - total < msize - IOHEADER) ? count - total : msize - IOHEADER;
        unsigned int read;

        if (exchange(p9p_mktread(transfer, TAG, FID, offset + total, 0, chunk)) != P9P_RREAD)
            break;

        read = p9p_read4(transfer, OFFSET_RREAD_COUNT);

        if (!read || read > chunk)
            break;

        total += buffer_write(data, count, transfer + OFFSET_RREAD_DATA, read, total);

        if (read < chunk)
            break;

    }

    return total;

}

static unsigned int readdirectory(unsigned int id, unsigned int offset, unsigned int capacity, struct record *records)
{

    char path[PATHSIZE];
    unsigned int skip = (offset > 2) ? offset - 2 : 0;
    unsigned int position = 0;
    unsigned int full = 0;
    unsigned int i = 0;

    cstring_write_fmt(path, PATHSIZE, 0, "%s\\0", getpath(id));

    if (offset == 0)
        record_init(&records[i++], id, RECORD_TYPE_DIRECTORY, 0, 1, 1, ".");

    if (offset <= 1)
        record_init(&records[i++], addparent(path), RECORD_TYPE_DIRECTORY, 0, 2, 2, "..");

    while (!full)
    {

        unsigned int count;
        unsigned int e;

        if (exchange(p9p_mktread(transfer, TAG, FID, position, 0, msize - IOHEADER)) != P9P_RREAD)
            break;

        count = p9p_read4(transfer, OFFSET_RREAD_COUNT);

        if (!count || count > msize - IOHEADER)
            break;

        for (e = 0; e + OFFSET_STAT_NAME + 2 <= count; )
        {

            struct entry entry = readentry(OFFSET_RREAD_DATA + e);

            if (e + entry.next > count)
                break;

            if (position + e >= skip)
            {

                char child[PATHSIZE];

                if ((i + 1) * sizeof (struct record) > capacity)
                {

                    full = 1;

                    break;

                }

                if (joinpath(child, path, entry.name, entry.length))
                    record_init(&records[i++], addnode(child), entry.type, entry.size, 2 + position + e + entry.next, entry.length, entry.name);

            }

            e += entry.next;

        }

        position += count;

    }

    return i * sizeof (struct record);

}

static unsigned int walk(unsigned int parent, char *path, unsigned int length)
{

    char *base = getpath(parent);
    char full[PATHSIZE];

    if (base && joinpath(full, base, path, length) && walkpath(full))
    {

        clunk();

    }

    else
    {

        return 0;

    }

    return addnode(full);

}

static unsigned int stat(unsigned int id, struct record *record)
{

    char *path = getpath(id);
    unsigned int count = 0;

    if (path && walkpath(path))
    {

        if (exchange(p9p_mktstat(transfer, TAG, FID)) == P9P_RSTAT)
        {

            struct entry entry = readentry(OFFSET_RSTAT_STAT);

            record_init(record, id, entry.type, entry.size, 0, entry.length, entry.name);

            count = sizeof (struct record);

        }

        clunk();

    }

    else
    {

        return 0;

    }

    return count;

}

static unsigned int readnode(unsigned int id, unsigned int offset, unsigned int count, unsigned int capacity, void *data)
{

    char *path = getpath(id);
    unsigned int total = 0;

    if (path && walkpath(path))
    {

        if (exchange(p9p_mktopen(transfer, TAG, FID, MODE_READ)) == P9P_ROPEN)
            total = (p9p_read1(transfer, OFFSET_ROPEN_QIDTYPE) & QTDIR) ? readdirectory(id, offset, capacity, data) : readfile(offset, (count < capacity) ? count : capacity, data);

        clunk();

    }

    else
    {

        return 0;

    }

    return total;

}

static unsigned int writenode(unsigned int id, unsigned int offset, unsigned int count, unsigned char *data)
{

    char *path = getpath(id);
    unsigned int total = 0;

    if (path && walkpath(path))
    {

        if (exchange(p9p_mktopen(transfer, TAG, FID, MODE_WRITE)) == P9P_ROPEN)
        {

            while (total < count)
            {

                unsigned int chunk = (count - total < msize - IOHEADER) ? count - total : msize - IOHEADER;
                unsigned int written;

                if (exchange(p9p_mktwrite(transfer, TAG, FID, offset + total, 0, chunk, data + total)) != P9P_RWRITE)
                    break;

                written = p9p_read4(transfer, OFFSET_RWRITE_COUNT);

                if (!written || written > chunk)
                    break;

                total += written;

            }

        }

        clunk();

    }

    else
    {

        return 0;

    }

    return total;

}

static unsigned int createnode(unsigned int parent, unsigned int type, char *name, unsigned int length)
{

    unsigned int id = walk(parent, name, length);
    unsigned int directory = type == RECORD_TYPE_DIRECTORY;
    char *base = getpath(parent);
    struct record record;

    if (!id)
    {

        char child[PATHSIZE];

        if ((type == RECORD_TYPE_NORMAL || directory) && base && length && length < RECORD_NAMESIZE && buffer_findbyte(name, length, '/') >= length && joinpath(child, base, name, length) && walkpath(base))
        {

            char filename[RECORD_NAMESIZE];

            buffer_write(filename, RECORD_NAMESIZE, name, length, 0);

            filename[length] = '\0';

            if (exchange(p9p_mktcreate(transfer, TAG, FID, filename, (directory) ? PERMISSION_DIRECTORY : PERMISSION, (directory) ? MODE_READ : MODE_WRITE)) == P9P_RCREATE)
                id = addnode(child);

            clunk();

        }

        else
        {

            return 0;

        }

    }

    else
    {

        return (stat(id, &record) && record.type == type) ? id : 0;

    }

    return id;

}

static unsigned int removenode(unsigned int id)
{

    char *path = getpath(id);

    if (path && id != ROOT && walkpath(path))
    {

        if (exchange(p9p_mktremove(transfer, TAG, FID)) == P9P_RREMOVE)
        {

            nodes[id - 1].used = 0;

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

    return 1;

}

static void serve(struct message *message)
{

    struct message_createrequest *createrequest;
    struct message_readrequest *readrequest;
    struct message_removerequest *removerequest;
    struct message_statrequest *statrequest;
    struct message_walkrequest *walkrequest;
    struct message_writerequest *writerequest;
    void *data;

    switch (message->type)
    {

    case MESSAGE_TYPE_CREATEREQUEST:
        if ((createrequest = message_validate(MESSAGE_TYPE_CREATEREQUEST, message->data, message->length)))
        {

            struct message_createresponse response;

            response.id = createnode((createrequest->parent) ? createrequest->parent : ROOT, createrequest->type, (char *)(createrequest + 1), createrequest->count);

            channel_send(message->source, MESSAGE_TYPE_CREATERESPONSE, sizeof (struct message_createresponse), &response);

        }

        break;

    case MESSAGE_TYPE_READREQUEST:
        if ((readrequest = message_validate(MESSAGE_TYPE_READREQUEST, message->data, message->length)) && (data = page_address(readrequest->page)))
            channel_give(message->source, MESSAGE_TYPE_DATA, readnode(readrequest->id, readrequest->offset, readrequest->count, PAGE_SIZE, data), data);

        break;

    case MESSAGE_TYPE_REMOVEREQUEST:
        if ((removerequest = message_validate(MESSAGE_TYPE_REMOVEREQUEST, message->data, message->length)))
        {

            struct message_removeresponse response;

            response.status = removenode(removerequest->id);

            channel_send(message->source, MESSAGE_TYPE_REMOVERESPONSE, sizeof (struct message_removeresponse), &response);

        }

        break;

    case MESSAGE_TYPE_STATREQUEST:
        if ((statrequest = message_validate(MESSAGE_TYPE_STATREQUEST, message->data, message->length)))
        {

            unsigned char buffer[MESSAGE_SIZE];
            struct message_statresponse *response = (struct message_statresponse *)buffer;

            response->count = stat(statrequest->id, (struct record *)(response + 1));

            channel_send(message->source, MESSAGE_TYPE_STATRESPONSE, sizeof (struct message_statresponse) + response->count, buffer);

        }

        break;

    case MESSAGE_TYPE_WALKREQUEST:
        if ((walkrequest = message_validate(MESSAGE_TYPE_WALKREQUEST, message->data, message->length)))
        {

            struct message_walkresponse response;

            response.id = walk((walkrequest->parent) ? walkrequest->parent : ROOT, (char *)(walkrequest + 1), walkrequest->length);

            channel_send(message->source, MESSAGE_TYPE_WALKRESPONSE, sizeof (struct message_walkresponse), &response);

        }

        break;

    case MESSAGE_TYPE_WRITEREQUEST:
        if ((writerequest = message_validate(MESSAGE_TYPE_WRITEREQUEST, message->data, message->length)))
        {

            struct message_writeresponse response;

            data = page_address(writerequest->page);
            response.count = (data) ? writenode(writerequest->id, writerequest->offset, (writerequest->count < PAGE_SIZE) ? writerequest->count : PAGE_SIZE, data) : 0;

            if (data)
            {

                buffer_copy(data, &response, sizeof (struct message_writeresponse));
                channel_give(message->source, MESSAGE_TYPE_WRITERESPONSE, sizeof (struct message_writeresponse), data);

            }

            else
                channel_send(message->source, MESSAGE_TYPE_WRITERESPONSE, sizeof (struct message_writeresponse), &response);

        }

        break;

    }

}

static void onrequest(struct message *message)
{

    if (!busy)
    {

        busy = 1;

        serve(message);

        while (requestcount)
        {

            struct request *request = &requests[requestfirst];
            struct message queued;

            message_init(&queued, request->type, request->source, request->length, request->data);

            queued.page = 0;
            requestfirst = (requestfirst + 1) % REQUESTS;
            requestcount--;

            serve(&queued);

        }

        busy = 0;

    }

    else
    {

        if (requestcount < REQUESTS && message->length <= MESSAGE_CONTROLSIZE)
        {

            struct request *request = &requests[(requestfirst + requestcount) % REQUESTS];

            request->type = message->type;
            request->source = message->source;
            request->length = buffer_write(request->data, MESSAGE_CONTROLSIZE, message->data, message->length, 0);
            requestcount++;

        }

        else
        {

            refusing = 1;

            serve(message);

            refusing = 0;

        }

    }

}

static unsigned int attach(void)
{

    if (exchange(p9p_mktversion(transfer, NOTAG, MSIZE, "9P2000")) == P9P_RVERSION)
    {

        if (p9p_readstringlength(transfer, OFFSET_RVERSION_VERSION) == 6 && buffer_match(p9p_readstringdata(transfer, OFFSET_RVERSION_VERSION), "9P2000", 6))
        {

            unsigned int size;

            size = p9p_read4(transfer, OFFSET_RVERSION_MSIZE);
            msize = (size < MSIZE) ? size : MSIZE;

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

    return msize > IOHEADER && exchange(p9p_mktattach(transfer, TAG, ROOTFID, NOFID, config_getstring("user"), config_getstring("aname"))) == P9P_RATTACH;

}

static void connect(unsigned int source)
{

    unsigned int timer = channel_lookup(config_getstring("timer-service"));
    char address[ADDRESSSIZE];
    struct mtwist_state state;

    mtwist_seed1(&state, system_unixtime(config_getstring("clock-service")));
    socket_bind_ipv4s(&local, system_address(config_getstring("ethernet-service"), config_getstring("local-address"), "address", address, ADDRESSSIZE));
    socket_bind_tcpv(&local, mtwist_rand(&state), mtwist_rand(&state), mtwist_rand(&state));
    socket_bind_ipv4s(&remote, config_getstring("remote-address"));
    socket_bind_tcpv(&remote, config_getdecimal("remote-port"), mtwist_rand(&state), mtwist_rand(&state));
    socket_bind_ipv4s(&gateway, system_address(config_getstring("ethernet-service"), config_getstring("gateway-address"), "gateway", address, ADDRESSSIZE));
    socket_resolvelocal(ethernet, &local);

    if (cstring_length(config_getstring("domain")) && system_resolve(config_getstring("domain"), address, ADDRESSSIZE))
        socket_bind_ipv4s(&remote, address);

    channel_send(ethernet, MESSAGE_TYPE_LINK, 0, 0);

    if (timer)
        settimeout(timer, config_getdecimal("timeout"));

    socket_resolveremote(ethernet, &local, &gateway);
    socket_connect_tcp(ethernet, &local, &remote, &gateway);

    connected = remote.info.tcp.state == TCP_STATE_ESTABLISHED;

    if (!connected)
        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Could not connect\n");

    if (connected && !attach())
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Could not attach to the 9P server\n");

        connected = 0;

    }

    if (timer)
        settimeout(timer, 0);

}

static void onmain(struct message *message)
{

    ethernet = channel_lookup(config_getstring("ethernet-service"));

    if (ethernet)
    {

        connect(message->source);

        if (connected)
        {

            if (channel_announce(config_getstring("service")))
            {

                while (connected)
                    pump();

            }

            else
            {

                channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Could not announce service: %s\n", config_getstring("service"));

            }

        }

        channel_send(ethernet, MESSAGE_TYPE_UNLINK, 0, 0);
        channel_close();

    }

    else
    {

        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Service not found: %s\n", config_getstring("ethernet-service"));
        channel_close();

    }

}

void init(void)
{

    nodes[0].used = 1;
    nextnode = 1;

    socket_init(&local);
    socket_init(&remote);
    socket_init(&gateway);
    channel_bind(MESSAGE_TYPE_CREATEREQUEST, onrequest);
    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_READREQUEST, onrequest);
    channel_bind(MESSAGE_TYPE_REMOVEREQUEST, onrequest);
    channel_bind(MESSAGE_TYPE_STATREQUEST, onrequest);
    channel_bind(MESSAGE_TYPE_TIMEREXPIRE, ontimerexpire);
    channel_bind(MESSAGE_TYPE_WALKREQUEST, onrequest);
    channel_bind(MESSAGE_TYPE_WRITEREQUEST, onrequest);

}

