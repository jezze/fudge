#include "ext2.h"

#define CRC32CTABLE                     16

static unsigned int crc32ctable[CRC32CTABLE] = {
    0x00000000, 0x105EC76F, 0x20BD8EDE, 0x30E349B1,
    0x417B1DBC, 0x5125DAD3, 0x61C69362, 0x7198540D,
    0x82F63B78, 0x92A8FC17, 0xA24BB5A6, 0xB21572C9,
    0xC38D26C4, 0xD3D3E1AB, 0xE330A81A, 0xF36E6F75
};

unsigned int ext2_read16(void *data)
{

    unsigned char *bytes = data;

    return (bytes[1] << 8) | bytes[0];

}

unsigned int ext2_read32(void *data)
{

    unsigned char *bytes = data;

    return ((unsigned int)bytes[3] << 24) | (bytes[2] << 16) | (bytes[1] << 8) | bytes[0];

}

void ext2_write16(void *data, unsigned int value)
{

    unsigned char *bytes = data;

    bytes[0] = value;
    bytes[1] = value >> 8;

}

void ext2_write32(void *data, unsigned int value)
{

    unsigned char *bytes = data;

    bytes[0] = value;
    bytes[1] = value >> 8;
    bytes[2] = value >> 16;
    bytes[3] = value >> 24;

}

void ext2_convertsuperblock(struct ext2_superblock *superblock)
{

    superblock->nodeCount = ext2_read32(&superblock->nodeCount);
    superblock->blockCount = ext2_read32(&superblock->blockCount);
    superblock->blockCountSuper = ext2_read32(&superblock->blockCountSuper);
    superblock->blockCountUnalloc = ext2_read32(&superblock->blockCountUnalloc);
    superblock->nodeCountUnalloc = ext2_read32(&superblock->nodeCountUnalloc);
    superblock->superblockIndex = ext2_read32(&superblock->superblockIndex);
    superblock->blockSize = ext2_read32(&superblock->blockSize);
    superblock->fragmentSize = ext2_read32(&superblock->fragmentSize);
    superblock->blockCountGroup = ext2_read32(&superblock->blockCountGroup);
    superblock->fragmentCountGroup = ext2_read32(&superblock->fragmentCountGroup);
    superblock->nodeCountGroup = ext2_read32(&superblock->nodeCountGroup);
    superblock->lastMountTime = ext2_read32(&superblock->lastMountTime);
    superblock->lastWriteTime = ext2_read32(&superblock->lastWriteTime);
    superblock->currentCheckCount = ext2_read16(&superblock->currentCheckCount);
    superblock->maxCheckCount = ext2_read16(&superblock->maxCheckCount);
    superblock->signature = ext2_read16(&superblock->signature);
    superblock->state = ext2_read16(&superblock->state);
    superblock->error = ext2_read16(&superblock->error);
    superblock->minorVersion = ext2_read16(&superblock->minorVersion);
    superblock->lastCheckTime = ext2_read32(&superblock->lastCheckTime);
    superblock->forcedIntervalTime = ext2_read32(&superblock->forcedIntervalTime);
    superblock->osId = ext2_read32(&superblock->osId);
    superblock->majorVersion = ext2_read32(&superblock->majorVersion);
    superblock->userId = ext2_read16(&superblock->userId);
    superblock->groupId = ext2_read16(&superblock->groupId);
    superblock->firstUnreservedNode = ext2_read32(&superblock->firstUnreservedNode);
    superblock->nodeSize = ext2_read16(&superblock->nodeSize);
    superblock->superblockGroup = ext2_read16(&superblock->superblockGroup);
    superblock->optionalAttributes = ext2_read32(&superblock->optionalAttributes);
    superblock->requiredFeatures = ext2_read32(&superblock->requiredFeatures);
    superblock->unsupportedFeatures = ext2_read32(&superblock->unsupportedFeatures);
    superblock->algorithm = ext2_read32(&superblock->algorithm);
    superblock->reservedDescBlocks = ext2_read16(&superblock->reservedDescBlocks);
    superblock->journalNode = ext2_read32(&superblock->journalNode);
    superblock->journalDevice = ext2_read32(&superblock->journalDevice);
    superblock->firstOrphan = ext2_read32(&superblock->firstOrphan);
    superblock->descSize = ext2_read16(&superblock->descSize);
    superblock->mountOptions = ext2_read32(&superblock->mountOptions);
    superblock->firstMetaGroup = ext2_read32(&superblock->firstMetaGroup);
    superblock->creationTime = ext2_read32(&superblock->creationTime);
    superblock->blockCountHigh = ext2_read32(&superblock->blockCountHigh);
    superblock->blockCountSuperHigh = ext2_read32(&superblock->blockCountSuperHigh);
    superblock->blockCountUnallocHigh = ext2_read32(&superblock->blockCountUnallocHigh);
    superblock->minExtraSize = ext2_read16(&superblock->minExtraSize);
    superblock->wantExtraSize = ext2_read16(&superblock->wantExtraSize);
    superblock->flags = ext2_read32(&superblock->flags);
    superblock->raidStride = ext2_read16(&superblock->raidStride);
    superblock->mmpInterval = ext2_read16(&superblock->mmpInterval);
    superblock->raidWidth = ext2_read32(&superblock->raidWidth);

}

