#define EXT2_MAXBLOCKSIZE               4096
#define EXT2_INCOMPAT_FILETYPE          0x0002
#define EXT2_INCOMPAT_RECOVER           0x0004
#define EXT2_INCOMPAT_EXTENTS           0x0040
#define EXT2_INCOMPAT_64BIT             0x0080
#define EXT2_INCOMPAT_FLEXBG            0x0200
#define EXT2_INCOMPAT_EAINODE           0x0400
#define EXT2_INCOMPAT_CSUMSEED          0x2000
#define EXT2_INCOMPAT_LARGEDIR          0x4000
#define EXT2_ROCOMPAT_SPARSESUPER       0x0001
#define EXT2_ROCOMPAT_LARGEFILE         0x0002
#define EXT2_ROCOMPAT_HUGEFILE          0x0008
#define EXT2_ROCOMPAT_GROUPCSUM         0x0010
#define EXT2_ROCOMPAT_DIRNLINK          0x0020
#define EXT2_ROCOMPAT_EXTRASIZE         0x0040
#define EXT2_ROCOMPAT_METADATACSUM      0x0400
#define EXT2_CHECKSUMTYPE_CRC32C        1
#define EXT2_SUPERBLOCK_SEED            0x0270
#define EXT2_SUPERBLOCK_CHECKSUM        0x03FC
#define EXT2_GROUP_NODEUNINIT           0x0001
#define EXT2_GROUP_BLOCKUNINIT          0x0002
#define EXT2_GROUP_CHECKSUM             0x001E
#define EXT2_NODE_GENERATION            0x0064
#define EXT2_NODE_CHECKSUMLOW           0x007C
#define EXT2_NODE_EXTRASIZE             0x0080
#define EXT2_NODE_CHECKSUMHIGH          0x0082
#define EXT2_NODE_BASESIZE              128
#define EXT2_NODE_EXTRADEFAULT          32
#define EXT2_ENTRY_TAILSIZE             12
#define EXT2_ENTRY_TAILTYPE             0xDE
#define EXT2_NODE_INDEX                 0x1000
#define EXT2_NODE_EXTENTS               0x80000
#define EXT2_EXTENTMAGIC                0xF30A
#define EXT2_EXTENTMAXDEPTH             5
#define EXT2_EXTENTMAXLENGTH            32768
#define EXT2_ATTRIBUTEMAGIC             0xEA020000
#define EXT2_ATTRIBUTE_REFCOUNT         0x0004
#define EXT2_ATTRIBUTE_CHECKSUM         0x0010
#define EXT2_MOUNT_READ                 1
#define EXT2_MOUNT_WRITE                2

struct ext2_superblock
{

    unsigned int nodeCount;
    unsigned int blockCount;
    unsigned int blockCountSuper;
    unsigned int blockCountUnalloc;
    unsigned int nodeCountUnalloc;
    unsigned int superblockIndex;
    unsigned int blockSize;
    unsigned int fragmentSize;
    unsigned int blockCountGroup;
    unsigned int fragmentCountGroup;
    unsigned int nodeCountGroup;
    unsigned int lastMountTime;
    unsigned int lastWriteTime;
    unsigned short currentCheckCount;
    unsigned short maxCheckCount;
    unsigned short signature;
    unsigned short state;
    unsigned short error;
    unsigned short minorVersion;
    unsigned int lastCheckTime;
    unsigned int forcedIntervalTime;
    unsigned int osId;
    unsigned int majorVersion;
    unsigned short userId;
    unsigned short groupId;
    unsigned int firstUnreservedNode;
    unsigned short nodeSize;
    unsigned short superblockGroup;
    unsigned int optionalAttributes;
    unsigned int requiredFeatures;
    unsigned int unsupportedFeatures;
    unsigned char system[16];
    unsigned char volume[16];
    unsigned char lastmount[64];
    unsigned int algorithm;
    unsigned char filePreallocBlocks;
    unsigned char directoryPreallocBlocks;
    unsigned short reservedDescBlocks;
    unsigned char journal[16];
    unsigned int journalNode;
    unsigned int journalDevice;
    unsigned int firstOrphan;
    unsigned char hashSeed[16];
    unsigned char hashVersion;
    unsigned char journalBackup;
    unsigned short descSize;
    unsigned int mountOptions;
    unsigned int firstMetaGroup;
    unsigned int creationTime;
    unsigned char journalBlocks[68];
    unsigned int blockCountHigh;
    unsigned int blockCountSuperHigh;
    unsigned int blockCountUnallocHigh;
    unsigned short minExtraSize;
    unsigned short wantExtraSize;
    unsigned int flags;
    unsigned short raidStride;
    unsigned short mmpInterval;
    unsigned char mmpBlock[8];
    unsigned int raidWidth;
    unsigned char flexGroups;
    unsigned char checksumType;

} __attribute__((packed));

