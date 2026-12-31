#include <fudge.h>
#include <kernel.h>
#include <cpu.h>
#include <arch.h>
#include <modules/driver.h>
#include <modules/video.h>
#include "virtio.h"

#define BPP                             4
#define CONTEXT                         1
#define CONTEXTNAMESIZE                 64
#define FEATURE_VIRGL                   (1 << 0)
#define POLLS                           0x10000000
#define SCANOUTS                        16
#define CMD_GETDISPLAYINFO              0x0100
#define CMD_RESOURCECREATE2D            0x0101
#define CMD_RESOURCEUNREF               0x0102
#define CMD_SETSCANOUT                  0x0103
#define CMD_RESOURCEFLUSH               0x0104
#define CMD_TRANSFERTOHOST2D            0x0105
#define CMD_RESOURCEATTACHBACKING       0x0106
#define CMD_CONTEXTCREATE               0x0200
#define CMD_CONTEXTDESTROY              0x0201
#define CMD_CONTEXTATTACHRESOURCE       0x0202
#define CMD_RESOURCECREATE3D            0x0204
#define CMD_SUBMIT3D                    0x0207
#define RESPONSE_OKNODATA               0x1100
#define RESPONSE_OKDISPLAYINFO          0x1101
#define FORMAT_B8G8R8X8                 2
#define FORMAT_X8R8G8B8                 4

struct header
{

    unsigned int type;
    unsigned int flags;
    unsigned int fencelow;
    unsigned int fencehigh;
    unsigned int context;
    unsigned int padding;

};

struct rect
{

    unsigned int x;
    unsigned int y;
    unsigned int width;
    unsigned int height;

};

struct displaymode
{

    struct rect rect;
    unsigned int enabled;
    unsigned int flags;

};

struct displayinfo
{

    struct header header;
    struct displaymode modes[SCANOUTS];

};

struct create
{

    struct header header;
    unsigned int resource;
    unsigned int format;
    unsigned int width;
    unsigned int height;

};

struct unref
{

    struct header header;
    unsigned int resource;
    unsigned int padding;

};

struct attach
{

    struct header header;
    unsigned int resource;
    unsigned int count;
    unsigned int addresslow;
    unsigned int addresshigh;
    unsigned int length;
    unsigned int padding;

};

struct scanout
{

    struct header header;
    struct rect rect;
    unsigned int scanout;
    unsigned int resource;

};

struct transfer
{

    struct header header;
    struct rect rect;
    unsigned int offsetlow;
    unsigned int offsethigh;
    unsigned int resource;
    unsigned int padding;

};

struct flush
{

    struct header header;
    struct rect rect;
    unsigned int resource;
    unsigned int padding;

};

struct context
{

    struct header header;
    unsigned int length;
    unsigned int capset;
    char name[CONTEXTNAMESIZE];

};

struct contextresource
{

    struct header header;
    unsigned int resource;
    unsigned int padding;

};

struct create3d
{

    struct header header;
    unsigned int resource;
    unsigned int target;
    unsigned int format;
    unsigned int bind;
    unsigned int width;
    unsigned int height;
    unsigned int depth;
    unsigned int layers;
    unsigned int lastlevel;
    unsigned int samples;
    unsigned int flags;
    unsigned int padding;

};

struct submit
{

    struct header header;
    unsigned int length;
    unsigned int padding;

};

struct submission
{

    struct submit submit;
    unsigned char data[MESSAGE_SIZE];

};

static struct driver driver;
static struct video_interface videointerface;
static struct spinlock spinlock;
static struct virtio_queue queue;
static unsigned char memory[VIRTIO_QUEUEMEMORY];
static struct virtio_device device;
static struct displayinfo response;
static struct submission submission;
static unsigned int resources[VIDEO_RESOURCES];
static unsigned int virgl;
static unsigned int context;
static unsigned int ready;
static unsigned int busy;
static unsigned int created;

static void setheader(struct header *header, unsigned int type)
{

    buffer_clear(header, sizeof (struct header));

    header->type = virtio_le32(type);

}

static void setrect(struct rect *rect, unsigned int x, unsigned int y, unsigned int width, unsigned int height)
{

    rect->x = virtio_le32(x);
    rect->y = virtio_le32(y);
    rect->width = virtio_le32(width);
    rect->height = virtio_le32(height);

}

static unsigned int settle(void)
{

    if (busy && virtio_pending(&queue))
    {

        virtio_pop(&queue);

        busy = 0;

    }

    return !busy;

}

static unsigned int send(unsigned int count, unsigned int size)
{

    unsigned int i;

    response.header.type = 0;
    busy = 1;

    virtio_setdesc(&queue, 0, &submission, count, VIRTIO_DESC_NEXT, 1);
    virtio_setdesc(&queue, 1, &response, size, VIRTIO_DESC_WRITE, 0);
    virtio_push(&queue, 0);
    virtio_notify(&queue);

    for (i = 0; i < POLLS && !settle(); i++);

    return (busy) ? 0 : virtio_le32(response.header.type);

}