void ext2_convertblockgroup(struct ext2_blockgroup *blockgroup)
{

    blockgroup->blockUsageAddress = ext2_read32(&blockgroup->blockUsageAddress);
    blockgroup->nodeUsageAddress = ext2_read32(&blockgroup->nodeUsageAddress);
    blockgroup->blockTableAddress = ext2_read32(&blockgroup->blockTableAddress);
    blockgroup->blockCountUnalloc = ext2_read16(&blockgroup->blockCountUnalloc);
    blockgroup->nodeCountUnalloc = ext2_read16(&blockgroup->nodeCountUnalloc);
    blockgroup->directoryCount = ext2_read16(&blockgroup->directoryCount);
    blockgroup->flags = ext2_read16(&blockgroup->flags);
    blockgroup->excludeAddress = ext2_read32(&blockgroup->excludeAddress);
    blockgroup->blockUsageChecksum = ext2_read16(&blockgroup->blockUsageChecksum);
    blockgroup->nodeUsageChecksum = ext2_read16(&blockgroup->nodeUsageChecksum);
    blockgroup->nodeCountUnused = ext2_read16(&blockgroup->nodeCountUnused);
    blockgroup->checksum = ext2_read16(&blockgroup->checksum);
    blockgroup->blockUsageAddressHigh = ext2_read32(&blockgroup->blockUsageAddressHigh);
    blockgroup->nodeUsageAddressHigh = ext2_read32(&blockgroup->nodeUsageAddressHigh);
    blockgroup->blockTableAddressHigh = ext2_read32(&blockgroup->blockTableAddressHigh);
    blockgroup->blockCountUnallocHigh = ext2_read16(&blockgroup->blockCountUnallocHigh);
    blockgroup->nodeCountUnallocHigh = ext2_read16(&blockgroup->nodeCountUnallocHigh);
    blockgroup->directoryCountHigh = ext2_read16(&blockgroup->directoryCountHigh);
    blockgroup->nodeCountUnusedHigh = ext2_read16(&blockgroup->nodeCountUnusedHigh);
    blockgroup->excludeAddressHigh = ext2_read32(&blockgroup->excludeAddressHigh);
    blockgroup->blockUsageChecksumHigh = ext2_read16(&blockgroup->blockUsageChecksumHigh);
    blockgroup->nodeUsageChecksumHigh = ext2_read16(&blockgroup->nodeUsageChecksumHigh);
    blockgroup->reserved = ext2_read32(&blockgroup->reserved);

}

