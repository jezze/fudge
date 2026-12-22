#include <fudge.h>
#include <abi.h>

#define NUM_LINKS                       32
#define NUM_WATCHES                     16
#define NUM_UNITS                       8
#define REQUESTS                        8
#define NAMESSIZE                       128
#define DOCUMENTNODES                   1024
#define PATHSIZE                        128
#define STATENAMESIZE                   21
#define DEVICESIZE                      32
#define NUM_SECTIONS                    16

struct link
{

    unsigned int target;
    char names[NAMESSIZE];

};

struct request
{

    unsigned int source;
    unsigned int own;
    char names[NAMESSIZE];

};

struct instance
{

    struct mq_text base;
    unsigned int id;

};

struct watch
{

    unsigned int unit;
    char section[STATENAMESIZE + 1];

};

static struct link links[NUM_LINKS];
static unsigned int nlinks;
static struct watch watches[NUM_WATCHES];
static unsigned int nwatches;
static unsigned int units[NUM_UNITS];
static unsigned int nunits;
static struct request requests[REQUESTS];
static unsigned int firstrequest;
static unsigned int nrequests;
static unsigned int serving;
static struct mq_node documentnodes[DOCUMENTNODES];
static char serveddata[MESSAGE_SIZE];
static struct mq_node servednodes[DOCUMENTNODES];
static struct mq_document served;
static char schemadata[MESSAGE_SIZE];
static struct mq_node schemanodes[DOCUMENTNODES];
static struct mq_document schema;
static char statedata[MESSAGE_SIZE];
static struct mq_node statenodes[DOCUMENTNODES];
static struct mq_document state;
static char diskdata[MESSAGE_SIZE];
static struct mq_node disknodes[DOCUMENTNODES];
static struct mq_document disk;
static char outdata[MESSAGE_SIZE];
static struct mq_node outnodes[DOCUMENTNODES];
static struct mq_document out;
static char workdata[MESSAGE_SIZE];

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

static unsigned int clearstate(unsigned int target, char *path)
{

    unsigned int parent = (target) ? fs_walkparent(target, path) : 0;
    unsigned int id = (parent) ? fs_walk(target, 0, path) : 0;

    return (parent && (!id || fs_remove(target, parent, id))) ? parent : 0;

}

static void removelink(unsigned int index)
{

    struct link *link = &links[index];
    unsigned int length = buffer_findbyte(link->names, cstring_length(link->names), ' ');

    if (length)
    {

        char path[PATHSIZE];

        cstring_write_fmt(path, PATHSIZE, 0, "%s%w-%u.mq\\0", CONFIG_STATEPATH, link->names, &length, &link->target);
        clearstate(fs_auth(path), path);

    }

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

    if (!own)
    {

        count = cstring_write_fmt(data, MESSAGE_SIZE, 0, "{ %w %w }", key.start, &key.length, value.start, &value.length);

    }

    else
    {

        return channel_send(target, MESSAGE_TYPE_CONFIG, value.length, value.start);

    }

    return count >= MESSAGE_SIZE || channel_send(target, MESSAGE_TYPE_CONFIG, count, data);

}

static struct instance getinstance(struct mq_text key)
{

    struct instance instance;
    unsigned int offset = 0;
    unsigned int dash = key.length;
    unsigned int next;

    instance.base = key;
    instance.id = 0;

    for (next = buffer_findbyte(key.start, key.length, '-'); next < key.length; next = offset + buffer_findbyte(key.start + offset, key.length - offset, '-'))
    {

        dash = next;
        offset = next + 1;

    }

    if (dash != key.length && key.length - dash - 1 < DEVICESIZE)
    {

        char digits[DEVICESIZE];

        instance.id = cstring_read_value(key.start + dash + 1, key.length - dash - 1, 10);

        if (cstring_write_fmt(digits, DEVICESIZE, 0, "%u", &instance.id) != key.length - dash - 1 || !buffer_match(digits, key.start + dash + 1, key.length - dash - 1))
            instance.id = 0;
        else
            instance.base.length = dash;

    }

    return instance;

}

static unsigned int islinked(struct link *link, struct mq_text key, struct instance *instance)
{

    if (!link->names[0] || findname(link->names, key))
        return 1;

    return instance->id && instance->id == link->target && findname(link->names, instance->base) == 1;

}

static void notify(struct mq_text key)
{

    struct instance instance = getinstance(key);
    unsigned int i = nlinks;

    while (i--)
    {

        if (i >= nlinks || !islinked(&links[i], key, &instance))
            continue;

        if (!channel_send(links[i].target, MESSAGE_TYPE_CHANGE, key.length, key.start))
            removelink(i);

    }

}

