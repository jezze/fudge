#include <fudge.h>
#include <kernel.h>
#include <cpu.h>
#include <arch.h>
#include <modules/bus.h>
#include <modules/driver.h>
#include <modules/pci/pci.h>
#include <modules/pic/pic.h>
#include <modules/apic/apic.h>
#include "usb.h"

#define PAGESIZE                        0x1000
#define RINGSIZE                        (PAGESIZE / sizeof (struct trb))
#define CONTROLLERS                     2
#define DEVICES                         16
#define HUBPORTS                        15
#define HUBDEPTH                        5
#define SCRATCHPADS                     72
#define INTERFACES                      4
#define DEVICEPAGES                     (7 + BULKPAGES + INTERFACES)
#define REPORTSIZE                      512
#define BULKPAGES                       4
#define RECEIVES                        2
#define RECEIVESIZE                     (PAGESIZE / RECEIVES)
#define CONFIGURATIONS                  4
#define CONFIGURATIONSIZE               256
#define CLASS_HUB                       0x09
#define CLASS_VENDOR                    0xFF
#define PROTOCOL_VENDOR                 0xFF
#define CONTROLLERPAGES                 (CONTROLLERS * 4 + SCRATCHPADS)
#define PAGES                           (CONTROLLERPAGES + DEVICES * DEVICEPAGES)
#define LIMIT_POLL                      1000000
#define LIMIT_WAIT                      4000000
#define TIMEOUT_COMMAND                 500
#define TIMEOUT_CONTROL                 500
#define TIMEOUT_BULK                    2000
#define ERRORS                          5
#define TIMERIRQ                        0
#define DEBOUNCETICKS                   6
#define RESETTICKS                      3
#define RESETTRIES                      20
#define MMIOSIZE                        0x10000
#define CAP_LENGTH                      0x00
#define CAP_HCSPARAMS1                  0x04
#define CAP_HCSPARAMS2                  0x08
#define CAP_HCCPARAMS1                  0x10
#define CAP_HCCPARAMS1_CSZ              (1 << 2)
#define CAP_DBOFF                       0x14
#define CAP_RTSOFF                      0x18
#define OP_USBCMD                       0x00
#define OP_USBCMD_RS                    (1 << 0)
#define OP_USBCMD_HCRST                 (1 << 1)
#define OP_USBCMD_INTE                  (1 << 2)
#define OP_USBSTS                       0x04
#define OP_USBSTS_HCH                   (1 << 0)
#define OP_USBSTS_EINT                  (1 << 3)
#define OP_USBSTS_CNR                   (1 << 11)
#define OP_CRCR                         0x18
#define OP_DCBAAP                       0x30
#define OP_CONFIG                       0x38
#define OP_PORTSC                       0x400
#define PORTSC_CCS                      (1 << 0)
#define PORTSC_PED                      (1 << 1)
#define PORTSC_PR                       (1 << 4)
#define PORTSC_PRC                      (1 << 21)
#define PORTSC_CHANGES                  (0x7F << 17)
#define PORTSC_NEUTRAL                  ((1 << 0) | (1 << 3) | (0xF << 10) | (1 << 30) | (0xF << 5) | (1 << 9) | (0x3 << 14) | (0x7 << 25))
#define RT_MFINDEX                      0x00
#define RT_MFINDEX_MASK                 0x3FFF
#define RT_MFINDEX_MS                   8
#define IR_IMAN                         0x20
#define IR_IMAN_IP                      (1 << 0)
#define IR_IMAN_IE                      (1 << 1)
#define IR_IMOD                         0x24
#define IR_ERSTSZ                       0x28
#define IR_ERSTBA                       0x30
#define IR_ERDP                         0x38
#define IR_ERDP_EHB                     (1 << 3)
#define EXTCAP_LEGACY                   1
#define EXTCAP_LEGACY_BIOS              (1 << 16)
#define EXTCAP_LEGACY_OS                (1 << 24)
#define TRB_CYCLE                       (1 << 0)
#define TRB_LINK_TC                     (1 << 1)
#define TRB_ISP                         (1 << 2)
#define TRB_ED                          (1 << 2)
#define TRB_CHAIN                       (1 << 4)
#define TRB_IOC                         (1 << 5)
#define TRB_IDT                         (1 << 6)
#define TRB_DIR_IN                      (1 << 16)
#define TRB_TYPE(t)                     ((t) << 10)
#define TRB_GETTYPE(c)                  (((c) >> 10) & 0x3F)
#define TRB_NORMAL                      1
#define TRB_SETUP                       2
#define TRB_DATA                        3
#define TRB_STATUS                      4
#define TRB_LINK                        6
#define TRB_EVENTDATA                   7
#define TRB_ENABLESLOT                  9
#define TRB_DISABLESLOT                 10
#define TRB_ADDRESSDEVICE               11
#define TRB_CONFIGUREENDPOINT           12
#define TRB_EVALUATECONTEXT             13
#define TRB_RESETENDPOINT               14
#define TRB_STOPENDPOINT                15
#define TRB_SETDEQUEUE                  16
#define TRB_TRANSFEREVENT               32
#define TRB_COMMANDEVENT                33
#define TRB_PORTEVENT                   34
#define COMPLETION_SUCCESS              1
#define COMPLETION_SHORTPACKET          13
#define EP_STATE                        0x07
#define EP_STATE_HALTED                 2
#define EP_CONTROL                      4
#define EP_BULKOUT                      2
#define EP_BULKIN                       6
#define EP_INTERRUPTIN                  7
#define SPEED_FULL                      1
#define SPEED_LOW                       2
#define SPEED_HIGH                      3
#define SPEED_SUPER                     4
#define REQUEST_CLEARFEATURE            1
#define FEATURE_ENDPOINTHALT            0
#define REQUEST_GETDESCRIPTOR           6
#define REQUEST_SETCONFIGURATION        9
#define DESCRIPTOR_DEVICE               1
#define DESCRIPTOR_CONFIGURATION        2
#define DESCRIPTOR_INTERFACE            4
#define DESCRIPTOR_ENDPOINT             5
#define DESCRIPTOR_HID                  0x21
#define DESCRIPTOR_HUB                  0x29
#define DESCRIPTOR_SUPERHUB             0x2A
#define HUBDESCRIPTORSIZE               12
#define HUB_GETSTATUS                   0
#define HUB_CLEARFEATURE                1
#define HUB_SETFEATURE                  3
#define HUB_SETDEPTH                    12
#define HUB_PORT                        0x03
#define HUB_FEATURE_RESET               4
#define HUB_FEATURE_POWER               8
#define HUB_CHANGES                     8
#define HUB_STATUS_CONNECTED            (1 << 0)
#define HUB_STATUS_ENABLED              (1 << 1)
#define HUB_STATUS_RESET                (1 << 4)
#define HUB_STATUS_LOWSPEED             (1 << 9)
#define HUB_STATUS_HIGHSPEED            (1 << 10)
#define SLOT_HUB                        (1 << 26)

struct trb
{

    unsigned int parameter0;
    unsigned int parameter1;
    unsigned int status;
    unsigned int control;

};

struct trbring
{

    volatile struct trb *trbs;
    unsigned int index;
    unsigned int cycle;

};

struct interface
{

    unsigned int number;
    unsigned int class;
    unsigned int subclass;
    unsigned int protocol;
    unsigned int reportlength;
    unsigned int endpoint;
    unsigned int endpointsize;
    unsigned int endpointinterval;
    struct trbring interrupt;
    void (*callback)(unsigned int id, void *data, unsigned int count);
    unsigned char report[64];
    unsigned int reportcount;
    unsigned int pending;
    unsigned int halted;
    unsigned int errors;

};

