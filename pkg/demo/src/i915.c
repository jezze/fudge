#include <fudge.h>
#include <abi.h>
#include "i915.h"

/* everything a frame needs is one message: commands first, then what they point to, at these offsets */
#define OFFSET_SHADER8                  0x600
#define OFFSET_SHADER16                 0x680
#define OFFSET_BLEND                    0x740
#define OFFSET_BLENDHIDDEN              0x7C0
#define OFFSET_COLORCALC                0x840
#define OFFSET_VIEWPORT                 0x860
#define OFFSET_SURFACE                  0x880
#define OFFSET_BINDINGS                 0x900
#define OFFSET_VERTICES                 0xA00
#define COMMAND_BATCHEND                0x05000000
#define COMMAND_STORE                   0x10000002
#define STORE_WORDS                     4
#define STORE_TRIES                     100
#define COMMAND_BASEADDRESS             0x61010014
#define COMMAND_VERTEXSTATISTICS        0x680B0000
#define COMMAND_SELECT3D                0x69041310
#define COMMAND_CLEARPARAMS             0x78040001
#define COMMAND_DEPTHBUFFER             0x78050006
#define COMMAND_STENCILBUFFER           0x78060006
#define COMMAND_DEPTHHIERARCHY          0x78070003
#define COMMAND_VERTEXBUFFERS           0x78080003
#define COMMAND_VERTEXELEMENTS          0x78090005
#define COMMAND_MULTISAMPLE             0x780D0000
#define COMMAND_COLORCALC               0x780E0000
#define COMMAND_VERTEXSHADER            0x78100007
#define COMMAND_GEOMETRYSHADER          0x78110008
#define COMMAND_CLIP                    0x78120002
#define COMMAND_SETUP                   0x78130002
#define COMMAND_WINDOW                  0x78140000
#define COMMAND_SAMPLEMASK              0x78180000
#define COMMAND_HULLSHADER              0x781B0007
#define COMMAND_TESSELLATE              0x781C0003
#define COMMAND_DOMAINSHADER            0x781D0009
#define COMMAND_STREAMOUT               0x781E0003
#define COMMAND_SETUPOUTPUT             0x781F0004
#define COMMAND_PIXELSHADER             0x7820000A
#define COMMAND_VIEWPORT                0x78230000
#define COMMAND_BLEND                   0x78240000
#define COMMAND_BINDINGSVERTEX          0x78260000
#define COMMAND_BINDINGSHULL            0x78270000
#define COMMAND_BINDINGSDOMAIN          0x78280000
#define COMMAND_BINDINGSGEOMETRY        0x78290000
#define COMMAND_BINDINGSPIXEL           0x782A0000
#define COMMAND_INSTANCING              0x78490001
#define COMMAND_SYSTEMVALUES            0x784A0000
#define COMMAND_TOPOLOGY                0x784B0000
#define COMMAND_CHROMAKEY               0x784C0000
#define COMMAND_PIXELBLEND              0x784D0000
#define COMMAND_DEPTHSTENCIL            0x784E0002
#define COMMAND_PIXELEXTRA              0x784F0000
#define COMMAND_RASTER                  0x78500003
#define COMMAND_DEPTHOPERATION          0x78520003
#define COMMAND_SYSTEMVALUES2           0x78560001
#define COMMAND_URBVERTEX               0x78580001
#define COMMAND_URBHULL                 0x78590001
#define COMMAND_URBDOMAIN               0x785A0001
#define COMMAND_URBGEOMETRY             0x785B0001
#define COMMAND_REPLICATION             0x786C0004
#define COMMAND_CONSTANTS               0x786D1F00
#define COMMAND_DEPTHBOUNDS             0x78710002
#define COMMAND_RECTANGLE               0x79000002
#define COMMAND_LINES                   0x790A0001
#define COMMAND_PUSHVERTEX              0x79120000
#define COMMAND_PUSHHULL                0x79130000
#define COMMAND_PUSHDOMAIN              0x79140000
#define COMMAND_PUSHGEOMETRY            0x79150000
#define COMMAND_PUSHPIXEL               0x79160000
#define COMMAND_BINDINGPOOL             0x79190002
#define COMMAND_SAMPLEPATTERN           0x791C0007
#define COMMAND_MODE                    0x791E0000
#define COMMAND_SLICEHASH               0x791F000C
#define COMMAND_PIPEPLAIN               0x7A000004
#define COMMAND_PIPE                    0x7A000204
#define COMMAND_DRAW                    0x7B000005
#define PIPE_WAIT                       0x00100002
#define PIPE_WRITE                      0x00004000
#define PRIMITIVE_TRIANGLES             4
#define UNCACHED                        6
#define BASE_COMMANDS                   (I915_COMMANDS | (UNCACHED << 4) | 1)
#define BASE_ZERO                       ((UNCACHED << 4) | 1)
#define SIZE_ALL                        0xFFFFF001
#define FLOAT_ONE                       0x3F800000
#define BLEND_TARGETS                   8
#define BLEND_CLAMP                     0x0000000B
#define BLEND_HIDDEN                    0x0000000F
#define VIEWPORTS                       4
#define DEPTH_FLOAT                     0x31000000
#define DEPTH_NONE                      0xE1000000
#define DEPTH_ENABLE                    (1 << 1)
#define DEPTH_WRITE                     (1 << 0)
#define TILE_WIDTH                      128
#define SHADER_LAYOUT                   0x40040000
#define SHADER_THREADS                  0x1F800003
#define SHADER_REGISTERS                0x00040006
#define SHADER_NARROWTHREADS            0x1F800001
#define SHADER_NARROWREGISTERS          0x00040000
#define SHADER8_WORDS                   28
#define SHADER16_WORDS                  44
#define STATE_WORDS                     246