static void setdocument(struct mq_document *document, char *data, struct mq_node *nodes)
{

    document->data = data;
    document->count = 0;
    document->nodes = nodes;
    document->maxnodes = DOCUMENTNODES;
    document->nnodes = 0;

}

static void writepath(char *path, char *prefix, struct mq_text key, char *suffix)
{

    cstring_write_fmt(path, PATHSIZE, 0, "%s%w%s\\0", prefix, key.start, &key.length, suffix);

}

static unsigned int loaddocument(struct mq_document *document, char *prefix, struct mq_text key, char *suffix)
{

    char path[PATHSIZE];

    writepath(path, prefix, key, suffix);

    document->count = fs_read_path(path, document->data, MESSAGE_SIZE);

    if (document->count && document->count < MESSAGE_SIZE)
    {

        if (mq_parse(document) && mq_istyped(document, 0, MQ_NODE_OBJECT))
            return 1;

    }

    document->nnodes = 0;

    return 0;

}

static unsigned int loadconfig(struct mq_document *document, struct mq_text key, char *suffix)
{

    return loaddocument(document, config_getstring("path"), key, suffix) || loaddocument(document, CONFIG_ROOTPATH, key, suffix);

}

static unsigned int loadsaved(struct mq_document *document, struct mq_text key)
{

    return loaddocument(document, CONFIG_STATEPATH, key, ".mq") || loadconfig(document, key, ".mq");

}

static void writestate(struct mq_text key, struct mq_text value)
{

    char path[PATHSIZE];
    unsigned int target;
    unsigned int parent;

    writepath(path, CONFIG_STATEPATH, key, ".mq");

    target = fs_auth(path);
    parent = clearstate(target, path);

    if (parent)
    {

        char *name = path + fs_dirlength(path);
        unsigned int id = fs_create(target, parent, RECORD_TYPE_NORMAL, name, cstring_length(name));

        if (id)
            fs_write(target, id, value.start, value.length, 0);

    }

}

static struct mq_text getscalar(struct mq_document *document, unsigned int parent, struct mq_text key)
{

    unsigned int id = mq_findchild(document, parent, key);

    return (mq_istyped(document, id, MQ_NODE_SCALAR)) ? mq_gettext(document, id) : mq_maketext("");

}

static unsigned int nextrecords(unsigned int id)
{

    unsigned int sections = mq_findchild(&schema, 0, mq_maketext("sections"));

    if (sections != MQ_NONE)
    {

        for (id = (id == MQ_NONE) ? 0 : id + 1; id < schema.nnodes; id++)
        {

            unsigned int fields = schema.nodes[id].parent;
            unsigned int section = (fields != MQ_NONE) ? schema.nodes[fields].parent : MQ_NONE;

            if (section != MQ_NONE && schema.nodes[section].parent == sections)
            {

                if (mq_matchtext(mq_getkey(&schema, fields), mq_maketext("fields")))
                {

                    if (mq_istyped(&schema, id, MQ_NODE_OBJECT) && mq_matchtext(getscalar(&schema, id, mq_maketext("type")), mq_maketext("records")))
                        return id;

                }

            }

        }

    }

    return MQ_NONE;

}

static unsigned int findelement(struct mq_document *document, unsigned int array, struct mq_text key, struct mq_text value)
{

    if (value.length && mq_istyped(document, array, MQ_NODE_ARRAY))
    {

        unsigned int element;

        for (element = array + 1; element < document->nodes[array].next; element = document->nodes[element].next)
        {

            if (mq_matchtext(getscalar(document, element, key), value))
                return element;

        }

    }

    return MQ_NONE;

}

static unsigned int getend(struct mq_document *document, unsigned int array)
{

    unsigned int end = document->nodes[array].start + 1;
    unsigned int child;

    for (child = array + 1; child < document->nodes[array].next; child = document->nodes[child].next)
        end = document->nodes[child].start + document->nodes[child].length;

    return end;

}

static unsigned int splice(unsigned int offset, unsigned int removed, struct mq_text text)
{

    unsigned int count = 0;

    if (out.count - removed + text.length < MESSAGE_SIZE)
    {

        count += buffer_write(workdata, MESSAGE_SIZE, out.data, offset, count);
        count += buffer_write(workdata, MESSAGE_SIZE, text.start, text.length, count);
        count += buffer_write(workdata, MESSAGE_SIZE, out.data + offset + removed, out.count - offset - removed, count);

        buffer_copy(out.data, workdata, count);

        out.count = count;

        if (!mq_parse(&out))
        {

            out.nnodes = 0;

        }

        else
        {

            return 1;

        }

    }

    else
    {

        out.nnodes = 0;

    }

    return 0;

}