/* the device may answer after we gave up, until then it owns the request and nothing new can be sent */
static unsigned int exchange(void *request, unsigned int count, unsigned int size)
{

    if (settle())
    {

        buffer_copy(&submission, request, count);

        return send(count, size);

    }

    return 0;

}

static unsigned int command(void *request, unsigned int count)
{

    return exchange(request, count, sizeof (struct header)) == RESPONSE_OKNODATA;

}

static void getdisplayinfo(void)
{

    struct header request;

    setheader(&request, CMD_GETDISPLAYINFO);

    if (exchange(&request, sizeof (struct header), sizeof (struct displayinfo)) == RESPONSE_OKDISPLAYINFO && response.modes[0].enabled && response.modes[0].rect.width && response.modes[0].rect.height)
    {

        videointerface.preferredwidth = virtio_le32(response.modes[0].rect.width);
        videointerface.preferredheight = virtio_le32(response.modes[0].rect.height);

    }

}

static void unref(unsigned int resource)
{

    struct unref request;

    setheader(&request.header, CMD_RESOURCEUNREF);

    request.resource = virtio_le32(resource);
    request.padding = 0;

    command(&request, sizeof (struct unref));

}

static unsigned int create(unsigned int width, unsigned int height)
{

    struct create request;

    setheader(&request.header, CMD_RESOURCECREATE2D);

    request.resource = virtio_le32(VIDEO_SCREEN);
    request.format = virtio_le32((virtio_le32(1) == 1) ? FORMAT_B8G8R8X8 : FORMAT_X8R8G8B8);
    request.width = virtio_le32(width);
    request.height = virtio_le32(height);

    return command(&request, sizeof (struct create));

}

static unsigned int attachmemory(unsigned long address, unsigned int length)
{

    struct attach request;

    setheader(&request.header, CMD_RESOURCEATTACHBACKING);

    request.resource = virtio_le32(VIDEO_SCREEN);
    request.count = virtio_le32(1);
    request.addresslow = virtio_le32(address);
    request.addresshigh = virtio_le32((address >> 16) >> 16);
    request.length = virtio_le32(length);
    request.padding = 0;

    return command(&request, sizeof (struct attach));

}

static unsigned int setscanout(unsigned int width, unsigned int height, unsigned int resource)
{

    struct scanout request;

    setheader(&request.header, CMD_SETSCANOUT);
    setrect(&request.rect, 0, 0, width, height);

    request.scanout = 0;
    request.resource = virtio_le32(resource);

    return command(&request, sizeof (struct scanout));

}

static void transfer(unsigned int x, unsigned int y, unsigned int width, unsigned int height)
{

    struct transfer request;
    unsigned int offset = (y * videointerface.state->width + x) * BPP;

    setheader(&request.header, CMD_TRANSFERTOHOST2D);
    setrect(&request.rect, x, y, width, height);

    request.offsetlow = virtio_le32(offset);
    request.offsethigh = 0;
    request.resource = virtio_le32(VIDEO_SCREEN);
    request.padding = 0;

    command(&request, sizeof (struct transfer));

}

static void flush(unsigned int x, unsigned int y, unsigned int width, unsigned int height)
{

    struct flush request;

    setheader(&request.header, CMD_RESOURCEFLUSH);
    setrect(&request.rect, x, y, width, height);

    request.resource = virtio_le32(VIDEO_SCREEN);
    request.padding = 0;

    command(&request, sizeof (struct flush));

}

static unsigned int createcontext(void)
{

    struct context request;

    buffer_clear(&request, sizeof (struct context));
    setheader(&request.header, CMD_CONTEXTCREATE);

    request.header.context = virtio_le32(CONTEXT);

    return command(&request, sizeof (struct context));

}

static void destroycontext(void)
{

    struct header request;

    setheader(&request, CMD_CONTEXTDESTROY);

    request.context = virtio_le32(CONTEXT);

    command(&request, sizeof (struct header));

}

static unsigned int attachresource(unsigned int resource)
{

    struct contextresource request;

    setheader(&request.header, CMD_CONTEXTATTACHRESOURCE);

    request.header.context = virtio_le32(CONTEXT);
    request.resource = virtio_le32(resource);
    request.padding = 0;

    return command(&request, sizeof (struct contextresource));

}

static unsigned int create3d(struct message_videoresource *videoresource)
{

    struct create3d request;

    setheader(&request.header, CMD_RESOURCECREATE3D);

    request.header.context = virtio_le32(CONTEXT);
    request.resource = virtio_le32(videoresource->id);
    request.target = virtio_le32(videoresource->target);
    request.format = virtio_le32(videoresource->format);
    request.bind = virtio_le32(videoresource->bind);
    request.width = virtio_le32(videoresource->width);
    request.height = virtio_le32(videoresource->height);
    request.depth = virtio_le32(1);
    request.layers = virtio_le32(1);
    request.lastlevel = 0;
    request.samples = 0;
    request.flags = 0;
    request.padding = 0;

    return command(&request, sizeof (struct create3d));

}

