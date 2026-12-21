#include <fudge.h>
#include <abi.h>
#include <disk.h>

#define SERVICE_PATHSIZE                64
#define DEVICES                         8
#define PARTITIONS                      128
#define MBRPARTITIONS                   4
#define LABELSIZE                       32
#define FATLABELSIZE                    11
#define EXT2LABELSIZE                   16
#define CDFSLABELSIZE                   32

static struct message_blockinfo blockinfo;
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

static unsigned int matchlabel(void *field, unsigned int size)
{

    char *label = config_getstring("label");
    unsigned int length = cstring_length(label);
    char padded[LABELSIZE];

    if (length)
    {

        if (length <= size)
        {

            unsigned int i;

            buffer_copy(padded, field, size);

            for (i = length; i < size; i++)
            {

                if (padded[i] != ' ' && padded[i] != '\0')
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

        return 1;

    }

    return buffer_match(padded, label, length);

}

static unsigned char *getfatlabel(struct fat *fat)
{

    struct fat16 *fat16 = (struct fat16 *)fat->extended_section;
    struct fat32 *fat32 = (struct fat32 *)fat->extended_section;

    return (fat_read16(&fat->root_entry_count)) ? fat16->volume_label : fat32->volume_label;

}

static unsigned int mountfat(unsigned int source, unsigned int target, unsigned int sector, char *name, char *service, unsigned int index)
{

    struct fat *fat = (struct fat *)blockbuffer;

    sendblockreadrequest(blockbuffer, target, sector, 512);

    if (!fat_validate(fat) || !matchlabel(getfatlabel(fat), FATLABELSIZE))
        return 0;

    return system_run(source, "initrd:bin/fatsrv -service %s -block-service %s/%u -partsector %u &", name, service, &index, &sector);

}

static unsigned int mountext2(unsigned int source, unsigned int target, unsigned int sector, char *name, char *service, unsigned int index)
{

    struct ext2_superblock *superblock = (struct ext2_superblock *)blockbuffer;

    sendblockreadrequest(blockbuffer, target, sector + 1024 / MESSAGE_SECTORSIZE, 1024);

    if (!ext2_validate(superblock) || !matchlabel(superblock->volume, EXT2LABELSIZE))
        return 0;

    return system_run(source, "initrd:bin/ext2srv -service %s -block-service %s/%u -partsector %u &", name, service, &index, &sector);

}

static unsigned int mountcdfs(unsigned int source, unsigned int target, char *name, char *service, unsigned int index)
{

    struct cdfs_descriptor *descriptor = (struct cdfs_descriptor *)blockbuffer;

    if (sendblockreadrequest(blockbuffer, target, CDFS_DESCRIPTORSECTOR * (CDFS_SECTORSIZE / MESSAGE_SECTORSIZE), CDFS_SECTORSIZE) == CDFS_SECTORSIZE)
    {

        if (!cdfs_validate(descriptor) || !matchlabel(descriptor->volume, CDFSLABELSIZE))
            return 0;

    }

    else
    {

        return 0;

    }

    return system_run(source, "initrd:bin/cdfssrv -service %s -block-service %s/%u &", name, service, &index);

}

static unsigned int mountmbr(unsigned int source, unsigned int target, struct mbr_partition *partition, char *name, char *service, unsigned int index)
{

    unsigned int lba = (partition->sectorlba[3] << 24) | (partition->sectorlba[2] << 16) | (partition->sectorlba[1] << 8) | (partition->sectorlba[0]);
    unsigned int total = (partition->sectortotal[3] << 24) | (partition->sectortotal[2] << 16) | (partition->sectortotal[1] << 8) | (partition->sectortotal[0]);
    unsigned int sector = lba * getsectors();

    if (reachable(lba, total))
    {

        switch (partition->systemid)
        {

        case 0x83:
            return mountfat(source, target, sector, name, service, index) || mountext2(source, target, sector, name, service, index);

        case 0x01:
        case 0x04:
        case 0x06:
        case 0x0B:
        case 0x0C:
        case 0x0E:
        case 0xEF:
            return mountfat(source, target, sector, name, service, index);

        }

    }

    return 0;

}

static unsigned int mountgptentry(unsigned int source, unsigned int target, struct gpt_entry *entry, char *name, char *service, unsigned int index)
{

    unsigned int first = gpt_read32(entry->firstlba);
    unsigned int last = gpt_read32(entry->lastlba);
    unsigned int sector = first * getsectors();

    if (!gpt_read32(entry->firstlba + 4) && !gpt_read32(entry->lastlba + 4))
    {

        if (last >= first && reachable(last, 1))
        {

            if ((buffer_match(entry->type, gptlinux, 16) || buffer_match(entry->type, gptefi, 16) || buffer_match(entry->type, gptbasic, 16)) && mountfat(source, target, sector, name, service, index))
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

    return buffer_match(entry->type, gptlinux, 16) && mountext2(source, target, sector, name, service, index);

}

static unsigned int mountgpt(unsigned int source, unsigned int target, unsigned int ipartition, unsigned int count, char *name, char *service, unsigned int index)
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
                        return 0;

                    loaded = block;

                }

                buffer_copy(&entry, entrybuffer + entryoffset % blockinfo.blocksize, sizeof (struct gpt_entry));

                if (mountgptentry(source, target, &entry, name, service, index))
                    return 1;

            }

        }

    }

    return 0;

}

