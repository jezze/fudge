#include <fudge.h>
#include <abi.h>
#include <disk.h>

#define ROOT                            1
#define NAMESIZE                        768
#define UNITSIZE                        260
#define CACHESLOTS                      32
#define SYNCDELAY                       100
#define ROWPAGES                        4
#define CHAINS                          8

struct cacheslot
{

    unsigned int sector;
    unsigned int count;
    unsigned int used;
    unsigned int dirty;
    unsigned char data[PAGE_SIZE];

};

struct chain
{

    unsigned int first;
    unsigned int index;
    unsigned int cluster;
    unsigned int used;

};

static struct message_blockinfo blockinfo;
static struct cacheslot cache[CACHESLOTS];
static struct chain chains[CHAINS];
static unsigned int cacheclock;
static unsigned int dirty;
static unsigned int armed;
static char *blockbuffer;
static char *rowbuffer;
static unsigned int rowlimit;
static char ahead[ROWPAGES * PAGE_SIZE];
static unsigned int aheadsector;
static unsigned int aheadcount;
static char gather[ROWPAGES * PAGE_SIZE];
static unsigned int gathersector;
static unsigned int gathercount;
static unsigned int block;
static unsigned int partsector;
static unsigned int sectorsize;
static unsigned int clustersize;
static unsigned int fatstart;
static unsigned int datastart;
static unsigned int rootcluster;
static unsigned int rootstart;
static unsigned int rootsectors;
static unsigned int fattype;
static unsigned int fatcount;
static unsigned int fatsize;
static unsigned int clustercount;
static unsigned int sectorcount;
static unsigned int fsinfo;
static unsigned int nextfree;
static unsigned int clock;
static unsigned int timer;
static unsigned int failed;

static void sendblockrequest(unsigned int event, unsigned int reply, void *buffer, unsigned int sector, unsigned int count)
{

    if (!failed)
    {

        struct message_blockrequest request;
        struct message_blockresponse response;

        request.sector = partsector + sector * (sectorsize / MESSAGE_SECTORSIZE);
        request.count = count * sectorsize;
        request.page = page_number(buffer);

        if (!channel_request(block, event, sizeof (struct message_blockrequest), &request, reply, sizeof (struct message_blockresponse), &response) || response.count < request.count)
            failed = 1;

    }

}

static void flushgather(void)
{

    if (gathercount && !failed)
    {

        buffer_copy(rowbuffer, gather, gathercount * sectorsize);
        sendblockrequest(MESSAGE_TYPE_BLOCKWRITEREQUEST, MESSAGE_TYPE_BLOCKWRITERESPONSE, rowbuffer, gathersector, gathercount);

        if (!failed)
            gathercount = 0;

    }

}

static unsigned int ingather(unsigned int sector, unsigned int count)
{

    return sector < gathersector + gathercount && sector + count > gathersector;

}

static void *readsectors(unsigned int sector, unsigned int count)
{

    if (sector >= gathersector && sector + count <= gathersector + gathercount)
    {

        buffer_copy(blockbuffer, gather + (sector - gathersector) * sectorsize, count * sectorsize);

        return blockbuffer;

    }

    if (ingather(sector, count))
        flushgather();

    sendblockrequest(MESSAGE_TYPE_BLOCKREADREQUEST, MESSAGE_TYPE_BLOCKREADRESPONSE, blockbuffer, sector, count);

    if (failed)
        buffer_clear(blockbuffer, PAGE_SIZE);

    return blockbuffer;

}

static void updatecache(unsigned int sector, unsigned int count)
{

    unsigned int i;

    for (i = 0; i < CACHESLOTS; i++)
    {

        struct cacheslot *slot = &cache[i];
        unsigned int first = (slot->sector > sector) ? slot->sector : sector;
        unsigned int last = (slot->sector + slot->count < sector + count) ? slot->sector + slot->count : sector + count;

        if (first < last)
            buffer_copy(slot->data + (first - slot->sector) * sectorsize, blockbuffer + (first - sector) * sectorsize, (last - first) * sectorsize);

    }

}

static void writesectors(unsigned int sector, unsigned int count)
{

    if (sector < gathersector || sector > gathersector + gathercount || sector + count > gathersector + rowlimit / sectorsize)
        flushgather();

    if (!failed)
    {

        if (!gathercount)
            gathersector = sector;

        buffer_copy(gather + (sector - gathersector) * sectorsize, blockbuffer, count * sectorsize);

        if (gathercount < sector + count - gathersector)
            gathercount = sector + count - gathersector;

        if (sector < aheadsector + aheadcount && sector + count > aheadsector)
            aheadcount = 0;

        updatecache(sector, count);

        dirty = 1;

    }

}

static void sync(void)
{

    /* what is in the files goes before what refers to it */
    flushgather();

    while (dirty && !failed)
    {

        struct cacheslot *next = 0;
        unsigned int i;

        /* lowest first, so that the table is written before the directories */
        for (i = 0; i < CACHESLOTS; i++)
        {

            if (cache[i].dirty && (!next || cache[i].sector < next->sector))
                next = &cache[i];

        }

        if (next)
        {

            buffer_copy(rowbuffer, next->data, next->count * sectorsize);
            sendblockrequest(MESSAGE_TYPE_BLOCKWRITEREQUEST, MESSAGE_TYPE_BLOCKWRITERESPONSE, rowbuffer, next->sector, next->count);

            next->dirty = failed;

        }

        else
        {

            dirty = 0;

        }

    }

}

static void delaysync(void)
{

    if (dirty && !armed)
    {

        struct message_timerrequest request;

        request.id = 0;
        request.ms = SYNCDELAY;
        request.repeat = 0;
        armed = timer && channel_send(timer, MESSAGE_TYPE_TIMERREQUEST, sizeof (struct message_timerrequest), &request);

        if (!armed)
            sync();

    }

}

static struct cacheslot *findslot(unsigned int sector)
{

    unsigned int i;

    for (i = 0; i < CACHESLOTS; i++)
    {

        struct cacheslot *slot = &cache[i];

        if (sector >= slot->sector && sector < slot->sector + slot->count)
        {

            slot->used = ++cacheclock;

            return slot;

        }

    }