struct hubport
{

    unsigned int pending;
    unsigned int due;

};

struct device
{

    struct controller *controller;
    struct device *parent;
    unsigned int parentport;
    unsigned int depth;
    unsigned int route;
    unsigned int translatorslot;
    unsigned int translatorport;
    unsigned int nhubports;
    unsigned int thinktime;
    unsigned int powerticks;
    struct hubport hubports[HUBPORTS + 1];
    unsigned int slot;
    unsigned int port;
    unsigned int speed;
    unsigned int maxpacket;
    unsigned int configuration;
    unsigned int bulkin;
    unsigned int bulkinsize;
    unsigned int bulkout;
    unsigned int bulkoutsize;
    unsigned char *input;
    unsigned char *output;
    unsigned char *buffer;
    unsigned char *bulkbuffer;
    struct trbring control;
    struct trbring bulkinring;
    struct trbring bulkoutring;
    struct interface interfaces[INTERFACES];
    unsigned int ninterfaces;
    unsigned char *receivebuffer;
    void (*receive)(unsigned int id, void *data, unsigned int count);
    unsigned int receiveid;
    unsigned int receiving;
    unsigned int receivenext;
    unsigned int receivecount[RECEIVES];
    unsigned int receivedone[RECEIVES];
    unsigned int receivequeued[RECEIVES];
    unsigned int receivehalted;
    unsigned int receiveerrors;

};

struct result
{

    unsigned int done;
    unsigned int code;
    unsigned int slot;
    unsigned int length;
    unsigned int ed;

};

struct controller
{

    unsigned int pciid;
    unsigned int irq;
    unsigned int msi;
    unsigned int firstpage;
    unsigned long mmio;
    unsigned long op;
    unsigned long rt;
    unsigned long db;
    unsigned int contextsize;
    unsigned int ports;
    volatile unsigned int *dcbaa;
    struct trbring command;
    struct trbring event;
    struct result commandresult;
    struct result transferresult;
    unsigned char portchanges[256];
    unsigned int porttimes[256];

};

static struct base_bus bus;
static struct spinlock spinlock;
static unsigned char memory[(PAGES + 1) * PAGESIZE];
static unsigned char *pages;
static struct controller controllers[CONTROLLERS];
static unsigned int ncontrollers;
static unsigned int controllerpages;
static struct device devices[DEVICES];
static struct {struct device *hub; unsigned int port; unsigned int tries;} resetting;
static unsigned int hotplugging;
static unsigned int ticks;
/* the features that clear the bits of a port's changes, the last three are only on usb 3 hubs */
static unsigned char changefeatures[HUB_CHANGES] = {16, 17, 18, 19, 20, 29, 25, 26};

static unsigned int gethigh(void *address)
{

    return ((unsigned long)address >> 16) >> 16;

}

static unsigned int read32(unsigned long address)
{

    return *(volatile unsigned int *)address;

}

static void write32(unsigned long address, unsigned int value)
{

    *(volatile unsigned int *)address = value;

}

static void write64(unsigned long address, void *value, unsigned int flags)
{

    write32(address, (unsigned long)value | flags);
    write32(address + 4, gethigh(value));

}

static void *getpage(unsigned int index)
{

    void *page = pages + index * PAGESIZE;

    buffer_clear(page, PAGESIZE);

    return page;

}

static void initring(struct trbring *ring, void *page)
{

    ring->trbs = page;
    ring->index = 0;
    ring->cycle = 1;

}

static void enqueue(struct trbring *ring, unsigned int parameter0, unsigned int parameter1, unsigned int status, unsigned int control)
{

    volatile struct trb *trb = &ring->trbs[ring->index];

    trb->parameter0 = parameter0;
    trb->parameter1 = parameter1;
    trb->status = status;
    trb->control = control | ring->cycle;

    ring->index++;

    if (ring->index == RINGSIZE - 1)
    {

        volatile struct trb *link = &ring->trbs[ring->index];

        link->parameter0 = (unsigned long)ring->trbs;
        link->parameter1 = gethigh((void *)ring->trbs);
        link->status = 0;
        link->control = TRB_TYPE(TRB_LINK) | TRB_LINK_TC | (control & TRB_CHAIN) | ring->cycle;

        ring->index = 0;
        ring->cycle ^= 1;

    }

}

static void ringdoorbell(struct controller *controller, unsigned int slot, unsigned int target)
{

    write32(controller->db + slot * 4, target);

}

static struct device *finddevice(struct controller *controller, unsigned int slot)
{

    unsigned int i;

    for (i = 0; i < DEVICES; i++)
    {

        if (devices[i].slot && devices[i].controller == controller && devices[i].slot == slot)
            return &devices[i];

    }

    return 0;

}

static struct device *getdevice(unsigned int id)
{

    unsigned int index = id / 4 - 1;

    return (id >= 4 && index < DEVICES && devices[index].slot) ? &devices[index] : 0;

}

static unsigned int getid(struct device *device, unsigned int interface)
{

    return (device - devices + 1) * 4 + interface;

}

static unsigned char *getreportbuffer(struct device *device, unsigned int index)
{

    return device->buffer + PAGESIZE / 2 + index * REPORTSIZE;

}

static void queueinterrupt(struct device *device, unsigned int index)
{

    struct interface *interface = &device->interfaces[index];
    unsigned char *buffer = getreportbuffer(device, index);

    enqueue(&interface->interrupt, (unsigned long)buffer, gethigh(buffer), interface->endpointsize, TRB_TYPE(TRB_NORMAL) | TRB_IOC | TRB_ISP);
    ringdoorbell(device->controller, device->slot, interface->endpoint);

}

static void queuereceive(struct device *device, unsigned int index)
{

    unsigned char *buffer = device->receivebuffer + index * RECEIVESIZE;

    device->receivequeued[index] = 1;

    enqueue(&device->bulkinring, (unsigned long)buffer, gethigh(buffer), RECEIVESIZE, TRB_TYPE(TRB_NORMAL) | TRB_CHAIN);
    enqueue(&device->bulkinring, index, 0, 0, TRB_TYPE(TRB_EVENTDATA) | TRB_IOC);
    ringdoorbell(device->controller, device->slot, device->bulkin);

}

static void handletransfer(struct controller *controller, volatile struct trb *trb)
{

    unsigned int slot = trb->control >> 24;
    unsigned int endpoint = (trb->control >> 16) & 0x1F;
    unsigned int code = trb->status >> 24;
    unsigned int remaining = trb->status & 0xFFFFFF;
    unsigned int ok = code == COMPLETION_SUCCESS || code == COMPLETION_SHORTPACKET;
    struct device *device = finddevice(controller, slot);
    unsigned int i;

    if (device && device->receiving && endpoint == device->bulkin)
    {

        unsigned int index = trb->parameter0 % RECEIVES;

        if (!ok)
        {

            device->receivehalted = 1;

        }

        else if (trb->control & TRB_ED)
        {

            device->receivequeued[index] = 0;
            device->receiveerrors = 0;
            device->receivecount[index] = (remaining > RECEIVESIZE) ? RECEIVESIZE : remaining;
            device->receivedone[index] = 1;

        }

        return;

    }

    for (i = 0; device && i < device->ninterfaces; i++)
    {

        struct interface *interface = &device->interfaces[i];

        if (interface->endpoint && endpoint == interface->endpoint)
        {

            if (ok && interface->callback)
            {

                unsigned int count = interface->endpointsize - remaining;

                interface->reportcount = (count > sizeof (interface->report)) ? sizeof (interface->report) : count;
                interface->pending = 1;

                buffer_copy(interface->report, getreportbuffer(device, i), interface->reportcount);

            }

            if (ok)
            {

                interface->errors = 0;

                queueinterrupt(device, i);

            }

            else
            {

                interface->halted = 1;

            }

            return;

        }

    }

    controller->transferresult.code = code;
    controller->transferresult.slot = slot;
    controller->transferresult.length = remaining;
    controller->transferresult.ed = trb->control & TRB_ED;
    controller->transferresult.done = 1;

}

