#include <fudge.h>
#include <math.h>
#include <abi.h>
#include "virgl.h"
#include "i915.h"

#define RESOURCE_DEPTH                  (VIDEO_SCREEN + 1)
#define RESOURCE_VERTICES               (VIDEO_SCREEN + 2)
#define HANDLE_BLEND                    1
#define HANDLE_RASTERIZER               2
#define HANDLE_DEPTH                    3
#define HANDLE_VERTEXSHADER             4
#define HANDLE_FRAGMENTSHADER           5
#define HANDLE_ELEMENTS                 6
#define HANDLE_COLORSURFACE             7
#define HANDLE_DEPTHSURFACE             8
#define FACES                           6
#define FACECORNERS                     4
#define FACEVERTICES                    6
#define VERTICES                        (FACES * FACEVERTICES)
#define VERTEXFLOATS                    6
#define FLOATS                          (VERTICES * VERTEXFLOATS)
#define MATRIXFLOATS                    16
#define SECONDSPERTURN                  6
#define TILT                            0.5
#define DISTANCE                        5.0
#define FOCAL                           2.0
#define NEAR                            1.0
#define FAR                             10.0

static char *vertexshader =
    "VERT\n"
    "DCL IN[0]\n"
    "DCL IN[1]\n"
    "DCL OUT[0], POSITION\n"
    "DCL OUT[1], GENERIC[0]\n"
    "DCL CONST[0..3]\n"
    "DCL TEMP[0]\n"
    "MUL TEMP[0], IN[0].xxxx, CONST[0]\n"
    "MAD TEMP[0], IN[0].yyyy, CONST[1], TEMP[0]\n"
    "MAD TEMP[0], IN[0].zzzz, CONST[2], TEMP[0]\n"
    "ADD OUT[0], TEMP[0], CONST[3]\n"
    "MOV OUT[1], IN[1]\n"
    "END\n";
static char *fragmentshader =
    "FRAG\n"
    "DCL IN[0], GENERIC[0], PERSPECTIVE\n"
    "DCL OUT[0], COLOR\n"
    "MOV OUT[0], IN[0]\n"
    "END\n";
static float corners[FACES][FACECORNERS][3] = {
    {{-1, -1, 1}, {1, -1, 1}, {1, 1, 1}, {-1, 1, 1}},
    {{1, -1, -1}, {-1, -1, -1}, {-1, 1, -1}, {1, 1, -1}},
    {{1, -1, 1}, {1, -1, -1}, {1, 1, -1}, {1, 1, 1}},
    {{-1, -1, -1}, {-1, -1, 1}, {-1, 1, 1}, {-1, 1, -1}},
    {{-1, 1, 1}, {1, 1, 1}, {1, 1, -1}, {-1, 1, -1}},
    {{-1, -1, -1}, {1, -1, -1}, {1, -1, 1}, {-1, -1, 1}}
};
static float colors[FACES][4] = {
    {0.9, 0.2, 0.2, 1.0},
    {0.9, 0.6, 0.1, 1.0},
    {0.2, 0.7, 0.3, 1.0},
    {0.2, 0.4, 0.9, 1.0},
    {0.95, 0.95, 0.95, 1.0},
    {0.9, 0.9, 0.2, 1.0}
};
static unsigned int facevertices[FACEVERTICES] = {0, 1, 2, 0, 2, 3};
static float background[4] = {0.0, 0.06, 0.12, 1.0};
static struct virgl_stream stream;
static struct i915_stream i915stream;
static struct keys keys;
static unsigned int timer;
static unsigned int video;
static unsigned int commands;
static unsigned int width;
static unsigned int height;

static void setupvertices(void)
{

    float vertices[FLOATS];
    unsigned int count = 0;
    unsigned int face;

    for (face = 0; face < FACES; face++)
    {

        unsigned int i;

        for (i = 0; i < FACEVERTICES; i++)
        {

            unsigned int j;

            for (j = 0; j < 3; j++)
                vertices[count++] = corners[face][facevertices[i]][j];

            for (j = 0; j < 3; j++)
                vertices[count++] = colors[face][j];

        }

    }

    virgl_writebuffer(&stream, RESOURCE_VERTICES, 0, FLOATS, vertices);

}