    return 0;

}

static struct cacheslot *takeslot(void)
{

    struct cacheslot *slot = &cache[0];
    unsigned int i;

    for (i = 1; i < CACHESLOTS; i++)
    {

        if (cache[i].used < slot->used)
            slot = &cache[i];

    }

    if (slot->dirty)
        sync();

    return slot;

}

static void *readsector(unsigned int sector)
{

    struct cacheslot *slot = findslot(sector);

    if (!slot)
    {

        unsigned int count = PAGE_SIZE / sectorsize;
        unsigned int first = sector - sector % count;

        if (sector >= sectorcount)
        {

            buffer_clear(blockbuffer, PAGE_SIZE);

            return blockbuffer;

        }

        if (count > sectorcount - first)
            count = sectorcount - first;

        slot = takeslot();

        readsectors(first, count);

        if (failed)
            return blockbuffer;

        buffer_copy(slot->data, blockbuffer, count * sectorsize);

        slot->sector = first;
        slot->count = count;
        slot->used = ++cacheclock;

    }

    return slot->data + (sector - slot->sector) * sectorsize;

}

static void writesector(unsigned int sector)
{

    struct cacheslot *slot = findslot(sector);

    if (slot && !failed)
    {

        slot->dirty = 1;
        dirty = 1;

    }

}

static unsigned char getfatbyte(unsigned int copy, unsigned int offset)
{

    unsigned char *data = readsector(fatstart + copy * fatsize + offset / sectorsize);

    return data[offset % sectorsize];

}

static void setfatbyte(unsigned int copy, unsigned int offset, unsigned char value)
{

    unsigned int sector = fatstart + copy * fatsize + offset / sectorsize;
    unsigned char *data = readsector(sector);

    data[offset % sectorsize] = value;

    writesector(sector);

}

static unsigned int nextcluster(unsigned int cluster)
{

    unsigned int next;

    switch (fattype)
    {

    case 12:
        next = getfatbyte(0, cluster + cluster / 2) | (getfatbyte(0, cluster + cluster / 2 + 1) << 8);
        next = (cluster & 1) ? next >> 4 : next & 0xFFF;

        return (next >= 0xFF8) ? FAT_CLUSTER_MASK : next;

    case 16:
        next = getfatbyte(0, cluster * 2) | (getfatbyte(0, cluster * 2 + 1) << 8);

        return (next >= 0xFFF8) ? FAT_CLUSTER_MASK : next;

    default:
        next = fat_read32((unsigned char *)readsector(fatstart + cluster * 4 / sectorsize) + cluster * 4 % sectorsize);

        return next & FAT_CLUSTER_MASK;

    }

}

static unsigned int clustersector(unsigned int cluster)
{

    return datastart + (cluster - 2) * (clustersize / sectorsize);

}

static void setcluster(unsigned int cluster, unsigned int value)
{

    unsigned int i;

    for (i = 0; i < fatcount; i++)
    {

        switch (fattype)
        {

        case 12:
            {

                unsigned int offset = cluster + cluster / 2;
                unsigned int old = getfatbyte(i, offset) | (getfatbyte(i, offset + 1) << 8);
                unsigned int new = (cluster & 1) ? (old & 0x000F) | ((value & 0xFFF) << 4) : (old & 0xF000) | (value & 0xFFF);

                setfatbyte(i, offset, new);
                setfatbyte(i, offset + 1, new >> 8);

            }

            break;

        case 16:
            setfatbyte(i, cluster * 2, value);
            setfatbyte(i, cluster * 2 + 1, value >> 8);

            break;

        default:
            {

                unsigned int sector = fatstart + i * fatsize + cluster * 4 / sectorsize;
                unsigned char *data = readsector(sector);
                unsigned int old = fat_read32(data + cluster * 4 % sectorsize);

                fat_write32(data + cluster * 4 % sectorsize, (old & ~FAT_CLUSTER_MASK) | (value & FAT_CLUSTER_MASK));
                writesector(sector);

            }

            break;

        }

    }

}

static void addfree(unsigned int count, unsigned int used)
{

    if (fsinfo)
    {

        unsigned char *data;
        unsigned int free;

        data = readsector(fsinfo);

        free = fat_read32(data + 488);

        if (free != 0xFFFFFFFF)
        {

            fat_write32(data + 488, free + count - used);
            writesector(fsinfo);

        }

    }

}

static unsigned int allocate(void)
{

    unsigned int loaded = 0;
    unsigned char *table = 0;
    unsigned int n;

    for (n = 0; n < clustercount - 2; n++)
    {

        unsigned int cluster = 2 + (nextfree + n) % (clustercount - 2);
        unsigned int used;

        if (fattype == 12)
        {

            used = nextcluster(cluster);

        }

        else
        {

            unsigned int perSector = sectorsize / (fattype / 8);
            unsigned int sector = fatstart + cluster / perSector;

            if (sector != loaded)
            {

                table = readsector(sector);
                loaded = sector;

            }

            if (fattype == 32)
                used = fat_read32(table + cluster % perSector * 4) & FAT_CLUSTER_MASK;
            else
                used = fat_read16(table + cluster % perSector * 2);

        }

        if (!used)
        {

            nextfree = cluster - 1;

            setcluster(cluster, FAT_CLUSTER_MASK);
            addfree(0, 1);

            return cluster;

        }

    }

    return 0;

}

static void clearcluster(unsigned int cluster)
{

    unsigned int chunk = PAGE_SIZE / sectorsize;
    unsigned int i;

    buffer_clear(blockbuffer, PAGE_SIZE);

    for (i = 0; i < clustersize / sectorsize; i += chunk)
        writesectors(clustersector(cluster) + i, (clustersize / sectorsize - i < chunk) ? clustersize / sectorsize - i : chunk);

}

static void resetchains(void)
{

    unsigned int i;

    for (i = 0; i < CHAINS; i++)
        chains[i].first = 0;

}

static struct chain *getchain(unsigned int first)
{

    struct chain *chain = &chains[0];
    unsigned int i;

