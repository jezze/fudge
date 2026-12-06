#include <fudge.h>
#include <abi.h>
#include <disk.h>

#define DISKS                           8
#define TYPES                           3
#define MBR_PARTITIONS                  4
#define MBR_DISKID                      440
#define GPT_ENTRIES                     128
#define GPT_ENTRYSIZE                   128
#define GPT_TABLESIZE                   (GPT_ENTRIES * GPT_ENTRYSIZE)
#define GPT_HEADERSIZE                  92
#define GUIDSIZE                        16
#define MIB                             0x100000
#define SIZEDIGITS                      7
#define TYPENAMESIZE                    16
#define NAMESIZE                        37
#define SERVICENAMESIZE                 64
#define TYPELABELSIZE                   16
#define TABLES                          3
#define DIALOGSIZE                      2048
#define TABLE_NONE                      0
#define TABLE_MBR                       1
#define TABLE_GPT                       2
#define VIEWS                           2
#define VIEW_PARTITIONING               0
#define VIEW_VOLUMES                    1
#define FORMATS                         2
#define VOLUMES                         32
#define VOLUMENAMESIZE                  32
#define DISKLABELSIZE                   64
#define PARTITIONTEXTSIZE               24
#define VOLUMEWAITS                     40
#define VOLUMEWAITMS                    50

struct type
{

    char label[TYPELABELSIZE];
    unsigned char mbrid;
    unsigned char guid[GUIDSIZE];

};

struct span
{

    unsigned int used;
    unsigned int start;
    unsigned int count;

};

struct chs
{

    unsigned char head;
    unsigned char sector;
    unsigned char cylinder;

};

struct guid
{

    unsigned char bytes[GUIDSIZE];

};

struct typename
{

    char text[TYPENAMESIZE];

};

struct name
{

    char text[NAMESIZE];

};

struct digits
{

    char text[SIZEDIGITS + 1];

};

struct disklabel
{

    char text[DISKLABELSIZE];

};

struct partitiontext
{

    char text[PARTITIONTEXTSIZE];

};

struct volume
{

    char name[VOLUMENAMESIZE];
    unsigned int selected;

};

struct device
{

    unsigned int target;
    unsigned int blocksize;
    unsigned int blockcount;
    unsigned int sectors;

};

struct partitionentry
{

    unsigned int index;
    unsigned int start;
    unsigned int count;

};

struct partitions
{

    struct device device;
    unsigned int count;
    struct partitionentry entries[GPT_ENTRIES];

};

static struct type types[TYPES] = {
    {"FAT32", 0x0C, {0xA2, 0xA0, 0xD0, 0xEB, 0xE5, 0xB9, 0x33, 0x44, 0x87, 0xC0, 0x68, 0xB6, 0xB7, 0x26, 0x99, 0xC7}},
    {"Linux", 0x83, {0xAF, 0x3D, 0xC6, 0x0F, 0x83, 0x84, 0x72, 0x47, 0x8E, 0x79, 0x3D, 0x69, 0xD8, 0x47, 0x7D, 0xE4}},
    {"EFI system", 0xEF, {0x28, 0x73, 0x2A, 0xC1, 0x1F, 0xF8, 0xD2, 0x11, 0xBA, 0x4B, 0x00, 0xA0, 0xC9, 0x3E, 0xC9, 0x3B}}
};
static char *tablenames[TABLES] = {"None", "MBR", "GPT"};
static char *viewlabels[VIEWS] = {"Partition", "Volume"};
static char *viewids[VIEWS] = {"partitioning", "volumes"};
static unsigned int disks[DISKS];
static struct disklabel disklabels[DISKS];
static unsigned int ndisks;
static unsigned int disk;
static unsigned int block;
static struct message_blockinfo blockinfo;
/* the page block data goes in and out through */
static unsigned long blockbuffer;
static unsigned char scratch[PAGE_SIZE];
static unsigned int table;
static struct mbr mbr;
static struct gpt_header header;
static unsigned char entries[GPT_TABLESIZE];
static unsigned char selected[GPT_ENTRIES];
static unsigned int dirty;
static unsigned int type;
static unsigned int adding;
static struct digits sizetext;
static unsigned int formatting;
static unsigned int formattable = TABLE_GPT;
static unsigned int view;
static struct volume volumes[VOLUMES];
static unsigned int nvolumes;
static unsigned int creating;
static unsigned int volumedisk;
static struct partitions volumeparts;
static unsigned int volumepart;
static char volumename[VOLUMENAMESIZE];
static unsigned int timer;
static unsigned int busy;
static struct mtwist_state mtwist;

static unsigned int reachable(unsigned int lba, unsigned int count)
{

    unsigned int limit = 0xFFFFFFFF / (blockinfo.blocksize / MESSAGE_SECTORSIZE);

    return lba <= limit && count <= limit - lba;

}

static unsigned int transfer(unsigned int event, unsigned int reply, unsigned int lba, unsigned int count)
{

    struct message_blockrequest request;
    struct message_blockresponse response;

    request.sector = lba * (blockinfo.blocksize / MESSAGE_SECTORSIZE);
    request.count = count;
    request.page = page_number((void *)blockbuffer);

    return reachable(lba, count / blockinfo.blocksize) && channel_request(block, event, sizeof (struct message_blockrequest), &request, reply, sizeof (struct message_blockresponse), &response) && response.count == count;

}

static unsigned int readblocks(unsigned int lba, unsigned char *data, unsigned int count)
{

    unsigned int offset;

    for (offset = 0; offset < count; offset += PAGE_SIZE)
    {

        unsigned int chunk = (count - offset < PAGE_SIZE) ? count - offset : PAGE_SIZE;

        if (!transfer(MESSAGE_TYPE_BLOCKREADREQUEST, MESSAGE_TYPE_BLOCKREADRESPONSE, lba + offset / blockinfo.blocksize, chunk))
            return 0;

        buffer_copy(data + offset, (void *)blockbuffer, chunk);

    }

    return 1;

}

static unsigned int writeblocks(unsigned int lba, unsigned char *data, unsigned int count)
{

    unsigned int offset;

    for (offset = 0; offset < count; offset += PAGE_SIZE)
    {

        unsigned int chunk = (count - offset < PAGE_SIZE) ? count - offset : PAGE_SIZE;

        buffer_copy((void *)blockbuffer, data + offset, chunk);

        if (!transfer(MESSAGE_TYPE_BLOCKWRITEREQUEST, MESSAGE_TYPE_BLOCKWRITERESPONSE, lba + offset / blockinfo.blocksize, chunk))
            return 0;

    }

    return 1;

}

static unsigned int getblockspermib(void)
{

    return MIB / blockinfo.blocksize;

}

static unsigned int gettableblocks(void)
{

    unsigned int size = gpt_read32(header.entrycount) * gpt_read32(header.entrysize);

    return (size + blockinfo.blocksize - 1) / blockinfo.blocksize;

}

