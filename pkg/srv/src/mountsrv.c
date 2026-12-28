#include <fudge.h>
#include <abi.h>
#include <disk.h>

#define SERVICE_PATHSIZE                64
#define DEVICES                         8
#define PARTITIONS                      128
#define MBRPARTITIONS                   4
#define MOUNTS                          16
#define MOUNTSSIZE                      4096
#define MOUNTSNODES                     256
#define NAMESIZE                        32
#define FATLABELSIZE                    11
#define EXT2LABELSIZE                   16
#define CDFSLABELSIZE                   32

struct mount
{

    char name[NAMESIZE];
    unsigned int target;

};

static struct message_blockinfo blockinfo;
static struct mq_document document;
static struct mq_node nodes[MOUNTSNODES];
static char mountsdata[MOUNTSSIZE];
static struct mount mounts[MOUNTS];
static unsigned int devices[DEVICES];
static unsigned int changed;
static char *blockbuffer;
static char *entrybuffer;
static unsigned char gptefi[16] = {0x28, 0x73, 0x2A, 0xC1, 0x1F, 0xF8, 0xD2, 0x11, 0xBA, 0x4B, 0x00, 0xA0, 0xC9, 0x3E, 0xC9, 0x3B};
static unsigned char gptbasic[16] = {0xA2, 0xA0, 0xD0, 0xEB, 0xE5, 0xB9, 0x33, 0x44, 0x87, 0xC0, 0x68, 0xB6, 0xB7, 0x26, 0x99, 0xC7};
static unsigned char gptlinux[16] = {0xAF, 0x3D, 0xC6, 0x0F, 0x83, 0x84, 0x72, 0x47, 0x8E, 0x79, 0x3D, 0x69, 0xD8, 0x47, 0x7D, 0xE4};

static unsigned int sendblockreadrequest(char *buffer, unsigned int target, unsigned int sector, unsigned int count)
{

    struct message_blockrequest request;
    struct message_blockresponse response;

    request.sector = sector;
    request.count = count;
    request.page = page_number(buffer);

    return (channel_request(target, MESSAGE_TYPE_BLOCKREADREQUEST, sizeof (struct message_blockrequest), &request, MESSAGE_TYPE_BLOCKREADRESPONSE, sizeof (struct message_blockresponse), &response)) ? response.count : 0;

}

static unsigned int getsectors(void)
{

    return blockinfo.blocksize / MESSAGE_SECTORSIZE;

}

static unsigned int reachable(unsigned int lba, unsigned int count)
{

    unsigned int limit = 0xFFFFFFFF / getsectors();

    return lba <= limit && count <= limit - lba;

}

static struct mq_text getscalar(unsigned int parent, char *key)
{

    unsigned int id = mq_findchild(&document, parent, mq_maketext(key));

    return (mq_istyped(&document, id, MQ_NODE_SCALAR)) ? mq_gettext(&document, id) : mq_maketext("");

}

static unsigned int matchlabel(struct mq_text label, char *field, unsigned int size)
{

    if (label.length && label.length <= size)
    {

        unsigned int i;

        for (i = label.length; i < size; i++)
        {

            if (field[i] != ' ' && field[i] != '\0')
                return 0;

        }

        return buffer_match(field, label.start, label.length);

    }

    return 0;

}

static unsigned int hasdevice(unsigned int *list, unsigned int target)
{

    unsigned int i;

    for (i = 0; i < DEVICES; i++)
    {

        if (list[i] == target)
            return 1;

    }

    return 0;

}

static unsigned int reserve(char *name, unsigned int target)
{

    struct mount *mount = 0;
    unsigned int i;

    for (i = 0; i < MOUNTS && !mount; i++)
    {

        if (cstring_match(mounts[i].name, name))
            mount = &mounts[i];

    }

    for (i = 0; i < MOUNTS && !mount; i++)
    {

        if (!mounts[i].target)
            mount = &mounts[i];

    }

    if (mount && !(mount->target && hasdevice(devices, mount->target)) && !channel_lookup(name))
    {

        cstring_write_fmt(mount->name, NAMESIZE, 0, "%s\\0", name);

        mount->target = target;

        return 1;

    }

    return 0;

}

static unsigned int findname(char *name, char *service, unsigned int target, void *field, unsigned int size)
{

    unsigned int entries = mq_find(&document, "mounts");
    unsigned int entry;

    if (cstring_length(config_getstring("name")))
    {

        cstring_write_fmt(name, NAMESIZE, 0, "%s\\0", config_getstring("name"));

        return 1;

    }

    for (entry = entries + 1; mq_istyped(&document, entries, MQ_NODE_ARRAY) && entry < document.nodes[entries].next; entry = document.nodes[entry].next)
    {

        struct mq_text found = getscalar(entry, "name");

        if (found.length && found.length < NAMESIZE && mq_matchtext(getscalar(entry, "service"), mq_maketext(service)) && matchlabel(getscalar(entry, "label"), field, size))
        {

            cstring_write_fmt(name, NAMESIZE, 0, "%w\\0", found.start, &found.length);

            return reserve(name, target);

        }

    }

    return 0;

}