    for (i = 0; i < CHAINS && chain->first != first; i++)
    {

        if (chains[i].first == first || chains[i].used < chain->used)
            chain = &chains[i];

    }

    if (chain->first != first)
    {

        chain->first = first;
        chain->index = 0;
        chain->cluster = first;

    }

    chain->used = ++cacheclock;

    return chain;

}

static unsigned int findcluster(unsigned int first, unsigned int index, unsigned int grow)
{

    if (first >= 2 && first < FAT_CLUSTER_END)
    {

        struct chain *chain = getchain(first);

        if (chain->index > index)
        {

            chain->index = 0;
            chain->cluster = first;

        }

        while (chain->index < index)
        {

            unsigned int next = nextcluster(chain->cluster);

            if (next < 2 || next >= FAT_CLUSTER_END)
            {

                if (!grow || failed || !(next = allocate()))
                    return 0;

                setcluster(chain->cluster, next);

            }

            chain->cluster = next;
            chain->index++;

        }

        return chain->cluster;

    }

    return 0;

}

static unsigned int findsector(unsigned int first, unsigned int offset)
{

    if (first)
    {

        unsigned int cluster;

        cluster = findcluster(first, offset / clustersize, 0);

        return (cluster) ? clustersector(cluster) + (offset % clustersize) / sectorsize : 0;

    }

    return (fattype != 32 && offset < rootsectors * sectorsize) ? rootstart + offset / sectorsize : 0;

}

static unsigned int getcluster(struct fat_entry *entry)
{

    unsigned int cluster = (fat_read16(&entry->clusterhigh) << 16) | fat_read16(&entry->clusterlow);

    return (cluster) ? cluster : rootcluster;

}

static unsigned int gettype(struct fat_entry *entry)
{

    return (entry->attributes & FAT_ATTRIBUTE_DIRECTORY) ? RECORD_TYPE_DIRECTORY : RECORD_TYPE_NORMAL;

}

static void getnode(unsigned int id, struct fat_entry *entry)
{

    if (id == ROOT)
    {

        buffer_clear(entry, sizeof (struct fat_entry));

        entry->attributes = FAT_ATTRIBUTE_DIRECTORY;
        fat_write16(&entry->clusterhigh, rootcluster >> 16);
        fat_write16(&entry->clusterlow, rootcluster);

    }

    else
    {

        unsigned char *sector = readsector(id / (sectorsize / sizeof (struct fat_entry)));

        buffer_copy(entry, sector + (id % (sectorsize / sizeof (struct fat_entry))) * sizeof (struct fat_entry), sizeof (struct fat_entry));

    }

}

static void putnode(unsigned int id, struct fat_entry *entry)
{

    unsigned int perSector = sectorsize / sizeof (struct fat_entry);
    unsigned char *sector = readsector(id / perSector);

    buffer_copy(sector + (id % perSector) * sizeof (struct fat_entry), entry, sizeof (struct fat_entry));
    writesector(id / perSector);

}

static unsigned int getnow(unsigned short *date, unsigned short *time)
{

    if (clock)
    {

        struct message_clockinfo clockinfo;

        if (channel_request(clock, MESSAGE_TYPE_INFO, 0, 0, MESSAGE_TYPE_CLOCKINFO, sizeof (struct message_clockinfo), &clockinfo))
        {

            struct time_date now = time_fromunix(clockinfo.seconds);

            if (now.year >= 1980)
            {

                *date = ((now.year - 1980) << 9) | (now.month << 5) | now.day;
                *time = (now.hours << 11) | (now.minutes << 5) | (now.seconds / 2);

                return 1;

            }

        }

    }

    return 0;

}

static void setcreated(struct fat_entry *entry)
{

    unsigned short date;
    unsigned short time;

    if (getnow(&date, &time))
    {

        fat_write16(&entry->createdate, date);
        fat_write16(&entry->createtime, time);
        fat_write16(&entry->modifydate, date);
        fat_write16(&entry->modifytime, time);
        fat_write16(&entry->accessdate, date);

    }

}

static unsigned int setmodified(struct fat_entry *entry)
{

    unsigned short date;
    unsigned short time;

    if (getnow(&date, &time) && (fat_read16(&entry->modifydate) != date || fat_read16(&entry->modifytime) != time))
    {

        fat_write16(&entry->modifydate, date);
        fat_write16(&entry->modifytime, time);
        fat_write16(&entry->accessdate, date);

    }

    else
    {

        return 0;

    }

    return 1;

}

static unsigned int isshortchar(unsigned char c)
{

    if ((c < 'A' || c > 'Z') && (c < '0' || c > '9'))
    {

        switch (c)
        {

        case '_':
        case '-':
        case '~':
        case '!':
        case '#':
        case '$':
        case '%':
        case '&':
        case '(':
        case ')':
        case '@':
            return 1;

        }

    }

    else
    {

        return 1;

    }

    return 0;

}

static unsigned int makeshortname(struct fat_entry *entry, char *name, unsigned int length)
{

    unsigned int dot = length;
    unsigned int i;

    for (i = 0; i < length; i++)
    {

        if (name[i] == '.')
            dot = i;

    }

    if (dot && dot <= 8)
    {

        if (dot != length - 1 && length - dot <= 4)
        {

            unsigned int cases[2];

            cases[0] = 0;
            cases[1] = 0;

            buffer_write(entry->name, 11, "           ", 11, 0);

            for (i = 0; i < length; i++)
            {

                unsigned int part = (i > dot);
                unsigned char c = name[i];

                if (i == dot)
                    continue;

                if (c >= 'a' && c <= 'z')
                {

                    cases[part] |= 1;
                    c -= 32;

                }

                else if (c >= 'A' && c <= 'Z')
                {

                    cases[part] |= 2;

                }

                if (!isshortchar(c))
                    return 0;

                entry->name[(part) ? 8 + i - dot - 1 : i] = c;

            }

            if (cases[0] != 3 && cases[1] != 3)
            {

                entry->lowercase = ((cases[0] == 1) ? FAT_LOWERCASE_NAME : 0) | ((cases[1] == 1) ? FAT_LOWERCASE_EXTENSION : 0);

                return 1;

            }

        }

    }

    return 0;

}