static void handlecommand(struct controller *controller, volatile struct trb *trb)
{

    controller->commandresult.code = trb->status >> 24;
    controller->commandresult.slot = trb->control >> 24;
    controller->commandresult.done = 1;

}

static void process(struct controller *controller)
{

    struct trbring *event = &controller->event;
    unsigned int handled = 0;

    while ((event->trbs[event->index].control & TRB_CYCLE) == event->cycle)
    {

        volatile struct trb *trb = &event->trbs[event->index];

        switch (TRB_GETTYPE(trb->control))
        {

        case TRB_TRANSFEREVENT:
            handletransfer(controller, trb);

            break;

        case TRB_COMMANDEVENT:
            handlecommand(controller, trb);

            break;

        case TRB_PORTEVENT:
            controller->portchanges[trb->parameter0 >> 24] = 1;
            controller->porttimes[trb->parameter0 >> 24] = ticks;

            break;

        }

        event->index++;

        if (event->index == RINGSIZE)
        {

            event->index = 0;
            event->cycle ^= 1;

        }

        handled = 1;

    }

    if (handled)
        write64(controller->rt + IR_ERDP, (void *)&event->trbs[event->index], IR_ERDP_EHB);

}

static void recover(void);
static void hotplug(void);

static void deliverreceives(struct device *device)
{

    while (device->receiving)
    {

        void (*callback)(unsigned int id, void *data, unsigned int count) = 0;
        unsigned int index;
        unsigned int count;
        unsigned int id;

        spinlock_acquire(&spinlock);

        index = device->receivenext;

        if (!device->slot || !device->receiving || !device->receivedone[index])
        {

            spinlock_release(&spinlock);

            return;

        }

        callback = device->receive;
        count = device->receivecount[index];
        id = device->receiveid;
        device->receivedone[index] = 0;
        device->receivenext = (index + 1) % RECEIVES;

        spinlock_release(&spinlock);

        if (callback && count)
            callback(id, device->receivebuffer + index * RECEIVESIZE, count);

        spinlock_acquire(&spinlock);

        if (device->slot && device->receiving)
            queuereceive(device, index);

        spinlock_release(&spinlock);

    }

}

static void deliver(void)
{

    unsigned int i;
    unsigned int k;

    for (i = 0; i < DEVICES; i++)
    {

        for (k = 0; k < INTERFACES; k++)
        {

            struct device *device = &devices[i];
            struct interface *interface = &device->interfaces[k];
            void (*callback)(unsigned int id, void *data, unsigned int count) = 0;
            unsigned char report[64];
            unsigned int count = 0;
            unsigned int id = 0;

            spinlock_acquire(&spinlock);

            if (device->slot && k < device->ninterfaces && interface->pending && interface->callback)
            {

                callback = interface->callback;
                count = interface->reportcount;
                id = getid(device, k);

                buffer_copy(report, interface->report, count);

            }

            interface->pending = 0;

            spinlock_release(&spinlock);

            if (callback)
                callback(id, report, count);

        }

        deliverreceives(&devices[i]);

    }

}

static void runhotplug(void)
{

    unsigned int run;

    spinlock_acquire(&spinlock);

    run = !hotplugging;
    hotplugging = 1;

    spinlock_release(&spinlock);

    if (!run)
        return;

    recover();
    hotplug();
    spinlock_acquire(&spinlock);

    hotplugging = 0;

    spinlock_release(&spinlock);

}

static void handleirq(unsigned int irq)
{

    unsigned int i;

    spinlock_acquire(&spinlock);

    for (i = 0; i < ncontrollers; i++)
    {

        struct controller *controller = &controllers[i];

        write32(controller->op + OP_USBSTS, OP_USBSTS_EINT);
        write32(controller->rt + IR_IMAN, read32(controller->rt + IR_IMAN) | IR_IMAN_IP);
        process(controller);

    }

    spinlock_release(&spinlock);
    deliver();
    runhotplug();

}

static void handletick(unsigned int irq)
{

    spinlock_acquire(&spinlock);

    ticks++;

    spinlock_release(&spinlock);
    deliver();
    runhotplug();

}

/* the controller's own clock counts in eighths of a millisecond, the loop limit is for a controller that stopped */
static unsigned int waitresult(struct controller *controller, struct result *result, unsigned int timeout)
{

    unsigned int last = read32(controller->rt + RT_MFINDEX);
    unsigned int elapsed = 0;
    unsigned int i;

    for (i = 0; i < LIMIT_WAIT && elapsed < timeout * RT_MFINDEX_MS; i++)
    {

        unsigned int now = read32(controller->rt + RT_MFINDEX);

        process(controller);

        if (result->done)
            return 1;

        elapsed += (now - last) & RT_MFINDEX_MASK;
        last = now;

    }

    return 0;

}

static unsigned int runcommand(struct controller *controller, void *parameter, unsigned int control)
{

    controller->commandresult.done = 0;

    enqueue(&controller->command, (unsigned long)parameter, gethigh(parameter), 0, control);
    ringdoorbell(controller, 0, 0);

    return waitresult(controller, &controller->commandresult, TIMEOUT_COMMAND) && controller->commandresult.code == COMPLETION_SUCCESS;

}

static void recoverendpoint(struct device *device, unsigned int dci, struct trbring *ring);

static unsigned int runcontrol(struct device *device, unsigned char type, unsigned char request, unsigned short value, unsigned short index, unsigned short length, void *data)
{

    if (length <= PAGESIZE / 2)
    {

        struct result *result = &device->controller->transferresult;
        unsigned int in = type & USB_REQUEST_IN;

        if (data && !in)
            buffer_copy(device->buffer, data, length);

        result->done = 0;

        enqueue(&device->control, type | (request << 8) | ((unsigned int)value << 16), index | ((unsigned int)length << 16), 8, TRB_TYPE(TRB_SETUP) | TRB_IDT | ((length) ? ((in) ? (3 << 16) : (2 << 16)) : 0));

        if (length)
            enqueue(&device->control, (unsigned long)device->buffer, gethigh(device->buffer), length, TRB_TYPE(TRB_DATA) | ((in) ? TRB_DIR_IN : 0));

        enqueue(&device->control, 0, 0, 0, TRB_TYPE(TRB_STATUS) | TRB_IOC | ((length && in) ? 0 : TRB_DIR_IN));
        ringdoorbell(device->controller, device->slot, 1);

        if (waitresult(device->controller, result, TIMEOUT_CONTROL) && result->code == COMPLETION_SUCCESS)
        {

            if (data && in)
                buffer_copy(data, device->buffer, length);

            return 1;

        }

        recoverendpoint(device, 1, &device->control);

    }

    return 0;

}

static unsigned int getendpointstate(struct device *device, unsigned int dci)
{

    volatile unsigned int *endpoint = (volatile unsigned int *)(device->output + dci * device->controller->contextsize);

    return endpoint[0] & EP_STATE;

}