static struct gpt_entry *getentry(unsigned int index)
{

    return (struct gpt_entry *)(entries + index * gpt_read32(header.entrysize));

}

static unsigned int getslots(void)
{

    switch (table)
    {

    case TABLE_MBR:
        return MBR_PARTITIONS;

    case TABLE_GPT:
        return gpt_read32(header.entrycount);

    }

    return 0;

}

static struct span getspan(unsigned int index)
{

    struct span span;

    span.used = 0;
    span.start = 0;
    span.count = 0;

    if (table == TABLE_MBR)
    {

        struct mbr_partition *partition = &mbr.partition[index];

        span.used = partition->systemid != 0;
        span.start = mbr_read32(partition->sectorlba);
        span.count = mbr_read32(partition->sectortotal);

    }

    if (table == TABLE_GPT)
    {

        struct gpt_entry *entry = getentry(index);
        unsigned int first = gpt_read32(entry->firstlba);
        unsigned int last = gpt_read32(entry->lastlba);

        span.used = gpt_isused(entry);
        span.start = first;
        span.count = (last >= first) ? last - first + 1 : 0;

    }

    return span;

}

static unsigned int getspanend(struct span *span)
{

    return (span->count > 0xFFFFFFFF - span->start) ? 0xFFFFFFFF : span->start + span->count;

}

static struct span getusable(void)
{

    struct span span;

    span.used = 1;
    span.start = 1;
    span.count = blockinfo.blockcount - 1;

    if (table == TABLE_GPT)
    {

        span.start = gpt_read32(header.firstlba);
        span.count = gpt_read32(header.lastlba) - span.start + 1;

    }

    return span;

}

/* a count of 0 asks for the largest gap */
static struct span findspace(unsigned int count)
{

    struct span usable = getusable();
    unsigned int align = getblockspermib();
    unsigned int position = usable.start;
    unsigned int end = getspanend(&usable);
    struct span best;

    best.used = 0;
    best.start = 0;
    best.count = 0;

    while (position < end)
    {

        unsigned int next = end;
        unsigned int blocked = 0;
        unsigned int pad;
        unsigned int i;

        for (i = 0; i < getslots(); i++)
        {

            struct span span = getspan(i);
            unsigned int spanend = getspanend(&span);

            if (!span.used || !span.count)
                continue;

            if (span.start <= position && position < spanend)
            {

                position = spanend;
                blocked = 1;

                break;

            }

            if (span.start > position && span.start < next)
                next = span.start;

        }

        if (blocked)
            continue;

        pad = (align - position % align) % align;

        if (pad < next - position)
        {

            unsigned int start = position + pad;
            unsigned int size = next - start;

            if (count && size >= count)
            {

                best.used = 1;
                best.start = start;
                best.count = count;

                return best;

            }

            if (!count && size > best.count)
            {

                best.used = 1;
                best.start = start;
                best.count = size;

            }

        }

        position = next;

    }

    return best;

}

static unsigned int findslot(void)
{

    unsigned int i;

    for (i = 0; i < getslots(); i++)
    {

        struct span span = getspan(i);

        if (!span.used)
            break;

    }

    return i;

}

static struct chs getchs(unsigned int lba)
{

    unsigned int cylinder = lba / (255 * 63);
    struct chs chs;

    if (cylinder > 1023)
    {

        chs.head = 0xFE;
        chs.sector = 0xFF;
        chs.cylinder = 0xFF;

    }

    else
    {

        chs.head = (lba / 63) % 255;
        chs.sector = (lba % 63 + 1) | ((cylinder >> 2) & 0xC0);
        chs.cylinder = cylinder;

    }

    return chs;

}

static struct guid makeguid(void)
{

    struct guid guid;
    unsigned int i;

    for (i = 0; i < GUIDSIZE; i += 4)
        gpt_write32(guid.bytes + i, mtwist_rand(&mtwist));

    /* random version 4, variant 1 */
    guid.bytes[7] = (guid.bytes[7] & 0x0F) | 0x40;
    guid.bytes[8] = (guid.bytes[8] & 0x3F) | 0x80;

    return guid;

}

static unsigned int getheadercrc(struct gpt_header *gpt)
{

    struct gpt_header copy;

    buffer_copy(&copy, gpt, sizeof (struct gpt_header));
    gpt_write32(copy.headercrc, 0);

    return ~gpt_crc32(0xFFFFFFFF, &copy, sizeof (struct gpt_header));

}

static unsigned int getentrycrc(void)
{

    return ~gpt_crc32(0xFFFFFFFF, entries, gpt_read32(header.entrycount) * gpt_read32(header.entrysize));

}

static unsigned int loadgpt(void)
{

    unsigned int entrysize;
    unsigned int entrycount;
    unsigned int i;

    if (!readblocks(1, scratch, blockinfo.blocksize))
        return 0;

    buffer_copy(&header, scratch, sizeof (struct gpt_header));

    if (!gpt_validate(&header) || gpt_read32(header.headersize) != GPT_HEADERSIZE || gpt_read32(header.headercrc) != getheadercrc(&header))
        return 0;

    /* blockcount is 32 bits, so a table reaching past that is not this disk's */
    if (gpt_read32(header.firstlba + 4) || gpt_read32(header.lastlba + 4) || gpt_read32(header.backuplba + 4) || gpt_read32(header.entrylba + 4))
        return 0;

    entrysize = gpt_read32(header.entrysize);
    entrycount = gpt_read32(header.entrycount);

    if (entrysize % GPT_ENTRYSIZE || entrycount > GPT_TABLESIZE / entrysize)
        return 0;

    if (gpt_read32(header.firstlba) > gpt_read32(header.lastlba) || gpt_read32(header.backuplba) <= gettableblocks())
        return 0;

    buffer_clear(entries, GPT_TABLESIZE);

    if (!readblocks(gpt_read32(header.entrylba), entries, gettableblocks() * blockinfo.blocksize))
        return 0;

    if (gpt_read32(header.entrycrc) != getentrycrc())
        return 0;

    for (i = 0; i < entrycount; i++)
    {

        struct gpt_entry *entry = getentry(i);

        if (gpt_isused(entry) && (gpt_read32(entry->firstlba + 4) || gpt_read32(entry->lastlba + 4)))
            return 0;

    }

    return 1;

}

static void load(void)
{

    buffer_clear(&mbr, sizeof (struct mbr));

    table = TABLE_NONE;
    dirty = 0;

    if (!readblocks(0, scratch, blockinfo.blocksize))
        return;

    buffer_copy(&mbr, scratch, sizeof (struct mbr));

    if (!mbr_validate(&mbr))
        return;

    if (mbr.partition[0].systemid == 0xEE)
        table = (loadgpt()) ? TABLE_GPT : TABLE_NONE;
    else
        table = TABLE_MBR;

}