static char lower(unsigned char c, unsigned int lowercase)
{

    return (lowercase && c >= 'A' && c <= 'Z') ? c + 32 : c;

}

static unsigned int getshortname(struct fat_entry *entry, char *name)
{

    unsigned int length = 0;
    unsigned int i;

    for (i = 0; i < 8 && entry->name[i] != ' '; i++)
        name[length++] = lower(entry->name[i], entry->lowercase & FAT_LOWERCASE_NAME);

    if (entry->name[8] != ' ')
    {

        name[length++] = '.';

        for (i = 8; i < 11 && entry->name[i] != ' '; i++)
            name[length++] = lower(entry->name[i], entry->lowercase & FAT_LOWERCASE_EXTENSION);

    }

    name[length] = '\0';

    return length;

}

static unsigned char getchecksum(struct fat_entry *entry)
{

    unsigned char checksum = 0;
    unsigned int i;

    for (i = 0; i < 11; i++)
        checksum = ((checksum & 1) << 7) + (checksum >> 1) + entry->name[i];

    return checksum;

}

static void addlongname(struct fat_longname *longname, unsigned short *units)
{

    unsigned int index = (longname->order & 0x1F) - 1;

    if (index < UNITSIZE / 13)
    {

        unsigned int i;

        buffer_copy(units + index * 13, longname->name1, 10);
        buffer_copy(units + index * 13 + 5, longname->name2, 12);
        buffer_copy(units + index * 13 + 11, longname->name3, 4);

        for (i = index * 13; i < index * 13 + 13; i++)
            units[i] = fat_read16(&units[i]);

        if (longname->order & 0x40 && index < UNITSIZE / 13 - 1)
            units[index * 13 + 13] = 0x0000;

    }

}

static unsigned int getlongname(unsigned short *units, char *name)
{

    unsigned int length = 0;
    unsigned int i;

    for (i = 0; i < UNITSIZE && units[i] != 0x0000 && units[i] != 0xFFFF; i++)
    {

        unsigned int codepoint = units[i];

        if (codepoint >= 0xD800 && codepoint < 0xE000)
        {

            unsigned int low = (i + 1 < UNITSIZE) ? units[i + 1] : 0;

            if (codepoint < 0xDC00 && low >= 0xDC00 && low < 0xE000)
                codepoint = 0x10000 + ((codepoint - 0xD800) << 10) + (units[++i] - 0xDC00);
            else
                codepoint = 0xFFFD;

        }

        length += utf8_write(name + length, NAMESIZE - 1 - length, codepoint);

    }

    name[length] = '\0';

    return length;

}

static unsigned int nextentry(unsigned int first, unsigned int *offset, struct fat_entry *entry, char *name)
{

    unsigned short units[UNITSIZE];
    unsigned int haslongname = 0;
    unsigned char checksum = 0;

    for (;;)
    {

        unsigned int sector = findsector(first, *offset);
        unsigned int slot = (*offset % sectorsize) / sizeof (struct fat_entry);

        if (!sector)
            return 0;

        buffer_copy(entry, (unsigned char *)readsector(sector) + slot * sizeof (struct fat_entry), sizeof (struct fat_entry));

        if (entry->name[0] == FAT_ENTRY_END)
            return 0;

        *offset += sizeof (struct fat_entry);

        if (entry->attributes == FAT_ATTRIBUTE_LONGNAME && entry->name[0] != FAT_ENTRY_DELETED)
        {

            struct fat_longname *longname = (struct fat_longname *)entry;

            addlongname(longname, units);

            checksum = longname->checksum;
            haslongname = 1;

            continue;

        }

        if (entry->name[0] == FAT_ENTRY_DELETED || (entry->attributes & FAT_ATTRIBUTE_VOLUME))
        {

            haslongname = 0;

            continue;

        }

        if (haslongname && checksum == getchecksum(entry))
            getlongname(units, name);
        else
            getshortname(entry, name);

        return sector * (sectorsize / sizeof (struct fat_entry)) + slot;

    }

}

static unsigned int matchname(char *name, char *path, unsigned int length)
{

    if (cstring_length(name) == length)
    {

        unsigned int i;

        for (i = 0; i < length; i++)
        {

            if (lower(name[i], 1) != lower(path[i], 1))
                return 0;

        }

        return 1;

    }

    return 0;

}

