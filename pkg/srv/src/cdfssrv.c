#include <fudge.h>
#include <abi.h>
#include <disk.h>

#define NAMESIZE                        256
#define NAMES_PLAIN                     0
#define NAMES_JOLIET                    1
#define NAMES_ROCKRIDGE                 2
#define ENTRIES                         64
#define SECTORLIMIT                     (0xFFFFFFFF / ENTRIES)

struct node
{

    unsigned int found;
    unsigned int extent;
    unsigned int size;
    unsigned int type;

};

struct cursor
{

    unsigned int extent;
    unsigned int size;
    unsigned int next;
    unsigned int id;
    struct node node;
    unsigned int length;
    char name[NAMESIZE];

};

struct span
{

    unsigned int sector;
    unsigned int sectors;
    unsigned int count;

};

static struct message_blockinfo blockinfo;
static char *blockbuffer;
static unsigned int block;
static unsigned int partsector;
static unsigned int root;
static unsigned int names;
static unsigned int suspskip;
static unsigned char cache[CDFS_SECTORSIZE];
static unsigned int cached;

static unsigned int sendblockrequest(unsigned int sector, unsigned int count)
{

    struct message_blockrequest request;
    struct message_blockresponse response;

    request.sector = partsector + sector * (CDFS_SECTORSIZE / MESSAGE_SECTORSIZE);
    request.count = count;
    request.page = page_number(blockbuffer);

    return (channel_request(block, MESSAGE_TYPE_BLOCKREADREQUEST, sizeof (struct message_blockrequest), &request, MESSAGE_TYPE_BLOCKREADRESPONSE, sizeof (struct message_blockresponse), &response)) ? response.count : 0;

}

static unsigned int readsector(unsigned int sector)
{

    if (cached != sector + 1)
    {

        if (sendblockrequest(sector, CDFS_SECTORSIZE) == CDFS_SECTORSIZE)
        {

            buffer_copy(cache, blockbuffer, CDFS_SECTORSIZE);

            cached = sector + 1;

        }

        else
        {

            return 0;

        }

    }

    return 1;

}

static unsigned int checkentry(unsigned int offset)
{

    struct cdfs_entry *entry = (struct cdfs_entry *)&cache[offset];

    return offset + CDFS_ENTRYSIZE <= CDFS_SECTORSIZE && entry->length >= CDFS_ENTRYSIZE + entry->namelength && offset + entry->length <= CDFS_SECTORSIZE;

}

static struct node getentrynode(unsigned int offset)
{

    struct cdfs_entry *entry = (struct cdfs_entry *)&cache[offset];
    struct node node;

    node.found = 1;
    node.extent = cdfs_read32(entry->extent);
    node.size = cdfs_read32(entry->size);
    node.type = (entry->flags & CDFS_FLAG_DIRECTORY) ? RECORD_TYPE_DIRECTORY : RECORD_TYPE_NORMAL;

    return node;

}

static unsigned int makeid(unsigned int sector, unsigned int offset)
{

    unsigned int current = 0;
    unsigned int index = 0;

    while (current < offset && checkentry(current))
    {

        struct cdfs_entry *entry = (struct cdfs_entry *)&cache[current];

        current += entry->length;
        index++;

    }

    return sector * ENTRIES + index;

}

static unsigned int getentryoffset(unsigned int id)
{

    unsigned int offset = 0;

    if (id && readsector(id / ENTRIES))
    {

        unsigned int index;

        for (index = id % ENTRIES; index; index--)
        {

            struct cdfs_entry *entry = (struct cdfs_entry *)&cache[offset];

            if (!checkentry(offset))
                return CDFS_SECTORSIZE;

            offset += entry->length;

        }

    }

    else
    {

        return CDFS_SECTORSIZE;

    }

    return offset;

}

static struct node getnode(unsigned int id)
{

    unsigned int offset = getentryoffset(id);
    struct node node;

    if (!checkentry(offset))
    {

        node.found = 0;
        node.extent = 0;
        node.size = 0;
        node.type = RECORD_TYPE_NORMAL;

    }

    else
    {

        return getentrynode(offset);

    }

    return node;

}

static void appendname(struct cursor *cursor, unsigned char c)
{

    if (cursor->length < NAMESIZE - 1)
    {

        cursor->name[cursor->length] = c;
        cursor->length++;

    }

}

