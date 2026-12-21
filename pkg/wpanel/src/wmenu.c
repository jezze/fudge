#include <fudge.h>
#include <abi.h>

#define ENTRIES                         64
#define IDSIZE                          64
#define VOLUMESIZE                      32
#define COMMANDSIZE                     256
#define PATHSIZE                        128
#define FILESIZE                        0x1000
#define NODES                           128

struct entry
{

    char id[IDSIZE];
    char command[COMMANDSIZE];
    unsigned int used;
    unsigned int seen;

};

static struct entry entries[ENTRIES];
static char filedata[FILESIZE];
static struct mq_node nodes[NODES];
static struct mq_document document;

static struct entry *findentry(char *id)
{

    unsigned int i;

    for (i = 0; i < ENTRIES; i++)
    {

        if (entries[i].used && cstring_match(entries[i].id, id))
            return &entries[i];

    }

    return 0;

}

static struct entry *freeentry(void)
{

    unsigned int i;

    for (i = 0; i < ENTRIES; i++)
    {

        if (!entries[i].used)
            return &entries[i];

    }

    return 0;

}

static char *getfield(unsigned int parent, char *key)
{

    unsigned int id = mq_findchild(&document, parent, mq_maketext(key));

    return (mq_istyped(&document, id, MQ_NODE_SCALAR)) ? document.data + document.nodes[id].start + 1 : "";

}

static unsigned int hasquote(char *text)
{

    unsigned int length = cstring_length(text);

    return buffer_findbyte(text, length, '"') < length;

}

static void writecommand(char *out, char *command, char *volume)
{

    unsigned int length = cstring_length(command);
    unsigned int count = 0;
    unsigned int i;

    for (i = 0; i < length; i++)
    {

        if (i + 8 <= length && buffer_match(command + i, "{volume}", 8))
        {

            count += cstring_write_fmt(out, COMMANDSIZE, count, "%s", volume);
            i += 7;

        }

        else
        {

            count += buffer_write(out, COMMANDSIZE, command + i, 1, count);

        }

    }

    cstring_write_fmt(out, COMMANDSIZE, (count < COMMANDSIZE) ? count : COMMANDSIZE - 1, "\\0");

}

static void addentries(unsigned int wm, char *volume, char *name)
{

    char path[PATHSIZE];
    unsigned int target;
    unsigned int id;
    unsigned int length = cstring_length(volume) - 1;

    cstring_write_fmt(path, PATHSIZE, 0, "%sdata/menu/%s\\0", volume, name);

    target = fs_auth(path);
    id = (target) ? fs_walk(target, 0, path) : 0;

    if (id)
    {

        document.data = filedata;
        document.count = fs_read_full(target, id, filedata, FILESIZE, 0);
        document.nodes = nodes;
        document.maxnodes = NODES;
        document.nnodes = 0;

        if (document.count != FILESIZE && mq_parse(&document))
        {

            mq_terminate(&document);

            if (mq_istyped(&document, 0, MQ_NODE_OBJECT))
            {

                unsigned int entry;

                for (entry = 1; entry < document.nnodes && entry < document.nodes[0].next; entry = document.nodes[entry].next)
                {

                    char *menu = getfield(entry, "menu");
                    char *label = getfield(entry, "label");
                    char *command = getfield(entry, "command");
                    char *key = document.data + document.nodes[entry].key;
                    char widgetid[IDSIZE];
                    struct entry *current;

                    if (!mq_istyped(&document, entry, MQ_NODE_OBJECT) || !cstring_length(menu) || !cstring_length(command) || hasquote(menu) || hasquote(label))
                        continue;

                    if (length + cstring_length(key) + 7 > IDSIZE)
                        continue;

                    cstring_write_fmt(widgetid, IDSIZE, 0, "menu-%w-%s\\0", volume, &length, key);

                    if (hasquote(widgetid))
                        continue;

                    current = findentry(widgetid);

                    if (!current)
                    {

                        current = freeentry();

                        if (!current)
                            return;

                        cstring_write_fmt(current->id, IDSIZE, 0, "%s\\0", widgetid);
                        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "+ item id \"%s\" in \"%s-layout\" padding \"4\" onclick \"run\"\n+ text in \"%s\" label \"%s\"\n", widgetid, menu, widgetid, label);

                        current->used = 1;

                    }

                    writecommand(current->command, command, volume);

                    current->seen = 1;

                }

            }

        }

    }

}