/* an endpoint is halted by an error, or still running after a timeout; what was queued is skipped, and the device has to forget the error too */
static void recoverendpoint(struct device *device, unsigned int dci, struct trbring *ring)
{

    unsigned int halted = getendpointstate(device, dci) == EP_STATE_HALTED;
    unsigned int target = (device->slot << 24) | (dci << 16);
    unsigned long dequeue = (unsigned long)&ring->trbs[ring->index] | ring->cycle;

    runcommand(device->controller, 0, TRB_TYPE((halted) ? TRB_RESETENDPOINT : TRB_STOPENDPOINT) | target);
    runcommand(device->controller, (void *)dequeue, TRB_TYPE(TRB_SETDEQUEUE) | target);

    if (halted && dci > 1)
        runcontrol(device, USB_REQUEST_OUT | USB_REQUEST_STANDARD | USB_REQUEST_ENDPOINT, REQUEST_CLEARFEATURE, FEATURE_ENDPOINTHALT, (dci >> 1) | ((dci & 1) ? 0x80 : 0), 0, 0);

}

static void recoverinterrupt(struct device *device, unsigned int index)
{

    struct interface *interface = &device->interfaces[index];

    spinlock_acquire(&spinlock);

    if (device->slot && interface->halted)
    {

        interface->halted = 0;

        if (interface->errors < ERRORS)
        {

            interface->errors++;

            recoverendpoint(device, interface->endpoint, &interface->interrupt);
            queueinterrupt(device, index);

        }

    }

    spinlock_release(&spinlock);

}

static void recoverreceive(struct device *device)
{

    spinlock_acquire(&spinlock);

    if (device->slot && device->receivehalted)
    {

        device->receivehalted = 0;

        if (device->receiveerrors < ERRORS)
        {

            unsigned int i;

            device->receiveerrors++;

            recoverendpoint(device, device->bulkin, &device->bulkinring);

            for (i = 0; i < RECEIVES; i++)
            {

                unsigned int index = (device->receivenext + i) % RECEIVES;

                if (device->receivequeued[index])
                    queuereceive(device, index);

            }

        }

    }

    spinlock_release(&spinlock);

}

static void recover(void)
{

    unsigned int i;
    unsigned int k;

    for (i = 0; i < DEVICES; i++)
    {

        for (k = 0; k < INTERFACES; k++)
            recoverinterrupt(&devices[i], k);

        recoverreceive(&devices[i]);

    }

}

static volatile unsigned int *getinputcontext(struct device *device, unsigned int index)
{

    return (volatile unsigned int *)(device->input + index * device->controller->contextsize);

}

static unsigned int getdefaultpacket(unsigned int speed)
{

    switch (speed)
    {

    case SPEED_FULL:
    case SPEED_LOW:
        return 8;

    case SPEED_HIGH:
        return 64;

    default:
        return 512;

    }

}

static unsigned int addressdevice(struct device *device)
{

    volatile unsigned int *control = getinputcontext(device, 0);
    volatile unsigned int *slot = getinputcontext(device, 1);
    volatile unsigned int *ep0 = getinputcontext(device, 2);

    control[1] = (1 << 0) | (1 << 1);
    slot[0] = device->route | (device->speed << 20) | (1 << 27);
    slot[1] = device->port << 16;
    slot[2] = device->translatorslot | (device->translatorport << 8);
    ep0[1] = (3 << 1) | (EP_CONTROL << 3) | (device->maxpacket << 16);
    ep0[2] = (unsigned long)device->control.trbs | 1;
    ep0[3] = gethigh((void *)device->control.trbs);
    ep0[4] = 8;

    device->controller->dcbaa[device->slot * 2] = (unsigned long)device->output;
    device->controller->dcbaa[device->slot * 2 + 1] = gethigh(device->output);

    return runcommand(device->controller, device->input, TRB_TYPE(TRB_ADDRESSDEVICE) | (device->slot << 24));

}

static unsigned int updatemaxpacket(struct device *device, unsigned int maxpacket)
{

    volatile unsigned int *control = getinputcontext(device, 0);
    volatile unsigned int *ep0 = getinputcontext(device, 2);

    device->maxpacket = maxpacket;
    control[0] = 0;
    control[1] = (1 << 1);
    ep0[1] = (3 << 1) | (EP_CONTROL << 3) | (maxpacket << 16);

    return runcommand(device->controller, device->input, TRB_TYPE(TRB_EVALUATECONTEXT) | (device->slot << 24));

}

static unsigned int getinterval(struct device *device, unsigned int interval)
{

    if (device->speed == SPEED_FULL || device->speed == SPEED_LOW)
    {

        unsigned int units = interval * 8;
        unsigned int exponent = 0;

        while ((2u << exponent) <= units)
            exponent++;

        return (exponent < 3) ? 3 : (exponent > 10) ? 10 : exponent;

    }

    return (interval) ? ((interval - 1 > 15) ? 15 : interval - 1) : 0;

}

static void parseconfiguration(struct device *device, unsigned char *data, unsigned int length)
{

    struct interface *interface = 0;
    unsigned int offset = 0;

    while (offset + 2 <= length && data[offset])
    {

        unsigned char *descriptor = data + offset;

        if (descriptor[1] == DESCRIPTOR_INTERFACE)
        {

            interface = 0;

            if (descriptor[3] == 0 && device->ninterfaces < INTERFACES)
            {

                interface = &device->interfaces[device->ninterfaces++];
                interface->number = descriptor[2];
                interface->class = descriptor[5];
                interface->subclass = descriptor[6];
                interface->protocol = descriptor[7];

            }

        }

        else if (descriptor[1] == DESCRIPTOR_HID && descriptor[0] >= 9)
        {

            if (interface)
                interface->reportlength = descriptor[7] | (descriptor[8] << 8);

        }

        else if (descriptor[1] == DESCRIPTOR_ENDPOINT)
        {

            unsigned int in = descriptor[2] & 0x80;
            unsigned int dci = (descriptor[2] & 0x0F) * 2 + ((in) ? 1 : 0);
            unsigned int size = (descriptor[4] | (descriptor[5] << 8)) & 0x7FF;

            switch (descriptor[3] & 0x03)
            {

            case 2:
                if (in && !device->bulkin)
                {

                    device->bulkin = dci;
                    device->bulkinsize = size;

                }

                if (!in && !device->bulkout)
                {

                    device->bulkout = dci;
                    device->bulkoutsize = size;

                }

                break;

            case 3:
                if (interface && in && !interface->endpoint)
                {

                    interface->endpoint = dci;
                    interface->endpointsize = (size > REPORTSIZE) ? REPORTSIZE : size;
                    interface->endpointinterval = getinterval(device, descriptor[6]);

                }

                break;

            }

        }

        offset += descriptor[0];

    }

}

static void setendpoint(struct device *device, unsigned int dci, unsigned int type, unsigned int size, unsigned int interval, struct trbring *ring)
{

    volatile unsigned int *endpoint = getinputcontext(device, dci + 1);

    endpoint[0] = interval << 16;
    endpoint[1] = (3 << 1) | (type << 3) | (size << 16);
    endpoint[2] = (unsigned long)ring->trbs | 1;
    endpoint[3] = gethigh((void *)ring->trbs);
    endpoint[4] = (type == EP_INTERRUPTIN) ? size | (size << 16) : size;

}