static void newmbr(void)
{

    buffer_clear(&mbr, sizeof (struct mbr));
    mbr_write32(mbr.boot + MBR_DISKID, mtwist_rand(&mtwist));

    mbr.signature[0] = 0x55;
    mbr.signature[1] = 0xAA;
    table = TABLE_MBR;
    dirty = 1;

}

static unsigned int newgpt(void)
{

    unsigned int tableblocks = GPT_TABLESIZE / blockinfo.blocksize;
    unsigned int last = blockinfo.blockcount - 1;
    struct mbr_partition *protective = &mbr.partition[0];
    struct chs start = getchs(1);
    struct chs end = getchs(last);
    struct guid guid = makeguid();

    if (blockinfo.blockcount < 2 * tableblocks + 2 * getblockspermib())
        return 0;

    newmbr();

    protective->headbase = start.head;
    protective->sectorbase = start.sector;
    protective->cylinderbase = start.cylinder;
    protective->systemid = 0xEE;
    protective->headlimit = end.head;
    protective->sectorlimit = end.sector;
    protective->cylinderlimit = end.cylinder;

    mbr_write32(protective->sectorlba, 1);
    mbr_write32(protective->sectortotal, last);
    buffer_clear(&header, sizeof (struct gpt_header));
    buffer_copy(header.signature, "EFI PART", 8);
    gpt_write32(header.revision, 0x00010000);
    gpt_write32(header.headersize, GPT_HEADERSIZE);
    gpt_write32(header.currentlba, 1);
    gpt_write32(header.backuplba, last);
    gpt_write32(header.firstlba, 2 + tableblocks);
    gpt_write32(header.lastlba, last - 1 - tableblocks);
    buffer_copy(header.guid, guid.bytes, GUIDSIZE);
    gpt_write32(header.entrylba, 2);
    gpt_write32(header.entrycount, GPT_ENTRIES);
    gpt_write32(header.entrysize, GPT_ENTRYSIZE);
    buffer_clear(entries, GPT_TABLESIZE);

    table = TABLE_GPT;
    dirty = 1;

    return 1;

}

static unsigned int writeheader(struct gpt_header *gpt)
{

    gpt_write32(gpt->entrycrc, getentrycrc());
    gpt_write32(gpt->headercrc, getheadercrc(gpt));
    buffer_clear(scratch, blockinfo.blocksize);
    buffer_copy(scratch, gpt, sizeof (struct gpt_header));

    return writeblocks(gpt_read32(gpt->currentlba), scratch, blockinfo.blocksize);

}

static unsigned int writegpt(void)
{

    unsigned int tablesize = gettableblocks() * blockinfo.blocksize;
    struct gpt_header backup;

    buffer_copy(&backup, &header, sizeof (struct gpt_header));
    buffer_copy(backup.currentlba, header.backuplba, 8);
    buffer_copy(backup.backuplba, header.currentlba, 8);
    gpt_write32(backup.entrylba, gpt_read32(header.backuplba) - gettableblocks());

    if (!writeblocks(gpt_read32(backup.entrylba), entries, tablesize) || !writeheader(&backup))
        return 0;

    return writeblocks(gpt_read32(header.entrylba), entries, tablesize) && writeheader(&header);

}

static unsigned int writembr(void)
{

    /* a block bigger than a sector keeps the rest of its contents */
    if (!readblocks(0, scratch, blockinfo.blocksize))
        return 0;

    buffer_copy(scratch, &mbr, sizeof (struct mbr));

    return writeblocks(0, scratch, blockinfo.blocksize);

}

static void setmbrpartition(unsigned int index, struct span *span)
{

    struct mbr_partition *partition = &mbr.partition[index];
    struct chs start = getchs(span->start);
    struct chs end = getchs(span->start + span->count - 1);

    buffer_clear(partition, sizeof (struct mbr_partition));

    partition->headbase = start.head;
    partition->sectorbase = start.sector;
    partition->cylinderbase = start.cylinder;
    partition->systemid = types[type].mbrid;
    partition->headlimit = end.head;
    partition->sectorlimit = end.sector;
    partition->cylinderlimit = end.cylinder;

    mbr_write32(partition->sectorlba, span->start);
    mbr_write32(partition->sectortotal, span->count);

}

static void setgptentry(unsigned int index, struct span *span)
{

    struct gpt_entry *entry = getentry(index);
    struct guid guid = makeguid();
    unsigned int i;

    buffer_clear(entry, gpt_read32(header.entrysize));
    buffer_copy(entry->type, types[type].guid, GUIDSIZE);
    buffer_copy(entry->guid, guid.bytes, GUIDSIZE);
    gpt_write32(entry->firstlba, span->start);
    gpt_write32(entry->lastlba, span->start + span->count - 1);

    for (i = 0; types[type].label[i]; i++)
        entry->name[i * 2] = types[type].label[i];

}

static void clearslot(unsigned int index)
{

    if (table == TABLE_MBR)
        buffer_clear(&mbr.partition[index], sizeof (struct mbr_partition));

    if (table == TABLE_GPT)
        buffer_clear(getentry(index), gpt_read32(header.entrysize));

}

static struct typename gettypename(unsigned int index)
{

    struct typename name;
    unsigned int i;

    name.text[0] = '\0';

    if (table == TABLE_MBR)
    {

        struct mbr_partition *partition = &mbr.partition[index];

        for (i = 0; i < TYPES; i++)
        {

            if (partition->systemid == types[i].mbrid)
            {

                cstring_write_fmt(name.text, TYPENAMESIZE, 0, "%s\\0", types[i].label);

                return name;

            }

        }

        cstring_write_fmt(name.text, TYPENAMESIZE, 0, "Type 0x%H2c\\0", &partition->systemid);

    }

    if (table == TABLE_GPT)
    {

        struct gpt_entry *entry = getentry(index);

        for (i = 0; i < TYPES; i++)
        {

            if (buffer_match(entry->type, types[i].guid, GUIDSIZE))
            {

                cstring_write_fmt(name.text, TYPENAMESIZE, 0, "%s\\0", types[i].label);

                return name;

            }

        }

        cstring_write_fmt(name.text, TYPENAMESIZE, 0, "Type %H2c%H2c%H2c%H2c\\0", &entry->type[3], &entry->type[2], &entry->type[1], &entry->type[0]);

    }

    return name;

}

static struct name getname(unsigned int index)
{

    struct name name;
    unsigned int i = 0;

    if (table == TABLE_GPT)
    {

        struct gpt_entry *entry = getentry(index);

        for (i = 0; i < NAMESIZE - 1 && entry->name[i * 2]; i++)
        {

            unsigned char low = entry->name[i * 2];

            name.text[i] = (entry->name[i * 2 + 1] || low < 0x20 || low > 0x7E || low == '"') ? '?' : low;

        }

    }