static void scanvolume(unsigned int wm, char *volume)
{

    char path[PATHSIZE];
    struct record directory;
    unsigned int target;
    unsigned int id;

    cstring_write_fmt(path, PATHSIZE, 0, "%sdata/menu/\\0", volume);

    target = fs_auth(path);
    id = (target) ? fs_walk(target, 0, path) : 0;

    if (!id || (fs_stat(target, id, &directory) && directory.type == RECORD_TYPE_DIRECTORY))
    {

        unsigned char data[MESSAGE_SIZE];
        unsigned int count;
        unsigned int offset = 0;

        while (id && (count = fs_read(target, id, data, MESSAGE_SIZE, offset)))
        {

            unsigned int i;

            for (i = 0; i < count; i += sizeof (struct record))
            {

                struct record *record = (struct record *)(data + i);
                char name[RECORD_NAMESIZE + 1];

                offset = record->offset;

                if (record->type != RECORD_TYPE_NORMAL || record->length < 4 || !buffer_match(record->name + record->length - 3, ".mq", 3))
                    continue;

                cstring_write_fmt(name, RECORD_NAMESIZE + 1, 0, "%w\\0", record->name, &record->length);
                addentries(wm, volume, name);

            }

        }

    }

}

static void refresh(unsigned int wm)
{

    unsigned int service = channel_lookup("namesrv");
    unsigned int root = (service) ? fs_walk(service, 0, "namesrv:") : 0;
    unsigned char data[MESSAGE_SIZE];
    unsigned int count;
    unsigned int offset = 0;
    unsigned int i;

    for (i = 0; i < ENTRIES; i++)
        entries[i].seen = 0;

    while (root && (count = fs_read(service, root, data, MESSAGE_SIZE, offset)))
    {

        for (i = 0; i < count; i += sizeof (struct record))
        {

            struct record *record = (struct record *)(data + i);
            char volume[VOLUMESIZE];

            offset = record->offset;

            if (record->name[0] == '.' || record->length + 2 > VOLUMESIZE)
                continue;

            cstring_write_fmt(volume, VOLUMESIZE, 0, "%w:\\0", record->name, &record->length);
            scanvolume(wm, volume);

        }

    }

    for (i = 0; i < ENTRIES; i++)
    {

        if (entries[i].used && !entries[i].seen)
        {

            channel_send_fmt(wm, MESSAGE_TYPE_DATA, "- %s\n", entries[i].id);

            entries[i].used = 0;

        }

    }

}

static void onmain(struct message *message)
{

    unsigned int wm = channel_lookup(config_getstring("wm-service"));
    unsigned int service = channel_lookup("namesrv");

    if (wm)
    {

        channel_send(service, MESSAGE_TYPE_LINK, 0, 0);
        refresh(wm);
        channel_hold();
        channel_send(service, MESSAGE_TYPE_UNLINK, 0, 0);
        channel_send(wm, MESSAGE_TYPE_WMUNMAP, 0, 0);

    }

}

static void onchange(struct message *message)
{

    unsigned int wm = channel_lookup(config_getstring("wm-service"));

    if (wm && message->source == channel_lookup("namesrv"))
        refresh(wm);

}

static void onwmevent(struct message *message)
{

    struct message_wmevent *event = message_validate(MESSAGE_TYPE_WMEVENT, message->data, message->length);

    if (event)
    {

        char *data = (char *)(event + 1);
        unsigned int length = buffer_findbyte(data, event->length - 1, '\n');
        struct line_value id = line_getvalue(data, length, "id");

        if (line_iskind(data, length, "run") && id.length < IDSIZE)
        {

            char key[IDSIZE];
            struct entry *entry;

            cstring_write_fmt(key, IDSIZE, 0, "%w\\0", id.start, &id.length);

            entry = findentry(key);

            if (entry)
                system_run(0, "%s &", entry->command);

        }

    }

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_CHANGE, onchange);
    channel_bind(MESSAGE_TYPE_WMEVENT, onwmevent);

}

