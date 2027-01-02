#include <fudge.h>
#include <abi.h>
#include <disk.h>

static struct message_blockinfo blockinfo;
static char *blockbuffer;
static char *rowbuffer;
static unsigned int rowlimit;

static unsigned int block;
static unsigned int timer;
static unsigned int partsector;
static unsigned int mode;
static unsigned int failed;

#define CACHESLOTS 16
#define SUPERBLOCKSIZE 1024
#define EXTENTROOTSIZE 60
#define SYNCDELAY 100
#define ROWPAGES 4
#define RESERVEBLOCKS 64

struct cacheslot
{

    unsigned int sector;
    unsigned int count;
    unsigned int used;
    unsigned int dirty;
    char data[EXT2_MAXBLOCKSIZE];

};

struct run
{

    unsigned int sector;
    unsigned int blocks;

};

struct reserve
{

    unsigned int igroup;
    unsigned int block;
    unsigned int count;

};

struct extentroot
{

    unsigned char data[EXTENTROOTSIZE];

};

struct extentleaf
{

    struct ext2_extentheader *header;
    unsigned int block;
    unsigned int first;

};

struct span
{

    unsigned int sector;
    unsigned int blocks;
    unsigned int count;

};

static struct cacheslot cache[CACHESLOTS];
static unsigned int cacheclock;
static unsigned int dirty;
static unsigned int dirtysuperblock;
static unsigned int armed;
static char ahead[ROWPAGES * PAGE_SIZE];
static unsigned int aheadsector;
static unsigned int aheadblocks;
static char gather[ROWPAGES * PAGE_SIZE];
static unsigned int gathersector;
static unsigned int gatherblocks;
static struct reserve reserve;

static void updatecache(unsigned int sector, unsigned int count)
{

    unsigned int sectors = count / MESSAGE_SECTORSIZE;
    unsigned int i;

    for (i = 0; i < CACHESLOTS; i++)
    {

        struct cacheslot *slot = &cache[i];
        unsigned int slotsectors = slot->count / MESSAGE_SECTORSIZE;

        if (slot->sector + slotsectors <= sector || slot->sector >= sector + sectors)
            continue;

        if (slot->sector >= sector && slot->sector + slotsectors <= sector + sectors)
            buffer_copy(slot->data, blockbuffer + (slot->sector - sector) * MESSAGE_SECTORSIZE, slot->count);
        else
            slot->count = 0;

        slot->dirty = 0;

    }

}

static unsigned int getdisksector(unsigned int sector, unsigned int blocksize)
{

    return sector * (blocksize / MESSAGE_SECTORSIZE);

}

static unsigned int sendblockrequest(unsigned int event, unsigned int reply, void *buffer, unsigned int count, unsigned int sector, unsigned int blocksize)
{

    if (!failed)
    {

        struct message_blockrequest request;
        struct message_blockresponse response;

        request.sector = partsector + getdisksector(sector, blocksize);
        request.count = count;
        request.page = page_number(buffer);

        if (channel_request(block, event, sizeof (struct message_blockrequest), &request, reply, sizeof (struct message_blockresponse), &response) && response.count >= count)
            return response.count;

        failed = 1;

    }

    return 0;

}

static unsigned int sendblockreadrequest(unsigned int count, unsigned int sector, unsigned int blocksize)
{

    unsigned int total = sendblockrequest(MESSAGE_TYPE_BLOCKREADREQUEST, MESSAGE_TYPE_BLOCKREADRESPONSE, blockbuffer, count, sector, blocksize);

    if (failed)
        buffer_clear(blockbuffer, PAGE_SIZE);

    return total;

}

static struct ext2_superblock sb;
static char superblock[SUPERBLOCKSIZE];
static unsigned int blocksize;
static unsigned int descsize;
static unsigned int csumseed;

static unsigned int hasmetadatachecksums(void)
{

    return sb.unsupportedFeatures & EXT2_ROCOMPAT_METADATACSUM;

}

static void writesync(unsigned int count, unsigned int sector, unsigned int blocksize)
{

    sendblockrequest(MESSAGE_TYPE_BLOCKWRITEREQUEST, MESSAGE_TYPE_BLOCKWRITERESPONSE, rowbuffer, count, sector, blocksize);

}

static unsigned int ingather(unsigned int sector, unsigned int blocks)
{

    return sector < gathersector + gatherblocks && sector + blocks > gathersector;

}

static void flushgather(void)
{

    if (gatherblocks && !failed)
    {

        buffer_copy(rowbuffer, gather, gatherblocks * blocksize);
        writesync(gatherblocks * blocksize, gathersector, blocksize);

        if (!failed)
            gatherblocks = 0;

    }

}

static void readblock(unsigned int sector)
{

    if (ingather(sector, 1))
        buffer_copy(blockbuffer, gather + (sector - gathersector) * blocksize, blocksize);
    else
        sendblockreadrequest(blocksize, sector, blocksize);

}

static void writeblock(unsigned int sector)
{

    /* a full row waits for the next block, more can come to the last one */
    if (sector < gathersector || sector > gathersector + gatherblocks || sector >= gathersector + rowlimit / blocksize)
        flushgather();

    if (!failed)
    {

        if (!gatherblocks)
            gathersector = sector;

        buffer_copy(gather + (sector - gathersector) * blocksize, blockbuffer, blocksize);

        if (sector == gathersector + gatherblocks)
            gatherblocks++;

        if (sector >= aheadsector && sector < aheadsector + aheadblocks)
            aheadblocks = 0;

        updatecache(getdisksector(sector, blocksize), blocksize);

        dirty = 1;

    }

}

static void syncsuperblock(void)
{

    buffer_copy(rowbuffer, superblock, SUPERBLOCKSIZE);
    buffer_copy(rowbuffer, &sb, sizeof (struct ext2_superblock));
    ext2_convertsuperblock((struct ext2_superblock *)rowbuffer);

    if (hasmetadatachecksums())
        ext2_write32(rowbuffer + EXT2_SUPERBLOCK_CHECKSUM, ext2_crc32c(0xFFFFFFFF, rowbuffer, EXT2_SUPERBLOCK_CHECKSUM));

    writesync(SUPERBLOCKSIZE, 1, SUPERBLOCKSIZE);

}

static void sync(void)
{

    /* what is in the files goes before what refers to it */
    flushgather();

    while (dirty && !failed)
    {

        struct cacheslot *next = 0;
        unsigned int i;

        /* lowest first, so that what is in use is marked before something refers to it */
        for (i = 0; i < CACHESLOTS; i++)
        {

            if (cache[i].dirty && (!next || cache[i].sector < next->sector))
                next = &cache[i];

        }

        if (next)
        {

            buffer_copy(rowbuffer, next->data, next->count);
            writesync(next->count, next->sector, MESSAGE_SECTORSIZE);

            next->dirty = failed;

        }

        else
        {

            if (dirtysuperblock)
                syncsuperblock();

            dirtysuperblock = failed;
            dirty = failed;

        }

    }

}

static struct cacheslot *findslot(unsigned int first)
{

    unsigned int i;