    name.text[i] = '\0';

    return name;

}

static void setstatus(unsigned int wm, char *id, char *status)
{

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= %s label \"%s\"\n", id, status);

}

static void setbuttons(unsigned int wm)
{

    unsigned int count = 0;
    unsigned int i;

    for (i = 0; i < getslots(); i++)
        count += selected[i];

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= format mode \"%s\"\n", (block && !formatting) ? "normal" : "disabled");
    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= newpartition mode \"%s\"\n= remove mode \"%s\"\n", (table && !adding) ? "normal" : "disabled", (count) ? "normal" : "disabled");
    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= write mode \"%s\"\n= revert mode \"%s\"\n", (dirty) ? "normal" : "disabled", (dirty) ? "normal" : "disabled");

}

static void refresh(unsigned int wm)
{

    char *tablename = (!table && mbr_validate(&mbr) && mbr.partition[0].systemid == 0xEE) ? "Damaged GPT" : tablenames[table];
    unsigned int mib = blockinfo.blockcount / getblockspermib();
    struct span largest = findspace(0);
    unsigned int available = largest.count / getblockspermib();
    unsigned int i;

    buffer_clear(selected, GPT_ENTRIES);
    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "@- partitions\n");

    for (i = 0; i < getslots(); i++)
    {

        struct span span = getspan(i);

        if (span.used)
        {

            struct typename typename = gettypename(i);
            struct name name = getname(i);
            unsigned int number = i + 1;
            unsigned int last = (span.count) ? span.start + span.count - 1 : span.start;
            unsigned int size = span.count / getblockspermib();

            /* a name that only repeats the type, as wdisk writes them, is not shown */
            if (cstring_match(name.text, typename.text))
                name.text[0] = '\0';

            channel_send_fmt(wm, MESSAGE_TYPE_DATA, "@ partitions %u number \"%u\" type \"%s\" name \"%s\" blocks \"%u-%u\" size \"%u\"\n", &i, &number, typename.text, name.text, &span.start, &last, &size);

        }

    }

    if (block)
        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= disksize label \"%u MiB (%u blocks of %u bytes)\"\n= table label \"%s\"\n", &mib, &blockinfo.blockcount, &blockinfo.blocksize, tablename);
    else
        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= disksize label \"\"\n= table label \"\"\n");

    if (block && table)
        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= gap label \"%u MiB\"\n", &available);
    else
        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= gap label \"\"\n");

    setbuttons(wm);

}

static void sendformats(unsigned int wm)
{

    unsigned int i;

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "@- formats\n");

    for (i = 0; i < FORMATS; i++)
        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "@ formats %u label \"%s\"\n", &i, tablenames[TABLE_MBR + i]);

}

static void openformat(unsigned int wm)
{

    char dialog[DIALOGSIZE];
    unsigned int count = 0;

    if (formatting)
        return;

    count += cstring_write_fmt(dialog, DIALOGSIZE, count, "+ window id \"format-window\" label \"Format\" onclose \"formatcancel\"\n+ panel id \"format-base\" in \"format-window\" flow \"vertical-stretch\" padding \"2\" spacing \"2\" span \"1\"\n");
    count += cstring_write_fmt(dialog, DIALOGSIZE, count, "+ layout id \"formattable-row\" in \"format-base\" flow \"horizontal-stretch\" spacing \"2\"\n+ panel id \"formattable-label\" in \"formattable-row\" flow \"stretch\" padding \"3\" span \"1\"\n+ text in \"formattable-label\" valign \"middle\" label \"Table\"\n");
    count += cstring_write_fmt(dialog, DIALOGSIZE, count, "+ layout id \"formattable-value\" in \"formattable-row\" flow \"horizontal-stretch\" spacing \"2\" span \"2\"\n+ cycle id \"formattable\" in \"formattable-value\" span \"1\" data \"formats\" onclick \"formattable\" label \"%s\"\n", tablenames[formattable]);
    count += cstring_write_fmt(dialog, DIALOGSIZE, count, "+ panel id \"format-note\" in \"format-base\" padding \"3\" flow \"stretch\"\n+ text in \"format-note\" label \"Erases all partitions on %s\"\n", disklabels[disk].text);
    count += cstring_write_fmt(dialog, DIALOGSIZE, count, "+ layout id \"format-space\" in \"format-base\" span \"1\"\n+ layout id \"format-bottom\" in \"format-base\" flow \"horizontal\" spacing \"2\"\n+ button id \"format-write\" in \"format-bottom\" label \"Write\" onclick \"formatwrite\"\n+ text id \"format-status\" in \"format-bottom\" valign \"middle\"\n");

    channel_send(wm, MESSAGE_TYPE_DATA, count, dialog);

    formatting = 1;

}

static void closeformat(unsigned int wm)
{

    if (formatting)
        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "- format-window\n");

    formatting = 0;

}

static void opendisk(unsigned int wm, unsigned int index)
{

    char name[SERVICENAMESIZE];

    closeformat(wm);
    cstring_write_fmt(name, SERVICENAMESIZE, 0, "%s/%u\\0", config_getstring("block-service"), &disks[index]);

    block = channel_lookup(name);
    disk = index;
    table = TABLE_NONE;
    dirty = 0;

    if (block && channel_request(block, MESSAGE_TYPE_INFO, 0, 0, MESSAGE_TYPE_BLOCKINFO, sizeof (struct message_blockinfo), &blockinfo) && blockinfo.blocksize >= MESSAGE_SECTORSIZE && PAGE_SIZE % blockinfo.blocksize == 0 && blockinfo.blockcount)
    {

        load();

    }

    else
    {

        block = 0;

    }

    refresh(wm);

}

static void senddisks(unsigned int wm)
{

    char *service = config_getstring("block-service");
    unsigned int i;

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "@- disks\n");

    for (i = 0; i < DISKS; i++)
    {

        struct message_blockinfo info;
        char name[SERVICENAMESIZE];
        unsigned int target;

        cstring_write_fmt(name, SERVICENAMESIZE, 0, "%s/%u\\0", service, &i);

        target = channel_lookup(name);

        if (target && channel_request(target, MESSAGE_TYPE_INFO, 0, 0, MESSAGE_TYPE_BLOCKINFO, sizeof (struct message_blockinfo), &info) && info.blocksize >= MESSAGE_SECTORSIZE)
        {

            unsigned int mib = info.blockcount / (MIB / info.blocksize);

            disks[ndisks] = i;

            cstring_write_fmt(disklabels[ndisks].text, DISKLABELSIZE - 1, 0, "%s (%u MiB)\\0", name, &mib);
            channel_send_fmt(wm, MESSAGE_TYPE_DATA, "@ disks %u label \"%s\"\n", &ndisks, disklabels[ndisks].text);

            if (!ndisks)
                channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= disk label \"%s\"\n", disklabels[ndisks].text);

            ndisks++;

        }

    }

}

