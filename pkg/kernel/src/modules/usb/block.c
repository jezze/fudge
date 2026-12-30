#include <fudge.h>
#include <kernel.h>
#include <modules/driver.h>
#include <modules/block.h>
#include "usb.h"

#define CLASS_STORAGE                   0x08
#define SUBCLASS_SCSI                   0x06
#define PROTOCOL_BULKONLY               0x50
#define CBW_SIGNATURE                   0x43425355
#define CSW_SIGNATURE                   0x53425355
#define SCSI_TESTUNITREADY              0x00
#define SCSI_REQUESTSENSE               0x03
#define SCSI_READCAPACITY               0x25
#define SCSI_READ                       0x28
#define SCSI_WRITE                      0x2A
#define TRANSFERSIZE                    0x4000
#define RETRIES                         8
#define TRIES                           2
#define FAILURES                        3
#define CSW_OK                          0
#define CSW_PHASEERROR                  2
#define REQUEST_RESET                   0xFF
#define DISKS                           4

struct cbw
{

    unsigned int signature;
    unsigned int tag;
    unsigned int length;
    unsigned char flags;
    unsigned char lun;
    unsigned char cblength;
    unsigned char cb[16];

} __attribute__((packed));

struct csw
{

    unsigned int signature;
    unsigned int tag;
    unsigned int residue;
    unsigned char status;

} __attribute__((packed));

struct disk
{

    struct base_driver driver;
    struct block_interface blockinterface;
    unsigned int tag;
    unsigned int ready;
    unsigned int failures;

};

static struct disk disks[DISKS];
static struct spinlock spinlock;

static struct disk *getdisk(unsigned int id)
{

    unsigned int i;

    for (i = 0; i < DISKS; i++)
    {

        if (disks[i].driver.id == id)
            return &disks[i];

    }

    return 0;

}

static struct disk *getsessiondisk(struct block_session *session)
{

    unsigned int i;

    for (i = 0; i < DISKS; i++)
    {

        if (session == block_getsession(&disks[i].blockinterface))
            return &disks[i];

    }

    return 0;

}

static unsigned int readstatus(struct disk *disk, struct csw *csw)
{

    unsigned int i;

    for (i = 0; i < TRIES; i++)
    {

        if (usb_bulk(disk->driver.id, 1, csw, sizeof (struct csw)) == sizeof (struct csw))
            return csw->signature == CSW_SIGNATURE && csw->tag == disk->tag && csw->status < CSW_PHASEERROR;

    }

    return 0;

}

/* the status follows the data even if there was less of it or an error, without it the next command would be out of step; a device that keeps failing is given up, since every timeout stops everything else */
static unsigned int command(struct disk *disk, unsigned char *cb, unsigned int cblength, unsigned int in, void *data, unsigned int length)
{

    if (disk->failures < FAILURES)
    {

        struct cbw cbw;

        buffer_clear(&cbw, sizeof (struct cbw));

        cbw.signature = CBW_SIGNATURE;
        cbw.tag = ++disk->tag;
        cbw.length = length;
        cbw.flags = (in) ? 0x80 : 0x00;
        cbw.cblength = cblength;

        buffer_copy(cbw.cb, cb, cblength);

        if (usb_bulk(disk->driver.id, 0, &cbw, sizeof (struct cbw)) == sizeof (struct cbw))
        {

            unsigned int transferred = (length) ? usb_bulk(disk->driver.id, in, data, length) : 0;
            struct csw csw;

            if (readstatus(disk, &csw))
            {

                disk->failures = 0;

                return csw.status == CSW_OK && transferred == length;

            }

        }

        disk->failures++;

        usb_control(disk->driver.id, USB_REQUEST_OUT | USB_REQUEST_CLASS | USB_REQUEST_INTERFACE, REQUEST_RESET, 0, usb_getinterface(disk->driver.id), 0, 0);
        usb_resetbulk(disk->driver.id);

    }

    return 0;

}

static unsigned int testready(struct disk *disk)
{

    unsigned int i;

    for (i = 0; i < RETRIES; i++)
    {

        unsigned char cb[6] = {SCSI_TESTUNITREADY};
        unsigned char sense[18];
        unsigned char request[6] = {SCSI_REQUESTSENSE, 0, 0, 0, sizeof (sense), 0};

        if (command(disk, cb, sizeof (cb), 0, 0, 0))
            return 1;

        command(disk, request, sizeof (request), 1, sense, sizeof (sense));

    }

    return 0;

}