static unsigned int configureendpoints(struct device *device)
{

    volatile unsigned int *control = getinputcontext(device, 0);
    volatile unsigned int *slot = getinputcontext(device, 1);
    unsigned int last = 1;
    unsigned int i;

    control[0] = 0;
    control[1] = (1 << 0);

    for (i = 0; i < device->ninterfaces; i++)
    {

        struct interface *interface = &device->interfaces[i];

        if (!interface->endpoint)
            continue;

        setendpoint(device, interface->endpoint, EP_INTERRUPTIN, interface->endpointsize, interface->endpointinterval, &interface->interrupt);

        control[1] |= 1 << interface->endpoint;
        last = (interface->endpoint > last) ? interface->endpoint : last;

    }

    if (device->bulkin)
    {

        setendpoint(device, device->bulkin, EP_BULKIN, device->bulkinsize, 0, &device->bulkinring);

        control[1] |= 1 << device->bulkin;
        last = (device->bulkin > last) ? device->bulkin : last;

    }

    if (device->bulkout)
    {

        setendpoint(device, device->bulkout, EP_BULKOUT, device->bulkoutsize, 0, &device->bulkoutring);

        control[1] |= 1 << device->bulkout;
        last = (device->bulkout > last) ? device->bulkout : last;

    }

    if (last == 1)
        return 1;

    slot[0] = (slot[0] & ~(0x1F << 27)) | (last << 27);

    if (device->nhubports)
    {

        slot[0] |= SLOT_HUB;
        slot[1] |= device->nhubports << 24;
        slot[2] |= device->thinktime << 16;

    }

    return runcommand(device->controller, device->input, TRB_TYPE(TRB_CONFIGUREENDPOINT) | (device->slot << 24));

}

static unsigned int readconfiguration(struct device *device, unsigned int index, unsigned char *configuration, unsigned int size)
{

    unsigned int length;

    if (!runcontrol(device, USB_REQUEST_IN, REQUEST_GETDESCRIPTOR, (DESCRIPTOR_CONFIGURATION << 8) | index, 0, 9, configuration))
        return 0;

    length = configuration[2] | (configuration[3] << 8);

    if (length > size)
        length = size;

    if (!runcontrol(device, USB_REQUEST_IN, REQUEST_GETDESCRIPTOR, (DESCRIPTOR_CONFIGURATION << 8) | index, 0, length, configuration))
        return 0;

    return length;

}

static unsigned int isvendor(unsigned char *configuration, unsigned int length)
{

    unsigned int offset = 0;

    while (offset + 9 <= length && configuration[offset])
    {

        unsigned char *descriptor = configuration + offset;

        if (descriptor[1] == DESCRIPTOR_INTERFACE)
            return descriptor[5] == CLASS_VENDOR || descriptor[7] == PROTOCOL_VENDOR;

        offset += descriptor[0];

    }

    return 0;

}

static unsigned int readhub(struct device *device)
{

    unsigned int super = device->speed >= SPEED_SUPER;
    unsigned int ready = !super || runcontrol(device, USB_REQUEST_OUT | USB_REQUEST_CLASS | USB_REQUEST_DEVICE, HUB_SETDEPTH, device->depth, 0, 0, 0);
    unsigned char descriptor[HUBDESCRIPTORSIZE];

    if (ready && runcontrol(device, USB_REQUEST_IN | USB_REQUEST_CLASS | USB_REQUEST_DEVICE, REQUEST_GETDESCRIPTOR, ((super) ? DESCRIPTOR_SUPERHUB : DESCRIPTOR_HUB) << 8, 0, HUBDESCRIPTORSIZE, descriptor))
    {

        device->nhubports = (descriptor[2] > HUBPORTS) ? HUBPORTS : descriptor[2];
        device->thinktime = (device->speed == SPEED_HIGH) ? (descriptor[3] >> 5) & 3 : 0;
        device->powerticks = descriptor[5] / 8 + 1;

        return 1;

    }

    return 0;

}

static unsigned int setupdevice(struct device *device)
{

    if (addressdevice(device))
    {

        unsigned char descriptor[18];
        unsigned char configuration[CONFIGURATIONSIZE];
        unsigned int length = 0;
        unsigned int count;
        unsigned int i;

        if (!runcontrol(device, USB_REQUEST_IN, REQUEST_GETDESCRIPTOR, DESCRIPTOR_DEVICE << 8, 0, 8, descriptor))
            return 0;

        if (descriptor[7] && descriptor[7] != device->maxpacket && device->speed < 4)
        {

            if (!updatemaxpacket(device, descriptor[7]))
                return 0;

        }

        if (!runcontrol(device, USB_REQUEST_IN, REQUEST_GETDESCRIPTOR, DESCRIPTOR_DEVICE << 8, 0, 18, descriptor))
            return 0;

        count = (descriptor[17] > CONFIGURATIONS) ? CONFIGURATIONS : descriptor[17];

        for (i = 0; i < count; i++)
        {

            length = readconfiguration(device, i, configuration, CONFIGURATIONSIZE);

            if (length && !isvendor(configuration, length))
                break;

        }

        if (i == count || !length)
            length = readconfiguration(device, 0, configuration, CONFIGURATIONSIZE);

        if (!length)
            return 0;

        parseconfiguration(device, configuration, length);

        if (!runcontrol(device, USB_REQUEST_OUT, REQUEST_SETCONFIGURATION, configuration[5], 0, 0, 0))
            return 0;

        if (device->interfaces[0].class == CLASS_HUB && !readhub(device))
            return 0;

        return configureendpoints(device);

    }

    return 0;

}

static unsigned int resetport(struct controller *controller, unsigned int port)
{

    unsigned long portsc = controller->op + OP_PORTSC + (port - 1) * 0x10;

    if (!(read32(portsc) & PORTSC_CCS))
    {

        write32(portsc, (read32(portsc) & PORTSC_NEUTRAL) | PORTSC_CHANGES);

        return 0;

    }

    if (!(read32(portsc) & PORTSC_PED))
    {

        unsigned int i;

        write32(portsc, (read32(portsc) & PORTSC_NEUTRAL) | PORTSC_PR);

        for (i = 0; i < LIMIT_POLL && !(read32(portsc) & PORTSC_PRC); i++);

    }

    write32(portsc, (read32(portsc) & PORTSC_NEUTRAL) | PORTSC_CHANGES);

    return (read32(portsc) & PORTSC_PED) ? (read32(portsc) >> 10) & 0x0F : 0;

}

static void disableslot(struct controller *controller, unsigned int slot)
{

    runcommand(controller, 0, TRB_TYPE(TRB_DISABLESLOT) | (slot << 24));

    controller->dcbaa[slot * 2] = 0;
    controller->dcbaa[slot * 2 + 1] = 0;

}

static struct device *findport(struct controller *controller, unsigned int port)
{

    unsigned int i;

    for (i = 0; i < DEVICES; i++)
    {

        if (devices[i].slot && !devices[i].parent && devices[i].controller == controller && devices[i].port == port)
            return &devices[i];

    }

    return 0;

}

static void schedulehubport(struct device *hub, unsigned int port, unsigned int delay)
{

    struct hubport *hubport = &hub->hubports[port];

    if (!hubport->pending)
    {

        hubport->pending = 1;
        hubport->due = ticks + delay;

    }

}

static void onhubreport(unsigned int id, void *data, unsigned int count)
{

    struct device *hub = getdevice(id);
    unsigned char *changes = data;
    unsigned int port;

    spinlock_acquire(&spinlock);

    for (port = 1; hub && port <= hub->nhubports && port < count * 8; port++)
    {

        if (changes[port >> 3] & (1 << (port & 7)))
            schedulehubport(hub, port, DEBOUNCETICKS);

    }

    spinlock_release(&spinlock);

}

static void starthub(struct device *hub)
{

    unsigned int port;

    if (hub->interfaces[0].endpoint)
    {

        hub->interfaces[0].callback = onhubreport;

        queueinterrupt(hub, 0);

    }

    for (port = 1; port <= hub->nhubports; port++)
    {

        runcontrol(hub, USB_REQUEST_OUT | USB_REQUEST_CLASS | HUB_PORT, HUB_SETFEATURE, HUB_FEATURE_POWER, port, 0, 0);
        schedulehubport(hub, port, hub->powerticks + DEBOUNCETICKS);

    }

}