static unsigned char *getfatlabel(struct fat *fat)
{

    struct fat16 *fat16 = (struct fat16 *)fat->extended_section;
    struct fat32 *fat32 = (struct fat32 *)fat->extended_section;

    return (fat_read16(&fat->root_entry_count)) ? fat16->volume_label : fat32->volume_label;

}

static unsigned int mountfat(unsigned int source, unsigned int target, unsigned int sector, char *service, unsigned int index)
{

    struct fat *fat = (struct fat *)blockbuffer;
    char name[NAMESIZE];

    sendblockreadrequest(blockbuffer, target, sector, 512);

    if (!fat_validate(fat) || !findname(name, service, target, getfatlabel(fat), FATLABELSIZE))
        return 0;

    return system_run(source, "initrd:bin/fatsrv -service %s -block-service %s/%u -partsector %u &", name, service, &index, &sector);

}

static unsigned int mountext2(unsigned int source, unsigned int target, unsigned int sector, char *service, unsigned int index)
{

    struct ext2_superblock *superblock = (struct ext2_superblock *)blockbuffer;
    char name[NAMESIZE];

    sendblockreadrequest(blockbuffer, target, sector + 1024 / MESSAGE_SECTORSIZE, 1024);

    if (!ext2_validate(superblock) || !findname(name, service, target, superblock->volume, EXT2LABELSIZE))
        return 0;

    return system_run(source, "initrd:bin/ext2srv -service %s -block-service %s/%u -partsector %u &", name, service, &index, &sector);

}

static unsigned int mountcdfs(unsigned int source, unsigned int target, char *service, unsigned int index)
{

    struct cdfs_descriptor *descriptor = (struct cdfs_descriptor *)blockbuffer;
    char name[NAMESIZE];

    if (sendblockreadrequest(blockbuffer, target, CDFS_DESCRIPTORSECTOR * (CDFS_SECTORSIZE / MESSAGE_SECTORSIZE), CDFS_SECTORSIZE) == CDFS_SECTORSIZE)
    {

        if (!cdfs_validate(descriptor) || !findname(name, service, target, descriptor->volume, CDFSLABELSIZE))
            return 0;

    }

    else
    {

        return 0;

    }

    return system_run(source, "initrd:bin/cdfssrv -service %s -block-service %s/%u &", name, service, &index);

}

static unsigned int mountmbr(unsigned int source, unsigned int target, struct mbr_partition *partition, char *service, unsigned int index)
{

    unsigned int lba = (partition->sectorlba[3] << 24) | (partition->sectorlba[2] << 16) | (partition->sectorlba[1] << 8) | (partition->sectorlba[0]);
    unsigned int total = (partition->sectortotal[3] << 24) | (partition->sectortotal[2] << 16) | (partition->sectortotal[1] << 8) | (partition->sectortotal[0]);
    unsigned int sector = lba * getsectors();

    if (reachable(lba, total))
    {

        switch (partition->systemid)
        {

        case 0x83:
            return mountfat(source, target, sector, service, index) || mountext2(source, target, sector, service, index);

        case 0x01:
        case 0x04:
        case 0x06:
        case 0x0B:
        case 0x0C:
        case 0x0E:
        case 0xEF:
            return mountfat(source, target, sector, service, index);

        }

    }

    return 0;

}