void ext2_convertnode(struct ext2_node *node)
{

    unsigned int i;

    node->type = ext2_read16(&node->type);
    node->userId = ext2_read16(&node->userId);
    node->sizeLow = ext2_read32(&node->sizeLow);
    node->lastAccessTime = ext2_read32(&node->lastAccessTime);
    node->creationTime = ext2_read32(&node->creationTime);
    node->lastModificationTime = ext2_read32(&node->lastModificationTime);
    node->deletionTime = ext2_read32(&node->deletionTime);
    node->groupId = ext2_read16(&node->groupId);
    node->hardCount = ext2_read16(&node->hardCount);
    node->sectorCount = ext2_read32(&node->sectorCount);
    node->flags = ext2_read32(&node->flags);
    node->osSpecific = ext2_read32(&node->osSpecific);

    for (i = 0; i < 12; i++)
        node->pointer[i] = ext2_read32(&node->pointer[i]);

    node->singlyIndirectPointer = ext2_read32(&node->singlyIndirectPointer);
    node->doublyIndirectPointer = ext2_read32(&node->doublyIndirectPointer);
    node->tripplyIndirectPointer = ext2_read32(&node->tripplyIndirectPointer);
    node->generation = ext2_read32(&node->generation);
    node->extendedAttributes = ext2_read32(&node->extendedAttributes);
    node->sizeHigh = ext2_read32(&node->sizeHigh);
    node->fragmentBlockAddress = ext2_read32(&node->fragmentBlockAddress);

}

unsigned int ext2_crc16(unsigned int crc, void *data, unsigned int count)
{

    unsigned char *bytes = data;
    unsigned int i;

    for (i = 0; i < count; i++)
    {

        unsigned int bit;

        crc ^= bytes[i];

        for (bit = 0; bit < 8; bit++)
            crc = (crc >> 1) ^ ((crc & 1) ? 0xA001 : 0);

    }

    return crc;

}

unsigned int ext2_crc32c(unsigned int crc, void *data, unsigned int count)
{

    unsigned char *bytes = data;
    unsigned int i;

    for (i = 0; i < count; i++)
    {

        crc ^= bytes[i];
        crc = (crc >> 4) ^ crc32ctable[crc & 0x0F];
        crc = (crc >> 4) ^ crc32ctable[crc & 0x0F];

    }

    return crc;

}

unsigned int ext2_validate(struct ext2_superblock *superblock)
{

    unsigned int incompat = ext2_read32(&superblock->requiredFeatures);
    unsigned int rocompat = ext2_read32(&superblock->unsupportedFeatures);
    unsigned int descsize = ext2_read16(&superblock->descSize);

    if (ext2_read16(&superblock->signature) != 0xEF53)
        return 0;

    if (ext2_read32(&superblock->blockSize) > 2)
        return 0;

    if (!(incompat & EXT2_INCOMPAT_FILETYPE))
        return 0;

    if (incompat & ~(EXT2_INCOMPAT_FILETYPE | EXT2_INCOMPAT_RECOVER | EXT2_INCOMPAT_EXTENTS | EXT2_INCOMPAT_64BIT | EXT2_INCOMPAT_FLEXBG | EXT2_INCOMPAT_EAINODE | EXT2_INCOMPAT_CSUMSEED | EXT2_INCOMPAT_LARGEDIR))
        return 0;

    if ((incompat & EXT2_INCOMPAT_64BIT) && descsize != 32 && descsize != 64)
        return 0;

    if (incompat & ~(EXT2_INCOMPAT_FILETYPE | EXT2_INCOMPAT_EXTENTS | EXT2_INCOMPAT_64BIT | EXT2_INCOMPAT_FLEXBG | EXT2_INCOMPAT_CSUMSEED))
        return EXT2_MOUNT_READ;

    if (rocompat & ~(EXT2_ROCOMPAT_SPARSESUPER | EXT2_ROCOMPAT_LARGEFILE | EXT2_ROCOMPAT_HUGEFILE | EXT2_ROCOMPAT_GROUPCSUM | EXT2_ROCOMPAT_DIRNLINK | EXT2_ROCOMPAT_EXTRASIZE | EXT2_ROCOMPAT_METADATACSUM))
        return EXT2_MOUNT_READ;

    if ((rocompat & EXT2_ROCOMPAT_METADATACSUM) && superblock->checksumType != EXT2_CHECKSUMTYPE_CRC32C)
        return EXT2_MOUNT_READ;

    return EXT2_MOUNT_WRITE;

}