static void setparent(struct device *device, struct device *hub, unsigned int port)
{

    device->parent = hub;
    device->parentport = port;
    device->depth = hub->depth + 1;
    device->route = hub->route | (port << (hub->depth * 4));

    if (device->speed == SPEED_FULL || device->speed == SPEED_LOW)
    {

        device->translatorslot = (hub->speed == SPEED_HIGH) ? hub->slot : hub->translatorslot;
        device->translatorport = (hub->speed == SPEED_HIGH) ? port : hub->translatorport;

    }

}

static struct device *createdevice(struct controller *controller, struct device *hub, unsigned int port, unsigned int speed)
{

    unsigned int index;

    for (index = 0; index < DEVICES && devices[index].slot; index++);

    if (index < DEVICES && runcommand(controller, 0, TRB_TYPE(TRB_ENABLESLOT)))
    {

        struct device *device = &devices[index];
        unsigned int page = CONTROLLERPAGES + index * DEVICEPAGES;
        unsigned int i;

        buffer_clear(device, sizeof (struct device));

        device->controller = controller;
        device->port = (hub) ? hub->port : port;
        device->speed = speed;
        device->maxpacket = getdefaultpacket(speed);
        device->input = getpage(page + 0);
        device->output = getpage(page + 1);
        device->buffer = getpage(page + 3);
        device->bulkbuffer = getpage(page + 6);
        device->receivebuffer = getpage(page + 6 + BULKPAGES + INTERFACES);

        for (i = 1; i < BULKPAGES; i++)
            getpage(page + 6 + i);

        initring(&device->control, getpage(page + 2));
        initring(&device->bulkinring, getpage(page + 4));
        initring(&device->bulkoutring, getpage(page + 5));

        for (i = 0; i < INTERFACES; i++)
            initring(&device->interfaces[i].interrupt, getpage(page + 6 + BULKPAGES + i));

        if (hub)
            setparent(device, hub, port);

        device->slot = controller->commandresult.slot;

        if (setupdevice(device))
        {

            if (device->nhubports)
                starthub(device);

            return device;

        }

        disableslot(controller, device->slot);

        device->slot = 0;

    }

    return 0;

}

static struct device *enumerateport(struct controller *controller, unsigned int port)
{

    unsigned int speed = resetport(controller, port);

    return (speed) ? createdevice(controller, 0, port, speed) : 0;

}

static void enumerate(struct controller *controller)
{

    unsigned int port;

    for (port = 1; port <= controller->ports; port++)
        enumerateport(controller, port);

}

static void attachdevice(struct device *device)
{

    unsigned int i;

    for (i = 0; i < device->ninterfaces; i++)
        base_attachdevice(USB_BUS, getid(device, i));

}

static void removedevice(struct device *device)
{

    unsigned int i;

    for (i = 0; i < DEVICES; i++)
    {

        if (devices[i].slot && devices[i].parent == device)
            removedevice(&devices[i]);

    }

    spinlock_acquire(&spinlock);

    if (resetting.hub == device)
        resetting.hub = 0;

    for (i = 0; i < device->ninterfaces; i++)
        device->interfaces[i].callback = 0;

    spinlock_release(&spinlock);

    for (i = 0; i < device->ninterfaces; i++)
        base_detachdevice(USB_BUS, getid(device, i));

    spinlock_acquire(&spinlock);
    disableslot(device->controller, device->slot);

    device->slot = 0;

    spinlock_release(&spinlock);

}

static void hotplugport(struct controller *controller, unsigned int port)
{

    unsigned long portsc = controller->op + OP_PORTSC + (port - 1) * 0x10;
    struct device *removed = 0;
    struct device *added = 0;

    spinlock_acquire(&spinlock);

    if (controller->portchanges[port])
    {

        struct device *device = findport(controller, port);
        unsigned int connected = read32(portsc) & PORTSC_CCS;

        if (device || !connected || ticks - controller->porttimes[port] >= DEBOUNCETICKS)
        {

            controller->portchanges[port] = 0;

            if (device && !connected)
                removed = device;

            if (!device && connected)
                added = enumerateport(controller, port);

            write32(portsc, (read32(portsc) & PORTSC_NEUTRAL) | PORTSC_CHANGES);

        }

    }

    spinlock_release(&spinlock);

    if (removed)
        removedevice(removed);

    if (added)
        attachdevice(added);

}

static struct device *findhubport(struct device *hub, unsigned int port)
{

    unsigned int i;

    for (i = 0; i < DEVICES; i++)
    {

        if (devices[i].slot && devices[i].parent == hub && devices[i].parentport == port)
            return &devices[i];

    }

    return 0;

}

static unsigned int getchildspeed(struct device *hub, unsigned int state)
{

    if (hub->speed >= SPEED_SUPER)
        return SPEED_SUPER;

    if (state & HUB_STATUS_LOWSPEED)
        return SPEED_LOW;

    return (state & HUB_STATUS_HIGHSPEED) ? SPEED_HIGH : SPEED_FULL;

}

static void clearchanges(struct device *hub, unsigned int port, unsigned int changes)
{

    unsigned int i;

    for (i = 0; i < HUB_CHANGES; i++)
    {

        if (changes & (1 << i))
            runcontrol(hub, USB_REQUEST_OUT | USB_REQUEST_CLASS | HUB_PORT, HUB_CLEARFEATURE, changefeatures[i], port, 0, 0);

    }

}

/* a device answers address 0 between its reset and its new address, so only one port is reset at a time */
static struct device *resethubport(struct device *hub, unsigned int port, unsigned int state)
{

    if (resetting.hub == hub && resetting.port == port)
    {

        if ((state & HUB_STATUS_RESET) && resetting.tries < RESETTRIES)
        {

            resetting.tries++;

            schedulehubport(hub, port, RESETTICKS);

        }

        else
        {

            resetting.hub = 0;

            if ((state & HUB_STATUS_ENABLED) && hub->depth < HUBDEPTH)
                return createdevice(hub->controller, hub, port, getchildspeed(hub, state));

        }

    }

    else if (resetting.hub)
    {

        schedulehubport(hub, port, RESETTICKS);

    }

    else if (runcontrol(hub, USB_REQUEST_OUT | USB_REQUEST_CLASS | HUB_PORT, HUB_SETFEATURE, HUB_FEATURE_RESET, port, 0, 0))
    {

        resetting.hub = hub;
        resetting.port = port;
        resetting.tries = 0;

        schedulehubport(hub, port, RESETTICKS);

    }

    return 0;

}

static void hotplughubport(struct device *hub, unsigned int port)
{

    struct hubport *hubport = &hub->hubports[port];
    struct device *removed = 0;
    struct device *added = 0;

    spinlock_acquire(&spinlock);

    if (hub->slot && hubport->pending && (int)(ticks - hubport->due) >= 0)
    {

        unsigned char status[4];

        hubport->pending = 0;

        if (runcontrol(hub, USB_REQUEST_IN | USB_REQUEST_CLASS | HUB_PORT, HUB_GETSTATUS, 0, port, 4, status))
        {

            struct device *device = findhubport(hub, port);
            unsigned int state = status[0] | (status[1] << 8);
            unsigned int changes = status[2] | (status[3] << 8);

            clearchanges(hub, port, changes);

            if (device)
            {

                if (!(state & HUB_STATUS_CONNECTED) || (changes & HUB_STATUS_CONNECTED))
                {

                    removed = device;

                    schedulehubport(hub, port, DEBOUNCETICKS);

                }

            }

            else if (state & HUB_STATUS_CONNECTED)
            {

                added = resethubport(hub, port, state);

            }

            else if (resetting.hub == hub && resetting.port == port)
            {

                resetting.hub = 0;

            }

        }

        else if (resetting.hub == hub && resetting.port == port)
        {

            resetting.hub = 0;

        }

    }

    spinlock_release(&spinlock);

    if (removed)
        removedevice(removed);

    if (added)
        attachdevice(added);

}