/* from mesa: blends the colors of the three corners and writes the result, for 8 and 16 pixels at a time */
static unsigned int shader8[SHADER8_WORDS] = {
    0x0003005B, 0x000402A0, 0x02020464, 0x03050424,
    0x0003005B, 0x010402A0, 0x020204E4, 0x030504A4,
    0x0003005B, 0x060402A0, 0x02020564, 0x03050524,
    0x0003005B, 0x070402A0, 0x020205E4, 0x030505A4,
    0x217F045B, 0x04020001,
    0x217C045B, 0x04020171,
    0x217D045B, 0x05020601,
    0x217E045B, 0x05020771,
    0x00030132, 0x00000004, 0x58007F0C, 0x00C47C1C
};
static unsigned int shader16[SHADER16_WORDS] = {
    0x640C0061, 0x00100200,
    0x640D0061, 0x00100400,
    0x64000061, 0x00100300,
    0x64010061, 0x00100500,
    0x80000101, 0x00000000, 0x00000000, 0x00000000,
    0x0004005B, 0x020402A0, 0x02020664, 0x00050624,
    0x0004005B, 0x040402A0, 0x020206E4, 0x000506A4,
    0x0004005B, 0x080402A0, 0x02020764, 0x00050724,
    0x0004005B, 0x0A0402A0, 0x020207E4, 0x000507A4,
    0x80000401, 0x00000000, 0x00000000, 0x00000000,
    0x207E005B, 0x060C0201,
    0x2078045B, 0x060C0471,
    0x207A045B, 0x070C0801,
    0x207C045B, 0x070C0A71,
    0x00040132, 0x00000004, 0x50007E14, 0x00C47834
};
static unsigned int state[STATE_WORDS] = {
    COMMAND_SELECT3D,
    COMMAND_BASEADDRESS, BASE_ZERO, 0, UNCACHED << 16, BASE_COMMANDS, 0, BASE_COMMANDS, 0, BASE_ZERO, 0, BASE_COMMANDS, 0,
    SIZE_ALL, SIZE_ALL, SIZE_ALL, SIZE_ALL, UNCACHED << 4, 0, 0, UNCACHED << 4, 0, 0,
    COMMAND_PIPE, 0x00100404, 0, 0, 0, 0,
    COMMAND_SLICEHASH, 0x00000002, 0, 0, 0, 0, 0x24491244, 0x49124491, 0x12449124, 0x44912449, 0x91244912, 0x24491244, 0x49124491, 0x12449124,
    COMMAND_MODE, 0x00200020,
    COMMAND_RECTANGLE, 0, 0xFFFFFFFF, 0,
    COMMAND_SAMPLEPATTERN, 0xC75A7599, 0xB3DBAD36, 0x2C42816E, 0x10EFF408, 0xF1BF173D, 0x53D97B95, 0xAE2AE662, 0x008844CC,
    COMMAND_LINES, 0, 0,
    COMMAND_CHROMAKEY, 0,
    COMMAND_DEPTHOPERATION, 0, 0, 0, 0,
    COMMAND_PUSHVERTEX, 0x00000006,
    COMMAND_PUSHHULL, 0x00060006,
    COMMAND_PUSHDOMAIN, 0x000C0006,
    COMMAND_PUSHGEOMETRY, 0x00120006,
    COMMAND_PUSHPIXEL, 0x00180008,
    COMMAND_VERTEXELEMENTS, 0x02000000, 0x22220000, 0x02000000, 0x11110000, 0x02000010, 0x11110000,
    COMMAND_VERTEXSTATISTICS | 1,
    COMMAND_SYSTEMVALUES, 0,
    COMMAND_SYSTEMVALUES2, 0, 0,
    COMMAND_INSTANCING, 0, 0,
    COMMAND_INSTANCING, 1, 0,
    COMMAND_INSTANCING, 2, 0,
    COMMAND_TOPOLOGY, PRIMITIVE_TRIANGLES,
    COMMAND_URBVERTEX, 0x00801000, 0x0DF80DF8,
    COMMAND_URBHULL, 0x00801000, 0,
    COMMAND_URBDOMAIN, 0x00801000, 0,
    COMMAND_URBGEOMETRY, 0x00801000, 0,
    COMMAND_PIXELBLEND, 0x40000000,
    COMMAND_COLORCALC, OFFSET_COLORCALC | 1,
    COMMAND_DEPTHBOUNDS, 0, 0, FLOAT_ONE,
    COMMAND_CONSTANTS, UNCACHED,
    COMMAND_MULTISAMPLE, 0,
    COMMAND_SAMPLEMASK, 1,
    COMMAND_VERTEXSHADER, 0, 0, 0, 0, 0, 0, 0, 0,
    COMMAND_HULLSHADER, 0, 0, 0, 0, 0, 0, 0, 0,
    COMMAND_TESSELLATE, 0, 0, 0, 0,
    COMMAND_DOMAINSHADER, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    COMMAND_STREAMOUT, 0, 0, 0, 0,
    COMMAND_GEOMETRYSHADER, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    COMMAND_CLIP, 0x00000400, 0x00000200, 0,
    COMMAND_SETUP, 0, 0, 0,
    COMMAND_RASTER, 0x00010000, 0, 0, 0,
    COMMAND_SETUPOUTPUT, 0x30400820, 0, 0, 0xFFFFFFFF, 0xFFFFFFFF,
    COMMAND_WINDOW, 0x80000800,
    COMMAND_PIXELSHADER, OFFSET_SHADER8, 0, SHADER_LAYOUT, 0, 0, SHADER_THREADS, SHADER_REGISTERS, OFFSET_SHADER8, 0, OFFSET_SHADER16, 0,
    COMMAND_PIXELEXTRA, 0x80000100,
    COMMAND_VIEWPORT, OFFSET_VIEWPORT,
    COMMAND_REPLICATION, 0, 0, 0, 0, 0,
    COMMAND_PIPE, 0x00100000, 0, 0, 0, 0,
    COMMAND_BINDINGPOOL, I915_COMMANDS | 0x800 | UNCACHED, 0, 0x00080000,
    COMMAND_PIPE, 0x00100404, 0, 0, 0, 0,
    COMMAND_BINDINGSVERTEX, 0,
    COMMAND_BINDINGSHULL, 0,
    COMMAND_BINDINGSDOMAIN, 0,
    COMMAND_BINDINGSGEOMETRY, 0,
    COMMAND_BINDINGSPIXEL, OFFSET_BINDINGS >> 3
};