static unsigned int createresources(void)
{

    struct message_videoresource depth;
    struct message_videoresource vertices;

    depth.id = RESOURCE_DEPTH;
    depth.target = VIRGL_TARGET_TEXTURE2D;
    depth.format = VIRGL_FORMAT_Z24X8;
    depth.bind = VIRGL_BIND_DEPTH;
    depth.width = width;
    depth.height = height;
    vertices.id = RESOURCE_VERTICES;
    vertices.target = VIRGL_TARGET_BUFFER;
    vertices.format = VIRGL_FORMAT_R8;
    vertices.bind = VIRGL_BIND_VERTEXBUFFER;
    vertices.width = FLOATS * sizeof (float);
    vertices.height = 1;

    return channel_send(video, MESSAGE_TYPE_VIDEORESOURCE, sizeof (struct message_videoresource), &depth) && channel_send(video, MESSAGE_TYPE_VIDEORESOURCE, sizeof (struct message_videoresource), &vertices);

}

static unsigned int setupvirgl(void)
{

    if (createresources())
    {

        virgl_init(&stream);
        virgl_createblend(&stream, HANDLE_BLEND);
        virgl_createrasterizer(&stream, HANDLE_RASTERIZER);
        virgl_createdepth(&stream, HANDLE_DEPTH);
        virgl_createshader(&stream, HANDLE_VERTEXSHADER, VIRGL_SHADER_VERTEX, vertexshader);
        virgl_createshader(&stream, HANDLE_FRAGMENTSHADER, VIRGL_SHADER_FRAGMENT, fragmentshader);
        virgl_createvertexelements(&stream, HANDLE_ELEMENTS, 2, VIRGL_FORMAT_R32G32B32, 3 * sizeof (float));
        virgl_createsurface(&stream, HANDLE_COLORSURFACE, VIDEO_SCREEN, VIRGL_FORMAT_B8G8R8X8);
        virgl_createsurface(&stream, HANDLE_DEPTHSURFACE, RESOURCE_DEPTH, VIRGL_FORMAT_Z24X8);
        virgl_bindobject(&stream, VIRGL_OBJECT_BLEND, HANDLE_BLEND);
        virgl_bindobject(&stream, VIRGL_OBJECT_RASTERIZER, HANDLE_RASTERIZER);
        virgl_bindobject(&stream, VIRGL_OBJECT_DEPTH, HANDLE_DEPTH);
        virgl_bindobject(&stream, VIRGL_OBJECT_VERTEXELEMENTS, HANDLE_ELEMENTS);
        virgl_bindshader(&stream, HANDLE_VERTEXSHADER, VIRGL_SHADER_VERTEX);
        virgl_bindshader(&stream, HANDLE_FRAGMENTSHADER, VIRGL_SHADER_FRAGMENT);
        virgl_setframebuffer(&stream, HANDLE_COLORSURFACE, HANDLE_DEPTHSURFACE);
        virgl_setviewport(&stream, width, height);
        virgl_setvertexbuffer(&stream, RESOURCE_VERTICES, VERTEXFLOATS * sizeof (float));
        setupvertices();

        return virgl_submit(&stream, video);

    }

    return 0;

}

static void setmatrix(float *matrix, double angle)
{

    double sx = math_sin(TILT);
    double cx = math_cos(TILT);
    double sy = math_sin(angle);
    double cy = math_cos(angle);
    double scalex = FOCAL * height / width;
    double scalez = (FAR + NEAR) / (NEAR - FAR);

    matrix[0] = scalex * cy;
    matrix[1] = FOCAL * sx * sy;
    matrix[2] = scalez * -cx * sy;
    matrix[3] = cx * sy;
    matrix[4] = 0;
    matrix[5] = FOCAL * cx;
    matrix[6] = scalez * sx;
    matrix[7] = -sx;
    matrix[8] = scalex * sy;
    matrix[9] = FOCAL * -sx * cy;
    matrix[10] = scalez * cx * cy;
    matrix[11] = -cx * cy;
    matrix[12] = 0;
    matrix[13] = 0;
    matrix[14] = 2 * FAR * NEAR / (NEAR - FAR) - scalez * DISTANCE;
    matrix[15] = DISTANCE;

}