static unsigned int mountdisk(unsigned int source, unsigned int target, unsigned int ipartition, unsigned int count, char *name, char *service, unsigned int index)
{

    if (channel_request(target, MESSAGE_TYPE_INFO, 0, 0, MESSAGE_TYPE_BLOCKINFO, sizeof (struct message_blockinfo), &blockinfo) && blockinfo.blocksize >= MESSAGE_SECTORSIZE)
    {

        if (ipartition || !mountcdfs(source, target, name, service, index))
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

                            if (mbr.partition[i].systemid && mountmbr(source, target, &mbr.partition[i], name, service, index))
                                return 1;

                        }

                    }

                    else
                    {

                        return mountgpt(source, target, ipartition, count, name, service, index);

                    }

                }

            }

        }

        else
        {

            return 1;

        }

    }

    return 0;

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

static void mountposition(unsigned int source, char *service, unsigned int index, unsigned int ipartition, char *name)
{

    char path[SERVICE_PATHSIZE];
    unsigned int target;

    cstring_write_fmt(path, SERVICE_PATHSIZE, 0, "%s/%u\\0", service, &index);

    target = waitdevice(service, path);

    if (target)
        mountdisk(source, target, ipartition, 1, name, service, index);

}

static void mountlabel(unsigned int source, char *service, char *name)
{

    unsigned int unit = channel_lookup(service);
    unsigned int checked = 0;
    unsigned int mounted = 0;

    if (unit)
        channel_send(unit, MESSAGE_TYPE_LINK, 0, 0);

    do
    {

        unsigned int index;

        for (index = 0; index < DEVICES && !mounted; index++)
        {

            char path[SERVICE_PATHSIZE];
            unsigned int target;

            if (checked & (1 << index))
                continue;

            cstring_write_fmt(path, SERVICE_PATHSIZE, 0, "%s/%u\\0", service, &index);

            target = channel_lookup(path);

            if (!target)
                continue;

            checked |= 1 << index;
            mounted = mountdisk(source, target, 0, PARTITIONS, name, service, index);

        }

    } while (!mounted && unit && channel_poll(unit, MESSAGE_TYPE_CHANGE));

    if (unit)
        channel_send(unit, MESSAGE_TYPE_UNLINK, 0, 0);

}

static void onmain(struct message *message)
{

    if (cstring_length(config_getstring("label")))
        mountlabel(message->source, config_getstring("service"), config_getstring("name"));
    else
        mountposition(message->source, config_getstring("service"), config_getdecimal("index"), config_getdecimal("partition"), config_getstring("name"));

}

void init(void)
{

    blockbuffer = page_alloc();
    entrybuffer = page_alloc();
    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