static void put(struct i915_stream *stream, unsigned int value)
{

    if (stream->count < OFFSET_SHADER8 / 4)
        stream->words[stream->count++] = value;

}

static void putzeros(struct i915_stream *stream, unsigned int count)
{

    unsigned int i;

    for (i = 0; i < count; i++)
        put(stream, 0);

}

static void putwords(struct i915_stream *stream, unsigned int count, unsigned int *values)
{

    unsigned int i;

    for (i = 0; i < count; i++)
        put(stream, values[i]);

}

static void setwords(struct i915_stream *stream, unsigned int offset, unsigned int count, unsigned int *values)
{

    unsigned int i;

    for (i = 0; i < count; i++)
        stream->words[offset / 4 + i] = values[i];

}

static unsigned int toword(float value)
{

    union {float value; unsigned int word;} convert;

    convert.value = value;

    return convert.word;

}

static void setblend(struct i915_stream *stream, unsigned int offset, unsigned int mask)
{

    unsigned int i;

    for (i = 0; i < BLEND_TARGETS; i++)
    {

        stream->words[offset / 4 + 1 + i * 2] = mask;
        stream->words[offset / 4 + 2 + i * 2] = BLEND_CLAMP;

    }

}

static void setscreen(struct i915_stream *stream, unsigned int width, unsigned int height)
{

    unsigned int surface = OFFSET_SURFACE / 4;

    stream->words[surface] = 0x23014000;
    stream->words[surface + 1] = UNCACHED << 24;
    stream->words[surface + 2] = ((height - 1) << 16) | (width - 1);
    stream->words[surface + 3] = width * 4 - 1;
    stream->words[surface + 5] = 0x00000100;
    stream->words[surface + 7] = 0x09770000;
    stream->words[surface + 8] = I915_ADDRESS(VIDEO_SCREEN);
    stream->words[OFFSET_BINDINGS / 4] = OFFSET_SURFACE;

}