static unsigned int readcapacity(struct disk *disk)
{

    unsigned char cb[10] = {SCSI_READCAPACITY};
    unsigned char data[8];

    if (!command(disk, cb, sizeof (cb), 1, data, sizeof (data)))
        return 0;

    disk->blockinterface.blockcount = (((unsigned int)data[0] << 24) | (data[1] << 16) | (data[2] << 8) | data[3]) + 1;

    return ((unsigned int)data[4] << 24) | (data[5] << 16) | (data[6] << 8) | data[7];

}

static unsigned int transfer(struct disk *disk, unsigned int write, unsigned int block, void *data, unsigned int count)
{

    unsigned int blocks = count / disk->blockinterface.blocksize;
    unsigned char cb[10];

    buffer_clear(cb, sizeof (cb));

    cb[0] = (write) ? SCSI_WRITE : SCSI_READ;
    cb[2] = block >> 24;
    cb[3] = block >> 16;
    cb[4] = block >> 8;
    cb[5] = block;
    cb[7] = blocks >> 8;
    cb[8] = blocks;

    return command(disk, cb, sizeof (cb), !write, data, count);

}

static unsigned int trytransfer(struct disk *disk, unsigned int write, unsigned int block, void *data, unsigned int count)
{

    unsigned int i;

    for (i = 0; i < TRIES; i++)
    {

        if (transfer(disk, write, block, data, count))
            return 1;

    }

    return 0;

}

static unsigned int blockinterface_startsession(struct block_session *session)
{

    struct disk *disk = getsessiondisk(session);
    unsigned char *buffer = (unsigned char *)session->buffer;
    unsigned int blocksize = disk->blockinterface.blocksize;
    unsigned int count = (session->count > PAGE_SIZE) ? PAGE_SIZE : session->count;
    unsigned int offset;

    count -= count % blocksize;

    spinlock_acquire(&spinlock);

    for (offset = 0; buffer && offset < count; offset += TRANSFERSIZE)
    {

        unsigned int length = (count - offset > TRANSFERSIZE) ? TRANSFERSIZE : count - offset;

        if (!trytransfer(disk, session->type == BLOCK_TYPE_WRITE, session->sector / (blocksize / MESSAGE_SECTORSIZE) + offset / blocksize, buffer + offset, length))
            break;

    }

    session->count = (offset < count) ? offset : count;

    spinlock_release(&spinlock);
    block_session_done(&disk->blockinterface, session);

    return MESSAGE_OK;

}

static void driver_init(unsigned int id)
{

    block_initinterface(&getdisk(id)->blockinterface, 0, blockinterface_startsession);

}

static unsigned int driver_match(unsigned int type, unsigned int id)
{

    return type == USB_BUS && usb_getclass(id) == CLASS_STORAGE && usb_getsubclass(id) == SUBCLASS_SCSI && usb_getprotocol(id) == PROTOCOL_BULKONLY;

}

static void driver_reset(unsigned int id)
{

    struct disk *disk = getdisk(id);

    disk->failures = 0;
    disk->ready = testready(disk);

    if (disk->ready)
        disk->blockinterface.blocksize = readcapacity(disk);

    disk->ready = disk->ready && disk->blockinterface.blocksize >= MESSAGE_SECTORSIZE;

}

static void driver_attach(unsigned int id)
{

    struct disk *disk = getdisk(id);

    if (disk->ready)
        block_registerinterface(&disk->blockinterface);

}

static void driver_detach(unsigned int id)
{

    struct disk *disk = getdisk(id);

    if (disk->ready)
        block_unregisterinterface(&disk->blockinterface);

}

void module_init(void)
{

    unsigned int i;

    for (i = 0; i < DISKS; i++)
        base_initdriver(&disks[i].driver, "usbblock", driver_init, driver_match, driver_reset, driver_attach, driver_detach);

}

void module_register(void)
{

    unsigned int i;

    for (i = 0; i < DISKS; i++)
        base_registerdriver(&disks[i].driver);

}

void module_unregister(void)
{

    unsigned int i;

    for (i = 0; i < DISKS; i++)
        base_unregisterdriver(&disks[i].driver);

}