static void sendtypes(unsigned int wm)
{

    unsigned int i;

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "@- types\n");

    for (i = 0; i < TYPES; i++)
        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "@ types %u label \"%s\"\n", &i, types[i].label);

}

static void opennew(unsigned int wm)
{

    char dialog[DIALOGSIZE];
    unsigned int count = 0;

    if (adding)
        return;

    /* in one message, as the wm sizes a window when the message that makes it is parsed */
    count += cstring_write_fmt(dialog, DIALOGSIZE, count, "+ window id \"new-window\" label \"New Partition\" onclose \"cancel\"\n+ panel id \"new-base\" in \"new-window\" flow \"vertical-stretch\" padding \"2\" spacing \"2\" span \"1\"\n");
    count += cstring_write_fmt(dialog, DIALOGSIZE, count, "+ layout id \"type-row\" in \"new-base\" flow \"horizontal-stretch\" spacing \"2\"\n+ panel id \"type-label\" in \"type-row\" flow \"stretch\" padding \"3\" span \"1\"\n+ text in \"type-label\" valign \"middle\" label \"Type\"\n");
    count += cstring_write_fmt(dialog, DIALOGSIZE, count, "+ layout id \"type-value\" in \"type-row\" flow \"horizontal-stretch\" spacing \"2\" span \"2\"\n+ cycle id \"type\" in \"type-value\" span \"1\" data \"types\" onclick \"type\" label \"%s\"\n", types[type].label);
    count += cstring_write_fmt(dialog, DIALOGSIZE, count, "+ layout id \"size-row\" in \"new-base\" flow \"horizontal-stretch\" spacing \"2\"\n+ panel id \"size-label\" in \"size-row\" flow \"stretch\" padding \"3\" span \"1\"\n+ text in \"size-label\" valign \"middle\" label \"Size (MiB)\"\n");
    count += cstring_write_fmt(dialog, DIALOGSIZE, count, "+ layout id \"size-value\" in \"size-row\" flow \"horizontal-stretch\" spacing \"2\" span \"2\"\n+ box id \"sizebox\" in \"size-value\" mode \"edit\" padding \"3\" flow \"stretch\" span \"1\" onchange \"size\" onenter \"add\"\n+ text id \"size\" in \"sizebox\"\n");
    count += cstring_write_fmt(dialog, DIALOGSIZE, count, "+ layout id \"new-space\" in \"new-base\" span \"1\"\n+ layout id \"new-bottom\" in \"new-base\" flow \"horizontal\" spacing \"2\"\n+ button id \"new-add\" in \"new-bottom\" label \"Add\" onclick \"add\"\n+ text id \"new-status\" in \"new-bottom\" valign \"middle\"\n");

    channel_send(wm, MESSAGE_TYPE_DATA, count, dialog);

    sizetext.text[0] = '\0';
    adding = 1;

}

static void closenew(unsigned int wm)
{

    if (adding)
        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "- new-window\n");

    adding = 0;

}

static unsigned int isdigits(struct digits *digits)
{

    unsigned int length = cstring_length(digits->text);
    unsigned int i;

    for (i = 0; i < length; i++)
    {

        if (!cstring_isdigit(digits->text[i]))
            return 0;

    }

    return 1;

}

static void setdigits(struct digits *digits, char *text, unsigned int length)
{

    /* too many digits are kept as a non-number, so the value is refused */
    if (length > SIZEDIGITS)
        cstring_write_fmt(digits->text, SIZEDIGITS + 1, 0, "x\\0");
    else
        cstring_write_fmt(digits->text, SIZEDIGITS + 1, 0, "%w\\0", text, &length);

}

static void add(unsigned int wm)
{

    unsigned int mib = cstring_read_value(sizetext.text, cstring_length(sizetext.text), 10);
    unsigned int slot = findslot();
    struct span span;

    if (!table)
    {

        setstatus(wm, "new-status", "No partition table");

        return;

    }

    if (!isdigits(&sizetext))
    {

        setstatus(wm, "new-status", "Size must be a number of MiB");

        return;

    }

    if (slot == getslots())
    {

        setstatus(wm, "new-status", "No free partition slot");

        return;

    }

    if (mib > blockinfo.blockcount / getblockspermib())
    {

        setstatus(wm, "new-status", "Not enough free space");

        return;

    }

    span = findspace(mib * getblockspermib());

    if (!span.used)
    {

        setstatus(wm, "new-status", "Not enough free space");

        return;

    }

    if (table == TABLE_MBR)
        setmbrpartition(slot, &span);
    else
        setgptentry(slot, &span);

    dirty = 1;

    closenew(wm);
    refresh(wm);

}

static void removeselected(unsigned int wm)
{

    unsigned int i;

    for (i = 0; i < getslots(); i++)
    {

        if (selected[i])
            clearslot(i);

    }

    dirty = 1;

    refresh(wm);

}

static void writetable(unsigned int wm)
{

    if (table != TABLE_GPT || writegpt())
        writembr();

    load();
    refresh(wm);

}

static void writeformat(unsigned int wm)
{

    if (formattable == TABLE_GPT && !newgpt())
    {

        setstatus(wm, "format-status", "Disk too small for GPT");

        return;

    }

    if (formattable == TABLE_MBR)
        newmbr();

    closeformat(wm);
    writetable(wm);

}

static void pause(unsigned int ms)
{

    struct message_timerrequest request;
    struct message_timerexpire expire;

    request.id = 0;
    request.ms = ms;
    request.repeat = 0;

    if (timer)
        channel_request(timer, MESSAGE_TYPE_TIMERREQUEST, sizeof (struct message_timerrequest), &request, MESSAGE_TYPE_TIMEREXPIRE, sizeof (struct message_timerexpire), &expire);

}

static unsigned int readdevice(struct device *device, unsigned int lba, unsigned int count)
{

    struct message_blockrequest request;
    struct message_blockresponse response;

    if (lba > 0xFFFFFFFF / device->sectors)
        return 0;

    request.sector = lba * device->sectors;
    request.count = count;
    request.page = page_number((void *)blockbuffer);

    return channel_request(device->target, MESSAGE_TYPE_BLOCKREADREQUEST, sizeof (struct message_blockrequest), &request, MESSAGE_TYPE_BLOCKREADRESPONSE, sizeof (struct message_blockresponse), &response) && response.count == count;

}

static struct device opendevice(char *name)
{

    struct message_blockinfo info;
    struct device device;

    device.target = channel_lookup(name);
    device.blocksize = 0;
    device.blockcount = 0;
    device.sectors = 0;