static void getplainname(struct cursor *cursor, unsigned int offset, unsigned int count)
{

    unsigned int i;

    for (i = 0; i < count && cache[offset + i] != ';'; i++)
        appendname(cursor, (cache[offset + i] >= 'A' && cache[offset + i] <= 'Z') ? cache[offset + i] + ('a' - 'A') : cache[offset + i]);

    if (cursor->length > 1 && cursor->name[cursor->length - 1] == '.')
        cursor->length--;

}

static void getjolietname(struct cursor *cursor, unsigned int offset, unsigned int count)
{

    unsigned int i;

    for (i = 0; i + 1 < count; i += 2)
    {

        unsigned int codepoint = (cache[offset + i] << 8) | cache[offset + i + 1];

        if (codepoint == ';')
            break;

        if (codepoint >= 0xD800 && codepoint < 0xE000)
        {

            unsigned int low = (i + 3 < count) ? (cache[offset + i + 2] << 8) | cache[offset + i + 3] : 0;

            if (codepoint < 0xDC00 && low >= 0xDC00 && low < 0xE000)
            {

                codepoint = 0x10000 + ((codepoint - 0xD800) << 10) + (low - 0xDC00);
                i += 2;

            }

            else
            {

                codepoint = 0xFFFD;

            }

        }

        cursor->length += utf8_write(cursor->name + cursor->length, NAMESIZE - 1 - cursor->length, codepoint);

    }

}

static unsigned int getrockridgename(struct cursor *cursor, unsigned int offset)
{

    struct cdfs_entry *entry = (struct cdfs_entry *)&cache[offset];
    unsigned int end = offset + entry->length;
    unsigned int position = offset + CDFS_ENTRYSIZE + entry->namelength + ((entry->namelength % 2) ? 0 : 1) + suspskip;

    while (position + 4 <= end && cache[position + 2] >= 4 && position + cache[position + 2] <= end)
    {

        unsigned int length = cache[position + 2];

        if (cache[position] == 'S' && cache[position + 1] == 'T')
            break;

        if (cache[position] == 'N' && cache[position + 1] == 'M')
        {

            unsigned int i;

            for (i = 5; i < length; i++)
                appendname(cursor, cache[position + i]);

        }

        position += length;

    }

    return cursor->length;

}

static void getname(struct cursor *cursor, unsigned int offset)
{

    struct cdfs_entry *entry = (struct cdfs_entry *)&cache[offset];
    unsigned int nameoffset = offset + CDFS_ENTRYSIZE;

    cursor->length = 0;

    if (entry->namelength == 1 && cache[nameoffset] < 2)
    {

        appendname(cursor, '.');

        if (cache[nameoffset] == 1)
            appendname(cursor, '.');

    }

    else if (names == NAMES_JOLIET)
    {

        getjolietname(cursor, nameoffset, entry->namelength);

    }

    else if (names != NAMES_ROCKRIDGE || !getrockridgename(cursor, offset))
    {

        getplainname(cursor, nameoffset, entry->namelength);

    }

}

static unsigned int nextentry(struct cursor *cursor)
{

    while (cursor->next < cursor->size)
    {

        unsigned int sector = cursor->extent + cursor->next / CDFS_SECTORSIZE;
        unsigned int offset = cursor->next % CDFS_SECTORSIZE;
        struct cdfs_entry *entry = (struct cdfs_entry *)&cache[offset];

        if (!readsector(sector))
            return 0;

        if (offset + CDFS_ENTRYSIZE > CDFS_SECTORSIZE || !entry->length)
        {

            cursor->next += CDFS_SECTORSIZE - offset;

            continue;

        }

        if (!checkentry(offset))
            return 0;

        cursor->next += entry->length;

        if (!(entry->flags & CDFS_FLAG_ASSOCIATED))
        {

            cursor->node = getentrynode(offset);
            cursor->id = (cursor->node.type == RECORD_TYPE_DIRECTORY) ? cursor->node.extent * ENTRIES : makeid(sector, offset);

            getname(cursor, offset);

            return 1;

        }

    }

    return 0;

}