static unsigned int submit(unsigned int count, void *data)
{

    if (settle())
    {

        setheader(&submission.submit.header, CMD_SUBMIT3D);
        buffer_copy(submission.data, data, count);

        submission.submit.header.context = virtio_le32(CONTEXT);
        submission.submit.length = virtio_le32(count);
        submission.submit.padding = 0;

        return send(sizeof (struct submit) + count, sizeof (struct header)) == RESPONSE_OKNODATA;

    }

    return 0;

}

static void enable(unsigned int width, unsigned int height)
{

    created = create(width, height) && attachmemory(ARCH_FRAMEBUFFER_BASE, width * height * BPP) && setscanout(width, height, VIDEO_SCREEN);

    if (created && virgl)
        context = createcontext() && attachresource(VIDEO_SCREEN);

}

static void disable(void)
{

    unsigned int i;

    if (created && virgl)
        destroycontext();

    for (i = 0; i < VIDEO_RESOURCES; i++)
    {

        if (resources[i])
            unref(i);

        resources[i] = 0;

    }

    if (created)
        unref(VIDEO_SCREEN);

    context = 0;
    created = 0;

}

static unsigned int videointerface_checkmode(unsigned int width, unsigned int height, unsigned int bpp)
{

    return bpp == BPP && width * height * BPP <= ARCH_FRAMEBUFFER_SIZE;

}

static void videointerface_setmode(unsigned int width, unsigned int height, unsigned int bpp)
{

    if (width * height * BPP > ARCH_FRAMEBUFFER_SIZE)
        height = ARCH_FRAMEBUFFER_SIZE / (width * BPP);

    spinlock_acquire(&spinlock);

    disable();
    enable(width, height);
    spinlock_release(&spinlock);

    if (created)
    {

        videointerface.state->width = width;
        videointerface.state->height = height;
        videointerface.state->bpp = BPP;

    }

}

static void videointerface_disable(void)
{

    spinlock_acquire(&spinlock);

    if (created)
        setscanout(0, 0, 0);

    disable();
    spinlock_release(&spinlock);

}

static void videointerface_flush(unsigned int x, unsigned int y, unsigned int width, unsigned int height)
{

    if (!created || x >= videointerface.state->width || y >= videointerface.state->height)
        return;

    if (width > videointerface.state->width - x)
        width = videointerface.state->width - x;

    if (height > videointerface.state->height - y)
        height = videointerface.state->height - y;

    spinlock_acquire(&spinlock);
    transfer(x, y, width, height);
    flush(x, y, width, height);
    spinlock_release(&spinlock);

}

static unsigned int videointerface_createresource(struct message_videoresource *videoresource)
{

    unsigned int id = videoresource->id;
    unsigned int status = 0;

    spinlock_acquire(&spinlock);

    if (context && id > VIDEO_SCREEN && id < VIDEO_RESOURCES && !resources[id])
    {

        resources[id] = create3d(videoresource);
        status = resources[id] && attachresource(id);

    }

    spinlock_release(&spinlock);

    return status;

}

static unsigned int videointerface_submit(unsigned int count, void *data)
{

    unsigned int status = 0;

    spinlock_acquire(&spinlock);

    if (context && count && count <= MESSAGE_SIZE)
    {

        status = submit(count, data);

        flush(0, 0, videointerface.state->width, videointerface.state->height);

    }

    spinlock_release(&spinlock);

    return status;

}

static void init(unsigned int id)
{

}

static unsigned int match(unsigned int type, unsigned int id)
{

    return virtio_match(type, id, VIRTIO_TYPE_GPU);

}

static void reset(unsigned int id)
{

    if (!virtio_setup(&device, id))
        return;

    virgl = virtio_negotiate(&device, FEATURE_VIRGL);

    if (!virtio_setqueue(&queue, &device, 0, memory) || queue.size < 2)
        return;

    virtio_nointerrupt(&queue);

    busy = 0;
    ready = 1;

}

static void attach(unsigned int id)
{

    if (!ready)
        return;

    video_initinterface(&videointerface, arch_mapdevice(ARCH_FRAMEBUFFER_BASE, ARCH_FRAMEBUFFER_SIZE, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE | MMAP_FLAG_USERMODE | MMAP_FLAG_WRITETHROUGH), 0, videointerface_setmode);

    videointerface.flush = videointerface_flush;
    videointerface.checkmode = videointerface_checkmode;
    videointerface.disable = videointerface_disable;

    if (virgl)
    {

        videointerface.createresource = videointerface_createresource;
        videointerface.submit = videointerface_submit;
        videointerface.state->commands = VIDEO_COMMANDS_VIRGL;

    }

    virtio_setstatus(&device, VIRTIO_STATUS_DRIVEROK);
    getdisplayinfo();
    video_registerinterface(&videointerface);

}

static void detach(unsigned int id)
{

    if (!ready)
        return;

    video_unregisterinterface(&videointerface);
    videointerface_disable();
    virtio_reset(&device);

    ready = 0;

}

void module_init(void)
{

    driver_init(&driver, "virtio-gpu", init, match, reset, attach, detach);

}

void module_register(void)
{

    driver_register(&driver);

}

void module_unregister(void)
{

    driver_unregister(&driver);

}

