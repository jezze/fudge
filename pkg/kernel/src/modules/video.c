#include <fudge.h>
#include <kernel.h>
#include "video.h"

#define PREFERREDWIDTH                  1920
#define PREFERREDHEIGHT                 1080
#define MODES                           14

static struct unit unit;
static struct video_mode modes[MODES] = {
    {320, 200, 4},
    {320, 240, 4},
    {640, 480, 4},
    {800, 600, 4},
    {1024, 768, 4},
    {1280, 720, 4},
    {1280, 1024, 4},
    {1366, 768, 4},
    {1600, 900, 4},
    {1920, 1080, 4},
    {1920, 1200, 4},
    {2560, 1440, 4},
    {2560, 1600, 4},
    {3840, 2160, 4}
};

static void addmode(struct video_state *state, unsigned int width, unsigned int height, unsigned int bpp)
{

    unsigned int i;
    unsigned int j;

    if (!width || !height || state->nmodes >= VIDEO_MODES)
        return;

    for (i = 0; i < state->nmodes; i++)
    {

        struct video_mode *mode = &state->modes[i];

        if (mode->width == width && mode->height == height && mode->bpp == bpp)
            return;

        if (mode->width > width || (mode->width == width && mode->height > height))
            break;

    }

    for (j = state->nmodes; j > i; j--)
        buffer_copy(&state->modes[j], &state->modes[j - 1], sizeof (struct video_mode));

    state->modes[i].width = width;
    state->modes[i].height = height;
    state->modes[i].bpp = bpp;
    state->nmodes++;

}

static void updatemodes(struct video_interface *interface)
{

    unsigned int i;

    interface->state->nmodes = 0;

    if (interface->checkmode)
    {

        for (i = 0; i < MODES; i++)
        {

            if (interface->checkmode(modes[i].width, modes[i].height, modes[i].bpp))
                addmode(interface->state, modes[i].width, modes[i].height, modes[i].bpp);

        }

        if (interface->checkmode(interface->preferredwidth, interface->preferredheight, 4))
            addmode(interface->state, interface->preferredwidth, interface->preferredheight, 4);

    }

    addmode(interface->state, interface->width, interface->height, interface->bpp);

}

static void updatestate(struct video_interface *interface)
{

    interface->state->framebuffer = interface->framebuffer;
    interface->state->width = interface->width;
    interface->state->height = interface->height;
    interface->state->bpp = interface->bpp;
    interface->state->connected = interface->connected;

    updatemodes(interface);

}

static unsigned int onvideodetect(struct video_interface *interface, struct message *message)
{

    if (interface->detect)
        interface->detect();

    updatestate(interface);

    return MESSAGE_OK;

}

static unsigned int onvideocmap(struct video_interface *interface, struct message *message)
{

    if (interface->setcmap)
    {

        interface->setcmap(message->length / 3, message->data);

        return MESSAGE_OK;

    }

    return MESSAGE_FAILED;

}

static unsigned int onvideoconf(struct video_interface *interface, struct message *message)
{

    struct message_videoconf *videoconf = message_validate(message);

    if (interface->detect)
        interface->detect();

    if (videoconf && !videoconf->bpp)
    {

        if (interface->disable)
            interface->disable();

        video_notifychange(interface);

        return MESSAGE_OK;

    }

    if (videoconf)
    {

        if (interface->setmode && videoconf->width && videoconf->height)
            interface->setmode(videoconf->width, videoconf->height, videoconf->bpp);
        else if (interface->setmode)
            interface->setmode(interface->preferredwidth, interface->preferredheight, videoconf->bpp);

        video_notifychange(interface);

        return MESSAGE_OK;

    }

    return MESSAGE_FAILED;

}

static unsigned int onvideoflush(struct video_interface *interface, struct message *message)
{

    struct message_videoflush *videoflush = message_validate(message);

    if (interface->flush && videoflush)
    {

        interface->flush(videoflush->x, videoflush->y, videoflush->width, videoflush->height);

        return MESSAGE_OK;

    }

    return MESSAGE_FAILED;

}

static unsigned int operands_place(unsigned int target, struct message *message)
{

    struct resource *resource = pool_getnoderesource(target);

    if (resource)
    {

        switch (message->type)
        {

        case MESSAGE_TYPE_LINK:
            return kernel_linknode(resource, message->source);

        case MESSAGE_TYPE_UNLINK:
            return kernel_unlinknode(resource, message->source);

        case MESSAGE_TYPE_VIDEODETECT:
            return onvideodetect(resource->data, message);

        case MESSAGE_TYPE_VIDEOCMAP:
            return onvideocmap(resource->data, message);

        case MESSAGE_TYPE_VIDEOCONF:
            return onvideoconf(resource->data, message);

        case MESSAGE_TYPE_VIDEOFLUSH:
            return onvideoflush(resource->data, message);

        }

    }

    return MESSAGE_FAILED;

}

void video_notifychange(struct video_interface *interface)
{

    updatestate(interface);
    kernel_notify(&interface->resource, MESSAGE_TYPE_CHANGE, 0, 0);

}

void video_registerinterface(struct video_interface *interface)
{

    interface->state = board_reserve();

    updatestate(interface);
    board_setstate(pool_attachnode(&interface->resource), interface->state);
    resource_register(&interface->resource);
    unit_notify(&unit);

}

void video_unregisterinterface(struct video_interface *interface)
{

    board_setstate(interface->resource.inode, 0);
    resource_unregister(&interface->resource);
    unit_notify(&unit);
    board_unreserve(interface->state);

}

void video_initinterface(struct video_interface *interface, unsigned long framebuffer, unsigned int (*setcmap)(unsigned int count, void *data), void (*setmode)(unsigned int width, unsigned int height, unsigned int bpp))
{

    resource_init(&interface->resource, RESOURCE_VIDEOINTERFACE, interface, operands_place);

    interface->width = 0;
    interface->height = 0;
    interface->bpp = 0;
    interface->connected = 1;
    interface->preferredwidth = PREFERREDWIDTH;
    interface->preferredheight = PREFERREDHEIGHT;
    interface->framebuffer = framebuffer;
    interface->setcmap = setcmap;
    interface->setmode = setmode;
    interface->flush = 0;
    interface->checkmode = 0;
    interface->detect = 0;
    interface->disable = 0;

}

void module_init(void)
{

    unit_init(&unit, RESOURCE_VIDEOINTERFACE, "video");

}

void module_register(void)
{

    unit_register(&unit);

}

void module_unregister(void)
{

    unit_unregister(&unit);

}

