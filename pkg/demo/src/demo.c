#include <fudge.h>
#include <math.h>
#include <abi.h>
#include "types.h"
#include "vector2.h"
#include "vector3.h"
#include "matrix3x3.h"
#include "scene/plasma.h"
#include "scene/cube.h"

unsigned int *framebuffer;
unsigned int wmax, hmax, wmid, hmid;
static struct keys keys;
static unsigned int framecount;
static unsigned int video;

unsigned int inperiod(unsigned int frame, unsigned int start, unsigned int end)
{

    return (frame >= start && frame < end);

}

static struct scene scenelist[] = {
    {1, 0, 0, 400, plasma_setup, plasma_render},
    {1, 0, 0, 1000, cube_setup, cube_render}
};
static unsigned int totaltime;
static unsigned int loopframe;

static void setup(void)
{

    unsigned int i;

    for (i = 0; i < 2; i++)
    {

        struct scene *scene = &scenelist[i];

        if (!scene->used)
            continue;

        scene->framestart = totaltime;
        scene->framestop = scene->framestart + scene->duration;
        scene->setup(scene);

        totaltime += scene->duration;

    }

}

static void render(unsigned int frame)
{

    unsigned int i;

    loopframe++;

    if (loopframe > totaltime)
        loopframe = 0;

    for (i = 0; i < 2; i++)
    {

        struct scene *scene = &scenelist[i];

        if (!scene->used)
            continue;

        if (loopframe >= scene->framestart && loopframe < scene->framestop)
            scene->render(scene, loopframe - scene->framestart, loopframe, frame);

    }

}

static void onchange(struct message *message)
{

    if (framebuffer)
    {

        struct message_videoflush videoflush;

        render(framecount++);

        videoflush.x = 0;
        videoflush.y = 0;
        videoflush.width = wmax;
        videoflush.height = hmax;

        channel_send(video, MESSAGE_TYPE_VIDEOFLUSH, sizeof (struct message_videoflush), &videoflush);

    }

}

static void onkeypress(struct message *message)
{

    struct message_keypress *keypress = message_validate(message);

    if (keypress && keys_getcode(&keys, keypress->scancode, keypress->locks) == KEYS_KEY_ESCAPE)
        channel_close();

}

static void ungrab(void)
{

    unsigned int wm = channel_lookup(config_getstring("wm-service"));

    if (wm)
    {

        channel_request(wm, MESSAGE_TYPE_WMUNGRAB, 0, 0, MESSAGE_TYPE_WMACK, 0, 0);

    }

}

static void onmain(struct message *message)
{

    unsigned int keyboard = channel_lookup(config_getstring("keyboard-service"));
    unsigned int timer = channel_lookup(config_getstring("timer-service"));
    unsigned int wm = channel_lookup(config_getstring("wm-service"));

    video = channel_lookup(config_getstring("video-service"));

    if (wm)
    {

        channel_request(wm, MESSAGE_TYPE_WMGRAB, 0, 0, MESSAGE_TYPE_WMACK, 0, 0);

    }

    if (keyboard && timer && video)
    {

        struct message_videoconf videoconf;
        struct video_state *state;

        videoconf.width = config_getdecimal("width");
        videoconf.height = config_getdecimal("height");
        videoconf.bpp = config_getdecimal("bpp");

        channel_send(video, MESSAGE_TYPE_VIDEOCONF, sizeof (struct message_videoconf), &videoconf);

        state = page_state(video);

        if (state && state->framebuffer)
        {

            framebuffer = (unsigned int *)state->framebuffer;
            wmax = state->width;
            hmax = state->height;
            wmid = wmax / 2;
            hmid = hmax / 2;

        }

        channel_send(keyboard, MESSAGE_TYPE_LINK, 0, 0);
        channel_send(timer, MESSAGE_TYPE_LINK, 0, 0);
        channel_hold();
        channel_send(keyboard, MESSAGE_TYPE_UNLINK, 0, 0);
        channel_send(timer, MESSAGE_TYPE_UNLINK, 0, 0);

    }

    ungrab();

}

void init(void)
{

    setup();
    keys_init(&keys, KEYS_LAYOUT_QWERTY_US, (void *)0);
    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_KEYPRESS, onkeypress);
    channel_bind(MESSAGE_TYPE_CHANGE, onchange);

}