    if (device.target && channel_request(device.target, MESSAGE_TYPE_INFO, 0, 0, MESSAGE_TYPE_BLOCKINFO, sizeof (struct message_blockinfo), &info) && info.blocksize >= MESSAGE_SECTORSIZE && PAGE_SIZE % info.blocksize == 0)
    {

        device.blocksize = info.blocksize;
        device.blockcount = info.blockcount;
        device.sectors = info.blocksize / MESSAGE_SECTORSIZE;

    }

    else
    {

        device.target = 0;

    }

    return device;

}

static void addpartition(struct partitions *partitions, unsigned int index, unsigned int start, unsigned int count)
{

    struct partitionentry *entry = &partitions->entries[partitions->count];

    entry->index = index;
    entry->start = start;
    entry->count = count;
    partitions->count++;

}

static void readmbrpartitions(struct partitions *partitions, struct mbr *disktable)
{

    unsigned int i;

    for (i = 0; i < MBR_PARTITIONS; i++)
    {

        struct mbr_partition *partition = &disktable->partition[i];

        if (partition->systemid)
            addpartition(partitions, i, mbr_read32(partition->sectorlba), mbr_read32(partition->sectortotal));

    }

}

static void readgptpartitions(struct partitions *partitions)
{

    struct device *device = &partitions->device;
    struct gpt_header gpt;
    unsigned int entrysize;
    unsigned int entrycount;
    unsigned int perblock;
    unsigned int i;

    if (!readdevice(device, 1, device->blocksize))
        return;

    buffer_copy(&gpt, (void *)blockbuffer, sizeof (struct gpt_header));

    if (!gpt_validate(&gpt) || gpt_read32(gpt.entrylba + 4))
        return;

    entrysize = gpt_read32(gpt.entrysize);
    entrycount = gpt_read32(gpt.entrycount);

    if (!entrysize || entrysize % GPT_ENTRYSIZE || device->blocksize % entrysize || entrycount > GPT_TABLESIZE / entrysize)
        return;

    perblock = device->blocksize / entrysize;

    for (i = 0; i < entrycount; i++)
    {

        struct gpt_entry *entry = (struct gpt_entry *)(blockbuffer + (i % perblock) * entrysize);
        unsigned int first;
        unsigned int last;

        if (i % perblock == 0 && !readdevice(device, gpt_read32(gpt.entrylba) + i / perblock, device->blocksize))
            return;

        first = gpt_read32(entry->firstlba);
        last = gpt_read32(entry->lastlba);

        if (gpt_isused(entry) && !gpt_read32(entry->firstlba + 4) && !gpt_read32(entry->lastlba + 4) && last >= first)
            addpartition(partitions, i, first, last - first + 1);

    }

}

static void loadpartitions(struct partitions *partitions)
{

    struct mbr disktable;

    partitions->count = 0;

    if (!partitions->device.target || !readdevice(&partitions->device, 0, partitions->device.blocksize))
        return;

    buffer_copy(&disktable, (void *)blockbuffer, sizeof (struct mbr));

    if (!mbr_validate(&disktable))
        return;

    if (disktable.partition[0].systemid == 0xEE)
        readgptpartitions(partitions);
    else
        readmbrpartitions(partitions, &disktable);

}

static struct partitiontext getpartitiontext(char *blockservice, unsigned int partsector)
{

    struct partitiontext partition;
    struct partitions partitions;
    unsigned int number = 0;
    unsigned int i;

    partitions.device = opendevice(blockservice);

    loadpartitions(&partitions);

    for (i = 0; i < partitions.count; i++)
    {

        if (partsector % partitions.device.sectors == 0 && partitions.entries[i].start == partsector / partitions.device.sectors)
            number = partitions.entries[i].index + 1;

    }

    if (number)
        cstring_write_fmt(partition.text, PARTITIONTEXTSIZE, 0, "%u\\0", &number);
    else if (partsector)
        cstring_write_fmt(partition.text, PARTITIONTEXTSIZE, 0, "Sector %u\\0", &partsector);
    else
        cstring_write_fmt(partition.text, PARTITIONTEXTSIZE, 0, "Whole disk\\0");

    return partition;

}

/* only a filesystem service answers with a volumeinfo, any other service refuses or answers with its own info */
static struct message_volumeinfo getvolumeinfo(unsigned int target)
{

    struct message_volumeinfo info;

    buffer_clear(&info, sizeof (struct message_volumeinfo));

    if (target)
        channel_request(target, MESSAGE_TYPE_INFO, 0, 0, MESSAGE_TYPE_VOLUMEINFO, sizeof (struct message_volumeinfo), &info);

    info.blockservice[MESSAGE_IDSIZE - 1] = '\0';

    return info;

}

static void setvolumebuttons(unsigned int wm)
{

    unsigned int count = 0;
    unsigned int i;

    for (i = 0; i < nvolumes; i++)
        count += volumes[i].selected;

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= newvolume mode \"%s\"\n= removevolume mode \"%s\"\n", (creating) ? "disabled" : "normal", (count) ? "normal" : "disabled");

}

static void addvolume(unsigned int wm, struct record *record)
{

    struct volume *volume = &volumes[nvolumes];
    struct message_volumeinfo info;
    struct partitiontext partition;
    unsigned int i;

    buffer_clear(volume, sizeof (struct volume));
    buffer_copy(volume->name, record->name, record->length);

    info = getvolumeinfo(channel_lookup(volume->name));

    if (!info.blockservice[0])
        return;

    partition = getpartitiontext(info.blockservice, info.partsector);

    for (i = 0; volume->name[i]; i++)
    {

        if (volume->name[i] == '"')
            volume->name[i] = '?';

    }

    for (i = 0; info.blockservice[i]; i++)
    {

        if (info.blockservice[i] == '"')
            info.blockservice[i] = '?';

    }

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "@ volumes %u name \"%s\" block \"%s\" partition \"%s\"\n", &nvolumes, volume->name, info.blockservice, partition.text);

    nvolumes++;

}

static void refreshvolumes(unsigned int wm)
{

    unsigned int target = fs_auth("namesrv:");
    unsigned int id = (target) ? fs_walk(target, 0, "namesrv:") : 0;
    unsigned char data[MESSAGE_SIZE];
    unsigned int offset = 0;
    unsigned int count;

    nvolumes = 0;

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "@- volumes\n");

    while (id && nvolumes < VOLUMES && (count = fs_read(target, id, data, MESSAGE_SIZE, offset)))
    {

        unsigned int i;

        for (i = 0; i + sizeof (struct record) <= count && nvolumes < VOLUMES; i += sizeof (struct record))
        {

            struct record *record = (struct record *)(data + i);

            offset = record->offset;

            if (record->length && record->length < VOLUMENAMESIZE && record->name[0] != '.')
                addvolume(wm, record);

        }

    }

    setvolumebuttons(wm);

}