static void initcursor(struct cursor *cursor, struct node *directory, unsigned int offset)
{

    cursor->extent = directory->extent;
    cursor->size = directory->size;
    cursor->next = offset;
    cursor->length = 0;

}

static unsigned int findentry(unsigned int id, char *path, unsigned int length)
{

    struct node node = getnode(id);

    if (node.type == RECORD_TYPE_DIRECTORY)
    {

        struct cursor cursor;

        initcursor(&cursor, &node, 0);

        while (nextentry(&cursor))
        {

            if (cursor.length == length && buffer_match(cursor.name, path, length))
                return cursor.id;

        }

    }

    return 0;

}

static unsigned int walk(unsigned int id, char *path, unsigned int length)
{

    unsigned int offset = 0;

    while (offset < length)
    {

        unsigned int next = buffer_eachbyte(path, length, '/', offset);
        unsigned int count = (next ? next : length + 1) - offset - 1;

        if (count)
        {

            id = findentry(id, path + offset, count);

            if (!id)
                return 0;

        }

        offset += count + 1;

    }

    return id;

}

static unsigned int readdirectory(struct node *directory, unsigned int offset, unsigned int capacity, struct record *records)
{

    struct cursor cursor;
    unsigned int i = 0;

    initcursor(&cursor, directory, offset);

    while ((i + 1) * sizeof (struct record) <= capacity && nextentry(&cursor))
    {

        record_init(&records[i], cursor.id, cursor.node.type, cursor.node.size, cursor.next, cursor.length, cursor.name);

        i++;

    }

    return i * sizeof (struct record);

}

static struct span getspan(struct node *node, unsigned int offset, unsigned int count, unsigned int capacity)
{

    unsigned int skip = offset % CDFS_SECTORSIZE;
    unsigned int room = PAGE_SIZE - PAGE_SIZE % CDFS_SECTORSIZE - skip;
    struct span span;

    span.count = count;

    if (span.count > capacity)
        span.count = capacity;

    if (span.count > node->size - offset)
        span.count = node->size - offset;

    if (span.count > room)
        span.count = room;

    span.sector = node->extent + offset / CDFS_SECTORSIZE;
    span.sectors = (skip + span.count + CDFS_SECTORSIZE - 1) / CDFS_SECTORSIZE;

    return span;

}

static unsigned int readfile(struct node *node, unsigned int offset, unsigned int count, unsigned int capacity, void *data)
{

    if (offset < node->size)
    {

        struct span span = getspan(node, offset, count, capacity);

        if (sendblockrequest(span.sector, span.sectors * CDFS_SECTORSIZE) == span.sectors * CDFS_SECTORSIZE)
            return buffer_write(data, capacity, blockbuffer + offset % CDFS_SECTORSIZE, span.count, 0);

    }

    return 0;

}

static unsigned int stat(unsigned int id, struct record *record)
{

    struct node node = getnode(id);

    if (node.found)
    {

        struct cursor cursor;

        cursor.length = 0;

        if (node.type != RECORD_TYPE_DIRECTORY)
            getname(&cursor, getentryoffset(id));

        record_init(record, id, node.type, node.size, 0, cursor.length, cursor.name);

    }

    else
    {

        return 0;

    }

    return sizeof (struct record);

}

static unsigned int isjoliet(struct cdfs_descriptor *descriptor)
{

    if (buffer_match(descriptor->escape, "%/", 2))
        return descriptor->escape[2] == '@' || descriptor->escape[2] == 'C' || descriptor->escape[2] == 'E';

    return 0;

}

static unsigned int hassusp(void)
{

    struct cdfs_entry *entry = (struct cdfs_entry *)cache;

    if (readsector(root / ENTRIES) && checkentry(0) && entry->length >= CDFS_ENTRYSIZE + 8)
    {

        unsigned char *field = &cache[CDFS_ENTRYSIZE];

        if (field[1] == 'S' && field[2] == 'P' && field[5] == 0xBE && field[6] == 0xEF)
        {

            suspskip = field[7];

            return 1;

        }

    }

    return 0;

}

