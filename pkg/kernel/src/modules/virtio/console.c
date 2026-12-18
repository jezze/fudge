#include <fudge.h>
#include <kernel.h>
#include <modules/driver.h>
#include <modules/console.h>
#include "virtio.h"

#define FEATURE_MULTIPORT               (1 << 1)
#define CONFIG_MAXPORTS                 0x04
#define CONTROL_DEVICEREADY             0
#define CONTROL_DEVICEADD               1
#define CONTROL_DEVICEREMOVE            2
#define CONTROL_PORTREADY               3
#define CONTROL_PORTOPEN                6
#define CONTROL_NOPORT                  0xFFFFFFFF
#define QUEUE_CONTROLRX                 2
#define QUEUE_CONTROLTX                 3
#define PORTS                           4
#define BUFFERSIZE                      1024
#define RXBUFFERS                       8
#define TXBUFFERS                       8
#define CONTROLBUFFERS                  16
#define TIMEOUT                         0x100000

struct control
{

    unsigned int id;
    unsigned short event;
    unsigned short value;

};

struct port
{

    struct console_interface consoleinterface;
    struct spinlock spinlock;
    struct virtio_queue rxqueue;
    struct virtio_queue txqueue;
    unsigned char rxmemory[VIRTIO_QUEUEMEMORY];
    unsigned char txmemory[VIRTIO_QUEUEMEMORY];
    unsigned char rxbuffers[RXBUFFERS][BUFFERSIZE];
    unsigned char txbuffers[TXBUFFERS][BUFFERSIZE];
    unsigned int txnext;
    unsigned int txpending;
    unsigned int stuck;
    unsigned int added;

};

struct controlqueue
{

    struct virtio_queue rxqueue;
    struct virtio_queue txqueue;
    unsigned char rxmemory[VIRTIO_QUEUEMEMORY];
    unsigned char txmemory[VIRTIO_QUEUEMEMORY];
    struct control rxbuffers[CONTROLBUFFERS];
    struct control txbuffers[CONTROLBUFFERS];
    unsigned int txnext;
    unsigned int txpending;

};

static struct base_driver driver;
static struct virtio_device device;
static struct port ports[PORTS];
static struct controlqueue controlqueue;
static unsigned int multiport;
static unsigned int nports;
static unsigned int ready;
static unsigned int msi;

static unsigned int rxindex(unsigned int id)
{

    return (id) ? id * 2 + 2 : 0;

}

static void sendcontrol(unsigned int id, unsigned short event, unsigned short value)
{

    struct control *control;

    while (virtio_pending(&controlqueue.txqueue))
    {

        virtio_pop(&controlqueue.txqueue);

        controlqueue.txpending--;

    }

    if (controlqueue.txpending == CONTROLBUFFERS)
        return;

    control = &controlqueue.txbuffers[controlqueue.txnext];
    control->id = virtio_le32(id);
    control->event = virtio_le16(event);
    control->value = virtio_le16(value);

    virtio_setdesc(&controlqueue.txqueue, controlqueue.txnext, control, sizeof (struct control), 0, 0);
    virtio_push(&controlqueue.txqueue, controlqueue.txnext);
    virtio_notify(&controlqueue.txqueue);

    controlqueue.txnext = (controlqueue.txnext + 1) % CONTROLBUFFERS;
    controlqueue.txpending++;

}

static void addport(unsigned int id)
{

    if (id < nports)
    {

        struct port *port = &ports[id];

        if (!port->added)
        {

            console_registerinterface(&port->consoleinterface);

            port->added = 1;

        }

        sendcontrol(id, CONTROL_PORTREADY, 1);
        sendcontrol(id, CONTROL_PORTOPEN, 1);

    }

    else
    {

        sendcontrol(id, CONTROL_PORTREADY, 0);

    }

}

static void removeport(unsigned int id)
{

    if (id < nports && ports[id].added)
    {

        console_unregisterinterface(&ports[id].consoleinterface);

        ports[id].added = 0;

    }

}