static void hotplug(void)
{

    unsigned int i;
    unsigned int port;

    for (i = 0; i < ncontrollers; i++)
    {

        for (port = 1; port <= controllers[i].ports && port < 256; port++)
            hotplugport(&controllers[i], port);

    }

    for (i = 0; i < DEVICES; i++)
    {

        for (port = 1; devices[i].slot && port <= devices[i].nhubports; port++)
            hotplughubport(&devices[i], port);

    }

}

static unsigned int nextcapability(unsigned long base, unsigned int offset)
{

    unsigned int next = (offset) ? offset + (((read32(base + offset) >> 8) & 0xFF) << 2) : (read32(base + CAP_HCCPARAMS1) >> 16) << 2;

    return (next > offset && next < MMIOSIZE) ? next : 0;

}

static void takeownership(struct controller *controller)
{

    unsigned int offset;
    unsigned int i;

    for (offset = nextcapability(controller->mmio, 0); offset; offset = nextcapability(controller->mmio, offset))
    {

        unsigned long capability = controller->mmio + offset;
        unsigned int value = read32(capability);

        if ((value & 0xFF) == EXTCAP_LEGACY)
        {

            write32(capability, value | EXTCAP_LEGACY_OS);

            for (i = 0; i < LIMIT_POLL && (read32(capability) & EXTCAP_LEGACY_BIOS); i++);

            return;

        }

    }

}

static unsigned int start(struct controller *controller)
{

    unsigned long mmio = controller->mmio;
    unsigned int hcsparams1 = read32(mmio + CAP_HCSPARAMS1);
    unsigned int hcsparams2 = read32(mmio + CAP_HCSPARAMS2);
    unsigned int scratchpads = (((hcsparams2 >> 21) & 0x1F) << 5) | ((hcsparams2 >> 27) & 0x1F);
    unsigned int slots = hcsparams1 & 0xFF;
    unsigned long op = mmio + (read32(mmio + CAP_LENGTH) & 0xFF);
    unsigned long rt = mmio + (read32(mmio + CAP_RTSOFF) & ~0x1F);
    volatile unsigned int *erst;
    unsigned int i;

    controller->op = op;
    controller->rt = rt;
    controller->db = mmio + (read32(mmio + CAP_DBOFF) & ~0x3);
    controller->ports = hcsparams1 >> 24;
    controller->contextsize = (read32(mmio + CAP_HCCPARAMS1) & CAP_HCCPARAMS1_CSZ) ? 64 : 32;

    if (controller->firstpage + 4 + scratchpads > CONTROLLERPAGES)
    {

        unsigned int left = CONTROLLERPAGES - controller->firstpage - 4;

        debug_fmt(DEBUG_WARNING, __FILE__, __LINE__, "usb: controller needs %u scratchpad pages, %u left", &scratchpads, &left);

        return 0;

    }

    takeownership(controller);

    write32(op + OP_USBCMD, read32(op + OP_USBCMD) & ~OP_USBCMD_RS);

    for (i = 0; i < LIMIT_POLL && !(read32(op + OP_USBSTS) & OP_USBSTS_HCH); i++);

    write32(op + OP_USBCMD, OP_USBCMD_HCRST);

    for (i = 0; i < LIMIT_POLL && (read32(op + OP_USBCMD) & OP_USBCMD_HCRST); i++);
    for (i = 0; i < LIMIT_POLL && (read32(op + OP_USBSTS) & OP_USBSTS_CNR); i++);

    if (i == LIMIT_POLL)
    {

        debug_fmt(DEBUG_WARNING, __FILE__, __LINE__, "usb: controller did not come out of reset");

        return 0;

    }

    if (slots > DEVICES)
        slots = DEVICES;

    controller->dcbaa = getpage(controller->firstpage + 0);

    initring(&controller->command, getpage(controller->firstpage + 1));
    initring(&controller->event, getpage(controller->firstpage + 2));

    erst = getpage(controller->firstpage + 3);
    erst[0] = (unsigned long)controller->event.trbs;
    erst[1] = gethigh((void *)controller->event.trbs);
    erst[2] = RINGSIZE;

    if (scratchpads)
    {

        volatile unsigned int *array = (volatile unsigned int *)((unsigned char *)erst + PAGESIZE / 2);

        for (i = 0; i < scratchpads; i++)
        {

            void *page = getpage(controller->firstpage + 4 + i);

            array[i * 2] = (unsigned long)page;
            array[i * 2 + 1] = gethigh(page);

        }

        controller->dcbaa[0] = (unsigned long)array;
        controller->dcbaa[1] = gethigh((void *)array);

    }

    write32(op + OP_CONFIG, slots);
    write64(op + OP_DCBAAP, (void *)controller->dcbaa, 0);
    write64(op + OP_CRCR, (void *)controller->command.trbs, 1);
    write32(rt + IR_ERSTSZ, 1);
    write64(rt + IR_ERDP, (void *)controller->event.trbs, 0);
    write64(rt + IR_ERSTBA, (void *)erst, 0);
    write32(rt + IR_IMOD, 0);
    write32(op + OP_USBCMD, OP_USBCMD_RS);

    for (i = 0; i < LIMIT_POLL && (read32(op + OP_USBSTS) & OP_USBSTS_HCH); i++);

    if (i == LIMIT_POLL)
    {

        debug_fmt(DEBUG_WARNING, __FILE__, __LINE__, "usb: controller did not start");

        return 0;

    }

    return 4 + scratchpads;

}

static void enableinterrupts(struct controller *controller)
{

    controller->msi = apic_setmsiroutine(handleirq);

    if (controller->msi && !pci_setmsix(controller->pciid, 0, apic_getmsiaddress(), apic_getmsidata(controller->msi)) && !pci_setmsi(controller->pciid, apic_getmsiaddress(), apic_getmsidata(controller->msi)))
    {

        apic_unsetroutine(controller->msi, handleirq);

        controller->msi = 0;

    }

    if (!controller->msi)
    {

        unsigned int i;

        controller->irq = pci_getirq(controller->pciid);

        for (i = 0; &controllers[i] != controller; i++)
        {

            if (!controllers[i].msi && controllers[i].irq == controller->irq)
                break;

        }

        if (&controllers[i] == controller)
        {

            pic_setroutine(controller->irq, handleirq);
            apic_setroutine(controller->irq, handleirq);

        }

    }

    write32(controller->rt + IR_IMAN, IR_IMAN_IP | IR_IMAN_IE);
    write32(controller->op + OP_USBCMD, read32(controller->op + OP_USBCMD) | OP_USBCMD_INTE);

}

static unsigned long getmmio(unsigned int id)
{

    if (sizeof (unsigned long) == 4 && (pci_ind(id, PCI_CONFIG_BAR0) & 0x06) == 0x04 && pci_ind(id, PCI_CONFIG_BAR1))
        return 0;

    return pci_getbar(id, 0);

}

static struct interface *getinterface(unsigned int id)
{

    struct device *device = getdevice(id);

    return (device && id % 4 < device->ninterfaces) ? &device->interfaces[id % 4] : 0;

}

unsigned int usb_getclass(unsigned int id)
{

    struct interface *interface = getinterface(id);

    return (interface) ? interface->class : 0;

}