void i915_init(struct i915_stream *stream, unsigned int width, unsigned int height)
{

    unsigned int i;

    buffer_clear(stream, sizeof (struct i915_stream));
    setwords(stream, OFFSET_SHADER8, SHADER8_WORDS, shader8);
    setwords(stream, OFFSET_SHADER16, SHADER16_WORDS, shader16);
    setblend(stream, OFFSET_BLEND, 0);
    setblend(stream, OFFSET_BLENDHIDDEN, BLEND_HIDDEN);
    setscreen(stream, width, height);

    for (i = 0; i < VIEWPORTS; i++)
        stream->words[OFFSET_VIEWPORT / 4 + 1 + i * 2] = FLOAT_ONE;

    putwords(stream, STATE_WORDS, state);
    put(stream, COMMAND_VERTEXBUFFERS);
    put(stream, 0x02004000 | (UNCACHED << 16) | (I915_VERTEXWORDS * 4));
    put(stream, I915_COMMANDS + OFFSET_VERTICES);
    put(stream, 0);
    put(stream, MESSAGE_SIZE - OFFSET_VERTICES);

}

static void finishdepth(struct i915_stream *stream)
{

    put(stream, COMMAND_STENCILBUFFER);
    put(stream, 0xE0000000);
    putzeros(stream, 3);
    put(stream, UNCACHED);
    putzeros(stream, 2);
    put(stream, COMMAND_DEPTHHIERARCHY);
    put(stream, UNCACHED << 25);
    putzeros(stream, 3);
    put(stream, COMMAND_CLEARPARAMS);
    putzeros(stream, 2);
    put(stream, COMMAND_PIPEPLAIN);
    put(stream, PIPE_WRITE);
    put(stream, I915_COMMANDS + MESSAGE_SIZE);
    putzeros(stream, 3);

}

void i915_setdepth(struct i915_stream *stream, unsigned int resource, unsigned int width, unsigned int height)
{

    unsigned int pitch = (width * 4 + TILE_WIDTH - 1) & ~(TILE_WIDTH - 1);

    put(stream, COMMAND_DEPTHBUFFER);
    put(stream, DEPTH_FLOAT | (pitch - 1));
    put(stream, I915_ADDRESS(resource));
    put(stream, 0);
    put(stream, ((height - 1) << 17) | ((width - 1) << 1));
    put(stream, UNCACHED);
    put(stream, 0x04000000);
    put(stream, (height + 3) / 4);
    finishdepth(stream);

}

void i915_cleardepth(struct i915_stream *stream)
{

    put(stream, COMMAND_DEPTHBUFFER);
    put(stream, DEPTH_NONE);
    putzeros(stream, 3);
    put(stream, UNCACHED);
    putzeros(stream, 2);
    finishdepth(stream);

}