struct ext2_blockgroup
{

    unsigned int blockUsageAddress;
    unsigned int nodeUsageAddress;
    unsigned int blockTableAddress;
    unsigned short blockCountUnalloc;
    unsigned short nodeCountUnalloc;
    unsigned short directoryCount;
    unsigned short flags;
    unsigned int excludeAddress;
    unsigned short blockUsageChecksum;
    unsigned short nodeUsageChecksum;
    unsigned short nodeCountUnused;
    unsigned short checksum;
    unsigned int blockUsageAddressHigh;
    unsigned int nodeUsageAddressHigh;
    unsigned int blockTableAddressHigh;
    unsigned short blockCountUnallocHigh;
    unsigned short nodeCountUnallocHigh;
    unsigned short directoryCountHigh;
    unsigned short nodeCountUnusedHigh;
    unsigned int excludeAddressHigh;
    unsigned short blockUsageChecksumHigh;
    unsigned short nodeUsageChecksumHigh;
    unsigned int reserved;

} __attribute__((packed));

struct ext2_node
{

    unsigned short type;
    unsigned short userId;
    unsigned int sizeLow;
    unsigned int lastAccessTime;
    unsigned int creationTime;
    unsigned int lastModificationTime;
    unsigned int deletionTime;
    unsigned short groupId;
    unsigned short hardCount;
    unsigned int sectorCount;
    unsigned int flags;
    unsigned int osSpecific;
    unsigned int pointer[12];
    unsigned int singlyIndirectPointer;
    unsigned int doublyIndirectPointer;
    unsigned int tripplyIndirectPointer;
    unsigned int generation;
    unsigned int extendedAttributes;
    unsigned int sizeHigh;
    unsigned int fragmentBlockAddress;

} __attribute__((packed));

struct ext2_extentheader
{

    unsigned short magic;
    unsigned short entries;
    unsigned short max;
    unsigned short depth;
    unsigned int generation;

} __attribute__((packed));

struct ext2_extentindex
{

    unsigned int block;
    unsigned int leaf;
    unsigned short leafHigh;
    unsigned short unused;

} __attribute__((packed));

struct ext2_extent
{

    unsigned int block;
    unsigned short length;
    unsigned short startHigh;
    unsigned int start;

} __attribute__((packed));

struct ext2_entry
{

    unsigned int node;
    unsigned short size;
    unsigned char length;
    unsigned char type;

} __attribute__((packed));

unsigned int ext2_read16(void *data);
unsigned int ext2_read32(void *data);
void ext2_write16(void *data, unsigned int value);
void ext2_write32(void *data, unsigned int value);
void ext2_convertsuperblock(struct ext2_superblock *superblock);
void ext2_convertblockgroup(struct ext2_blockgroup *blockgroup);
void ext2_convertnode(struct ext2_node *node);
unsigned int ext2_crc16(unsigned int crc, void *data, unsigned int count);
unsigned int ext2_crc32c(unsigned int crc, void *data, unsigned int count);
unsigned int ext2_validate(struct ext2_superblock *superblock);
