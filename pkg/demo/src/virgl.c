#include <fudge.h>
#include <abi.h>
#include "virgl.h"

#define COMMAND_CREATEOBJECT            1
#define COMMAND_BINDOBJECT              2
#define COMMAND_SETVIEWPORT             4
#define COMMAND_SETFRAMEBUFFER          5
#define COMMAND_SETVERTEXBUFFERS        6
#define COMMAND_CLEAR                   7
#define COMMAND_DRAW                    8
#define COMMAND_INLINEWRITE             9
#define COMMAND_SETCONSTANTS            12
#define COMMAND_BINDSHADER              31
#define COLORBUFFERS                    8
#define COLORMASK_ALL                   (0x0Fu << 27)
#define RASTERIZER_DEPTHCLIP            (1 << 1)
#define RASTERIZER_PIXELCENTER          (1 << 29)
#define DEPTH_ENABLE                    (1 << 0)
#define DEPTH_WRITE                     (1 << 1)
#define DEPTH_LESS                      (1 << 2)
#define SHADER_TOKENS                   1024
#define SHADER_HEADER                   6
#define SHADER_CONTINUE                 0x80000000
#define CLEAR_DEPTH                     (1 << 0)
#define CLEAR_COLOR                     (1 << 2)
#define CLEAR_DEPTHONELOW               0x00000000
#define CLEAR_DEPTHONEHIGH              0x3FF00000
#define PRIMITIVE_TRIANGLES             4

static void put(struct virgl_stream *stream, unsigned int value)
{

    if (stream->count < VIRGL_WORDS)
        stream->words[stream->count++] = value;

}

static void putzeros(struct virgl_stream *stream, unsigned int count)
{

    unsigned int i;

    for (i = 0; i < count; i++)
        put(stream, 0);

}

static void putfloat(struct virgl_stream *stream, float value)
{

    union {float value; unsigned int word;} convert;

    convert.value = value;

    put(stream, convert.word);

}

static void putfloats(struct virgl_stream *stream, unsigned int count, float *values)
{

    unsigned int i;

    for (i = 0; i < count; i++)
        putfloat(stream, values[i]);

}

static void puttext(struct virgl_stream *stream, unsigned int count, char *text)
{

    unsigned int i;

    for (i = 0; i < count; i += 4)
    {

        unsigned int word = 0;
        unsigned int j;

        for (j = 0; j < 4 && i + j < count; j++)
            word |= (unsigned int)(unsigned char)text[i + j] << (j * 8);

        put(stream, word);

    }

}

static void putcommand(struct virgl_stream *stream, unsigned int command, unsigned int object, unsigned int length)
{

    put(stream, command | (object << 8) | (length << 16));

}

void virgl_init(struct virgl_stream *stream)
{

    stream->count = 0;

}

unsigned int virgl_submit(struct virgl_stream *stream, unsigned int target)
{

    return channel_send(target, MESSAGE_TYPE_VIDEOSUBMIT, stream->count * 4, stream->words);

}

void virgl_createblend(struct virgl_stream *stream, unsigned int handle)
{

    putcommand(stream, COMMAND_CREATEOBJECT, VIRGL_OBJECT_BLEND, 3 + COLORBUFFERS);
    put(stream, handle);
    putzeros(stream, 2);
    put(stream, COLORMASK_ALL);
    putzeros(stream, COLORBUFFERS - 1);

}

void virgl_createrasterizer(struct virgl_stream *stream, unsigned int handle)
{

    putcommand(stream, COMMAND_CREATEOBJECT, VIRGL_OBJECT_RASTERIZER, 9);
    put(stream, handle);
    put(stream, RASTERIZER_DEPTHCLIP | RASTERIZER_PIXELCENTER);
    putfloat(stream, 1.0);
    putzeros(stream, 2);
    putfloat(stream, 1.0);
    putzeros(stream, 3);

}

void virgl_createdepth(struct virgl_stream *stream, unsigned int handle)
{

    putcommand(stream, COMMAND_CREATEOBJECT, VIRGL_OBJECT_DEPTH, 5);
    put(stream, handle);
    put(stream, DEPTH_ENABLE | DEPTH_WRITE | DEPTH_LESS);
    putzeros(stream, 3);

}

void virgl_createshader(struct virgl_stream *stream, unsigned int handle, unsigned int type, char *text)
{

    unsigned int count = cstring_length_zero(text);

    putcommand(stream, COMMAND_CREATEOBJECT, VIRGL_OBJECT_SHADER, 5 + (count + 3) / 4);
    put(stream, handle);
    put(stream, type);
    put(stream, count);
    put(stream, SHADER_TOKENS);
    put(stream, 0);
    puttext(stream, count, text);

}

static void startshader(struct virgl_stream *stream, unsigned int handle, unsigned int type, unsigned int tokens, unsigned int length)
{

    virgl_init(stream);
    putcommand(stream, COMMAND_CREATEOBJECT, VIRGL_OBJECT_SHADER, 0);
    put(stream, handle);
    put(stream, type);
    put(stream, length);
    put(stream, tokens);
    put(stream, 0);

}

