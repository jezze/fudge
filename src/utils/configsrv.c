#include <fudge.h>
#include <abi.h>

#define NUM_LINKS                       32
#define REQUESTS                        8
#define NAMESSIZE                       128
#define DOCUMENTNODES                   1024
#define PATHSIZE                        128
#define STATENAMESIZE                   21

struct link
{

    unsigned int target;
    char names[NAMESSIZE];

};

struct request
{

    unsigned int source;
    char names[NAMESSIZE];

};

static struct link links[NUM_LINKS];
static unsigned int nlinks;
static struct request requests[REQUESTS];
static unsigned int firstrequest;
static unsigned int nrequests;
static unsigned int serving;
static struct mq_node documentnodes[DOCUMENTNODES];
static char filedata[MESSAGE_SIZE];
static struct mq_node filenodes[DOCUMENTNODES];

static unsigned int findlink(unsigned int target)
{

    unsigned int i;

    for (i = 0; i < nlinks; i++)
    {

        if (links[i].target == target)
            return i;

    }

    return nlinks;

}

static void removelink(unsigned int index)
{

    nlinks--;

    buffer_copy(&links[index], &links[nlinks], sizeof (struct link));

}

static unsigned int findname(char *names, struct mq_text key)
{

    unsigned int length = cstring_length(names);
    unsigned int offset = 0;
    unsigned int index = 1;

    while (offset < length)
    {

        unsigned int count = buffer_findbyte(names + offset, length - offset, ' ');

        if (count == key.length && buffer_match(names + offset, key.start, count))
            return index;

        offset += count + 1;
        index++;

    }

    return 0;

}

static unsigned int sendpart(unsigned int target, unsigned int own, struct mq_text key, struct mq_text value)
{

    char data[MESSAGE_SIZE];
    unsigned int count;

    if (own)
        return channel_send(target, MESSAGE_TYPE_CONFIG, value.length, value.start);

    count = cstring_write_fmt(data, MESSAGE_SIZE, 0, "{ %w %w }", key.start, &key.length, value.start, &value.length);

    return count >= MESSAGE_SIZE || channel_send(target, MESSAGE_TYPE_CONFIG, count, data);

}

static void senddocument(struct mq_document *document, unsigned int source)
{

    unsigned int i = nlinks;

    while (i--)
    {

        unsigned int child;
        unsigned int j;

        if (links[i].target == source || !links[i].names[0])
            continue;

        for (j = 0; (child = mq_getchild(document, 0, j)) != MQ_NONE; j++)
        {

            struct mq_text key = mq_getkey(document, child);
            unsigned int index = findname(links[i].names, key);

            if (!index || !mq_istyped(document, child, MQ_NODE_OBJECT))
                continue;

            if (!sendpart(links[i].target, index == 1, key, mq_getraw(document, child)))
            {

                removelink(i);

                break;

            }

        }

    }

}

static void writepath(char *path, char *prefix, struct mq_text key)
{

    cstring_write_fmt(path, PATHSIZE, 0, "%s%w.mq\\0", prefix, key.start, &key.length);

}

static void savestate(struct mq_text key, struct mq_text value)
{

    char path[PATHSIZE];
    unsigned int target;
    unsigned int parent;
    unsigned int id;

    if (key.length > STATENAMESIZE)
        return;

    writepath(path, CONFIG_STATEPATH, key);

    target = fs_auth(path);
    parent = (target) ? fs_walkparent(target, path) : 0;
    id = (parent) ? fs_walk(target, 0, path) : 0;

    if (parent && (!id || fs_remove(target, parent, id)))
    {

        char *name = path + fs_dirlength(path);

        id = fs_create(target, parent, name, cstring_length(name));

        if (id)
            fs_write_all(target, id, value.start, value.length, 0);

    }

}

static void savestates(struct mq_document *document)
{

    unsigned int child;
    unsigned int i;

    for (i = 0; (child = mq_getchild(document, 0, i)) != MQ_NONE; i++)
    {

        if (mq_istyped(document, child, MQ_NODE_OBJECT))
            savestate(mq_getkey(document, child), mq_getraw(document, child));

    }

}