static void drawvirgl(float *matrix)
{

    virgl_init(&stream);
    virgl_clear(&stream, background[0], background[1], background[2]);
    virgl_setconstants(&stream, VIRGL_SHADER_VERTEX, MATRIXFLOATS, matrix);
    virgl_draw(&stream, 0, VERTICES);
    virgl_submit(&stream, video);

}

static unsigned int setupi915(void)
{

    struct message_videoresource depth;

    depth.id = RESOURCE_DEPTH;
    depth.target = 0;
    depth.format = 0;
    depth.bind = 0;
    depth.width = width;
    depth.height = height;

    return channel_send(video, MESSAGE_TYPE_VIDEORESOURCE, sizeof (struct message_videoresource), &depth);

}

static float transform(float *matrix, float *corner, unsigned int row)
{

    return corner[0] * matrix[row] + corner[1] * matrix[4 + row] + corner[2] * matrix[8 + row] + matrix[12 + row];

}

static void addvertices(float *matrix)
{

    unsigned int i;

    for (i = 0; i < VERTICES; i++)
    {

        unsigned int face = i / FACEVERTICES;
        float *corner = corners[face][facevertices[i % FACEVERTICES]];
        float w = transform(matrix, corner, 3);

        i915_addvertex(&i915stream, (1 + transform(matrix, corner, 0) / w) * width / 2, (1 - transform(matrix, corner, 1) / w) * height / 2, (1 + transform(matrix, corner, 2) / w) / 2, colors[face]);

    }

    for (i = 0; i < FACEVERTICES; i++)
    {

        float *corner = corners[0][facevertices[i]];

        i915_addvertex(&i915stream, (1 + corner[0]) * width / 2, (1 + corner[1]) * height / 2, 1.0, background);

    }

}

/* this goes straight to the visible screen, so depth is settled first and then each pixel gets its color only once */
static void drawi915(float *matrix)
{

    i915_init(&i915stream, width, height);
    i915_setdepth(&i915stream, RESOURCE_DEPTH, width, height);
    addvertices(matrix);
    i915_drawdepth(&i915stream, VERTICES, FACEVERTICES, I915_COMPARE_ALWAYS);
    i915_drawdepth(&i915stream, 0, VERTICES, I915_COMPARE_LESS);
    i915_draw(&i915stream, 0, VERTICES, I915_COMPARE_LESSEQUAL);
    i915_draw(&i915stream, VERTICES, FACEVERTICES, I915_COMPARE_LESSEQUAL);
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

static void draw(float *matrix)
{

    switch (commands)
    {

    case VIDEO_COMMANDS_VIRGL:
        drawvirgl(matrix);

        break;

    case VIDEO_COMMANDS_I915:
        drawi915(matrix);

        break;

    }

}

static void onchange(struct message *message)
{

    struct timer_state *state = page_state(timer);

    if (state)
    {

        unsigned int period = state->hz * SECONDSPERTURN;
        float matrix[MATRIXFLOATS];

        setmatrix(matrix, 2 * MATH_PI * (state->counter % period) / period);
        draw(matrix);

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
    struct video_state *state;

    videoconf.width = config_getdecimal("width");
    videoconf.height = config_getdecimal("height");
    videoconf.bpp = config_getdecimal("bpp");

    channel_send(video, MESSAGE_TYPE_VIDEOCONF, sizeof (struct message_videoconf), &videoconf);

    state = page_state(video);

    if (state)
    {

        width = state->width;
        height = state->height;
        commands = state->commands;

    }

    if (width && height && setup())
    {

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