unsigned int usb_getsubclass(unsigned int id)
{

    struct interface *interface = getinterface(id);

    return (interface) ? interface->subclass : 0;

}

unsigned int usb_getprotocol(unsigned int id)
{

    struct interface *interface = getinterface(id);

    return (interface) ? interface->protocol : 0;

}

unsigned int usb_getinterface(unsigned int id)
{

    struct interface *interface = getinterface(id);

    return (interface) ? interface->number : 0;

}

unsigned int usb_getreportlength(unsigned int id)
{

    struct interface *interface = getinterface(id);

    return (interface) ? interface->reportlength : 0;

}

unsigned int usb_control(unsigned int id, unsigned char type, unsigned char request, unsigned short value, unsigned short index, unsigned short length, void *data)
{

    struct device *device = getdevice(id);

    if (device)
    {

        unsigned int status;

        spinlock_acquire(&spinlock);

        status = runcontrol(device, type, request, value, index, length, data);

        spinlock_release(&spinlock);

        return status;

    }

    return 0;

}

unsigned int usb_listen(unsigned int id, void (*callback)(unsigned int id, void *data, unsigned int count))
{

    struct device *device = getdevice(id);
    struct interface *interface = getinterface(id);

    if (!interface || !interface->endpoint)
        return 0;

    spinlock_acquire(&spinlock);

    interface->callback = callback;

    queueinterrupt(device, id % 4);
    spinlock_release(&spinlock);

    return 1;

}

unsigned int usb_bulk(unsigned int id, unsigned int in, void *data, unsigned int count)
{

    struct device *device = getdevice(id);

    if (device && count <= BULKPAGES * PAGESIZE)
    {

        struct result *result = &device->controller->transferresult;
        struct trbring *ring;
        unsigned int dci;
        unsigned int offset;
        unsigned int status = 0;

        dci = (in) ? device->bulkin : device->bulkout;
        ring = (in) ? &device->bulkinring : &device->bulkoutring;

        if (!dci || (in && device->receiving))
            return 0;

        spinlock_acquire(&spinlock);

        if (!in)
            buffer_copy(device->bulkbuffer, data, count);

        result->done = 0;

        for (offset = 0; offset < count || !count; offset += PAGESIZE)
        {

            unsigned int length = (count - offset > PAGESIZE) ? PAGESIZE : count - offset;
            unsigned char *buffer = device->bulkbuffer + offset;

            enqueue(ring, (unsigned long)buffer, gethigh(buffer), length, TRB_TYPE(TRB_NORMAL) | TRB_CHAIN);

            if (offset + length >= count)
                break;

        }

        enqueue(ring, 0, 0, 0, TRB_TYPE(TRB_EVENTDATA) | TRB_IOC);

        ringdoorbell(device->controller, device->slot, dci);

        if (waitresult(device->controller, result, TIMEOUT_BULK) && result->ed && (result->code == COMPLETION_SUCCESS || result->code == COMPLETION_SHORTPACKET))
        {

            status = (result->length > count) ? count : result->length;

            if (in)
                buffer_copy(data, device->bulkbuffer, status);

        }

        else
        {

            recoverendpoint(device, dci, ring);

        }

        spinlock_release(&spinlock);

        return status;

    }

    return 0;

}

/* the bulk endpoints are dropped and added again, which starts them over as after the device was configured */
unsigned int usb_resetbulk(unsigned int id)
{

    struct device *device = getdevice(id);
    unsigned int status = 0;

    if (device && device->bulkin && device->bulkout && !device->receiving)
    {

        volatile unsigned int *control = getinputcontext(device, 0);
        unsigned int endpoints = (1 << device->bulkin) | (1 << device->bulkout);

        spinlock_acquire(&spinlock);
        buffer_clear((void *)device->bulkinring.trbs, PAGESIZE);
        buffer_clear((void *)device->bulkoutring.trbs, PAGESIZE);
        initring(&device->bulkinring, (void *)device->bulkinring.trbs);
        initring(&device->bulkoutring, (void *)device->bulkoutring.trbs);
        runcontrol(device, USB_REQUEST_OUT | USB_REQUEST_STANDARD | USB_REQUEST_ENDPOINT, REQUEST_CLEARFEATURE, FEATURE_ENDPOINTHALT, (device->bulkin >> 1) | 0x80, 0, 0);
        runcontrol(device, USB_REQUEST_OUT | USB_REQUEST_STANDARD | USB_REQUEST_ENDPOINT, REQUEST_CLEARFEATURE, FEATURE_ENDPOINTHALT, device->bulkout >> 1, 0, 0);

        control[0] = endpoints;
        control[1] = endpoints | (1 << 0);
        status = runcommand(device->controller, device->input, TRB_TYPE(TRB_CONFIGUREENDPOINT) | (device->slot << 24));

        spinlock_release(&spinlock);

    }

    return status;

}

unsigned int usb_listenbulk(unsigned int id, void (*callback)(unsigned int id, void *data, unsigned int count))
{

    struct device *device = getdevice(id);
    unsigned int i;

    if (!device || !device->bulkin)
        return 0;

    spinlock_acquire(&spinlock);

    device->receive = callback;
    device->receiveid = id;

    if (!device->receiving)
    {

        device->receiving = 1;

        for (i = 0; i < RECEIVES; i++)
            queuereceive(device, i);

    }

    spinlock_release(&spinlock);

    return 1;

}

void usb_unlistenbulk(unsigned int id)
{

    struct device *device = getdevice(id);

    if (device)
        device->receive = 0;

}

void usb_unlisten(unsigned int id)
{

    struct interface *interface = getinterface(id);

    if (interface)
        interface->callback = 0;

}

static void bus_setup(void)
{

    unsigned int id = 0;
    unsigned int used;
    unsigned int i;

    pages = (unsigned char *)(((unsigned long)memory + PAGESIZE - 1) & ~(PAGESIZE - 1UL));

    while ((id = pci_next(id)) && ncontrollers < CONTROLLERS)
    {

        struct controller *controller = &controllers[ncontrollers];

        if (pci_inb(id, PCI_CONFIG_CLASS) != PCI_CLASS_SERIAL || pci_inb(id, PCI_CONFIG_SUBCLASS) != PCI_CLASS_SERIAL_USB || pci_inb(id, PCI_CONFIG_INTERFACE) != 0x30)
            continue;

        buffer_clear(controller, sizeof (struct controller));

        controller->pciid = id;
        controller->mmio = getmmio(id);
        controller->firstpage = controllerpages;

        if (!controller->mmio)
            continue;

        arch_kmap(controller->mmio, controller->mmio, MMIOSIZE, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);
        pci_setmaster(id);

        used = start(controller);

        if (!used)
            continue;

        controllerpages += used;
        ncontrollers++;

        enumerate(controller);

    }

    for (i = 0; i < ncontrollers; i++)
        enableinterrupts(&controllers[i]);

    if (ncontrollers)
    {

        pic_setroutine(TIMERIRQ, handletick);
        apic_setroutine(TIMERIRQ, handletick);

    }

}

static unsigned int bus_next(unsigned int id)
{

    unsigned int next = 0;
    unsigned int i;
    unsigned int k;

    for (i = 0; i < DEVICES; i++)
    {

        for (k = 0; devices[i].slot && k < devices[i].ninterfaces; k++)
        {

            unsigned int current = getid(&devices[i], k);

            if (current > id && (!next || current < next))
                next = current;

        }

    }

    return next;

}

void module_init(void)
{

    base_initbus(&bus, USB_BUS, "usb", bus_setup, bus_next);

}

void module_register(void)
{

    base_registerbus(&bus);

}

void module_unregister(void)
{

    base_unregisterbus(&bus);

}