static unsigned int linkunit(unsigned int unit)
{

    unsigned int i;

    for (i = 0; i < nunits; i++)
    {

        if (units[i] == unit)
            return 1;

    }

    if (nunits != NUM_UNITS && channel_send(unit, MESSAGE_TYPE_LINK, 0, 0))
    {

        units[nunits++] = unit;

    }

    else
    {

        return 0;

    }

    return 1;

}

static void addwatch(struct mq_text discover, struct mq_text section)
{

    if (discover.length && discover.length < DEVICESIZE && nwatches != NUM_WATCHES)
    {

        char name[DEVICESIZE];
        unsigned int unit;

        cstring_write_fmt(name, DEVICESIZE, 0, "%w\\0", discover.start, &discover.length);

        unit = channel_lookup(name);

        if (unit)
        {

            unsigned int i;

            for (i = 0; i < nwatches; i++)
            {

                if (watches[i].unit == unit && mq_matchtext(mq_maketext(watches[i].section), section))
                    return;

            }

            if (linkunit(unit))
            {

                watches[nwatches].unit = unit;

                cstring_write_fmt(watches[nwatches].section, STATENAMESIZE + 1, 0, "%w\\0", section.start, &section.length);

                nwatches++;

            }

        }

    }

}

static void mergerecords(unsigned int field)
{

    struct mq_text path = getscalar(&schema, field, mq_maketext("path"));
    struct mq_text key = getscalar(&schema, field, mq_maketext("key"));
    unsigned int array = mq_findchild(&state, 0, path);

    if (mq_istyped(&state, array, MQ_NODE_ARRAY))
    {

        unsigned int element;

        for (element = array + 1; element < state.nodes[array].next && out.nnodes; element = state.nodes[element].next)
        {

            unsigned int target = mq_findchild(&out, 0, path);
            struct mq_text value = getscalar(&state, element, key);
            unsigned int offset;

            if (!mq_istyped(&out, target, MQ_NODE_ARRAY) || !value.length || findelement(&out, target, key, value) != MQ_NONE)
                continue;

            offset = getend(&out, target);

            if (splice(offset, 0, mq_maketext(" ")))
                splice(offset + 1, 0, mq_getraw(&state, element));

        }

    }

}

