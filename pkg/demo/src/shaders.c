#include <fudge.h>
#include <abi.h>
#include "virgl.h"
#include "i915.h"
#include "shader.h"

#define SHADERS                         5
#define SECONDS                         8
#define VERTICES                        6
#define VERTEXFLOATS                    8
#define FLOATS                          (VERTICES * VERTEXFLOATS)
#define PACKEDHEIGHT                    4096.0
#define RESOURCE_CODE                   (VIDEO_SCREEN + 1)
#define RESOURCE_VERTICES               (VIDEO_SCREEN + 2)
#define CODEWIDTH                       1024
#define CODEALIGN                       64
#define HANDLE_BLEND                    1
#define HANDLE_RASTERIZER               2
#define HANDLE_VERTEXSHADER             3
#define HANDLE_ELEMENTS                 4
#define HANDLE_COLORSURFACE             5
#define HANDLE_SHADERS                  6

static char *vertexshader =
    "VERT\n"
    "DCL IN[0]\n"
    "DCL IN[1]\n"
    "DCL OUT[0], POSITION\n"
    "DCL OUT[1], GENERIC[0]\n"
    "MOV OUT[0], IN[0]\n"
    "MOV OUT[1], IN[1]\n"
    "END\n";
static struct shader *shaders[SHADERS] = {
    &shader_waves,
    &shader_tunnel,
    &shader_julia,
    &shader_clouds,
    &shader_spheres
};
static unsigned int offsets[SHADERS];
/* two triangles that cover the screen, from the bottom left as shaders expect */
static float corners[VERTICES][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 1}};
static struct virgl_stream stream;
static struct i915_stream i915stream;
static struct keys keys;
static unsigned int timer;
static unsigned int video;
static unsigned int commands;
static unsigned int width;
static unsigned int height;
static unsigned int start;

static unsigned int createresource(unsigned int id, unsigned int target, unsigned int format, unsigned int bind, unsigned int w, unsigned int h)
{

    struct message_videoresource videoresource;

    videoresource.id = id;
    videoresource.target = target;
    videoresource.format = format;
    videoresource.bind = bind;
    videoresource.width = w;
    videoresource.height = h;

    return channel_send(video, MESSAGE_TYPE_VIDEORESOURCE, sizeof (struct message_videoresource), &videoresource);

}

/* what a shader needs to know comes with the corners: the pixel, the time and the screen size packed in one float */
static void setvalues(float *values, unsigned int index, float time)
{

    values[0] = corners[index][0] * width;
    values[1] = corners[index][1] * height;
    values[2] = time;
    values[3] = width + height / PACKEDHEIGHT;

}

static unsigned int setupvirgl(void)
{

    if (createresource(RESOURCE_VERTICES, VIRGL_TARGET_BUFFER, VIRGL_FORMAT_R8, VIRGL_BIND_VERTEXBUFFER, FLOATS * sizeof (float), 1))
    {

        unsigned int i;

        for (i = 0; i < SHADERS; i++)
        {

            if (!virgl_writeshader(&stream, video, HANDLE_SHADERS + i, VIRGL_SHADER_FRAGMENT, shaders[i]->tokens, shaders[i]->nlines, shaders[i]->lines))
                return 0;

        }

        virgl_init(&stream);
        virgl_createblend(&stream, HANDLE_BLEND);
        virgl_createrasterizer(&stream, HANDLE_RASTERIZER);
        virgl_createshader(&stream, HANDLE_VERTEXSHADER, VIRGL_SHADER_VERTEX, vertexshader);
        virgl_createvertexelements(&stream, HANDLE_ELEMENTS, 2, VIRGL_FORMAT_R32G32B32A32, 4 * sizeof (float));
        virgl_createsurface(&stream, HANDLE_COLORSURFACE, VIDEO_SCREEN, VIRGL_FORMAT_B8G8R8X8);
        virgl_bindobject(&stream, VIRGL_OBJECT_BLEND, HANDLE_BLEND);
        virgl_bindobject(&stream, VIRGL_OBJECT_RASTERIZER, HANDLE_RASTERIZER);
        virgl_bindobject(&stream, VIRGL_OBJECT_VERTEXELEMENTS, HANDLE_ELEMENTS);
        virgl_bindshader(&stream, HANDLE_VERTEXSHADER, VIRGL_SHADER_VERTEX);
        virgl_setframebuffer(&stream, HANDLE_COLORSURFACE, 0);
        virgl_setviewport(&stream, width, height);
        virgl_setvertexbuffer(&stream, RESOURCE_VERTICES, VERTEXFLOATS * sizeof (float));

        return virgl_submit(&stream, video);

    }

    return 0;

}