static unsigned int mountgptentry(unsigned int source, unsigned int target, struct gpt_entry *entry, char *service, unsigned int index)
{

    unsigned int first = gpt_read32(entry->firstlba);
    unsigned int last = gpt_read32(entry->lastlba);
    unsigned int sector = first * getsectors();

    if (!gpt_read32(entry->firstlba + 4) && !gpt_read32(entry->lastlba + 4))
    {

        if (last >= first && reachable(last, 1))
        {

            if ((buffer_match(entry->type, gptlinux, 16) || buffer_match(entry->type, gptefi, 16) || buffer_match(entry->type, gptbasic, 16)) && mountfat(source, target, sector, service, index))
                return 1;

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

    return buffer_match(entry->type, gptlinux, 16) && mountext2(source, target, sector, service, index);

}

static void mountgpt(unsigned int source, unsigned int target, unsigned int ipartition, unsigned int count, char *service, unsigned int index)
{

    if (sendblockreadrequest(blockbuffer, target, getsectors(), blockinfo.blocksize) == blockinfo.blocksize)
    {

        struct gpt_header header;

        buffer_copy(&header, blockbuffer, sizeof (struct gpt_header));

        if (gpt_validate(&header))
        {

            unsigned int loaded = 0xFFFFFFFF;
            unsigned int i;

            for (i = ipartition; i - ipartition < count && i < gpt_read32(header.entrycount); i++)
            {

                unsigned int entryoffset = i * gpt_read32(header.entrysize);
                unsigned int block = entryoffset / blockinfo.blocksize;
                struct gpt_entry entry;

                if (block != loaded)
                {

                    if (sendblockreadrequest(entrybuffer, target, (gpt_read32(header.entrylba) + block) * getsectors(), blockinfo.blocksize) != blockinfo.blocksize)
                        return;

                    loaded = block;

                }

                buffer_copy(&entry, entrybuffer + entryoffset % blockinfo.blocksize, sizeof (struct gpt_entry));

                mountgptentry(source, target, &entry, service, index);

            }

        }

    }

}

static void mountdisk(unsigned int source, unsigned int target, unsigned int ipartition, unsigned int count, char *service, unsigned int index)
{

    if (channel_request(target, MESSAGE_TYPE_INFO, 0, 0, MESSAGE_TYPE_BLOCKINFO, sizeof (struct message_blockinfo), &blockinfo) && blockinfo.blocksize >= MESSAGE_SECTORSIZE)
    {

        if (ipartition || !mountcdfs(source, target, service, index))
        {

            if (sendblockreadrequest(blockbuffer, target, 0, blockinfo.blocksize) == 512)
            {

                struct mbr mbr;

                buffer_copy(&mbr, blockbuffer, sizeof (struct mbr));

                if (mbr_validate(&mbr))
                {

                    if (mbr.partition[0].systemid != 0xEE)
                    {

                        unsigned int i;

                        for (i = ipartition; i - ipartition < count && i < MBRPARTITIONS; i++)
                        {

                            if (mbr.partition[i].systemid)
                                mountmbr(source, target, &mbr.partition[i], service, index);

                        }

                    }

                    else
                    {

                        mountgpt(source, target, ipartition, count, service, index);

                    }

                }

            }

        }

    }

}

static unsigned int waitdevice(char *service, char *path)
{

    unsigned int unit = channel_lookup(service);
    unsigned int target;

    if (unit)
    {

        channel_send(unit, MESSAGE_TYPE_LINK, 0, 0);

        while (!(target = channel_lookup(path)) && channel_poll(unit, MESSAGE_TYPE_CHANGE));

        channel_send(unit, MESSAGE_TYPE_UNLINK, 0, 0);

    }

    else
    {

        return channel_lookup(path);

    }

    return target;

}

static void mountposition(unsigned int source, char *service, unsigned int index, unsigned int ipartition)
{

    char path[SERVICE_PATHSIZE];
    unsigned int target;

    cstring_write_fmt(path, SERVICE_PATHSIZE, 0, "%s/%u\\0", service, &index);

    target = waitdevice(service, path);

    if (target)
        mountdisk(source, target, ipartition, 1, service, index);

}

static void loadmounts(void)
{

    document.data = mountsdata;
    document.count = fs_read_path(config_getstring("mounts"), mountsdata, MOUNTSSIZE);
    document.nodes = nodes;
    document.maxnodes = MOUNTSNODES;

    if (!mq_parse(&document))
        channel_notify(0, MESSAGE_NOTIFY_ERROR, "Could not read mounts: %s\n", config_getstring("mounts"));

}

static void scan(char *service)
{

    unsigned int known[DEVICES];
    unsigned int index;

    buffer_copy(known, devices, sizeof (unsigned int) * DEVICES);

    for (index = 0; index < DEVICES; index++)
    {

        char path[SERVICE_PATHSIZE];

        cstring_write_fmt(path, SERVICE_PATHSIZE, 0, "%s/%u\\0", service, &index);

        devices[index] = channel_lookup(path);

    }

    for (index = 0; index < DEVICES; index++)
    {

        if (devices[index] && !hasdevice(known, devices[index]))
        {

            loadmounts();
            mountdisk(0, devices[index], 0, PARTITIONS, service, index);

        }

    }

}

static void watch(unsigned int source, char *service)
{

    unsigned int unit = channel_lookup(service);

    if (unit)
    {

        channel_send(unit, MESSAGE_TYPE_LINK, 0, 0);

        do
        {

            changed = 0;

            scan(service);

        } while (changed || channel_poll(unit, MESSAGE_TYPE_CHANGE));

        channel_send(unit, MESSAGE_TYPE_UNLINK, 0, 0);

    }

    else
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Service not found: %s\n", service);

    }

}

static void onchange(struct message *message)
{

    changed = 1;

}

static void onmain(struct message *message)
{

    if (cstring_length(config_getstring("name")))
        mountposition(message->source, config_getstring("service"), config_getdecimal("index"), config_getdecimal("partition"));
    else
        watch(message->source, config_getstring("service"));

}

void init(void)
{

    blockbuffer = page_alloc();
    entrybuffer = page_alloc();
    channel_bind(MESSAGE_TYPE_CHANGE, onchange);
    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