static void removevolumes(unsigned int wm)
{

    unsigned int i;

    for (i = 0; i < nvolumes; i++)
    {

        unsigned int target = (volumes[i].selected) ? channel_lookup(volumes[i].name) : 0;
        struct message_volumeinfo info = getvolumeinfo(target);

        /* the service stops after the request it is on, and the reply comes when it is gone */
        if (info.blockservice[0])
        {

            struct message_status status;

            channel_request(target, MESSAGE_TYPE_INTERRUPT, 0, 0, MESSAGE_TYPE_STATUS, sizeof (struct message_status), &status);

        }

    }

    refreshvolumes(wm);

}

static struct partitiontext getvolumepartlabel(unsigned int index)
{

    struct partitiontext label;

    if (index < volumeparts.count)
    {

        struct partitionentry *entry = &volumeparts.entries[index];
        unsigned int number = entry->index + 1;
        unsigned int mib = entry->count / (MIB / volumeparts.device.blocksize);

        if (entry->start)
            cstring_write_fmt(label.text, PARTITIONTEXTSIZE, 0, "%u (%u MiB)\\0", &number, &mib);
        else
            cstring_write_fmt(label.text, PARTITIONTEXTSIZE, 0, "Whole disk (%u MiB)\\0", &mib);

    }

    else
    {

        cstring_write_fmt(label.text, PARTITIONTEXTSIZE, 0, "No partitions\\0");

    }

    return label;

}

static void loadvolumeparts(unsigned int wm)
{

    char name[SERVICENAMESIZE];
    unsigned int i;

    cstring_write_fmt(name, SERVICENAMESIZE, 0, "%s/%u\\0", config_getstring("block-service"), &disks[volumedisk]);

    volumeparts.device = opendevice(name);

    loadpartitions(&volumeparts);

    /* a disc or a disk without a table is one filesystem, which automount takes as the first partition */
    if (volumeparts.device.target && !volumeparts.count)
        addpartition(&volumeparts, 0, 0, volumeparts.device.blockcount);

    volumepart = 0;

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "@- volumeparts\n");

    for (i = 0; i < volumeparts.count; i++)
    {

        struct partitiontext label = getvolumepartlabel(i);

        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "@ volumeparts %u label \"%s\"\n", &i, label.text);

    }

}

static void opencreate(unsigned int wm)
{

    char dialog[DIALOGSIZE];
    unsigned int count = 0;
    struct partitiontext label;

    if (creating)
        return;


    volumedisk = (disk < ndisks) ? disk : 0;
    volumeparts.count = 0;

    if (ndisks)
        loadvolumeparts(wm);

    label = getvolumepartlabel(0);

    count += cstring_write_fmt(dialog, DIALOGSIZE, count, "+ window id \"volume-window\" label \"New Volume\" onclose \"volumecancel\"\n+ panel id \"volume-base\" in \"volume-window\" flow \"vertical-stretch\" padding \"2\" spacing \"2\" span \"1\"\n");
    count += cstring_write_fmt(dialog, DIALOGSIZE, count, "+ layout id \"volumedisk-row\" in \"volume-base\" flow \"horizontal-stretch\" spacing \"2\"\n+ panel id \"volumedisk-label\" in \"volumedisk-row\" flow \"stretch\" padding \"3\" span \"1\"\n+ text in \"volumedisk-label\" valign \"middle\" label \"Disk\"\n");
    count += cstring_write_fmt(dialog, DIALOGSIZE, count, "+ layout id \"volumedisk-value\" in \"volumedisk-row\" flow \"horizontal-stretch\" spacing \"2\" span \"2\"\n+ cycle id \"volumedisk\" in \"volumedisk-value\" span \"1\" data \"disks\" onclick \"volumedisk\" label \"%s\"\n", (ndisks) ? disklabels[volumedisk].text : "No disks");
    count += cstring_write_fmt(dialog, DIALOGSIZE, count, "+ layout id \"volumepart-row\" in \"volume-base\" flow \"horizontal-stretch\" spacing \"2\"\n+ panel id \"volumepart-label\" in \"volumepart-row\" flow \"stretch\" padding \"3\" span \"1\"\n+ text in \"volumepart-label\" valign \"middle\" label \"Partition\"\n");
    count += cstring_write_fmt(dialog, DIALOGSIZE, count, "+ layout id \"volumepart-value\" in \"volumepart-row\" flow \"horizontal-stretch\" spacing \"2\" span \"2\"\n+ cycle id \"volumepartition\" in \"volumepart-value\" span \"1\" data \"volumeparts\" onclick \"volumepartition\" label \"%s\"\n", label.text);
    count += cstring_write_fmt(dialog, DIALOGSIZE, count, "+ layout id \"volumename-row\" in \"volume-base\" flow \"horizontal-stretch\" spacing \"2\"\n+ panel id \"volumename-label\" in \"volumename-row\" flow \"stretch\" padding \"3\" span \"1\"\n+ text in \"volumename-label\" valign \"middle\" label \"Name\"\n");
    count += cstring_write_fmt(dialog, DIALOGSIZE, count, "+ layout id \"volumename-value\" in \"volumename-row\" flow \"horizontal-stretch\" spacing \"2\" span \"2\"\n+ box id \"volumenamebox\" in \"volumename-value\" mode \"edit\" padding \"3\" flow \"stretch\" span \"1\" onchange \"volumename\" onenter \"createvolume\"\n+ text id \"volumename\" in \"volumenamebox\"\n");
    count += cstring_write_fmt(dialog, DIALOGSIZE, count, "+ layout id \"volume-space\" in \"volume-base\" span \"1\"\n+ layout id \"volume-bottom2\" in \"volume-base\" flow \"horizontal\" spacing \"2\"\n+ button id \"volume-create\" in \"volume-bottom2\" label \"Create\" onclick \"createvolume\"\n+ text id \"volume-status\" in \"volume-bottom2\" valign \"middle\"\n");

    channel_send(wm, MESSAGE_TYPE_DATA, count, dialog);

    volumename[0] = '\0';
    creating = 1;

}

static void closecreate(unsigned int wm)
{

    if (creating)
        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "- volume-window\n");

    creating = 0;

}

static unsigned int isvalidname(void)
{

    unsigned int i;

    for (i = 0; volumename[i]; i++)
    {

        char c = volumename[i];

        if (!cstring_isalpha(c) && !cstring_isdigit(c) && c != '-' && c != '_')
            return 0;

    }

    return i > 0;

}