static void drawvirgl(unsigned int index, float time)
{

    float vertices[FLOATS];
    unsigned int i;

    for (i = 0; i < VERTICES; i++)
    {

        float *vertex = &vertices[i * VERTEXFLOATS];

        vertex[0] = corners[i][0] * 2 - 1;
        vertex[1] = corners[i][1] * 2 - 1;
        vertex[2] = 0;
        vertex[3] = 1;

        setvalues(&vertex[4], i, time);

    }

    virgl_init(&stream);
    virgl_writebuffer(&stream, RESOURCE_VERTICES, 0, FLOATS, vertices);
    virgl_bindshader(&stream, HANDLE_SHADERS + index, VIRGL_SHADER_FRAGMENT);
    virgl_draw(&stream, 0, VERTICES);
    virgl_submit(&stream, video);

}

static unsigned int setupi915(void)
{

    unsigned int size = 0;
    unsigned int i;

    for (i = 0; i < SHADERS; i++)
    {

        offsets[i] = size;
        size += (shaders[i]->count * 4 + CODEALIGN * 3 - 1) & ~(CODEALIGN - 1);

    }

    if (createresource(RESOURCE_CODE, 0, 0, 0, CODEWIDTH, size / (CODEWIDTH * 4) + 1))
    {

        for (i = 0; i < SHADERS; i++)
        {

            if (!i915_write(&i915stream, video, RESOURCE_CODE, offsets[i], shaders[i]->count, shaders[i]->words))
                return 0;

        }

        return 1;

    }

    return 0;

}

static void drawi915(unsigned int index, float time)
{

    unsigned int i;

    i915_init(&i915stream, width, height);
    i915_cleardepth(&i915stream);
    i915_setshader(&i915stream, RESOURCE_CODE, offsets[index], shaders[index]->wide);

    for (i = 0; i < VERTICES; i++)
    {

        float values[4];

        setvalues(values, i, time);
        i915_addvertex(&i915stream, corners[i][0] * width, (1 - corners[i][1]) * height, 0, values);

    }

    i915_draw(&i915stream, 0, VERTICES, I915_COMPARE_ALWAYS);
    i915_submit(&i915stream, video);

}

static unsigned int setup(void)
{

    switch (commands)
    {

    case VIDEO_COMMANDS_VIRGL:
        return setupvirgl();

    case VIDEO_COMMANDS_I915:
        return setupi915();

    }

    return 0;

}

static void draw(unsigned int index, float time)
{

    switch (commands)
    {

    case VIDEO_COMMANDS_VIRGL:
        drawvirgl(index, time);

        break;

    case VIDEO_COMMANDS_I915:
        drawi915(index, time);

        break;

    }

}

static void onchange(struct message *message)
{

    struct timer_state *state = page_state(timer);

    if (state)
    {

        unsigned int ticks = state->counter - start;
        unsigned int period = state->hz * SECONDS;

        draw(ticks / period % SHADERS, (float)(ticks % period) / state->hz);

    }

}

static void onkeypress(struct message *message)
{

    struct message_keypress *keypress = message_validate(message);

    if (keypress && keys_getcode(&keys, keypress->scancode, keypress->locks) == KEYS_KEY_ESCAPE)
        channel_close();

}

static void run(unsigned int keyboard)
{

    struct message_videoconf videoconf;
    struct video_state *videostate;

    videoconf.width = config_getdecimal("width");
    videoconf.height = config_getdecimal("height");
    videoconf.bpp = config_getdecimal("bpp");

    channel_send(video, MESSAGE_TYPE_VIDEOCONF, sizeof (struct message_videoconf), &videoconf);

    videostate = page_state(video);

    if (videostate)
    {

        width = videostate->width;
        height = videostate->height;
        commands = videostate->commands;

    }

    if (width && height && setup())
    {

        struct timer_state *timerstate = page_state(timer);

        if (timerstate)
            start = timerstate->counter;

        channel_send(keyboard, MESSAGE_TYPE_LINK, 0, 0);
        channel_send(timer, MESSAGE_TYPE_LINK, 0, 0);
        channel_hold();
        channel_send(keyboard, MESSAGE_TYPE_UNLINK, 0, 0);
        channel_send(timer, MESSAGE_TYPE_UNLINK, 0, 0);

    }

    else
    {

        channel_notify(0, MESSAGE_NOTIFY_ERROR, "No 3D support: %s\n", config_getstring("video-service"));

    }

}

static void onmain(struct message *message)
{

    unsigned int keyboard = channel_lookup(config_getstring("keyboard-service"));
    unsigned int wm = channel_lookup(config_getstring("wm-service"));

    timer = channel_lookup(config_getstring("timer-service"));
    video = channel_lookup(config_getstring("video-service"));

    if (wm)
        channel_request(wm, MESSAGE_TYPE_WMGRAB, 0, 0, MESSAGE_TYPE_WMACK, 0, 0);

    if (keyboard && timer && video)
        run(keyboard);

    if (wm)
        channel_request(wm, MESSAGE_TYPE_WMUNGRAB, 0, 0, MESSAGE_TYPE_WMACK, 0, 0);

}

void init(void)
{

    keys_init(&keys, KEYS_LAYOUT_QWERTY_US, (void *)0);
    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_KEYPRESS, onkeypress);
    channel_bind(MESSAGE_TYPE_CHANGE, onchange);

}