    for (i = 0; i < CACHESLOTS; i++)
    {

        struct cacheslot *slot = &cache[i];

        if (slot->count == blocksize && slot->sector == first)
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

static void fillslot(struct cacheslot *slot, unsigned int first, unsigned int dirty)
{

    buffer_copy(slot->data, blockbuffer, blocksize);

    slot->sector = first;
    slot->count = blocksize;
    slot->used = ++cacheclock;
    slot->dirty = dirty;

}

static char *readmeta(unsigned int sector)
{

    unsigned int first = getdisksector(sector, blocksize);
    struct cacheslot *slot = findslot(first);

    if (!slot)
    {

        slot = takeslot();

        if (ingather(sector, 1))
            flushgather();

        if (sendblockreadrequest(blocksize, sector, blocksize) != blocksize)
            return blockbuffer;

        fillslot(slot, first, 0);

    }

    return slot->data;

}

static void writemeta(unsigned int sector)
{

    unsigned int first = getdisksector(sector, blocksize);
    struct cacheslot *slot = findslot(first);

    if (!slot)
        slot = takeslot();

    if (!failed)
    {

        fillslot(slot, first, 1);

        dirty = 1;

    }

}

static char *copymeta(unsigned int sector)
{

    buffer_copy(blockbuffer, readmeta(sector), blocksize);

    return blockbuffer;

}

static void readsuperblock(void)
{

    sendblockreadrequest(SUPERBLOCKSIZE, 1, SUPERBLOCKSIZE);
    buffer_copy(superblock, blockbuffer, SUPERBLOCKSIZE);
    buffer_copy(&sb, blockbuffer, sizeof (struct ext2_superblock));
    ext2_convertsuperblock(&sb);

    blocksize = (1024 << sb.blockSize);
    descsize = (sb.requiredFeatures & EXT2_INCOMPAT_64BIT) ? sb.descSize : 32;
    csumseed = (sb.requiredFeatures & EXT2_INCOMPAT_CSUMSEED) ? ext2_read32(blockbuffer + EXT2_SUPERBLOCK_SEED) : ext2_crc32c(0xFFFFFFFF, sb.system, 16);

}

static unsigned int hasgroupchecksums(void)
{

    return sb.unsupportedFeatures & (EXT2_ROCOMPAT_GROUPCSUM | EXT2_ROCOMPAT_METADATACSUM);

}

static unsigned int getnodeseed(unsigned int id, unsigned int generation)
{

    unsigned char number[4];
    unsigned int crc;

    ext2_write32(number, id);

    crc = ext2_crc32c(csumseed, number, 4);

    ext2_write32(number, generation);

    return ext2_crc32c(crc, number, 4);

}

static void writesuperblock(void)
{

    dirtysuperblock = 1;
    dirty = 1;

}

static void readblockgroup(struct ext2_blockgroup *bg, unsigned int index)
{

    unsigned int slots = blocksize / descsize;
    unsigned int sector = sb.superblockIndex + 1 + index / slots;
    unsigned int offset = (index % slots) * descsize;

    buffer_clear(bg, sizeof (struct ext2_blockgroup));
    buffer_copy(bg, readmeta(sector) + offset, descsize);
    ext2_convertblockgroup(bg);

}

static void writeblockgroup(struct ext2_blockgroup *bg, unsigned int index)
{

    unsigned int slots = blocksize / descsize;
    unsigned int sector = sb.superblockIndex + 1 + index / slots;
    unsigned int offset = (index % slots) * descsize;
    char *descriptor = blockbuffer + offset;
    struct ext2_blockgroup raw;

    buffer_copy(&raw, bg, sizeof (struct ext2_blockgroup));
    ext2_convertblockgroup(&raw);
    copymeta(sector);
    buffer_copy(descriptor, &raw, descsize);

    if (hasgroupchecksums())
    {

        unsigned char number[4];
        unsigned int crc;

        ext2_write32(number, index);

        if (hasmetadatachecksums())
        {

            ext2_write16(descriptor + EXT2_GROUP_CHECKSUM, 0);

            crc = ext2_crc32c(ext2_crc32c(csumseed, number, 4), descriptor, descsize);

        }

        else
        {

            crc = ext2_crc16(ext2_crc16(ext2_crc16(0xFFFF, sb.system, 16), number, 4), descriptor, EXT2_GROUP_CHECKSUM);
            crc = ext2_crc16(crc, descriptor + EXT2_GROUP_CHECKSUM + 2, descsize - EXT2_GROUP_CHECKSUM - 2);

        }

        ext2_write16(descriptor + EXT2_GROUP_CHECKSUM, crc);

    }

    writemeta(sector);

}

static void readnode(struct ext2_node *node, unsigned int start, unsigned int index)
{

    unsigned int slots = blocksize / sb.nodeSize;
    unsigned int sector = start + index / slots;
    unsigned int offset = (index % slots) * sb.nodeSize;

    buffer_copy(node, readmeta(sector) + offset, sizeof (struct ext2_node));
    ext2_convertnode(node);

}

static unsigned int getextrasize(void)
{

    unsigned int size = (sb.wantExtraSize) ? sb.wantExtraSize : EXT2_NODE_EXTRADEFAULT;

    if (sb.nodeSize <= EXT2_NODE_BASESIZE || !(sb.unsupportedFeatures & (EXT2_ROCOMPAT_EXTRASIZE | EXT2_ROCOMPAT_METADATACSUM)))
        return 0;

    return (size > sb.nodeSize - EXT2_NODE_BASESIZE) ? sb.nodeSize - EXT2_NODE_BASESIZE : size;

}

static void setnodechecksum(char *raw, unsigned int id)
{

    unsigned int high = sb.nodeSize > EXT2_NODE_BASESIZE && ext2_read16(raw + EXT2_NODE_EXTRASIZE) >= EXT2_NODE_CHECKSUMHIGH + 2 - EXT2_NODE_BASESIZE;
    unsigned int crc;

    ext2_write16(raw + EXT2_NODE_CHECKSUMLOW, 0);

    if (high)
        ext2_write16(raw + EXT2_NODE_CHECKSUMHIGH, 0);

    crc = ext2_crc32c(getnodeseed(id, ext2_read32(raw + EXT2_NODE_GENERATION)), raw, sb.nodeSize);

    ext2_write16(raw + EXT2_NODE_CHECKSUMLOW, crc);

    if (high)
        ext2_write16(raw + EXT2_NODE_CHECKSUMHIGH, crc >> 16);

}

static void writenode(struct ext2_node *node, unsigned int start, unsigned int index, unsigned int id, unsigned int fresh)
{

    unsigned int slots = blocksize / sb.nodeSize;
    unsigned int sector = start + index / slots;
    char *raw = blockbuffer + (index % slots) * sb.nodeSize;

    copymeta(sector);

    if (fresh)
    {

        buffer_clear(raw, sb.nodeSize);

        if (getextrasize())
            ext2_write16(raw + EXT2_NODE_EXTRASIZE, getextrasize());

    }

    buffer_copy(raw, node, sizeof (struct ext2_node));
    ext2_convertnode((struct ext2_node *)raw);

    if (hasmetadatachecksums())
        setnodechecksum(raw, id);

    writemeta(sector);

}

static void simpleread(struct ext2_node *node, unsigned int id)
{

    unsigned int igroup = (id - 1) / sb.nodeCountGroup;
    unsigned int inode = (id - 1) % sb.nodeCountGroup;
    struct ext2_blockgroup bg;

    readblockgroup(&bg, igroup);
    readnode(node, bg.blockTableAddress, inode);

}

static void simplewrite(struct ext2_node *node, unsigned int id, unsigned int fresh)
{

    unsigned int igroup = (id - 1) / sb.nodeCountGroup;
    unsigned int inode = (id - 1) % sb.nodeCountGroup;
    struct ext2_blockgroup bg;

    readblockgroup(&bg, igroup);
    writenode(node, bg.blockTableAddress, inode, id, fresh);

}

static void setblockusagechecksum(struct ext2_blockgroup *bg, unsigned char *bitmap)
{

    if (hasmetadatachecksums())
    {

        unsigned int crc = ext2_crc32c(csumseed, bitmap, sb.blockCountGroup / 8);

        bg->blockUsageChecksum = crc & 0xFFFF;
        bg->blockUsageChecksumHigh = crc >> 16;

    }

}

static void setnodeusagechecksum(struct ext2_blockgroup *bg, unsigned char *bitmap)
{

    if (hasmetadatachecksums())
    {

        unsigned int crc = ext2_crc32c(csumseed, bitmap, sb.nodeCountGroup / 8);

        bg->nodeUsageChecksum = crc & 0xFFFF;
        bg->nodeUsageChecksumHigh = crc >> 16;

    }

}

static unsigned int getgroupcount(void)
{

    return (sb.blockCount - sb.superblockIndex + sb.blockCountGroup - 1) / sb.blockCountGroup;

}

static unsigned int getgroupstart(unsigned int igroup)
{

    return sb.superblockIndex + igroup * sb.blockCountGroup;

}

static unsigned int getgroupsize(unsigned int igroup)
{

    unsigned int left = sb.blockCount - getgroupstart(igroup);

    return (left < sb.blockCountGroup) ? left : sb.blockCountGroup;

}

static unsigned int ispower(unsigned int value, unsigned int base)
{

    while (value % base == 0)
        value /= base;

    return value == 1;

}

static unsigned int hassuperblock(unsigned int igroup)
{

    return !(sb.unsupportedFeatures & EXT2_ROCOMPAT_SPARSESUPER) || igroup < 2 || ispower(igroup, 3) || ispower(igroup, 5) || ispower(igroup, 7);

}

static void markused(unsigned char *bitmap, unsigned int first, unsigned int count)
{

    unsigned int i;

    for (i = first; i < first + count; i++)
        bitmap[i / 8] |= 1 << (i % 8);

}

static void markblocks(unsigned char *bitmap, unsigned int igroup, unsigned int block, unsigned int count)
{

    unsigned int start = getgroupstart(igroup);

    if (block >= start && block - start + count <= getgroupsize(igroup))
        markused(bitmap, block - start, count);

}

static unsigned int countfree(unsigned char *bitmap, unsigned int count)
{

    unsigned int total = 0;
    unsigned int i;

    for (i = 0; i < count; i++)
    {

        if (!(bitmap[i / 8] & (1 << (i % 8))))
            total++;

    }

    return total;

}

static unsigned int openblocks(struct ext2_blockgroup *bg, unsigned int igroup)
{

    if (hasgroupchecksums() && (bg->flags & EXT2_GROUP_BLOCKUNINIT))
    {

        unsigned char *bitmap = (unsigned char *)blockbuffer;
        unsigned int size = getgroupsize(igroup);
        unsigned int descblocks = (getgroupcount() * descsize + blocksize - 1) / blocksize;

        buffer_clear(bitmap, blocksize);

        if (hassuperblock(igroup))
            markblocks(bitmap, igroup, getgroupstart(igroup), 1 + descblocks + sb.reservedDescBlocks);

        markblocks(bitmap, igroup, bg->blockUsageAddress, 1);
        markblocks(bitmap, igroup, bg->nodeUsageAddress, 1);
        markblocks(bitmap, igroup, bg->blockTableAddress, (sb.nodeCountGroup * sb.nodeSize + blocksize - 1) / blocksize);
        markused(bitmap, size, blocksize * 8 - size);

        /* there is something in the group that is not known here */
        if (countfree(bitmap, size) != bg->blockCountUnalloc)
            return 0;

        writemeta(bg->blockUsageAddress);
        setblockusagechecksum(bg, bitmap);

        bg->flags &= ~EXT2_GROUP_BLOCKUNINIT;

    }

    return 1;

}

static unsigned int opennodes(struct ext2_blockgroup *bg, unsigned int igroup)
{

    if (hasgroupchecksums() && (bg->flags & EXT2_GROUP_NODEUNINIT))
    {

        unsigned char *bitmap = (unsigned char *)blockbuffer;

        /* blocks can not be unused in a group with nodes */
        if (bg->nodeCountUnalloc != sb.nodeCountGroup || !openblocks(bg, igroup))
            return 0;

        buffer_clear(bitmap, blocksize);
        markused(bitmap, sb.nodeCountGroup, blocksize * 8 - sb.nodeCountGroup);
        writemeta(bg->nodeUsageAddress);
        setnodeusagechecksum(bg, bitmap);

        bg->nodeCountUnused = sb.nodeCountGroup;
        bg->flags &= ~EXT2_GROUP_NODEUNINIT;

    }

    return 1;

}

static unsigned int markunused(unsigned char *bitmap, unsigned int count)
{

    unsigned int i = 0;

    while (i < count && bitmap[i / 8] == 0xFF)
        i += 8;

    while (i < count && (bitmap[i / 8] & (1 << (i % 8))))
        i++;

    if (i < count)
        bitmap[i / 8] |= 1 << (i % 8);

    return i;

}

static void freegroupblocks(unsigned int igroup, unsigned int first, unsigned int count)
{

    unsigned char *bitmap = (unsigned char *)blockbuffer;
    struct ext2_blockgroup bg;
    unsigned int i;

    readblockgroup(&bg, igroup);
    copymeta(bg.blockUsageAddress);

    for (i = first; i < first + count; i++)
        bitmap[i / 8] &= ~(1 << (i % 8));

    writemeta(bg.blockUsageAddress);
    setblockusagechecksum(&bg, bitmap);

    bg.blockCountUnalloc += count;

    writeblockgroup(&bg, igroup);

    sb.blockCountUnalloc += count;

    writesuperblock();

}

static void freeblocks(unsigned int block, unsigned int count)
{

    while (count)
    {

        unsigned int igroup = (block - sb.superblockIndex) / sb.blockCountGroup;
        unsigned int first = (block - sb.superblockIndex) % sb.blockCountGroup;
        unsigned int length = (count < sb.blockCountGroup - first) ? count : sb.blockCountGroup - first;

        freegroupblocks(igroup, first, length);

        block += length;
        count -= length;

    }

}

static void freereserve(void)
{

    if (reserve.count && !failed)
    {

        freeblocks(reserve.block, reserve.count);

        reserve.count = 0;

    }

}

static void reserveblocks(unsigned int blockgroup)
{

    struct ext2_blockgroup bg;

    readblockgroup(&bg, blockgroup);

    if (bg.blockCountUnalloc && openblocks(&bg, blockgroup))
    {

        unsigned char *bitmap = (unsigned char *)blockbuffer;
        unsigned int i;

        copymeta(bg.blockUsageAddress);

        i = markunused(bitmap, sb.blockCountGroup);

        if (i < sb.blockCountGroup)
        {

            unsigned int max = (bg.blockCountUnalloc < RESERVEBLOCKS) ? bg.blockCountUnalloc : RESERVEBLOCKS;
            unsigned int count;

            for (count = 1; count < max && i + count < sb.blockCountGroup && !(bitmap[(i + count) / 8] & (1 << ((i + count) % 8))); count++)
                bitmap[(i + count) / 8] |= 1 << ((i + count) % 8);

            writemeta(bg.blockUsageAddress);
            setblockusagechecksum(&bg, bitmap);

            bg.blockCountUnalloc -= count;

            writeblockgroup(&bg, blockgroup);

            sb.blockCountUnalloc -= count;

            writesuperblock();

            reserve.block = sb.superblockIndex + blockgroup * sb.blockCountGroup + i;
            reserve.count = count;

        }

    }

}

static unsigned int allocnodegroup(unsigned int igroup)
{

    struct ext2_blockgroup bg;

    readblockgroup(&bg, igroup);

    if (bg.nodeCountUnalloc && opennodes(&bg, igroup))
    {

        unsigned char *bitmap = (unsigned char *)blockbuffer;
        unsigned int i;

        copymeta(bg.nodeUsageAddress);

        i = markunused(bitmap, sb.nodeCountGroup);

        if (i < sb.nodeCountGroup)
        {

            writemeta(bg.nodeUsageAddress);
            setnodeusagechecksum(&bg, bitmap);

            bg.nodeCountUnalloc--;

            if (hasgroupchecksums() && i >= sb.nodeCountGroup - bg.nodeCountUnused)
                bg.nodeCountUnused = sb.nodeCountGroup - i - 1;

            writeblockgroup(&bg, igroup);

            sb.nodeCountUnalloc--;

            writesuperblock();

            return igroup * sb.nodeCountGroup + i + 1;

        }

    }

    return 0;

}

static unsigned int allocblock(unsigned int blockgroup)
{

    unsigned int count = getgroupcount();
    unsigned int i;

    if (reserve.igroup != blockgroup)
        freereserve();

    reserve.igroup = blockgroup;

    for (i = 0; i < count && !reserve.count; i++)
        reserveblocks((blockgroup + i) % count);

    if (reserve.count)
    {

        reserve.count--;

        return reserve.block++;

    }

    return 0;

}

static unsigned int allocnode(unsigned int igroup)
{

    unsigned int count = getgroupcount();
    unsigned int i;

    for (i = 0; i < count; i++)
    {

        unsigned int id = allocnodegroup((igroup + i) % count);

        if (id)
            return id;

    }

    return 0;

}

static void freenode(unsigned int id, unsigned int directory)
{

    unsigned int igroup = (id - 1) / sb.nodeCountGroup;
    unsigned int i = (id - 1) % sb.nodeCountGroup;
    unsigned char *bitmap = (unsigned char *)blockbuffer;
    struct ext2_blockgroup bg;

    readblockgroup(&bg, igroup);
    copymeta(bg.nodeUsageAddress);

    bitmap[i / 8] &= ~(1 << (i % 8));

    writemeta(bg.nodeUsageAddress);
    setnodeusagechecksum(&bg, bitmap);

    bg.nodeCountUnalloc++;

    if (directory)
        bg.directoryCount--;

    writeblockgroup(&bg, igroup);

    sb.nodeCountUnalloc++;

    writesuperblock();

}

static unsigned int getindirect(unsigned int sector, unsigned int index)
{

    if (sector)
    {

        unsigned int *table = (unsigned int *)readmeta(sector);

        return ext2_read32(&table[index]);

    }

    return 0;

}

static void getextentroot(struct ext2_node *node, struct extentroot *root)
{

    unsigned int i;

    for (i = 0; i < 12; i++)
        ext2_write32(root->data + i * 4, node->pointer[i]);

    ext2_write32(root->data + 48, node->singlyIndirectPointer);
    ext2_write32(root->data + 52, node->doublyIndirectPointer);
    ext2_write32(root->data + 56, node->tripplyIndirectPointer);

}

static unsigned int isextentheader(struct ext2_extentheader *header, unsigned int size)
{

    if (ext2_read16(&header->magic) == EXT2_EXTENTMAGIC)
    {

        unsigned int max = ext2_read16(&header->max);

        return ext2_read16(&header->entries) <= max && max <= (size - sizeof (struct ext2_extentheader)) / sizeof (struct ext2_extent) && ext2_read16(&header->depth) <= EXT2_EXTENTMAXDEPTH;

    }

    return 0;

}

static struct extentleaf findextentleaf(struct ext2_extentheader *header, unsigned int index)
{

    unsigned int size = EXTENTROOTSIZE;
    struct extentleaf leaf;
    unsigned int level;

    leaf.header = 0;
    leaf.block = 0;
    leaf.first = 0;

    for (level = 0; isextentheader(header, size) && ext2_read16(&header->depth); level++)
    {

        struct ext2_extentindex *entry = (struct ext2_extentindex *)(header + 1);
        unsigned int entries = ext2_read16(&header->entries);
        unsigned int i;

        if (!entries)
            return leaf;

        for (i = 1; i < entries && ext2_read32(&(entry + 1)->block) <= index; i++)
            entry++;

        if (level == EXT2_EXTENTMAXDEPTH || ext2_read16(&entry->leafHigh))
            return leaf;

        leaf.block = ext2_read32(&entry->leaf);
        leaf.first = ext2_read32(&entry->block);
        header = (struct ext2_extentheader *)readmeta(leaf.block);
        size = blocksize;

    }

    if (isextentheader(header, size))
        leaf.header = header;

    return leaf;

}

static struct run getextentrun(struct ext2_node *node, unsigned int index, unsigned int max)
{

    struct extentroot root;
    struct ext2_extentheader *header;
    struct run run;

    getextentroot(node, &root);

    header = findextentleaf((struct ext2_extentheader *)root.data, index).header;

    run.sector = 0;
    run.blocks = 1;

    if (header && !ext2_read16(&header->depth))
    {

        struct ext2_extent *extent = (struct ext2_extent *)(header + 1);
        unsigned int entries = ext2_read16(&header->entries);
        unsigned int i;

        for (i = 0; i < entries; i++, extent++)
        {

            unsigned int block = ext2_read32(&extent->block);
            unsigned int length = ext2_read16(&extent->length);
            unsigned int initialized = length <= EXT2_EXTENTMAXLENGTH;

            if (!initialized)
                length -= EXT2_EXTENTMAXLENGTH;

            if (index < block)
            {

                run.blocks = block - index;

                break;

            }

            if (index - block < length)
            {

                if (initialized && !ext2_read16(&extent->startHigh))
                    run.sector = ext2_read32(&extent->start) + index - block;

                run.blocks = length - (index - block);

                break;

            }

        }

    }

    if (run.blocks > max)
        run.blocks = max;

    return run;

}

static void setextentroot(struct ext2_node *node, struct extentroot *root)
{

    unsigned int i;

    for (i = 0; i < 12; i++)
        node->pointer[i] = ext2_read32(root->data + i * 4);

    node->singlyIndirectPointer = ext2_read32(root->data + 48);
    node->doublyIndirectPointer = ext2_read32(root->data + 52);
    node->tripplyIndirectPointer = ext2_read32(root->data + 56);

}

static unsigned int getextentlength(struct ext2_extent *extent)
{

    unsigned int length = ext2_read16(&extent->length);

    return (length > EXT2_EXTENTMAXLENGTH) ? length - EXT2_EXTENTMAXLENGTH : length;

}

static unsigned int insertextent(struct ext2_extentheader *header, unsigned int index, unsigned int sector)
{

    struct ext2_extent *first = (struct ext2_extent *)(header + 1);
    struct ext2_extent *extent = first;
    unsigned int entries = ext2_read16(&header->entries);
    unsigned int position = 0;

    while (position < entries && ext2_read32(&extent->block) <= index)
    {

        position++;
        extent++;

    }

    if (position)
    {

        struct ext2_extent *previous = extent - 1;
        unsigned int block = ext2_read32(&previous->block);
        unsigned int length = ext2_read16(&previous->length);

        if (index - block < getextentlength(previous))
            return 0;

        if (length < EXT2_EXTENTMAXLENGTH && block + length == index)
        {

            if (!ext2_read16(&previous->startHigh) && ext2_read32(&previous->start) + length == sector)
            {

                ext2_write16(&previous->length, length + 1);

                return 1;

            }

        }

    }

    if (entries != ext2_read16(&header->max))
    {

        unsigned int i;

        for (i = entries; i > position; i--)
            buffer_copy(first + i, first + i - 1, sizeof (struct ext2_extent));

        ext2_write32(&extent->block, index);
        ext2_write16(&extent->length, 1);
        ext2_write16(&extent->startHigh, 0);
        ext2_write32(&extent->start, sector);
        ext2_write16(&header->entries, entries + 1);

    }

    else
    {

        return 0;

    }

    return 1;

}

static void setextentchecksum(char *block, struct ext2_node *node, unsigned int id)
{

    struct ext2_extentheader *header = (struct ext2_extentheader *)block;
    unsigned int size = sizeof (struct ext2_extentheader) + ext2_read16(&header->max) * sizeof (struct ext2_extent);

    if (hasmetadatachecksums() && size + 4 <= blocksize)
        ext2_write32(block + size, ext2_crc32c(getnodeseed(id, node->generation), block, size));

}

static unsigned int allocextent(struct ext2_node *node, unsigned int index, unsigned int id)
{

    struct extentroot root;
    struct extentleaf leaf;
    char data[EXT2_MAXBLOCKSIZE];
    unsigned int sector;

    getextentroot(node, &root);

    leaf = findextentleaf((struct ext2_extentheader *)root.data, index);

    if (leaf.header && !ext2_read16(&leaf.header->depth) && index >= leaf.first)
    {

        if (leaf.block)
            buffer_copy(data, leaf.header, blocksize);

        sector = allocblock((id - 1) / sb.nodeCountGroup);

        if (sector)
        {

            if (insertextent((leaf.block) ? (struct ext2_extentheader *)data : (struct ext2_extentheader *)root.data, index, sector))
            {

                if (leaf.block)
                {

                    buffer_copy(blockbuffer, data, blocksize);
                    setextentchecksum(blockbuffer, node, id);
                    writemeta(leaf.block);

                }

                else
                {

                    setextentroot(node, &root);

                }

                node->sectorCount += blocksize / 512;

            }

            else
            {

                freeblocks(sector, 1);

                return 0;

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

    return sector;

}

static struct run getrun(struct ext2_node *node, unsigned int offset, unsigned int max)
{

    unsigned int index = offset / blocksize;
    unsigned int direct = index < 12;
    struct run run;

    if (!(node->flags & EXT2_NODE_EXTENTS))
    {

        unsigned int *entries;
        unsigned int available;
        unsigned int first;

        run.sector = 0;
        run.blocks = 1;

        if (direct)
        {

            entries = node->pointer + index;
            available = 12 - index;

        }

        else
        {

            unsigned int slots = blocksize / 4;
            unsigned int table;

            index -= 12;

            if (index < slots)
            {

                table = node->singlyIndirectPointer;

            }

            else if (index - slots < slots * slots)
            {

                index -= slots;
                table = getindirect(node->doublyIndirectPointer, index / slots);

            }

            else
            {

                index -= slots + slots * slots;
                table = getindirect(getindirect(node->tripplyIndirectPointer, index / (slots * slots)), (index / slots) % slots);

            }

            if (!table)
                return run;

            entries = (unsigned int *)readmeta(table) + index % slots;
            available = slots - index % slots;

        }

        if (available > max)
            available = max;

        first = (direct) ? entries[0] : ext2_read32(entries);

        for (run.blocks = 1; run.blocks < available; run.blocks++)
        {

            unsigned int next = (direct) ? entries[run.blocks] : ext2_read32(&entries[run.blocks]);

            if (next != ((first) ? first + run.blocks : 0))
                break;

        }

        run.sector = first;

    }

    else
    {

        return getextentrun(node, index, max);

    }

    return run;

}

static unsigned int getsector(struct ext2_node *node, unsigned int offset)
{

    return getrun(node, offset, 1).sector;

}

static unsigned int alloctable(struct ext2_node *node, unsigned int igroup)
{

    unsigned int block = allocblock(igroup);

    if (block)
    {

        buffer_clear(blockbuffer, blocksize);
        writemeta(block);

        node->sectorCount += blocksize / 512;

    }

    return block;

}

static unsigned int allocentry(struct ext2_node *node, unsigned int table, unsigned int index, unsigned int istable, unsigned int igroup)
{

    unsigned int *entries = (unsigned int *)blockbuffer;

    copymeta(table);

    if (!ext2_read32(&entries[index]))
    {

        unsigned int block;

        if (istable)
        {

            block = alloctable(node, igroup);

        }

        else
        {

            block = allocblock(igroup);

            if (block)
                node->sectorCount += blocksize / 512;

        }

        if (block)
        {

            copymeta(table);

            ext2_write32(&entries[index], block);

            writemeta(table);

        }

        return block;

    }

    return ext2_read32(&entries[index]);

}

static unsigned int allocsector(struct ext2_node *node, unsigned int offset, unsigned int id)
{

    unsigned int igroup = (id - 1) / sb.nodeCountGroup;
    unsigned int index = offset / blocksize;
    unsigned int slots = blocksize / 4;
    unsigned int table;

    if (!(node->flags & EXT2_NODE_EXTENTS))
    {

        if (index >= 12)
        {

            unsigned int depth;

            index -= 12;

            if (index < slots)
            {

                if (!node->singlyIndirectPointer)
                    node->singlyIndirectPointer = alloctable(node, igroup);

                table = node->singlyIndirectPointer;
                depth = 1;

            }

            else if (index - slots < slots * slots)
            {

                if (!node->doublyIndirectPointer)
                    node->doublyIndirectPointer = alloctable(node, igroup);

                index -= slots;
                table = node->doublyIndirectPointer;
                depth = 2;

            }

            else
            {

                if (!node->tripplyIndirectPointer)
                    node->tripplyIndirectPointer = alloctable(node, igroup);

                index -= slots + slots * slots;
                table = node->tripplyIndirectPointer;
                depth = 3;

            }

            for (; table && depth; depth--)
            {

                unsigned int divisor = 1;
                unsigned int i;

                for (i = 1; i < depth; i++)
                    divisor *= slots;

                table = allocentry(node, table, (index / divisor) % slots, depth > 1, igroup);

            }

        }

        else
        {

            unsigned int sector = allocblock(igroup);

            if (sector)
            {

                node->pointer[index] = sector;
                node->sectorCount += blocksize / 512;

            }

            return sector;

        }

    }

    else
    {

        return allocextent(node, index, id);

    }

    return table;

}

static unsigned int getfilesize(struct ext2_node *node)
{

    return (node->sizeHigh) ? 0xFFFFFFFF : node->sizeLow;

}

static unsigned int getrecord(struct ext2_entry *entry, struct record *record, unsigned int offset)
{

    unsigned int id = ext2_read32(&entry->node);
    struct ext2_node node;

    switch (entry->type)
    {

    case 1:
        record_init(record, id, RECORD_TYPE_NORMAL, 0, offset + ext2_read16(&entry->size), entry->length, (char *)(entry + 1));

        break;

    case 2:
        record_init(record, id, RECORD_TYPE_DIRECTORY, 0, offset + ext2_read16(&entry->size), entry->length, (char *)(entry + 1));

        break;

    default:
        return 0;

    }

    simpleread(&node, id);

    record->size = ((node.type & 0xF000) == 0x8000) ? getfilesize(&node) : node.sizeLow;

    return 1;

}

static struct ext2_entry *getentry(struct ext2_node *node, unsigned int offset)
{

    unsigned int sector = getsector(node, offset);

    if (sector)
    {

        struct ext2_entry *entry = (struct ext2_entry *)(readmeta(sector) + offset % blocksize);

        if (ext2_read16(&entry->size))
            return entry;

    }

    return 0;

}

static unsigned int matchentry(struct ext2_node *node, char *name, unsigned int length)
{

    unsigned int offset = 0;

    while (offset < node->sizeLow)
    {

        struct ext2_entry *entry = getentry(node, offset);

        if (!entry)
            break;

        if (ext2_read32(&entry->node) && entry->length == length && buffer_match(entry + 1, name, length))
            return ext2_read32(&entry->node);

        offset += ext2_read16(&entry->size);

    }

    return 0;

}

static void writeentry(struct ext2_entry *entry, unsigned int node, unsigned int size, unsigned int length, unsigned int type, char *name)
{

    ext2_write32(&entry->node, node);
    ext2_write16(&entry->size, size);
    entry->length = length;
    entry->type = type;

    buffer_copy(entry + 1, name, length);

}

static unsigned int entrysize(unsigned int namelength)
{

    return (8 + namelength + 3) & ~3;

}

static unsigned int istail(struct ext2_entry *entry)
{

    return !ext2_read32(&entry->node) && ext2_read16(&entry->size) == EXT2_ENTRY_TAILSIZE && !entry->length && entry->type == EXT2_ENTRY_TAILTYPE;

}

static unsigned int hastail(char *block)
{

    return !hasmetadatachecksums() || istail((struct ext2_entry *)(block + blocksize - EXT2_ENTRY_TAILSIZE));

}

static void setentrychecksum(char *block, struct ext2_node *node, unsigned int id)
{

    if (hasmetadatachecksums())
        ext2_write32(block + blocksize - 4, ext2_crc32c(getnodeseed(id, node->generation), block, blocksize - EXT2_ENTRY_TAILSIZE));

}

static unsigned int spliceentry(struct ext2_node *node, unsigned int parentid, unsigned int id, unsigned int length, unsigned int type, char *name)
{

    unsigned int realsize = entrysize(length);
    unsigned int offset = 0;

    while (offset < node->sizeLow)
    {

        struct ext2_entry *entry = getentry(node, offset);
        unsigned int used;
        unsigned int size;
        unsigned int reserved;

        if (!entry)
            break;

        used = ext2_read32(&entry->node) ? entrysize(entry->length) : 0;
        size = ext2_read16(&entry->size) - used;
        reserved = hasmetadatachecksums() && istail(entry);

        if (size >= realsize && !reserved && hastail((char *)entry - offset % blocksize))
        {

            unsigned int sector = getsector(node, offset);

            entry = (struct ext2_entry *)(copymeta(sector) + offset % blocksize);

            if (used)
                ext2_write16(&entry->size, used);

            writeentry((struct ext2_entry *)((char *)entry + used), id, size, length, type, name);
            setentrychecksum(blockbuffer, node, parentid);
            writemeta(sector);

            return 1;

        }

        offset += ext2_read16(&entry->size);

    }

    return 0;

}

static unsigned int growentry(struct ext2_node *node, unsigned int parentid, unsigned int id, unsigned int length, unsigned int type, char *name)
{

    unsigned int sector = allocsector(node, node->sizeLow, parentid);

    if (sector)
    {

        char *block = blockbuffer;

        buffer_clear(block, EXT2_MAXBLOCKSIZE);

        if (hasmetadatachecksums())
        {

            writeentry((struct ext2_entry *)block, id, blocksize - EXT2_ENTRY_TAILSIZE, length, type, name);
            writeentry((struct ext2_entry *)(block + blocksize - EXT2_ENTRY_TAILSIZE), 0, EXT2_ENTRY_TAILSIZE, 0, EXT2_ENTRY_TAILTYPE, "");
            setentrychecksum(block, node, parentid);

        }

        else
        {

            writeentry((struct ext2_entry *)block, id, blocksize, length, type, name);

        }

        writemeta(sector);

        node->sizeLow += blocksize;

        return 1;

    }

    return 0;

}

static unsigned int addentry(struct ext2_node *node, unsigned int parentid, unsigned int id, unsigned int length, unsigned int type, char *name)
{

    if (spliceentry(node, parentid, id, length, type, name))
        return 1;

    return growentry(node, parentid, id, length, type, name);

}

static unsigned int removeentry(struct ext2_node *parent, unsigned int parentid, unsigned int id)
{

    unsigned int offset;

    for (offset = 0; offset < parent->sizeLow; offset += blocksize)
    {

        unsigned int sector = getsector(parent, offset);
        char *block = blockbuffer;
        unsigned int position = 0;
        unsigned int previous = blocksize;

        if (!sector)
            return 0;

        copymeta(sector);

        while (position < blocksize)
        {

            struct ext2_entry *entry = (struct ext2_entry *)(block + position);

            if (!ext2_read16(&entry->size))
                break;

            if (ext2_read32(&entry->node) == id)
            {

                struct ext2_entry *before = (struct ext2_entry *)(block + previous);

                if (!hastail(block))
                    return 0;

                if (previous == blocksize)
                    ext2_write32(&entry->node, 0);
                else
                    ext2_write16(&before->size, ext2_read16(&before->size) + ext2_read16(&entry->size));

                setentrychecksum(block, parent, parentid);
                writemeta(sector);

                return 1;

            }

            previous = position;
            position += ext2_read16(&entry->size);

        }

    }

    return 0;

}

static unsigned int addtail(char *block)
{

    struct ext2_entry *entry = (struct ext2_entry *)block;
    unsigned int position = 0;
    unsigned int size;
    unsigned int used;

    while ((size = ext2_read16(&entry->size)) && position + size < blocksize)
    {

        position += size;
        entry = (struct ext2_entry *)(block + position);

    }

    used = ext2_read32(&entry->node) ? entrysize(entry->length) : entrysize(0);

    if (position + size == blocksize && size >= used + EXT2_ENTRY_TAILSIZE)
    {

        ext2_write16(&entry->size, size - EXT2_ENTRY_TAILSIZE);
        writeentry((struct ext2_entry *)(block + blocksize - EXT2_ENTRY_TAILSIZE), 0, EXT2_ENTRY_TAILSIZE, 0, EXT2_ENTRY_TAILTYPE, "");

        return 1;

    }

    return 0;

}

static unsigned int removeindex(struct ext2_node *node, unsigned int id)
{

    unsigned int offset;

    /* the index is in blocks that look like entries with a lot of space after them, only the checksum is not where it should be */
    for (offset = 0; offset < node->sizeLow; offset += blocksize)
    {

        unsigned int sector = getsector(node, offset);

        if (!sector)
            return 0;

        if (!hastail(copymeta(sector)))
        {

            if (!addtail(blockbuffer))
                return 0;

            setentrychecksum(blockbuffer, node, id);
            writemeta(sector);

        }

    }

    node->flags &= ~EXT2_NODE_INDEX;

    simplewrite(node, id, 0);

    return 1;

}

static unsigned int isempty(struct ext2_node *node)
{

    unsigned int offset = 0;

    while (offset < node->sizeLow)
    {

        struct ext2_entry *entry = getentry(node, offset);
        char *name;

        if (!entry)
            return 0;

        name = (char *)(entry + 1);

        if (ext2_read32(&entry->node))
        {

            unsigned int isdot = entry->length == 1 && name[0] == '.';
            unsigned int isdotdot = entry->length == 2 && name[0] == '.' && name[1] == '.';

            if (!isdot && !isdotdot)
                return 0;

        }

        offset += ext2_read16(&entry->size);

    }

    return 1;

}

static unsigned int readdirectory(struct ext2_node *node, unsigned int roffset, unsigned int rcount, unsigned int capacity, void *data)
{

    struct record *records = data;
    unsigned int count = 0;
    unsigned int i = 0;

    while (roffset < node->sizeLow && (i + 1) * sizeof (struct record) <= capacity)
    {

        struct ext2_entry *entry = getentry(node, roffset);
        unsigned int next;

        if (!entry)
            break;

        next = roffset + ext2_read16(&entry->size);

        if (ext2_read32(&entry->node) && getrecord(entry, &records[i], roffset))
        {

            i++;
            count += sizeof (struct record);

        }

        roffset = next;

    }

    return count;

}

static unsigned int writedirectory(struct ext2_node *node, unsigned int roffset, unsigned int rcount, unsigned int rid, void *data)
{

    return 0;

}

static struct span getspan(struct ext2_node *node, unsigned int roffset, unsigned int rcount, unsigned int capacity)
{

    unsigned int remaining = getfilesize(node) - roffset;
    unsigned int blockoffset = roffset % blocksize;
    struct span span;
    struct run run;

    span.count = capacity;

    if (span.count > rcount)
        span.count = rcount;

    if (span.count > remaining)
        span.count = remaining;

    if (span.count > PAGE_SIZE - blockoffset)
        span.count = PAGE_SIZE - blockoffset;

    run = getrun(node, roffset, (blockoffset + span.count + blocksize - 1) / blocksize);
    span.sector = run.sector;
    span.blocks = run.blocks;

    if (span.count > span.blocks * blocksize - blockoffset)
        span.count = span.blocks * blocksize - blockoffset;

    return span;

}

static char *readahead(struct ext2_node *node, unsigned int roffset, struct span *span)
{

    if (span->sector < aheadsector || span->sector + span->blocks > aheadsector + aheadblocks)
    {

        unsigned int blocks = (getfilesize(node) - roffset + roffset % blocksize + blocksize - 1) / blocksize;
        struct run run;

        if (blocks > rowlimit / blocksize)
            blocks = rowlimit / blocksize;

        run = getrun(node, roffset, blocks);

        if (ingather(run.sector, run.blocks))
            flushgather();

        sendblockrequest(MESSAGE_TYPE_BLOCKREADREQUEST, MESSAGE_TYPE_BLOCKREADRESPONSE, rowbuffer, run.blocks * blocksize, run.sector, blocksize);
        buffer_copy(ahead, rowbuffer, run.blocks * blocksize);

        aheadsector = run.sector;
        aheadblocks = (failed) ? 0 : run.blocks;

    }

    return ahead + (span->sector - aheadsector) * blocksize + roffset % blocksize;

}

static unsigned int readfile(struct ext2_node *node, unsigned int roffset, unsigned int rcount, unsigned int capacity, void *data)
{

    if (roffset < getfilesize(node))
    {

        struct span span = getspan(node, roffset, rcount, capacity);

        if (!span.sector)
        {

            buffer_clear(data, span.count);

            return span.count;

        }

        else
        {

            return buffer_write(data, capacity, readahead(node, roffset, &span), span.count, 0);

        }

    }

    return 0;

}

static void cleartail(struct ext2_node *node, unsigned int roffset)
{

    unsigned int blockoffset = node->sizeLow % blocksize;
    unsigned int sector = getsector(node, node->sizeLow);
    unsigned int count = blocksize - blockoffset;

    if (blockoffset && sector)
    {

        if (count > roffset - node->sizeLow)
            count = roffset - node->sizeLow;

        readblock(sector);
        buffer_clear(blockbuffer + blockoffset, count);
        writeblock(sector);

    }

}

static unsigned int writefile(struct ext2_node *node, unsigned int roffset, unsigned int rcount, unsigned int rid, void *data)
{

    unsigned int total = 0;

    if (!node->sizeHigh)
    {

        unsigned int changed = 0;

        if (roffset > node->sizeLow)
            cleartail(node, roffset);

        while (total < rcount)
        {

            unsigned int offset = roffset + total;
            unsigned int blockoffset = offset % blocksize;
            unsigned int sector = getsector(node, offset);
            unsigned int count = rcount - total;

            if (count > blocksize - blockoffset)
                count = blocksize - blockoffset;

            if (sector)
            {

                if (count < blocksize)
                    readblock(sector);

            }

            else
            {

                sector = allocsector(node, offset, rid);
                changed = 1;

                if (!sector)
                    break;

                buffer_clear(blockbuffer, blocksize);

            }

            buffer_copy(blockbuffer + blockoffset, (char *)data + total, count);
            writeblock(sector);

            total += count;

        }

        if (roffset + total > node->sizeLow)
        {

            node->sizeLow = roffset + total;
            changed = 1;

        }

        if (changed)
            simplewrite(node, rid, 0);

    }

    else
    {

        return 0;

    }

    return total;

}

static unsigned int stat(unsigned int id, struct record *record)
{

    if (id)
    {

        struct ext2_node node;

        simpleread(&node, id);
        record_init(record, id, ((node.type & 0xF000) == 0x4000) ? RECORD_TYPE_DIRECTORY : RECORD_TYPE_NORMAL, ((node.type & 0xF000) == 0x8000) ? getfilesize(&node) : node.sizeLow, 0, 0, "");

        return sizeof (struct record);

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

            struct ext2_node node;

            simpleread(&node, id);

            switch (node.type & 0xF000)
            {

            case 0x4000:
                id = matchentry(&node, path + offset, count);

                break;

            default:
                id = 0;

                break;

            }

            if (!id)
                return 0;

        }

        offset += count + 1;

    }

    return id;

}

static void adddirectorycount(unsigned int id)
{

    unsigned int igroup = (id - 1) / sb.nodeCountGroup;
    struct ext2_blockgroup bg;

    readblockgroup(&bg, igroup);

    bg.directoryCount++;

    writeblockgroup(&bg, igroup);

}

static void dropnode(struct ext2_node *node, unsigned int id)
{

    if (node->pointer[0])
        freeblocks(node->pointer[0], 1);

    buffer_clear(node, sizeof (struct ext2_node));
    simplewrite(node, id, 0);
    freenode(id, 0);

}

static unsigned int createnode(unsigned int parentid, unsigned int type, char *name, unsigned int length)
{

    unsigned int directory = type == RECORD_TYPE_DIRECTORY;
    struct ext2_node parent;
    unsigned int id;

    simpleread(&parent, parentid);

    if ((parent.type & 0xF000) == 0x4000 && (type == RECORD_TYPE_NORMAL || directory))
    {

        struct ext2_node node;

        id = matchentry(&parent, name, length);

        if (!id)
        {

            if (!(parent.flags & EXT2_NODE_INDEX) || removeindex(&parent, parentid))
            {

                id = allocnode((parentid - 1) / sb.nodeCountGroup);

                if (id)
                {

                    buffer_clear(&node, sizeof (struct ext2_node));

                    node.type = (directory) ? 0x41ED : 0x81A4;
                    node.hardCount = (directory) ? 2 : 1;

                    simplewrite(&node, id, 1);

                    if (directory)
                    {

                        if (!addentry(&node, id, id, 1, 2, ".") || !addentry(&node, id, parentid, 2, 2, ".."))
                        {

                            dropnode(&node, id);

                            return 0;

                        }

                        simplewrite(&node, id, 0);

                    }

                    if (addentry(&parent, parentid, id, length, (directory) ? 2 : 1, name))
                    {

                        if (directory)
                        {

                            parent.hardCount++;

                            adddirectorycount(id);

                        }

                        simplewrite(&parent, parentid, 0);

                    }

                    else
                    {

                        dropnode(&node, id);

                        return 0;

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

        }

        else
        {

            simpleread(&node, id);

            return ((node.type & 0xF000) == ((directory) ? 0x4000 : 0x8000)) ? id : 0;

        }

    }

    else
    {

        return 0;

    }

    return id;

}

static void delaysync(void)
{

    if ((dirty || reserve.count) && !armed)
    {

        struct message_timerrequest request;

        request.id = 0;
        request.ms = SYNCDELAY;
        request.repeat = 0;
        armed = timer && channel_send(timer, MESSAGE_TYPE_TIMERREQUEST, sizeof (struct message_timerrequest), &request);

        if (!armed)
        {

            freereserve();
            sync();

        }

    }

}

static void recover(void)
{

    if (failed)
    {

        unsigned int i;

        failed = 0;

        freereserve();
        sync();

        for (i = 0; i < CACHESLOTS; i++)
        {

            cache[i].count = 0;
            cache[i].dirty = 0;

        }

        aheadblocks = 0;
        gatherblocks = 0;
        reserve.count = 0;
        dirtysuperblock = 0;
        dirty = 0;
        failed = 0;

        if (sendblockreadrequest(1024, 1, 1024) == 1024)
            readsuperblock();

    }

}

static void oncreaterequest(struct message *message)
{

    struct message_createrequest *request = message_validate(message);
    struct message_createresponse response;

    recover();

    response.id = (request && mode == EXT2_MOUNT_WRITE) ? createnode(request->parent, request->type, (char *)(request + 1), request->count) : 0;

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

        struct ext2_node node;
        unsigned int count = 0;

        recover();
        simpleread(&node, request->id);

        switch (node.type & 0xF000)
        {

        case 0x4000:
            count = readdirectory(&node, request->offset, request->count, PAGE_SIZE, data);

            break;

        case 0x8000:
            count = readfile(&node, request->offset, request->count, PAGE_SIZE, data);

            break;

        }

        if (failed)
            count = 0;

        channel_give(message->source, MESSAGE_TYPE_DATA, count, data);

    }

}

static void freeindirect(unsigned int block, unsigned int depth)
{

    unsigned int table[EXT2_MAXBLOCKSIZE / 4];
    unsigned int count;
    unsigned int i;

    buffer_copy(table, readmeta(block), blocksize);

    for (i = 0; i < blocksize / 4; i += count)
    {

        unsigned int entry = ext2_read32(&table[i]);

        count = 1;

        if (!entry)
            continue;

        if (depth > 1)
        {

            freeindirect(entry, depth - 1);

        }

        else
        {

            while (i + count < blocksize / 4 && ext2_read32(&table[i + count]) == entry + count)
                count++;

            freeblocks(entry, count);

        }

    }

    freeblocks(block, 1);

}

static void freeextents(struct ext2_extentheader *header, unsigned int size, unsigned int level)
{

    unsigned int entries = ext2_read16(&header->entries);

    if (isextentheader(header, size) && level <= EXT2_EXTENTMAXDEPTH)
    {

        unsigned int i;

        if (ext2_read16(&header->depth))
        {

            struct ext2_extentindex *entry = (struct ext2_extentindex *)(header + 1);

            for (i = 0; i < entries; i++, entry++)
            {

                unsigned int leaf = ext2_read32(&entry->leaf);
                char data[EXT2_MAXBLOCKSIZE];

                if (ext2_read16(&entry->leafHigh))
                    continue;

                buffer_copy(data, readmeta(leaf), blocksize);
                freeextents((struct ext2_extentheader *)data, blocksize, level + 1);
                freeblocks(leaf, 1);

            }

        }

        else
        {

            struct ext2_extent *extent = (struct ext2_extent *)(header + 1);

            for (i = 0; i < entries; i++, extent++)
            {

                unsigned int start = ext2_read32(&extent->start);
                unsigned int length = getextentlength(extent);

                if (ext2_read16(&extent->startHigh))
                    continue;

                freeblocks(start, length);

            }

        }

    }

}

static void freeattributes(unsigned int block)
{

    char *data = readmeta(block);
    unsigned int refcount = ext2_read32(data + EXT2_ATTRIBUTE_REFCOUNT);

    if (ext2_read32(data) == EXT2_ATTRIBUTEMAGIC)
    {

        if (refcount > 1)
        {

            buffer_copy(blockbuffer, data, blocksize);
            ext2_write32(blockbuffer + EXT2_ATTRIBUTE_REFCOUNT, refcount - 1);

            if (hasmetadatachecksums())
            {

                unsigned char number[8];

                ext2_write32(number, block);
                ext2_write32(number + 4, 0);
                ext2_write32(blockbuffer + EXT2_ATTRIBUTE_CHECKSUM, 0);
                ext2_write32(blockbuffer + EXT2_ATTRIBUTE_CHECKSUM, ext2_crc32c(ext2_crc32c(csumseed, number, 8), blockbuffer, blocksize));

            }

            writemeta(block);

        }

        else
        {

            freeblocks(block, 1);

        }

    }

}

static unsigned int removenode(unsigned int parentid, unsigned int id)
{

    if (id != 2 && id != parentid)
    {

        struct ext2_node parent;
        struct ext2_node node;

        simpleread(&parent, parentid);
        simpleread(&node, id);

        if ((parent.type & 0xF000) == 0x4000)
        {

            unsigned int directory;

            switch (node.type & 0xF000)
            {

            case 0x4000:
                if (!isempty(&node))
                    return 0;

                directory = 1;

                break;

            case 0x8000:
                directory = 0;

                break;

            default:
                return 0;

            }

            if (removeentry(&parent, parentid, id))
            {

                unsigned int i;

                if (directory)
                {

                    parent.hardCount--;

                    simplewrite(&parent, parentid, 0);

                }

                else if (node.hardCount > 1)
                {

                    node.hardCount--;

                    simplewrite(&node, id, 0);

                    return 1;

                }

                if (node.flags & EXT2_NODE_EXTENTS)
                {

                    struct extentroot root;

                    getextentroot(&node, &root);
                    freeextents((struct ext2_extentheader *)root.data, EXTENTROOTSIZE, 0);

                }

                else
                {

                    for (i = 0; i < 12; i++)
                    {

                        if (node.pointer[i])
                            freeblocks(node.pointer[i], 1);

                    }

                    if (node.singlyIndirectPointer)
                        freeindirect(node.singlyIndirectPointer, 1);

                    if (node.doublyIndirectPointer)
                        freeindirect(node.doublyIndirectPointer, 2);

                    if (node.tripplyIndirectPointer)
                        freeindirect(node.tripplyIndirectPointer, 3);

                }

                if (node.extendedAttributes)
                    freeattributes(node.extendedAttributes);

                buffer_clear(&node, sizeof (struct ext2_node));
                simplewrite(&node, id, 0);
                freenode(id, directory);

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

    }

    else
    {

        return 0;

    }

    return 1;

}

static void onremoverequest(struct message *message)
{

    struct message_removerequest *request = message_validate(message);
    struct message_removeresponse response;

    recover();

    response.status = (request && mode == EXT2_MOUNT_WRITE) ? removenode(request->parent, request->id) : 0;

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

    response.id = (request) ? walk((request->parent) ? request->parent : 2, (char *)(request + 1), request->length) : 0;

    if (failed)
        response.id = 0;

    channel_send(message->source, MESSAGE_TYPE_WALKRESPONSE, sizeof (struct message_walkresponse), &response);

}

static void onwriterequest(struct message *message)
{

    struct message_writerequest *request = message_validate(message);
    void *data = (request) ? page_address(request->page) : 0;
    struct message_writeresponse response;

    response.count = 0;

    if (data && mode == EXT2_MOUNT_WRITE)
    {

        struct ext2_node node;
        unsigned int count = (request->count < PAGE_SIZE) ? request->count : PAGE_SIZE;

        recover();
        simpleread(&node, request->id);

        switch (node.type & 0xF000)
        {

        case 0x4000:
            response.count = writedirectory(&node, request->offset, count, request->id, data);

            break;

        case 0x8000:
            response.count = writefile(&node, request->offset, count, request->id, data);

            break;

        }

    }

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
    freereserve();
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
    timer = channel_lookup(config_getstring("timer-service"));
    partsector = config_getdecimal("partsector");

    if (block)
    {

        channel_send(block, MESSAGE_TYPE_LINK, 0, 0);

        if (channel_request(block, MESSAGE_TYPE_INFO, 0, 0, MESSAGE_TYPE_BLOCKINFO, sizeof (struct message_blockinfo), &blockinfo))
        {

            if (rowlimit > blockinfo.limit)
                rowlimit = blockinfo.limit;

            readsuperblock();

            mode = ext2_validate((struct ext2_superblock *)blockbuffer);

            if (mode)
            {

                if (sb.blockCount <= (0xFFFFFFFF - partsector) / (blocksize / MESSAGE_SECTORSIZE) && (!(sb.requiredFeatures & EXT2_INCOMPAT_64BIT) || !sb.blockCountHigh))
                {

                    if (channel_announce(config_getstring("service")))
                    {

                        channel_hold();
                        freereserve();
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