static unsigned int findentry(unsigned int id, char *path, unsigned int length)
{

    if (id != ROOT || length > 2 || !buffer_match("..", path, length))
    {

        struct fat_entry entry;

        getnode(id, &entry);

        if (gettype(&entry) == RECORD_TYPE_DIRECTORY)
        {

            char name[NAMESIZE];
            unsigned int offset = 0;
            unsigned int first;

            first = getcluster(&entry);

            while ((id = nextentry(first, &offset, &entry, name)))
            {

                if (matchname(name, path, length))
                {

                    if (gettype(&entry) == RECORD_TYPE_DIRECTORY && !fat_read16(&entry.clusterhigh) && !fat_read16(&entry.clusterlow))
                        return ROOT;

                    return id;

                }

            }

            return 0;

        }

        else
        {

            return 0;

        }

    }

    return ROOT;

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

static unsigned int readdirectory(unsigned int root, unsigned int first, unsigned int offset, unsigned int capacity, void *data)
{

    struct record *records = data;
    struct fat_entry entry;
    char name[NAMESIZE];
    unsigned int i = 0;
    unsigned int id;

    if (root && offset < 2)
    {

        if (!offset)
        {

            record_init(&records[0], ROOT, RECORD_TYPE_DIRECTORY, 0, 1, 1, ".");
            record_init(&records[1], ROOT, RECORD_TYPE_DIRECTORY, 0, 1, 2, "..");

            i = 2;

        }

        offset = 0;

    }

    while ((i + 1) * sizeof (struct record) <= capacity && (id = nextentry(first, &offset, &entry, name)))
    {

        record_init(&records[i], id, gettype(&entry), fat_read32(&entry.size), offset, cstring_length(name), name);

        i++;

    }

    return i * sizeof (struct record);

}

static char *readahead(unsigned int cluster, unsigned int sector, unsigned int count, unsigned int left)
{

    if (sector < aheadsector || sector + count > aheadsector + aheadcount)
    {

        unsigned int length = (left + sectorsize - 1) / sectorsize;
        unsigned int end;

        if (length > rowlimit / sectorsize)
            length = rowlimit / sectorsize;

        for (end = clustersector(cluster + 1); end < sector + length && nextcluster(cluster) == cluster + 1; end += clustersize / sectorsize)
            cluster++;

        if (length > end - sector)
            length = end - sector;

        if (ingather(sector, length))
            flushgather();

        sendblockrequest(MESSAGE_TYPE_BLOCKREADREQUEST, MESSAGE_TYPE_BLOCKREADRESPONSE, rowbuffer, sector, length);
        buffer_copy(ahead, rowbuffer, length * sectorsize);

        aheadsector = sector;
        aheadcount = (failed) ? 0 : length;

    }

    return ahead + (sector - aheadsector) * sectorsize;

}

static unsigned int readfile(unsigned int first, unsigned int size, unsigned int offset, unsigned int count, unsigned int capacity, void *data)
{

    if (offset < size)
    {

        unsigned int skip = offset % sectorsize;
        unsigned int cluster;

        if (count > capacity)
            count = capacity;

        if (count > size - offset)
            count = size - offset;

        if (count > PAGE_SIZE - skip)
            count = PAGE_SIZE - skip;

        cluster = findcluster(first, offset / clustersize, 0);

        if (cluster)
        {

            unsigned int sector = clustersector(cluster) + (offset % clustersize) / sectorsize;
            unsigned int last = cluster;
            unsigned int length;

            for (length = clustersize - offset % clustersize; length < count; length += clustersize)
            {

                if (nextcluster(last) != last + 1)
                    break;

                last++;

            }

            if (count > length)
                count = length;

            return buffer_write(data, capacity, readahead(cluster, sector, (skip + count + sectorsize - 1) / sectorsize, skip + size - offset) + skip, count, 0);

        }

    }

    return 0;

}

static unsigned int stat(unsigned int id, struct record *record)
{

    struct fat_entry entry;
    char name[NAMESIZE];
    unsigned int length = 0;

    getnode(id, &entry);

    if (id != ROOT)
        length = getshortname(&entry, name);

    record_init(record, id, gettype(&entry), fat_read32(&entry.size), 0, length, name);

    return sizeof (struct record);

}

static unsigned int getdirsector(unsigned int first, unsigned int offset)
{

    unsigned int sector = findsector(first, offset);

    if (!sector)
    {

        unsigned int cluster = findcluster(first, offset / clustersize, 1);

        if (!cluster)
            return 0;

        clearcluster(cluster);

        sector = findsector(first, offset);

    }

    return sector;

}

static unsigned int putdirentry(unsigned int first, unsigned int offset, void *entry)
{

    unsigned int sector = getdirsector(first, offset);

    if (sector)
    {

        unsigned int slot = (offset % sectorsize) / sizeof (struct fat_entry);

        buffer_copy((unsigned char *)readsector(sector) + slot * sizeof (struct fat_entry), entry, sizeof (struct fat_entry));
        writesector(sector);

        return sector * (sectorsize / sizeof (struct fat_entry)) + slot;

    }

    return 0;

}

static unsigned int findfree(unsigned int first, unsigned int count)
{

    unsigned int start = 0;
    unsigned int found = 0;
    unsigned int offset;

    for (offset = 0; found < count; offset += sizeof (struct fat_entry))
    {

        unsigned int sector = getdirsector(first, offset);
        unsigned char *data;

        if (!sector)
            return 0xFFFFFFFF;

        data = (unsigned char *)readsector(sector) + ((offset % sectorsize) / sizeof (struct fat_entry)) * sizeof (struct fat_entry);

        if (data[0] == FAT_ENTRY_END)
            return (found) ? start : offset;

        if (data[0] == FAT_ENTRY_DELETED)
        {

            if (!found)
                start = offset;

            found++;

        }

        else
        {

            found = 0;

        }

    }

    return start;

}

static unsigned int hasshortname(unsigned int first, unsigned char *name)
{

    unsigned int offset;

    for (offset = 0; ; offset += sizeof (struct fat_entry))
    {

        unsigned int sector = findsector(first, offset);
        struct fat_entry *entry;

        if (!sector)
            return 0;

        entry = (struct fat_entry *)((unsigned char *)readsector(sector) + ((offset % sectorsize) / sizeof (struct fat_entry)) * sizeof (struct fat_entry));

        if (entry->name[0] == FAT_ENTRY_END)
            return 0;

        if (entry->name[0] != FAT_ENTRY_DELETED && entry->attributes != FAT_ATTRIBUTE_LONGNAME)
        {

            if (buffer_match(entry->name, name, 11))
                return 1;

        }

    }

}

static unsigned int islongchar(unsigned int c)
{

    if (c >= 0x20)
    {

        switch (c)
        {

        case '\\':
        case '/':
        case ':':
        case '*':
        case '?':
        case '"':
        case '<':
        case '>':
        case '|':
            return 0;

        }

    }

    else
    {

        return 0;

    }

    return 1;

}

static unsigned int makealias(unsigned int first, struct fat_entry *entry, char *name, unsigned int length)
{

    char base[8];
    unsigned int baselength = 0;
    unsigned int dot = length;
    unsigned int tail;
    unsigned int i;
    unsigned int k;

    for (i = 0; i < length; i++)
    {

        if (name[i] == '.')
            dot = i;

    }

    buffer_write(entry->name, 11, "           ", 11, 0);

    for (i = 0; i < dot && baselength < 8; i++)
    {

        unsigned char c = name[i];

        if (c == ' ' || c == '.' || (c & 0xC0) == 0x80)
            continue;

        if (c >= 'a' && c <= 'z')
            c -= 32;

        base[baselength++] = (isshortchar(c)) ? c : '_';

    }

    if (!baselength)
        base[baselength++] = '_';

    for (i = dot + 1, k = 8; i < length && k < 11; i++)
    {

        unsigned char c = name[i];

        if ((c & 0xC0) == 0x80)
            continue;

        if (c >= 'a' && c <= 'z')
            c -= 32;

        entry->name[k++] = (isshortchar(c)) ? c : '_';

    }

    for (tail = 1; tail < 1000000; tail++)
    {

        char number[8];
        unsigned int digits = cstring_write_value(number, 8, tail, 10, 0, 0);
        unsigned int keep = (baselength < 7 - digits) ? baselength : 7 - digits;

        buffer_write(entry->name, 8, "        ", 8, 0);
        buffer_write(entry->name, 8, base, keep, 0);
        buffer_write(entry->name, 8, "~", 1, keep);
        buffer_write(entry->name, 8, number, digits, keep + 1);

        if (!hasshortname(first, entry->name))
            return 1;

    }

    return 0;

}

static unsigned int createlongname(unsigned int first, struct fat_entry *entry, char *name, unsigned int length)
{

    unsigned short units[UNITSIZE];
    unsigned int total = 0;
    unsigned int count;
    unsigned int i;

    for (i = 0; i < length; )
    {

        unsigned int codepoint;
        unsigned int n = utf8_read(name + i, length - i, &codepoint);

        if ((codepoint == 0xFFFD && n == 1) || !islongchar(codepoint))
            return 0;

        if (total + (codepoint >= 0x10000) >= 255)
            return 0;

        if (codepoint >= 0x10000)
        {

            units[total++] = 0xD800 + ((codepoint - 0x10000) >> 10);
            units[total++] = 0xDC00 + ((codepoint - 0x10000) & 0x3FF);

        }

        else
        {

            units[total++] = codepoint;

        }

        i += n;

    }

    count = (total + 12) / 13;

    if (makealias(first, entry, name, length))
    {

        unsigned int offset;

        offset = findfree(first, count + 1);

        if (offset != 0xFFFFFFFF)
        {

            unsigned char checksum;

            checksum = getchecksum(entry);

            for (i = 0; i < count; i++)
            {

                unsigned int order = count - i;
                struct fat_longname longname;
                unsigned short chars[13];
                unsigned int k;

                for (k = 0; k < 13; k++)
                {

                    unsigned int index = (order - 1) * 13 + k;

                    fat_write16(&chars[k], (index < total) ? units[index] : (index == total) ? 0x0000 : 0xFFFF);

                }

                buffer_clear(&longname, sizeof (struct fat_longname));

                longname.order = order | ((i == 0) ? 0x40 : 0);
                longname.attributes = FAT_ATTRIBUTE_LONGNAME;
                longname.checksum = checksum;

                buffer_copy(longname.name1, chars, 10);
                buffer_copy(longname.name2, chars + 5, 12);
                buffer_copy(longname.name3, chars + 11, 4);

                if (!putdirentry(first, offset + i * sizeof (struct fat_entry), &longname))
                    return 0;

            }

            return putdirentry(first, offset + count * sizeof (struct fat_entry), entry);

        }

    }

    return 0;

}

static void writedots(unsigned int cluster, unsigned int parentcluster, struct fat_entry *entry)
{

    unsigned char *sector = readsector(clustersector(cluster));
    struct fat_entry dot;

    buffer_copy(&dot, entry, sizeof (struct fat_entry));
    buffer_copy(dot.name, ".          ", 11);
    buffer_copy(sector, &dot, sizeof (struct fat_entry));
    buffer_copy(dot.name, "..         ", 11);
    fat_write16(&dot.clusterhigh, parentcluster >> 16);
    fat_write16(&dot.clusterlow, parentcluster);
    buffer_copy(sector + sizeof (struct fat_entry), &dot, sizeof (struct fat_entry));
    writesector(clustersector(cluster));

}

static unsigned int addentry(unsigned int first, struct fat_entry *entry, char *name, unsigned int length)
{

    unsigned int offset;

    if (makeshortname(entry, name, length))
    {

        offset = findfree(first, 1);

        if (offset == 0xFFFFFFFF)
            return 0;

    }

    else
    {

        return createlongname(first, entry, name, length);

    }

    return putdirentry(first, offset, entry);

}

static unsigned int createfile(unsigned int parent, unsigned int type, char *name, unsigned int length)
{

    unsigned int id = findentry(parent, name, length);
    struct fat_entry entry;

    if (!id)
    {

        struct fat_entry directory;

        getnode(parent, &directory);

        if (gettype(&directory) == RECORD_TYPE_DIRECTORY && (type == RECORD_TYPE_NORMAL || type == RECORD_TYPE_DIRECTORY))
        {

            unsigned int cluster = 0;

            buffer_clear(&entry, sizeof (struct fat_entry));
            setcreated(&entry);

            entry.attributes = FAT_ATTRIBUTE_ARCHIVE;

            if (type == RECORD_TYPE_DIRECTORY)
            {

                cluster = allocate();

                if (!cluster)
                    return 0;

                clearcluster(cluster);

                entry.attributes = FAT_ATTRIBUTE_DIRECTORY;

                fat_write16(&entry.clusterhigh, cluster >> 16);
                fat_write16(&entry.clusterlow, cluster);
                writedots(cluster, (parent == ROOT) ? 0 : (fat_read16(&directory.clusterhigh) << 16) | fat_read16(&directory.clusterlow), &entry);

            }

            id = addentry(getcluster(&directory), &entry, name, length);

            if (!id && cluster)
            {

                setcluster(cluster, 0);
                addfree(1, 0);

            }

        }

        else
        {

            return 0;

        }

    }

    else
    {

        getnode(id, &entry);

        return (gettype(&entry) == type) ? id : 0;

    }

    return id;

}

static unsigned int writerange(unsigned int first, unsigned int offset, unsigned int count, void *buffer)
{

    unsigned int total = 0;

    while (total < count)
    {

        unsigned int position = offset + total;
        unsigned int cluster = findcluster(first, position / clustersize, 1);
        unsigned int skip = position % sectorsize;
        unsigned int length = count - total;
        unsigned int sectors;
        unsigned int sector;

        if (!cluster || failed)
            break;

        if (length > clustersize - position % clustersize)
            length = clustersize - position % clustersize;

        if (length > PAGE_SIZE - skip)
            length = PAGE_SIZE - skip;

        sectors = (skip + length + sectorsize - 1) / sectorsize;
        sector = clustersector(cluster) + (position % clustersize) / sectorsize;

        if (skip || (skip + length) % sectorsize)
            readsectors(sector, sectors);

        if (buffer)
            buffer_copy(blockbuffer + skip, (char *)buffer + total, length);
        else
            buffer_clear(blockbuffer + skip, length);

        writesectors(sector, sectors);

        total += length;

    }

    return total;

}

static unsigned int writefile(unsigned int id, unsigned int offset, unsigned int count, void *buffer)
{

    if (id != ROOT)
    {

        struct fat_entry entry;

        getnode(id, &entry);

        if (gettype(&entry) == RECORD_TYPE_NORMAL)
        {

            unsigned int first;
            unsigned int size;

            first = (fat_read16(&entry.clusterhigh) << 16) | fat_read16(&entry.clusterlow);

            if (!first)
            {

                first = allocate();

                if (!first)
                    return 0;

                fat_write16(&entry.clusterhigh, first >> 16);
                fat_write16(&entry.clusterlow, first);

                putnode(id, &entry);

            }

            size = fat_read32(&entry.size);

            if (offset <= size || writerange(first, size, offset - size, (void *)0) == offset - size)
            {

                unsigned int total;

                total = writerange(first, offset, count, buffer);

                if (offset + total > size)
                {

                    fat_write32(&entry.size, offset + total);

                    setmodified(&entry);
                    putnode(id, &entry);

                }

                else if (setmodified(&entry))
                {

                    putnode(id, &entry);

                }

                return total;

            }

        }

    }

    return 0;

}

static unsigned int isempty(unsigned int first)
{

    unsigned int offset = 0;
    struct fat_entry entry;
    char name[NAMESIZE];

    while (nextentry(first, &offset, &entry, name))
    {

        if (!buffer_match(entry.name, ".          ", 11) && !buffer_match(entry.name, "..         ", 11))
            return 0;

    }

    return 1;

}

static unsigned int getentryid(unsigned int first, unsigned int offset)
{

    unsigned int sector = findsector(first, offset);

    return (sector) ? sector * (sectorsize / sizeof (struct fat_entry)) + (offset % sectorsize) / sizeof (struct fat_entry) : 0;

}

static void removelongname(unsigned int parent, unsigned int id)
{

    struct fat_entry entry;
    unsigned int offset = 0;
    unsigned int start = 0;
    unsigned int current;
    unsigned int first;

    getnode(parent, &entry);

    first = getcluster(&entry);

    while ((current = getentryid(first, offset)))
    {

        getnode(current, &entry);

        if (entry.name[0] == FAT_ENTRY_END)
            return;

        if (current == id)
        {

            for (; start < offset; start += sizeof (struct fat_entry))
            {

                current = getentryid(first, start);

                getnode(current, &entry);

                entry.name[0] = FAT_ENTRY_DELETED;

                putnode(current, &entry);

            }

            return;

        }

        offset += sizeof (struct fat_entry);

        if (entry.attributes != FAT_ATTRIBUTE_LONGNAME || entry.name[0] == FAT_ENTRY_DELETED)
            start = offset;

    }

}

static unsigned int removenode(unsigned int parent, unsigned int id)
{

    if (id != ROOT)
    {

        struct fat_entry entry;

        getnode(id, &entry);

        if (gettype(&entry) != RECORD_TYPE_DIRECTORY || isempty(getcluster(&entry)))
        {

            unsigned int freed = 0;
            unsigned int cluster;

            cluster = (fat_read16(&entry.clusterhigh) << 16) | fat_read16(&entry.clusterlow);

            while (cluster >= 2 && cluster < FAT_CLUSTER_END)
            {

                unsigned int next = nextcluster(cluster);

                setcluster(cluster, 0);

                cluster = next;
                freed++;

            }

            addfree(freed, 0);
            removelongname(parent, id);

            entry.name[0] = FAT_ENTRY_DELETED;

            putnode(id, &entry);

            resetchains();

            return 1;

        }

    }

    return 0;

}

static void recover(void)
{

    if (failed)
    {

        unsigned int i;

        failed = 0;

        sync();

        for (i = 0; i < CACHESLOTS; i++)
        {

            cache[i].count = 0;
            cache[i].dirty = 0;

        }

        aheadcount = 0;
        gathercount = 0;
        dirty = 0;
        failed = 0;

        resetchains();

    }

}

static void oncreaterequest(struct message *message)
{

    struct message_createrequest *request = message_validate(message);
    struct message_createresponse response;

    recover();

    response.id = (request) ? createfile((request->parent) ? request->parent : ROOT, request->type, (char *)(request + 1), request->count) : 0;

    delaysync();

    if (failed)
        response.id = 0;

    channel_send(message->source, MESSAGE_TYPE_CREATERESPONSE, sizeof (struct message_createresponse), &response);

}

static void onreadrequest(struct message *message)
{

    struct message_readrequest *request = message_validate(message);
    void *data = (request) ? page_address(request->page) : 0;

    if (data)
    {

        struct fat_entry entry;
        unsigned int count;

        recover();
        getnode(request->id, &entry);

        if (gettype(&entry) == RECORD_TYPE_DIRECTORY)
            count = readdirectory(request->id == ROOT, getcluster(&entry), request->offset, PAGE_SIZE, data);
        else
            count = readfile(getcluster(&entry), fat_read32(&entry.size), request->offset, request->count, PAGE_SIZE, data);

        if (failed)
            count = 0;

        channel_give(message->source, MESSAGE_TYPE_DATA, count, data);

    }

}

static void onremoverequest(struct message *message)
{

    struct message_removerequest *request = message_validate(message);
    struct message_removeresponse response;

    recover();

    response.status = (request) ? removenode(request->parent, request->id) : 0;

    delaysync();

    if (failed)
        response.status = 0;

    channel_send(message->source, MESSAGE_TYPE_REMOVERESPONSE, sizeof (struct message_removeresponse), &response);

}

static void onstatrequest(struct message *message)
{

    unsigned char data[MESSAGE_SIZE];
    struct message_statrequest *request = message_validate(message);
    struct message_statresponse *response = (struct message_statresponse *)data;

    recover();

    response->count = (request) ? stat(request->id, (struct record *)(response + 1)) : 0;

    if (failed)
        response->count = 0;

    channel_send(message->source, MESSAGE_TYPE_STATRESPONSE, sizeof (struct message_statresponse) + response->count, data);

}

static void onwalkrequest(struct message *message)
{

    struct message_walkrequest *request = message_validate(message);
    struct message_walkresponse response;

    recover();

    response.id = (request) ? walk((request->parent) ? request->parent : ROOT, (char *)(request + 1), request->length) : 0;

    if (failed)
        response.id = 0;

    channel_send(message->source, MESSAGE_TYPE_WALKRESPONSE, sizeof (struct message_walkresponse), &response);

}

static void onwriterequest(struct message *message)
{

    struct message_writerequest *request = message_validate(message);
    void *data = (request) ? page_address(request->page) : 0;
    struct message_writeresponse response;

    recover();

    response.count = (data) ? writefile(request->id, request->offset, (request->count < PAGE_SIZE) ? request->count : PAGE_SIZE, data) : 0;

    delaysync();

    if (failed)
        response.count = 0;

    if (data)
    {

        buffer_copy(data, &response, sizeof (struct message_writeresponse));
        channel_give(message->source, MESSAGE_TYPE_WRITERESPONSE, sizeof (struct message_writeresponse), data);

    }

    else
        channel_send(message->source, MESSAGE_TYPE_WRITERESPONSE, sizeof (struct message_writeresponse), &response);

}

static void oninfo(struct message *message)
{

    struct message_volumeinfo volumeinfo;

    buffer_clear(&volumeinfo, sizeof (struct message_volumeinfo));
    cstring_write_fmt(volumeinfo.blockservice, MESSAGE_IDSIZE - 1, 0, "%s", config_getstring("block-service"));

    volumeinfo.partsector = partsector;

    channel_send(message->source, MESSAGE_TYPE_VOLUMEINFO, sizeof (struct message_volumeinfo), &volumeinfo);

}

static void ontimerexpire(struct message *message)
{

    armed = 0;

    recover();
    sync();

}

static void onchange(struct message *message)
{

    if (message->source == block)
        channel_close();

}

static void onmain(struct message *message)
{

    block = channel_lookup(config_getstring("block-service"));
    clock = channel_lookup(config_getstring("clock-service"));
    timer = channel_lookup(config_getstring("timer-service"));
    partsector = config_getdecimal("partsector");

    if (block)
    {

        channel_send(block, MESSAGE_TYPE_LINK, 0, 0);

        if (channel_request(block, MESSAGE_TYPE_INFO, 0, 0, MESSAGE_TYPE_BLOCKINFO, sizeof (struct message_blockinfo), &blockinfo))
        {

            struct fat fat;

            if (rowlimit > blockinfo.limit)
                rowlimit = blockinfo.limit;

            sectorsize = 512;

            buffer_copy(&fat, readsectors(0, 1), sizeof (struct fat));

            if (fat_validate(&fat))
            {

                struct fat32 *fat32 = (struct fat32 *)fat.extended_section;
                unsigned int total = (fat_read16(&fat.total_sectors_16)) ? fat_read16(&fat.total_sectors_16) : fat_read32(&fat.total_sectors_32);
                unsigned int clusters;

                sectorsize = fat_read16(&fat.bytes_per_sector);
                clustersize = sectorsize * fat.sectors_per_cluster;
                fatstart = fat_read16(&fat.reserved_sector_count);
                fatcount = fat.table_count;
                fatsize = (fat_read16(&fat.table_size_16)) ? fat_read16(&fat.table_size_16) : fat_read32(&fat32->table_size_32);
                rootstart = fatstart + fatcount * fatsize;
                rootsectors = (fat_read16(&fat.root_entry_count) * sizeof (struct fat_entry) + sectorsize - 1) / sectorsize;
                datastart = rootstart + rootsectors;
                clusters = (total - datastart) / fat.sectors_per_cluster;
                clustercount = clusters + 2;
                sectorcount = total;
                fattype = (!fat_read16(&fat.table_size_16)) ? 32 : (clusters < 4085) ? 12 : 16;
                rootcluster = (fattype == 32) ? fat_read32(&fat32->root_cluster) : 0;
                fsinfo = (fattype == 32) ? fat_read16(&fat32->fat_info) : 0;

                if (total <= (0xFFFFFFFF - partsector) / (sectorsize / MESSAGE_SECTORSIZE) && total <= 0xFFFFFFFF / (sectorsize / sizeof (struct fat_entry)))
                {

                    if (channel_announce(config_getstring("service")))
                    {

                        channel_hold();
                        sync();

                    }

                    else
                    {

                        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Could not announce service: %s\n", config_getstring("service"));

                    }

                }

                else
                {

                    channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Volume too large: %s\n", config_getstring("service"));

                }

            }

        }

        channel_send(block, MESSAGE_TYPE_UNLINK, 0, 0);

    }

}

void init(void)
{

    blockbuffer = page_alloc();
    rowlimit = ROWPAGES * PAGE_SIZE;
    rowbuffer = page_allocrow(ROWPAGES);

    if (!rowbuffer)
    {

        rowlimit = PAGE_SIZE;
        rowbuffer = page_alloc();

    }

    channel_bind(MESSAGE_TYPE_CHANGE, onchange);
    channel_bind(MESSAGE_TYPE_INFO, oninfo);
    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_CREATEREQUEST, oncreaterequest);
    channel_bind(MESSAGE_TYPE_READREQUEST, onreadrequest);
    channel_bind(MESSAGE_TYPE_REMOVEREQUEST, onremoverequest);
    channel_bind(MESSAGE_TYPE_STATREQUEST, onstatrequest);
    channel_bind(MESSAGE_TYPE_WALKREQUEST, onwalkrequest);
    channel_bind(MESSAGE_TYPE_WRITEREQUEST, onwriterequest);
    channel_bind(MESSAGE_TYPE_TIMEREXPIRE, ontimerexpire);

}