static void createvolume(unsigned int wm)
{

    unsigned int partition = volumeparts.entries[volumepart].index;
    unsigned int i;

    if (!ndisks)
    {

        setstatus(wm, "volume-status", "No disks");

        return;

    }

    if (!volumeparts.count)
    {

        setstatus(wm, "volume-status", "No partitions");

        return;

    }

    if (!isvalidname())
    {

        setstatus(wm, "volume-status", "Name takes letters, digits, - and _");

        return;

    }

    if (channel_lookup(volumename))
    {

        setstatus(wm, "volume-status", "Name already in use");

        return;

    }

    setstatus(wm, "volume-status", "Creating...");

    busy = 1;

    system_run(0, "initrd:bin/automount -service %s -index %u -partition %u -name %s", config_getstring("block-service"), &disks[volumedisk], &partition, volumename);

    busy = 0;

    /* automount only starts the filesystem service, which then announces itself */
    for (i = 0; i < VOLUMEWAITS && !channel_lookup(volumename); i++)
        pause(VOLUMEWAITMS);

    if (!channel_lookup(volumename))
    {

        setstatus(wm, "volume-status", "No filesystem found");

        return;

    }

    closecreate(wm);
    refreshvolumes(wm);

}

static void sendviews(unsigned int wm)
{

    unsigned int i;

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "@- views\n");

    for (i = 0; i < VIEWS; i++)
        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "@ views %u label \"%s\"\n", &i, viewlabels[i]);

}

static void setview(unsigned int wm, unsigned int index)
{

    unsigned int i;

    view = index;

    for (i = 0; i < VIEWS; i++)
        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= %s display \"%s\"\n", viewids[i], (i == view) ? "block" : "none");

    if (view == VIEW_VOLUMES)
        refreshvolumes(wm);

}

static void onmain(struct message *message)
{

    unsigned int wm = channel_lookup(config_getstring("wm-service"));

    mtwist_seed1(&mtwist, system_unixtime(config_getstring("clock-service")));

    timer = channel_lookup(config_getstring("timer-service"));

    if (wm)
    {

        char *alfi = "initrd:data/alfi/wdisk.alfi";

        channel_send(wm, MESSAGE_TYPE_WMRENDERFILE, cstring_length_zero(alfi), alfi);
        sendviews(wm);
        sendtypes(wm);
        sendformats(wm);
        senddisks(wm);

        if (ndisks)
            opendisk(wm, 0);
        else
            refresh(wm);

        channel_hold();
        channel_send(wm, MESSAGE_TYPE_WMUNMAP, 0, 0);

    }

}

static void onwmevent(struct message *message)
{

    struct message_wmevent *event = message_validate(MESSAGE_TYPE_WMEVENT, message->data, message->length);

    if (event)
    {

        char *data = (char *)(event + 1);
        unsigned int count = event->length - 1;
        unsigned int length = buffer_findbyte(data, count, '\n');
        char *text = data + length + (length < count);
        struct line_value key = line_getvalue(data, length, "key");
        struct line_value value = line_getvalue(data, length, "value");
        unsigned int index = (key.length) ? cstring_read_value(key.start, key.length, 10) : GPT_ENTRIES;

        if (line_iskind(data, length, "disk"))
        {

            /* a cycle of one disk steps onto the same one, which must not drop unsaved changes */
            if (index < ndisks && index != disk)
                opendisk(message->source, index);

        }

        else if (line_iskind(data, length, "type"))
        {

            if (index < TYPES)
                type = index;

        }

        else if (line_iskind(data, length, "size"))
        {

            setdigits(&sizetext, text, data + count - text);

        }

        else if (line_iskind(data, length, "newpartition"))
        {

            if (block && table)
            {

                opennew(message->source);
                setbuttons(message->source);

            }

        }

        else if (line_iskind(data, length, "cancel"))
        {

            closenew(message->source);
            setbuttons(message->source);

        }

        else if (line_iskind(data, length, "add"))
        {

            if (block && adding)
                add(message->source);

        }

        else if (line_iskind(data, length, "mark"))
        {

            if (index < getslots())
                selected[index] = cstring_read_value(value.start, value.length, 10);

        }

        else if (line_iskind(data, length, "select"))
        {

            setbuttons(message->source);

        }

        else if (line_iskind(data, length, "remove"))
        {

            if (block)
                removeselected(message->source);

        }

        else if (line_iskind(data, length, "format"))
        {

            if (block)
            {

                openformat(message->source);
                setbuttons(message->source);

            }

        }

        else if (line_iskind(data, length, "formattable"))
        {

            if (index < FORMATS)
                formattable = TABLE_MBR + index;

        }

        else if (line_iskind(data, length, "formatwrite"))
        {

            if (block && formatting)
                writeformat(message->source);

        }

        else if (line_iskind(data, length, "formatcancel"))
        {

            closeformat(message->source);
            setbuttons(message->source);

        }

        else if (line_iskind(data, length, "view"))
        {

            if (index < VIEWS && index != view)
                setview(message->source, index);

        }

        else if (line_iskind(data, length, "volumemark"))
        {

            if (index < nvolumes)
                volumes[index].selected = cstring_read_value(value.start, value.length, 10);

        }

        else if (line_iskind(data, length, "volumeselect"))
        {

            setvolumebuttons(message->source);

        }

        else if (line_iskind(data, length, "removevolume"))
        {

            removevolumes(message->source);

        }

        else if (line_iskind(data, length, "newvolume"))
        {

            opencreate(message->source);
            setvolumebuttons(message->source);

        }

        else if (line_iskind(data, length, "volumecancel"))
        {

            closecreate(message->source);
            setvolumebuttons(message->source);

        }

        else if (line_iskind(data, length, "volumedisk"))
        {

            /* a cycle of one disk steps onto the same one, which must not drop the chosen partition */
            if (creating && index < ndisks && index != volumedisk)
            {

                struct partitiontext label;

                volumedisk = index;

                loadvolumeparts(message->source);

                label = getvolumepartlabel(0);

                channel_send_fmt(message->source, MESSAGE_TYPE_DATA, "= volumepartition label \"%s\"\n", label.text);

            }

        }

        else if (line_iskind(data, length, "volumepartition"))
        {

            if (index < volumeparts.count)
                volumepart = index;

        }

        else if (line_iskind(data, length, "volumename"))
        {

            unsigned int textlength = data + count - text;

            /* a name too long is kept as one with a refused character */
            if (textlength >= VOLUMENAMESIZE)
                cstring_write_fmt(volumename, VOLUMENAMESIZE, 0, "?\\0");
            else
                cstring_write_fmt(volumename, VOLUMENAMESIZE, 0, "%w\\0", text, &textlength);

        }

        else if (line_iskind(data, length, "createvolume"))
        {

            if (creating && !busy)
                createvolume(message->source);

        }

        else if (line_iskind(data, length, "write"))
        {

            if (block && dirty)
                writetable(message->source);

        }

        else if (line_iskind(data, length, "revert"))
        {

            if (block)
            {

                load();
                refresh(message->source);

            }

        }

    }

}

void init(void)
{

    blockbuffer = (unsigned long)page_alloc();
    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_WMEVENT, onwmevent);

}