static void handlecontrol(void)
{

    while (virtio_pending(&controlqueue.rxqueue))
    {

        unsigned int length = virtio_usedlength(&controlqueue.rxqueue);
        unsigned int id = virtio_pop(&controlqueue.rxqueue);

        if (id >= CONTROLBUFFERS)
            continue;

        if (length >= sizeof (struct control))
        {

            struct control *control = &controlqueue.rxbuffers[id];

            switch (virtio_le16(control->event))
            {

            case CONTROL_DEVICEADD:
                addport(virtio_le32(control->id));

                break;

            case CONTROL_DEVICEREMOVE:
                removeport(virtio_le32(control->id));

                break;

            }

        }

        virtio_push(&controlqueue.rxqueue, id);

    }

    virtio_notify(&controlqueue.rxqueue);

}

static void handledata(struct port *port)
{

    while (virtio_pending(&port->rxqueue))
    {

        unsigned int length = virtio_usedlength(&port->rxqueue);
        unsigned int id = virtio_pop(&port->rxqueue);

        if (id >= RXBUFFERS)
            continue;

        if (port->added && length)
            console_notifydata(&port->consoleinterface, port->rxbuffers[id], (length < BUFFERSIZE) ? length : BUFFERSIZE);

        virtio_push(&port->rxqueue, id);

    }

    virtio_notify(&port->rxqueue);

}

static void handleirq(unsigned int irq)
{

    unsigned int i;

    if (!msi)
        virtio_getisr(&device);

    if (multiport)
        handlecontrol();

    for (i = 0; i < nports; i++)
        handledata(&ports[i]);

}

static void reclaim(struct port *port)
{

    while (virtio_pending(&port->txqueue))
    {

        virtio_pop(&port->txqueue);

        port->txpending--;

    }

}

static unsigned int waittransmit(struct port *port)
{

    unsigned int i;

    for (i = 0; i < ((port->stuck) ? 1 : TIMEOUT); i++)
    {

        reclaim(port);

        if (port->txpending < TXBUFFERS)
        {

            port->stuck = 0;

            return 1;

        }

    }

    port->stuck = 1;

    return 0;

}

static unsigned int send(struct port *port, void *buffer, unsigned int count)
{

    unsigned int offset = 0;

    if (!ready || !port->added)
        return 0;

    spinlock_acquire(&port->spinlock);

    while (offset < count && waittransmit(port))
    {

        unsigned int length = buffer_write(port->txbuffers[port->txnext], BUFFERSIZE, (char *)buffer + offset, count - offset, 0);

        virtio_setdesc(&port->txqueue, port->txnext, port->txbuffers[port->txnext], length, 0, 0);
        virtio_push(&port->txqueue, port->txnext);
        virtio_notify(&port->txqueue);

        port->txnext = (port->txnext + 1) % TXBUFFERS;
        port->txpending++;
        offset += length;

    }

    spinlock_release(&port->spinlock);

    return offset;

}

static unsigned int consoleinterface_send0(void *buffer, unsigned int count)
{

    return send(&ports[0], buffer, count);

}

static unsigned int consoleinterface_send1(void *buffer, unsigned int count)
{

    return send(&ports[1], buffer, count);

}

static unsigned int consoleinterface_send2(void *buffer, unsigned int count)
{

    return send(&ports[2], buffer, count);

}

static unsigned int consoleinterface_send3(void *buffer, unsigned int count)
{

    return send(&ports[3], buffer, count);

}

static unsigned int (*sends[PORTS])(void *buffer, unsigned int count) = {
    consoleinterface_send0,
    consoleinterface_send1,
    consoleinterface_send2,
    consoleinterface_send3
};

static unsigned int getmaxports(void)
{

    unsigned int value = 0;
    unsigned int i;

    for (i = 0; i < 4; i++)
        value |= (unsigned int)virtio_getconfig(&device, CONFIG_MAXPORTS + i) << (i * 8);

    return value;

}