static unsigned int endshader(struct virgl_stream *stream, unsigned int target)
{

    stream->words[0] |= (stream->count - 1) << 16;

    return virgl_submit(stream, target);

}

/* a long shader takes several submits, each but the first one says where it continues */
unsigned int virgl_writeshader(struct virgl_stream *stream, unsigned int target, unsigned int handle, unsigned int type, unsigned int tokens, unsigned int count, char **lines)
{

    unsigned int length = 1;
    unsigned int total = 0;
    unsigned int word = 0;
    unsigned int i;

    for (i = 0; i < count; i++)
        length += cstring_length(lines[i]);

    startshader(stream, handle, type, tokens, length);

    for (i = 0; i < count; i++)
    {

        char *line = lines[i];
        unsigned int j;

        for (j = 0; line[j]; j++)
        {

            word |= (unsigned int)(unsigned char)line[j] << ((total % 4) * 8);
            total++;

            if (!(total % 4))
            {

                put(stream, word);

                word = 0;

                if (stream->count == VIRGL_WORDS)
                {

                    if (!endshader(stream, target))
                        return 0;

                    startshader(stream, handle, type, tokens, total | SHADER_CONTINUE);

                }

            }

        }

    }

    put(stream, word);

    return endshader(stream, target);

}

void virgl_createvertexelements(struct virgl_stream *stream, unsigned int handle, unsigned int count, unsigned int format, unsigned int size)
{

    unsigned int i;

    putcommand(stream, COMMAND_CREATEOBJECT, VIRGL_OBJECT_VERTEXELEMENTS, 1 + count * 4);
    put(stream, handle);

    for (i = 0; i < count; i++)
    {

        put(stream, i * size);
        putzeros(stream, 2);
        put(stream, format);

    }

}

void virgl_createsurface(struct virgl_stream *stream, unsigned int handle, unsigned int resource, unsigned int format)
{

    putcommand(stream, COMMAND_CREATEOBJECT, VIRGL_OBJECT_SURFACE, 5);
    put(stream, handle);
    put(stream, resource);
    put(stream, format);
    putzeros(stream, 2);

}

void virgl_bindobject(struct virgl_stream *stream, unsigned int object, unsigned int handle)
{

    putcommand(stream, COMMAND_BINDOBJECT, object, 1);
    put(stream, handle);

}

void virgl_bindshader(struct virgl_stream *stream, unsigned int handle, unsigned int type)
{

    putcommand(stream, COMMAND_BINDSHADER, 0, 2);
    put(stream, handle);
    put(stream, type);

}

void virgl_setframebuffer(struct virgl_stream *stream, unsigned int color, unsigned int depth)
{

    putcommand(stream, COMMAND_SETFRAMEBUFFER, 0, 3);
    put(stream, 1);
    put(stream, depth);
    put(stream, color);

}

void virgl_setviewport(struct virgl_stream *stream, unsigned int width, unsigned int height)
{

    putcommand(stream, COMMAND_SETVIEWPORT, 0, 7);
    put(stream, 0);
    putfloat(stream, width / 2.0);
    putfloat(stream, height / 2.0);
    putfloat(stream, 0.5);
    putfloat(stream, width / 2.0);
    putfloat(stream, height / 2.0);
    putfloat(stream, 0.5);

}

void virgl_setvertexbuffer(struct virgl_stream *stream, unsigned int resource, unsigned int stride)
{

    putcommand(stream, COMMAND_SETVERTEXBUFFERS, 0, 3);
    put(stream, stride);
    put(stream, 0);
    put(stream, resource);

}

void virgl_setconstants(struct virgl_stream *stream, unsigned int type, unsigned int count, float *values)
{

    putcommand(stream, COMMAND_SETCONSTANTS, 0, 2 + count);
    put(stream, type);
    put(stream, 0);
    putfloats(stream, count, values);

}

void virgl_writebuffer(struct virgl_stream *stream, unsigned int resource, unsigned int offset, unsigned int count, float *values)
{

    putcommand(stream, COMMAND_INLINEWRITE, 0, 11 + count);
    put(stream, resource);
    putzeros(stream, 4);
    put(stream, offset);
    putzeros(stream, 2);
    put(stream, count * 4);
    put(stream, 1);
    put(stream, 1);
    putfloats(stream, count, values);

}

void virgl_clear(struct virgl_stream *stream, float red, float green, float blue)
{

    putcommand(stream, COMMAND_CLEAR, 0, 8);
    put(stream, CLEAR_COLOR | CLEAR_DEPTH);
    putfloat(stream, red);
    putfloat(stream, green);
    putfloat(stream, blue);
    putfloat(stream, 1.0);
    put(stream, CLEAR_DEPTHONELOW);
    put(stream, CLEAR_DEPTHONEHIGH);
    put(stream, 0);

}

void virgl_draw(struct virgl_stream *stream, unsigned int start, unsigned int count)
{

    putcommand(stream, COMMAND_DRAW, 0, 12);
    put(stream, start);
    put(stream, count);
    put(stream, PRIMITIVE_TRIANGLES);
    put(stream, 0);
    put(stream, 1);
    putzeros(stream, 5);
    put(stream, start + count - 1);
    put(stream, 0);

}

