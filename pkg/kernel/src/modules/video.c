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

    addmode(interface->state, interface->state->width, interface->state->height, interface->state->bpp);

}

static unsigned int onvideodetect(struct video_interface *interface, struct message *message)
{

    if (interface->detect)
        interface->detect();

    updatemodes(interface);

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

static unsigned int onvideoresource(struct video_interface *interface, struct message *message)
{

    struct message_videoresource *videoresource = message_validate(message);

    return (interface->createresource && videoresource && interface->createresource(videoresource)) ? MESSAGE_OK : MESSAGE_FAILED;

}

static unsigned int onvideosubmit(struct video_interface *interface, struct message *message)
{

    return (interface->submit && interface->submit(message->length, message->data)) ? MESSAGE_OK : MESSAGE_FAILED;

}

static unsigned int place(unsigned int target, struct message *message)
{

    struct node *node = node_get(target);

    if (node)
    {

        switch (message->type)
        {

        case MESSAGE_TYPE_VIDEODETECT:
            return onvideodetect(node->data, message);

        case MESSAGE_TYPE_VIDEOCMAP:
            return onvideocmap(node->data, message);

        case MESSAGE_TYPE_VIDEOCONF:
            return onvideoconf(node->data, message);

        case MESSAGE_TYPE_VIDEOFLUSH:
            return onvideoflush(node->data, message);

        case MESSAGE_TYPE_VIDEORESOURCE:
            return onvideoresource(node->data, message);

        case MESSAGE_TYPE_VIDEOSUBMIT:
            return onvideosubmit(node->data, message);

        }

    }

    return link_place(target, message);

}

void video_notifychange(struct video_interface *interface)
{

    updatemodes(interface);
    board_raise(&interface->node);

}

void video_registerinterface(struct video_interface *interface)
{

    updatemodes(interface);

    interface->state = board_alloc(&interface->node, &interface->local, sizeof (struct video_state));

    unit_addinterface(&unit, &interface->node);

}

void video_unregisterinterface(struct video_interface *interface)
{

    interface->state = &interface->local;

    board_free(&interface->node);
    unit_removeinterface(&unit, &interface->node);

}

void video_initinterface(struct video_interface *interface, unsigned long framebuffer, unsigned int (*setcmap)(unsigned int count, void *data), void (*setmode)(unsigned int width, unsigned int height, unsigned int bpp))
{

    node_init(&interface->node, NODE_INTERFACE, interface, place);
    buffer_clear(&interface->local, sizeof (struct video_state));

    interface->state = &interface->local;
    interface->state->framebuffer = framebuffer;
    interface->state->connected = 1;
    interface->state->commands = VIDEO_COMMANDS_NONE;
    interface->preferredwidth = PREFERREDWIDTH;
    interface->preferredheight = PREFERREDHEIGHT;
    interface->setcmap = setcmap;
    interface->setmode = setmode;
    interface->flush = 0;
    interface->createresource = 0;
    interface->submit = 0;
    interface->checkmode = 0;
    interface->detect = 0;
    interface->disable = 0;

}

void module_init(void)
{

    unit_init(&unit, "video");

}

void module_register(void)
{

    unit_register(&unit);

}

void module_unregister(void)
{

    unit_unregister(&unit);

}

