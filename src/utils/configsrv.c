#include <fudge.h>
#include <abi.h>

#define NUM_LINKS                       32
#define REQUESTS                        8
#define NAMESSIZE                       128
#define LINESSIZE                       0x4000
#define LINKNAMESIZE                    32
#define DOCUMENTNODES                   256
#define FILESIZE                        0x4000
#define FILENODES                       1024
#define PATHSIZE                        128

struct link
{

    unsigned int target;
    char name[LINKNAMESIZE];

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
static char lines[LINESSIZE];
static struct mq_node documentnodes[DOCUMENTNODES];
static char schemadata[FILESIZE];
static struct mq_node schemanodes[FILENODES];
static char configdata[FILESIZE];
static struct mq_node confignodes[FILENODES];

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

static void senddocument(struct mq_document *document, unsigned int source)
{

    unsigned int i = nlinks;

    while (i--)
    {

        unsigned int id = mq_findchild(document, 0, mq_maketext(links[i].name));
        struct mq_text text;

        if (links[i].target == source || !mq_istyped(document, id, MQ_NODE_OBJECT))
            continue;

        text = mq_getraw(document, id);

        if (!channel_send(links[i].target, MESSAGE_TYPE_CONFIG, text.length, text.start))
            removelink(i);

    }

}

static void sendothers(struct message *message)
{

    unsigned int i = nlinks;

    while (i--)
    {

        if (cstring_length(links[i].name) || links[i].target == message->source)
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

    /* a document holds a config for each task linked by that name; lines go as they are to the tasks linked without one */
    if (mq_parse(&document) && mq_istyped(&document, 0, MQ_NODE_OBJECT))
        senddocument(&document, message->source);
    else
        sendothers(message);

}

static void sendlines(unsigned int target, unsigned int count)
{

    unsigned int offset = 0;

    while (offset < count)
    {

        unsigned int length = count - offset;

        if (length > MESSAGE_SIZE)
        {

            length = MESSAGE_SIZE;

            while (length && lines[offset + length - 1] != '\n')
                length--;

            if (!length)
                return;

        }

        channel_send(target, MESSAGE_TYPE_CONFIG, length, lines + offset);

        offset += length;

    }

}

static unsigned int readfile(struct mq_document *document, char *data, struct mq_node *nodes, char *name, unsigned int namelength, char *suffix)
{

    char path[PATHSIZE];

    cstring_write_fmt(path, PATHSIZE, 0, "%s%w%s\\0", config_getstring("path"), name, &namelength, suffix);

    document->data = data;
    document->count = fs_read_path(path, data, FILESIZE);
    document->nodes = nodes;
    document->maxnodes = FILENODES;

    if (document->count < FILESIZE && mq_parse(document))
        return 1;

    document->nnodes = 0;

    return 0;

}

static struct mq_text gettext(struct mq_document *document, unsigned int parent, char *key)
{

    unsigned int id = mq_findchild(document, parent, mq_maketext(key));

    return (mq_istyped(document, id, MQ_NODE_SCALAR)) ? mq_gettext(document, id) : mq_maketext("");

}

/* a line of the kind, then each value of the object as a key and its quoted value */
static unsigned int writeline(unsigned int count, struct mq_document *document, unsigned int id, struct mq_text kind)
{

    unsigned int child;
    unsigned int i;

    count += buffer_write(lines, LINESSIZE, kind.start, kind.length, count);

    for (i = 0; mq_istyped(document, id, MQ_NODE_OBJECT) && (child = mq_getchild(document, id, i)) != MQ_NONE; i++)
    {

        if (mq_istyped(document, child, MQ_NODE_SCALAR))
        {

            struct mq_text key = mq_getkey(document, child);
            struct mq_text value = mq_getraw(document, child);

            count += cstring_write_fmt(lines, LINESSIZE, count, " %w %w", key.start, &key.length, value.start, &value.length);

        }

    }

    return count + buffer_write(lines, LINESSIZE, "\n", 1, count);

}

static unsigned int writelines(struct mq_document *document, struct mq_text query, struct mq_text kind)
{

    char path[PATHSIZE];
    unsigned int id;
    unsigned int element;
    unsigned int count = 0;
    unsigned int i;

    cstring_write_fmt(path, PATHSIZE, 0, "%w\\0", query.start, &query.length);

    id = mq_find(document, path);

    if (!mq_istyped(document, id, MQ_NODE_ARRAY))
        return (id != MQ_NONE) ? writeline(0, document, id, kind) : 0;

    for (i = 0; (element = mq_getchild(document, id, i)) != MQ_NONE; i++)
        count = writeline(count, document, element, kind);

    return count;

}

/* each apply entry of the schema is a line to send, the lines of a kind from the config, or both */
static void sendconfig(unsigned int target, char *name, unsigned int namelength)
{

    struct mq_document schema;
    struct mq_document document;
    unsigned int apply;
    unsigned int entry;
    unsigned int loaded;
    unsigned int i;

    if (!readfile(&schema, schemadata, schemanodes, name, namelength, ".mqs"))
        return;

    apply = mq_find(&schema, "apply");

    if (!mq_istyped(&schema, apply, MQ_NODE_ARRAY))
        return;

    loaded = readfile(&document, configdata, confignodes, name, namelength, ".mq");

    for (i = 0; (entry = mq_getchild(&schema, apply, i)) != MQ_NONE; i++)
    {

        struct mq_text line = gettext(&schema, entry, "line");
        struct mq_text kind = gettext(&schema, entry, "kind");

        if (line.length)
            channel_send_fmt(target, MESSAGE_TYPE_CONFIG, "%w\n", line.start, &line.length);

        if (kind.length && loaded)
            sendlines(target, writelines(&document, gettext(&schema, entry, "query"), kind));

    }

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

    /* the lines came first, so this only says there are no more */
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

    /* mq is waited for, and a request coming meanwhile is served after this one rather than on top of it */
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

    if (nlinks == NUM_LINKS || message->length >= LINKNAMESIZE)
    {

        channel_send_fmt(message->source, MESSAGE_TYPE_ERROR, "Could not link to service: %s\n", config_getstring("service"));

        return;

    }

    link = &links[nlinks++];
    link->target = message->source;

    cstring_write_fmt(link->name, LINKNAMESIZE, 0, "%w\\0", message->data, &message->length);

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