static unsigned int storesection(struct mq_text key, struct mq_text value)
{

    if (key.length <= STATENAMESIZE)
    {

        out.count = buffer_write(out.data, MESSAGE_SIZE, value.start, value.length, 0);

        if (mq_parse(&out))
        {

            struct mq_text text;

            if (loadconfig(&schema, key, ".mqs"))
            {

                unsigned int merging = loadsaved(&state, key);
                unsigned int field = MQ_NONE;

                while ((field = nextrecords(field)) != MQ_NONE)
                {

                    addwatch(getscalar(&schema, field, mq_maketext("discover")), key);

                    if (merging)
                        mergerecords(field);

                }

            }

            if (!out.nnodes)
                out.count = buffer_write(out.data, MESSAGE_SIZE, value.start, value.length, 0);

            text.start = out.data;
            text.length = out.count;

            writestate(key, text);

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

static unsigned int ispresent(struct mq_text device)
{

    char name[DEVICESIZE];

    if (device.length && device.length < DEVICESIZE)
    {

        cstring_write_fmt(name, DEVICESIZE, 0, "%w\\0", device.start, &device.length);

    }

    else
    {

        return 1;

    }

    return channel_lookup(name) != 0;

}

static unsigned int prunerecords(unsigned int field)
{

    struct mq_text path = getscalar(&schema, field, mq_maketext("path"));
    struct mq_text key = getscalar(&schema, field, mq_maketext("key"));
    unsigned int changed = 0;
    unsigned int index = 0;
    unsigned int element;

    while ((element = mq_getchild(&out, mq_findchild(&out, 0, path), index)) != MQ_NONE)
    {

        struct mq_text device = getscalar(&out, element, key);
        unsigned int saved = findelement(&disk, mq_findchild(&disk, 0, path), key, device);
        unsigned int start = out.nodes[element].start;
        unsigned int length = out.nodes[element].length;

        if (ispresent(device))
        {

            index++;

        }

        else if (saved != MQ_NONE)
        {

            struct mq_text raw = mq_getraw(&disk, saved);

            index++;

            if (raw.length == length && buffer_match(out.data + start, raw.start, length))
                continue;

            if (!splice(start, length, raw))
                return 0;

            changed = 1;

        }

        else
        {

            unsigned int array = out.nodes[element].parent;
            unsigned int previous = (index) ? mq_getchild(&out, array, index - 1) : MQ_NONE;
            unsigned int gap = (previous != MQ_NONE) ? out.nodes[previous].start + out.nodes[previous].length : out.nodes[array].start + 1;

            if (!splice(gap, start + length - gap, mq_maketext("")))
                return 0;

            changed = 1;

        }

    }

    return changed;

}

static void prunesection(struct mq_text key)
{

    unsigned int field = MQ_NONE;

    if (loadconfig(&schema, key, ".mqs") && loaddocument(&out, CONFIG_STATEPATH, key, ".mq"))
    {

        unsigned int changed = 0;

        loadconfig(&disk, key, ".mq");

        while ((field = nextrecords(field)) != MQ_NONE && out.nnodes)
            changed |= prunerecords(field);

        if (changed && out.nnodes)
        {

            writestate(key, mq_getraw(&out, 0));
            notify(key);

        }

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

        struct mq_text keys[NUM_SECTIONS];
        unsigned int nkeys = 0;
        unsigned int child;
        unsigned int i;

        for (i = 0; (child = mq_getchild(&document, 0, i)) != MQ_NONE && nkeys < NUM_SECTIONS; i++)
        {

            if (mq_istyped(&document, child, MQ_NODE_OBJECT) && storesection(mq_getkey(&document, child), mq_getraw(&document, child)))
                keys[nkeys++] = mq_getkey(&document, child);

        }

        for (i = 0; i < nkeys; i++)
            notify(keys[i]);

    }

}

static void onchange(struct message *message)
{

    unsigned int i;

    for (i = 0; i < nwatches; i++)
    {

        if (watches[i].unit == message->source)
            prunesection(mq_maketext(watches[i].section));

    }

}

static void sendconfig(unsigned int target, struct mq_text key, unsigned int own)
{

    char name[NAMESSIZE];
    struct mq_text instance;

    instance.start = name;
    instance.length = cstring_write_fmt(name, NAMESSIZE, 0, "%w-%u", key.start, &key.length, &target);

    if ((own && loaddocument(&served, CONFIG_STATEPATH, instance, ".mq")) || loadsaved(&served, key))
        sendpart(target, own, key, mq_getraw(&served, 0));

}

static void serve(struct request *request)
{

    unsigned int length = cstring_length(request->names);
    unsigned int offset = 0;

    while (offset < length)
    {

        struct mq_text key;

        key.start = request->names + offset;
        key.length = buffer_findbyte(key.start, length - offset, ' ');

        if (key.length)
            sendconfig(request->source, key, request->own && !offset);

        offset += key.length + 1;

    }

    channel_send(request->source, MESSAGE_TYPE_QUERYRESPONSE, 0, 0);

}

static void onqueryrequest(struct message *message)
{

    struct request *request;

    if (nrequests != REQUESTS && message->length < NAMESSIZE)
    {

        request = &requests[(firstrequest + nrequests) % REQUESTS];
        request->source = message->source;
        request->own = !message->length;

        if (request->own)
            cstring_write_fmt(request->names, NAMESSIZE, 0, "%s\\0", (findlink(message->source) < nlinks) ? links[findlink(message->source)].names : "");
        else
            cstring_write_fmt(request->names, NAMESSIZE, 0, "%w\\0", message->data, &message->length);

        nrequests++;

        if (!serving)
        {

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

    }

    else
    {

        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Could not take request on service: %s\n", config_getstring("service"));

    }

}

static void onlink(struct message *message)
{

    unsigned int index = findlink(message->source);
    struct link *link;

    if ((index != nlinks || nlinks != NUM_LINKS) && message->length < NAMESSIZE)
    {

        if (index == nlinks)
            nlinks++;

        link = &links[index];
        link->target = message->source;

        cstring_write_fmt(link->names, NAMESSIZE, 0, "%w\\0", message->data, &message->length);

    }

    else
    {

        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Could not link to service: %s\n", config_getstring("service"));

    }

}

static void onunlink(struct message *message)
{

    unsigned int index = findlink(message->source);

    if (index < nlinks)
        removelink(index);

}

static void onmain(struct message *message)
{

    if (channel_announce(config_getstring("service")))
    {

        unsigned int i;

        channel_hold();

        for (i = 0; i < nunits; i++)
            channel_send(units[i], MESSAGE_TYPE_UNLINK, 0, 0);

    }

    else
    {

        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Could not announce service: %s\n", config_getstring("service"));

    }

}

void init(void)
{

    setdocument(&schema, schemadata, schemanodes);
    setdocument(&state, statedata, statenodes);
    setdocument(&disk, diskdata, disknodes);
    setdocument(&out, outdata, outnodes);
    setdocument(&served, serveddata, servednodes);
    channel_bind(MESSAGE_TYPE_CHANGE, onchange);
    channel_bind(MESSAGE_TYPE_CONFIG, onconfig);
    channel_bind(MESSAGE_TYPE_LINK, onlink);
    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_QUERYREQUEST, onqueryrequest);
    channel_bind(MESSAGE_TYPE_UNLINK, onunlink);

}

