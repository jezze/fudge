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

static struct base_driver driver;
static struct block_interface blockinterface;
static struct spinlock spinlock;
static unsigned int tag;
static unsigned int ready;
static unsigned int failures;

static unsigned int readstatus(unsigned int id, struct csw *csw)
{

    unsigned int i;

    for (i = 0; i < TRIES; i++)
    {

        if (usb_bulk(id, 1, csw, sizeof (struct csw)) == sizeof (struct csw))
            return csw->signature == CSW_SIGNATURE && csw->tag == tag && csw->status < CSW_PHASEERROR;

    }

    return 0;

}

/* the status follows the data even if there was less of it or an error, without it the next command would be out of step; a device that keeps failing is given up, since every timeout stops everything else */
static unsigned int command(unsigned int id, unsigned char *cb, unsigned int cblength, unsigned int in, void *data, unsigned int length)
{

    if (failures < FAILURES)
    {

        struct cbw cbw;

        buffer_clear(&cbw, sizeof (struct cbw));

        cbw.signature = CBW_SIGNATURE;
        cbw.tag = ++tag;
        cbw.length = length;
        cbw.flags = (in) ? 0x80 : 0x00;
        cbw.cblength = cblength;

        buffer_copy(cbw.cb, cb, cblength);

        if (usb_bulk(id, 0, &cbw, sizeof (struct cbw)) == sizeof (struct cbw))
        {

            unsigned int transferred = (length) ? usb_bulk(id, in, data, length) : 0;
            struct csw csw;

            if (readstatus(id, &csw))
            {

                failures = 0;

                return csw.status == CSW_OK && transferred == length;

            }

        }

        failures++;

        usb_control(id, USB_REQUEST_OUT | USB_REQUEST_CLASS | USB_REQUEST_INTERFACE, REQUEST_RESET, 0, usb_getinterface(id), 0, 0);
        usb_resetbulk(id);

    }

    return 0;

}

static unsigned int testready(unsigned int id)
{

    unsigned int i;

    for (i = 0; i < RETRIES; i++)
    {

        unsigned char cb[6] = {SCSI_TESTUNITREADY};
        unsigned char sense[18];
        unsigned char request[6] = {SCSI_REQUESTSENSE, 0, 0, 0, sizeof (sense), 0};

        if (command(id, cb, sizeof (cb), 0, 0, 0))
            return 1;

        command(id, request, sizeof (request), 1, sense, sizeof (sense));

    }

    return 0;

}

static unsigned int readcapacity(unsigned int id)
{

    unsigned char cb[10] = {SCSI_READCAPACITY};
    unsigned char data[8];

    if (!command(id, cb, sizeof (cb), 1, data, sizeof (data)))
        return 0;

    blockinterface.blockcount = (((unsigned int)data[0] << 24) | (data[1] << 16) | (data[2] << 8) | data[3]) + 1;

    return ((unsigned int)data[4] << 24) | (data[5] << 16) | (data[6] << 8) | data[7];

}

static unsigned int transfer(unsigned int id, unsigned int write, unsigned int block, void *data, unsigned int count)
{

    unsigned int blocks = count / blockinterface.blocksize;
    unsigned char cb[10];

    buffer_clear(cb, sizeof (cb));

    cb[0] = (write) ? SCSI_WRITE : SCSI_READ;
    cb[2] = block >> 24;
    cb[3] = block >> 16;
    cb[4] = block >> 8;
    cb[5] = block;
    cb[7] = blocks >> 8;
    cb[8] = blocks;

    return command(id, cb, sizeof (cb), !write, data, count);

}

static unsigned int trytransfer(unsigned int id, unsigned int write, unsigned int block, void *data, unsigned int count)
{

    unsigned int i;

    for (i = 0; i < TRIES; i++)
    {

        if (transfer(id, write, block, data, count))
            return 1;

    }

    return 0;

}

static unsigned int blockinterface_startsession(struct block_session *session)
{

    unsigned char *buffer = (unsigned char *)session->buffer;
    unsigned int blocksize = blockinterface.blocksize;
    unsigned int count = (session->count > PAGE_SIZE) ? PAGE_SIZE : session->count;
    unsigned int offset;

    count -= count % blocksize;

    spinlock_acquire(&spinlock);

    for (offset = 0; buffer && offset < count; offset += TRANSFERSIZE)
    {

        unsigned int length = (count - offset > TRANSFERSIZE) ? TRANSFERSIZE : count - offset;

        if (!trytransfer(driver.id, session->type == BLOCK_TYPE_WRITE, session->sector / (blocksize / MESSAGE_SECTORSIZE) + offset / blocksize, buffer + offset, length))
            break;

    }

    session->count = (offset < count) ? offset : count;

    spinlock_release(&spinlock);
    block_session_done(&blockinterface, session);

    return MESSAGE_OK;

}

static void driver_init(unsigned int id)
{

    block_initinterface(&blockinterface, 0, blockinterface_startsession);

}

static unsigned int driver_match(unsigned int type, unsigned int id)
{

    return type == USB_BUS && usb_getclass(id) == CLASS_STORAGE && usb_getsubclass(id) == SUBCLASS_SCSI && usb_getprotocol(id) == PROTOCOL_BULKONLY;

}

static void driver_reset(unsigned int id)
{

    failures = 0;
    ready = testready(id);

    if (ready)
        blockinterface.blocksize = readcapacity(id);

    ready = ready && blockinterface.blocksize >= MESSAGE_SECTORSIZE;

}

static void driver_attach(unsigned int id)
{

    if (!ready)
        return;

    block_registerinterface(&blockinterface);

}

static void driver_detach(unsigned int id)
{

    if (ready)
        block_unregisterinterface(&blockinterface);

}

void module_init(void)
{

    base_initdriver(&driver, "usbblock", driver_init, driver_match, driver_reset, driver_attach, driver_detach);

}

void module_register(void)
{

    base_registerdriver(&driver);

}

void module_unregister(void)
{

    base_unregisterdriver(&driver);

}