/* a shader that needs too many registers to run 16 pixels wide has no wide part and runs 8 */
void i915_setshader(struct i915_stream *stream, unsigned int resource, unsigned int offset, unsigned int wide)
{

    unsigned int address = I915_ADDRESS(resource) - I915_COMMANDS + offset;

    put(stream, COMMAND_PIXELSHADER);
    put(stream, address);
    put(stream, 0);
    put(stream, SHADER_LAYOUT);
    putzeros(stream, 2);
    put(stream, (wide) ? SHADER_THREADS : SHADER_NARROWTHREADS);
    put(stream, (wide) ? SHADER_REGISTERS : SHADER_NARROWREGISTERS);
    put(stream, address);
    put(stream, 0);
    put(stream, address + wide);
    put(stream, 0);

}

void i915_addvertex(struct i915_stream *stream, float x, float y, float z, float *values)
{

    if (stream->vertices < I915_VERTICES)
    {

        unsigned int vertex = OFFSET_VERTICES / 4 + stream->vertices * I915_VERTEXWORDS;

        stream->words[vertex] = toword(x);
        stream->words[vertex + 1] = toword(y);
        stream->words[vertex + 2] = toword(z);
        stream->words[vertex + 3] = FLOAT_ONE;
        stream->words[vertex + 4] = toword(values[0]);
        stream->words[vertex + 5] = toword(values[1]);
        stream->words[vertex + 6] = toword(values[2]);
        stream->words[vertex + 7] = toword(values[3]);
        stream->vertices++;

    }

}

static void draw(struct i915_stream *stream, unsigned int start, unsigned int count, unsigned int blend, unsigned int depth)
{

    put(stream, COMMAND_BLEND);
    put(stream, blend | 1);
    put(stream, COMMAND_DEPTHSTENCIL);
    put(stream, depth);
    putzeros(stream, 2);
    put(stream, COMMAND_DRAW);
    put(stream, PRIMITIVE_TRIANGLES);
    put(stream, count);
    put(stream, start);
    put(stream, 1);
    putzeros(stream, 2);

}

void i915_draw(struct i915_stream *stream, unsigned int start, unsigned int count, unsigned int compare)
{

    draw(stream, start, count, OFFSET_BLEND, (compare) ? DEPTH_ENABLE | (compare << 5) : 0);

}

void i915_drawdepth(struct i915_stream *stream, unsigned int start, unsigned int count, unsigned int compare)
{

    draw(stream, start, count, OFFSET_BLENDHIDDEN, DEPTH_ENABLE | DEPTH_WRITE | (compare << 5));

}

unsigned int i915_submit(struct i915_stream *stream, unsigned int target)
{

    put(stream, COMMAND_PIPE);
    put(stream, PIPE_WAIT);
    putzeros(stream, 4);
    put(stream, COMMAND_BATCHEND);

    return channel_send(target, MESSAGE_TYPE_VIDEOSUBMIT, MESSAGE_SIZE, stream->words);

}

/* the commands carry the words themselves, so this works for any amount in any resource */
unsigned int i915_write(struct i915_stream *stream, unsigned int target, unsigned int resource, unsigned int offset, unsigned int count, unsigned int *words)
{

    unsigned int max = (I915_WORDS - 1) / STORE_WORDS;
    unsigned int i;

    for (i = 0; i < count; i += max)
    {

        unsigned int j;

        stream->count = 0;

        for (j = 0; j < max && i + j < count; j++)
        {

            stream->words[stream->count++] = COMMAND_STORE;
            stream->words[stream->count++] = I915_ADDRESS(resource) + offset + (i + j) * 4;
            stream->words[stream->count++] = 0;
            stream->words[stream->count++] = words[i + j];

        }

        stream->words[stream->count++] = COMMAND_BATCHEND;

        /* refused for as long as the last one is running */
        for (j = 0; j < STORE_TRIES && !channel_send(target, MESSAGE_TYPE_VIDEOSUBMIT, stream->count * 4, stream->words); j++);

        if (j == STORE_TRIES)
            return 0;

    }

    return 1;

}