static unsigned int findroot(void)
{

    struct cdfs_descriptor *descriptor = (struct cdfs_descriptor *)cache;
    unsigned int joliet = 0;
    unsigned int sector;

    for (sector = CDFS_DESCRIPTORSECTOR; sector < CDFS_DESCRIPTORSECTOR + CDFS_DESCRIPTORLIMIT && readsector(sector); sector++)
    {

        if (!cdfs_validate(descriptor) || descriptor->type == CDFS_TYPE_TERMINATOR)
            break;

        if (!checkentry(descriptor->root - cache))
            continue;

        if (descriptor->type == CDFS_TYPE_PRIMARY && cdfs_read32(descriptor->sectorcount) > SECTORLIMIT)
            return 0;

        if (descriptor->type == CDFS_TYPE_PRIMARY && !root)
            root = getentrynode(descriptor->root - cache).extent * ENTRIES;

        if (descriptor->type == CDFS_TYPE_SUPPLEMENTARY && !joliet && isjoliet(descriptor))
            joliet = getentrynode(descriptor->root - cache).extent * ENTRIES;

    }

    if (root && hassusp())
        names = NAMES_ROCKRIDGE;
    else if (joliet)
        names = NAMES_JOLIET;
    else
        names = NAMES_PLAIN;

    if (names == NAMES_JOLIET)
        root = joliet;

    return root;

}

static void onreadrequest(struct message *message)
{

    struct message_readrequest *request = message_validate(message);
    void *data = (request) ? page_address(request->page) : 0;

    if (data)
    {

        struct node node = getnode(request->id);
        unsigned int count;

        if (node.type == RECORD_TYPE_DIRECTORY)
            count = readdirectory(&node, request->offset, PAGE_SIZE, data);
        else
            count = readfile(&node, request->offset, request->count, PAGE_SIZE, data);

        channel_give(message->source, MESSAGE_TYPE_DATA, count, data);

    }

}

static void onstatrequest(struct message *message)
{

    unsigned char data[MESSAGE_SIZE];
    struct message_statrequest *request = message_validate(message);
    struct message_statresponse *response = (struct message_statresponse *)data;

    response->count = (request) ? stat(request->id, (struct record *)(response + 1)) : 0;

    channel_send(message->source, MESSAGE_TYPE_STATRESPONSE, sizeof (struct message_statresponse) + response->count, data);

}

static void onwalkrequest(struct message *message)
{

    struct message_walkrequest *request = message_validate(message);
    struct message_walkresponse response;

    response.id = (request) ? walk((request->parent) ? request->parent : root, (char *)(request + 1), request->length) : 0;

    channel_send(message->source, MESSAGE_TYPE_WALKRESPONSE, sizeof (struct message_walkresponse), &response);

}

static void oninfo(struct message *message)
{

    struct message_volumeinfo volumeinfo;

    buffer_clear(&volumeinfo, sizeof (struct message_volumeinfo));
    cstring_write_fmt(volumeinfo.blockservice, MESSAGE_IDSIZE - 1, 0, "%s", config_getstring("block-service"));

    volumeinfo.partsector = partsector;

    channel_send(message->source, MESSAGE_TYPE_VOLUMEINFO, sizeof (struct message_volumeinfo), &volumeinfo);

}

static void onchange(struct message *message)
{

    if (message->source == block)
        channel_close();

}

static void onmain(struct message *message)
{

    block = channel_lookup(config_getstring("block-service"));
    partsector = config_getdecimal("partsector");

    if (block)
    {

        channel_send(block, MESSAGE_TYPE_LINK, 0, 0);

        if (channel_request(block, MESSAGE_TYPE_INFO, 0, 0, MESSAGE_TYPE_BLOCKINFO, sizeof (struct message_blockinfo), &blockinfo))
        {

            if (findroot())
            {

                if (channel_announce(config_getstring("service")))
                {

                    channel_hold();

                }

                else
                {

                    channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Could not announce service: %s\n", config_getstring("service"));

                }

            }

        }

        channel_send(block, MESSAGE_TYPE_UNLINK, 0, 0);

    }

}

void init(void)
{

    blockbuffer = page_alloc();
    channel_bind(MESSAGE_TYPE_CHANGE, onchange);
    channel_bind(MESSAGE_TYPE_INFO, oninfo);
    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_READREQUEST, onreadrequest);
    channel_bind(MESSAGE_TYPE_STATREQUEST, onstatrequest);
    channel_bind(MESSAGE_TYPE_WALKREQUEST, onwalkrequest);

}