static unsigned int setupport(struct port *port, unsigned int id)
{

    unsigned int i;

    if (!virtio_setqueue(&port->rxqueue, &device, rxindex(id), port->rxmemory) || port->rxqueue.size < RXBUFFERS)
        return 0;

    if (!virtio_setqueue(&port->txqueue, &device, rxindex(id) + 1, port->txmemory) || port->txqueue.size < TXBUFFERS)
        return 0;

    for (i = 0; i < RXBUFFERS; i++)
    {

        virtio_setdesc(&port->rxqueue, i, port->rxbuffers[i], BUFFERSIZE, VIRTIO_DESC_WRITE, 0);
        virtio_push(&port->rxqueue, i);

    }

    return 1;

}

static unsigned int setupcontrol(void)
{

    unsigned int i;

    if (!virtio_setqueue(&controlqueue.rxqueue, &device, QUEUE_CONTROLRX, controlqueue.rxmemory) || controlqueue.rxqueue.size < CONTROLBUFFERS)
        return 0;

    if (!virtio_setqueue(&controlqueue.txqueue, &device, QUEUE_CONTROLTX, controlqueue.txmemory) || controlqueue.txqueue.size < CONTROLBUFFERS)
        return 0;

    for (i = 0; i < CONTROLBUFFERS; i++)
    {

        virtio_setdesc(&controlqueue.rxqueue, i, &controlqueue.rxbuffers[i], sizeof (struct control), VIRTIO_DESC_WRITE, 0);
        virtio_push(&controlqueue.rxqueue, i);

    }

    return 1;

}

static void driver_init(unsigned int id)
{

    unsigned int i;

    for (i = 0; i < PORTS; i++)
    {

        console_initinterface(&ports[i].consoleinterface, sends[i]);
        spinlock_init(&ports[i].spinlock);

    }

}

static unsigned int driver_match(unsigned int type, unsigned int id)
{

    return virtio_match(type, id, VIRTIO_TYPE_CONSOLE);

}

static void driver_reset(unsigned int id)
{

    unsigned int features;
    unsigned int i;

    if (!virtio_setup(&device, id))
        return;

    features = virtio_negotiate(&device, FEATURE_MULTIPORT);

    if (device.failed)
        return;

    multiport = (features & FEATURE_MULTIPORT) != 0;
    nports = (multiport) ? getmaxports() : 1;

    if (nports > PORTS)
        nports = PORTS;

    if (!nports)
        return;

    if (multiport && !setupcontrol())
        return;

    for (i = 0; i < nports; i++)
    {

        ports[i].txnext = 0;
        ports[i].txpending = 0;
        ports[i].stuck = 0;
        ports[i].added = 0;

        if (!setupport(&ports[i], i))
            return;

    }

    controlqueue.txnext = 0;
    controlqueue.txpending = 0;
    ready = 1;

}

static void driver_attach(unsigned int id)
{

    unsigned int i;

    if (!ready)
        return;

    msi = virtio_setinterrupt(&device, rxindex(nports - 1) + 2, handleirq);

    virtio_setstatus(&device, VIRTIO_STATUS_DRIVEROK);

    for (i = 0; i < nports; i++)
        virtio_notify(&ports[i].rxqueue);

    if (multiport)
    {

        virtio_notify(&controlqueue.rxqueue);
        sendcontrol(CONTROL_NOPORT, CONTROL_DEVICEREADY, 1);

    }

    else
    {

        console_registerinterface(&ports[0].consoleinterface);

        ports[0].added = 1;

    }

}

static void driver_detach(unsigned int id)
{

    unsigned int i;

    if (!ready)
        return;

    for (i = 0; i < nports; i++)
        removeport(i);

    virtio_reset(&device);
    virtio_unsetinterrupt(&device, msi, handleirq);

    ready = 0;

}

void module_init(void)
{

    base_initdriver(&driver, "virtio-console", driver_init, driver_match, driver_reset, driver_attach, driver_detach);

}

void module_register(void)
{

    base_registerdriver(&driver);

}

void module_unregister(void)
{

    base_unregisterdriver(&driver);

}

