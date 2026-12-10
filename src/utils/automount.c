#include <fudge.h>
#include <abi.h>
#include <disk.h>

#define SERVICE_PATHSIZE                64

static struct message_blockinfo blockinfo;
static unsigned long blockbuffer;
static unsigned char gptefi[16] = {0x28, 0x73, 0x2A, 0xC1, 0x1F, 0xF8, 0xD2, 0x11, 0xBA, 0x4B, 0x00, 0xA0, 0xC9, 0x3E, 0xC9, 0x3B};
static unsigned char gptbasic[16] = {0xA2, 0xA0, 0xD0, 0xEB, 0xE5, 0xB9, 0x33, 0x44, 0x87, 0xC0, 0x68, 0xB6, 0xB7, 0x26, 0x99, 0xC7};
static unsigned char gptlinux[16] = {0xAF, 0x3D, 0xC6, 0x0F, 0x83, 0x84, 0x72, 0x47, 0x8E, 0x79, 0x3D, 0x69, 0xD8, 0x47, 0x7D, 0xE4};

static unsigned int sendblockreadrequest(unsigned int target, unsigned int sector, unsigned int count)
{

    struct message_blockrequest request;
    struct message_blockresponse response;

    request.sector = sector;
    request.count = count;
    request.page = page_number((void *)blockbuffer);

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

static void mountfat(unsigned int source, unsigned int target, unsigned int sector, char *name, char *service, unsigned int index)
{

    sendblockreadrequest(target, sector, 512);

    if (fat_validate((struct fat *)blockbuffer))
        system_run(source, "initrd:bin/fatsrv -service %s -block-service %s/%u -partsector %u &", name, service, &index, &sector);

}

static void mountext2(unsigned int source, unsigned int target, unsigned int sector, char *name, char *service, unsigned int index)
{

    sendblockreadrequest(target, sector + 1024 / MESSAGE_SECTORSIZE, 1024);

    if (ext2_validate((struct ext2_superblock *)blockbuffer))
        system_run(source, "initrd:bin/ext2srv -service %s -block-service %s/%u -partsector %u &", name, service, &index, &sector);

}

static unsigned int mountcdfs(unsigned int source, unsigned int target, char *name, char *service, unsigned int index)
{

    if (sendblockreadrequest(target, CDFS_DESCRIPTORSECTOR * (CDFS_SECTORSIZE / MESSAGE_SECTORSIZE), CDFS_SECTORSIZE) == CDFS_SECTORSIZE && cdfs_validate((struct cdfs_descriptor *)blockbuffer))
        return system_run(source, "initrd:bin/cdfssrv -service %s -block-service %s/%u &", name, service, &index);

    return 0;

}

static void mountmbr(unsigned int source, unsigned int target, struct mbr_partition *partition, char *name, char *service, unsigned int index)
{

    unsigned int lba = (partition->sectorlba[3] << 24) | (partition->sectorlba[2] << 16) | (partition->sectorlba[1] << 8) | (partition->sectorlba[0]);
    unsigned int total = (partition->sectortotal[3] << 24) | (partition->sectortotal[2] << 16) | (partition->sectortotal[1] << 8) | (partition->sectortotal[0]);
    unsigned int sector = lba * getsectors();

    if (!reachable(lba, total))
        return;

    switch (partition->systemid)
    {

    case 0x83:
        mountfat(source, target, sector, name, service, index);
        mountext2(source, target, sector, name, service, index);

        break;

    case 0x01:
    case 0x04:
    case 0x06:
    case 0x0B:
    case 0x0C:
    case 0x0E:
    case 0xEF:
        mountfat(source, target, sector, name, service, index);

        break;

    }

}

static void mountgpt(unsigned int source, unsigned int target, unsigned int ipartition, char *name, char *service, unsigned int index)
{

    if (sendblockreadrequest(target, getsectors(), blockinfo.blocksize) == blockinfo.blocksize)
    {

        struct gpt_header header;
        struct gpt_entry entry;
        unsigned int entryoffset;
        unsigned int sector;
        unsigned int first;
        unsigned int last;

        buffer_copy(&header, (void *)blockbuffer, sizeof (struct gpt_header));

        if (!gpt_validate(&header) || ipartition >= gpt_read32(header.entrycount))
            return;

        entryoffset = ipartition * gpt_read32(header.entrysize);

        if (sendblockreadrequest(target, (gpt_read32(header.entrylba) + entryoffset / blockinfo.blocksize) * getsectors(), blockinfo.blocksize) != blockinfo.blocksize)
            return;

        buffer_copy(&entry, (void *)(blockbuffer + entryoffset % blockinfo.blocksize), sizeof (struct gpt_entry));

        first = gpt_read32(entry.firstlba);
        last = gpt_read32(entry.lastlba);
        sector = first * getsectors();

        if (gpt_read32(entry.firstlba + 4) || gpt_read32(entry.lastlba + 4) || last < first || !reachable(last, 1))
            return;

        if (buffer_match(entry.type, gptlinux, 16) || buffer_match(entry.type, gptefi, 16) || buffer_match(entry.type, gptbasic, 16))
            mountfat(source, target, sector, name, service, index);

        if (buffer_match(entry.type, gptlinux, 16))
            mountext2(source, target, sector, name, service, index);

    }

}

static unsigned int waitdevice(char *service, char *path)
{

    unsigned int unit = channel_lookup(service);
    unsigned int target;

    if (!unit)
        return channel_lookup(path);

    channel_send(unit, MESSAGE_TYPE_LINK, 0, 0);

    while (!(target = channel_lookup(path)) && channel_poll(unit, MESSAGE_TYPE_CHANGE));

    channel_send(unit, MESSAGE_TYPE_UNLINK, 0, 0);

    return target;

}

static void mount(unsigned int source, char *service, unsigned int index, unsigned int ipartition, char *name)
{

    char path[SERVICE_PATHSIZE];
    unsigned int target;

    cstring_write_fmt(path, SERVICE_PATHSIZE, 0, "%s/%u\\0", service, &index);

    target = waitdevice(service, path);

    if (!target)
        return;

    if (!channel_request(target, MESSAGE_TYPE_INFO, 0, 0, MESSAGE_TYPE_BLOCKINFO, sizeof (struct message_blockinfo), &blockinfo) || blockinfo.blocksize < MESSAGE_SECTORSIZE)
        return;

    if (!ipartition && mountcdfs(source, target, name, service, index))
        return;

    if (sendblockreadrequest(target, 0, blockinfo.blocksize) == 512)
    {

        struct mbr mbr;

        buffer_copy(&mbr, (void *)blockbuffer, sizeof (struct mbr));

        if (!mbr_validate(&mbr))
            return;

        if (mbr.partition[0].systemid == 0xEE)
            mountgpt(source, target, ipartition, name, service, index);
        else if (ipartition < 4 && mbr.partition[ipartition].systemid)
            mountmbr(source, target, &mbr.partition[ipartition], name, service, index);

    }

}

static void onmain(struct message *message)
{

    mount(message->source, config_getstring("service"), config_getdecimal("index"), config_getdecimal("partition"), config_getstring("name"));

}

void init(void)
{

    blockbuffer = (unsigned long)page_alloc();
    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