static void sendothers(struct message *message)
{

    unsigned int i = nlinks;

    while (i--)
    {

        if (links[i].names[0] || links[i].target == message->source)
            continue;

        if (!channel_send(links[i].target, MESSAGE_TYPE_CONFIG, message->length, message->data))
            removelink(i);

    }

}

static void onconfig(struct message *message)
{

    struct mq_document document;

    document.data = message->data;
    document.count = message->length;
    document.nodes = documentnodes;
    document.maxnodes = DOCUMENTNODES;

    if (mq_parse(&document) && mq_istyped(&document, 0, MQ_NODE_OBJECT))
    {

        savestates(&document);
        senddocument(&document, message->source);

    }

    sendothers(message);

}

static void sendconfig(unsigned int target, char *name, unsigned int namelength)
{

    char path[PATHSIZE];
    struct mq_document document;
    struct mq_text key;

    key.start = name;
    key.length = namelength;

    writepath(path, CONFIG_STATEPATH, key);

    document.data = filedata;
    document.count = fs_read_path(path, filedata, MESSAGE_SIZE);
    document.nodes = filenodes;
    document.maxnodes = DOCUMENTNODES;

    if (!document.count)
    {

        writepath(path, config_getstring("path"), key);

        document.count = fs_read_path(path, filedata, MESSAGE_SIZE);

    }

    if (document.count >= MESSAGE_SIZE || !mq_parse(&document) || !mq_istyped(&document, 0, MQ_NODE_OBJECT))
        return;

    sendpart(target, 0, key, mq_getraw(&document, 0));

}

static void serve(struct request *request)
{

    unsigned int length = cstring_length(request->names);
    unsigned int offset = 0;

    while (offset < length)
    {

        unsigned int count = buffer_findbyte(request->names + offset, length - offset, ' ');

        if (count)
            sendconfig(request->source, request->names + offset, count);

        offset += count + 1;

    }

    channel_send(request->source, MESSAGE_TYPE_QUERYRESPONSE, 0, 0);

}

static void onqueryrequest(struct message *message)
{

    struct request *request;

    if (nrequests == REQUESTS || message->length >= NAMESSIZE)
    {

        channel_send_fmt(message->source, MESSAGE_TYPE_ERROR, "Could not take request on service: %s\n", config_getstring("service"));

        return;

    }

    request = &requests[(firstrequest + nrequests) % REQUESTS];
    request->source = message->source;

    buffer_write(request->names, NAMESSIZE, message->data, message->length, 0);

    request->names[message->length] = '\0';
    nrequests++;

    if (serving)
        return;

    serving = 1;

    while (nrequests)
    {

        struct request current;

        buffer_copy(&current, &requests[firstrequest], sizeof (struct request));

        firstrequest = (firstrequest + 1) % REQUESTS;
        nrequests--;

        serve(&current);

    }

    serving = 0;

}

static void onlink(struct message *message)
{

    struct link *link;

    if (findlink(message->source) < nlinks)
        return;

    if (nlinks == NUM_LINKS || message->length >= NAMESSIZE)
    {

        channel_send_fmt(message->source, MESSAGE_TYPE_ERROR, "Could not link to service: %s\n", config_getstring("service"));

        return;

    }

    link = &links[nlinks++];
    link->target = message->source;

    cstring_write_fmt(link->names, NAMESSIZE, 0, "%w\\0", message->data, &message->length);

}

static void onunlink(struct message *message)
{

    unsigned int index = findlink(message->source);

    if (index < nlinks)
        removelink(index);

}

static void onmain(struct message *message)
{

    if (!channel_announce(config_getstring("service")))
    {

        channel_send_fmt(message->source, MESSAGE_TYPE_ERROR, "Could not announce service: %s\n", config_getstring("service"));

        return;

    }

    channel_hold();

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_CONFIG, onconfig);
    channel_bind(MESSAGE_TYPE_LINK, onlink);
    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_QUERYREQUEST, onqueryrequest);
    channel_bind(MESSAGE_TYPE_UNLINK, onunlink);

}

