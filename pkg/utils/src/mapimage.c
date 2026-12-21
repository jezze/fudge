#include <fudge.h>
#include <abi.h>
#include <compression.h>
#include <image.h>

#define ROWSIZE                         4096
#define TEXTSIZE                        0x4000
#define TYPE_PCX                        0
#define TYPE_PNG                        1
#define TYPE_TOFFEE                     2
#define TYPE_JPEG                       3
#define TYPE_GIF                        4

static struct message_path from;
static unsigned int paths;
static unsigned int filetarget;
static unsigned int fileid;
static unsigned int width;
static unsigned int height;
static unsigned int *pixels;
static struct png png;
static struct jpeg jpeg;
static struct gif gif;
static unsigned char colormap[768];
static unsigned char rawline[ROWSIZE * 2];
static unsigned char line[ROWSIZE];
static struct toffee toffee;
static unsigned int palette[TOFFEE_SLOTS];
static char text[TEXTSIZE];

static unsigned int readpng(struct png *png, void *buffer, unsigned int count, unsigned int offset)
{

    return fs_read_full(filetarget, fileid, buffer, count, offset);

}

static unsigned int openpng(void)
{

    if (png_open(&png, readpng))
    {

        width = png.width;
        height = png.height;

    }

    else
    {

        return 0;

    }

    return 1;

}

static unsigned int decodepng(void)
{

    unsigned int y;

    for (y = 0; y < height; y++)
    {

        if (!png_readrow(&png, pixels + y * width))
            return 0;

    }

    return 1;

}

static unsigned int readgif(struct gif *gif, void *buffer, unsigned int count, unsigned int offset)
{

    return fs_read_full(filetarget, fileid, buffer, count, offset);

}

static unsigned int opengif(void)
{

    if (gif_open(&gif, readgif))
    {

        width = gif.width;
        height = gif.height;

    }

    else
    {

        return 0;

    }

    return 1;

}

static unsigned int readjpeg(struct jpeg *jpeg, void *buffer, unsigned int count, unsigned int offset)
{

    return fs_read_full(filetarget, fileid, buffer, count, offset);

}

static unsigned int openjpeg(void)
{

    if (jpeg_open(&jpeg, readjpeg) && !jpeg.needed)
    {

        width = jpeg.width;
        height = jpeg.height;

    }

    else
    {

        return 0;

    }

    return 1;

}

static unsigned int decodejpeg(void)
{

    unsigned int y;

    for (y = 0; y < height; y++)
    {

        if (!jpeg_readrow(&jpeg, pixels + y * width))
            return 0;

    }

    return 1;

}

static unsigned int openpcx(struct pcx_header *header)
{

    if (fs_read_full(filetarget, fileid, header, sizeof (struct pcx_header), 0) == sizeof (struct pcx_header))
    {

        pcx_convertheader(header);

        if (header->identifier == PCX_IDENTIFIER && header->version == PCX_VERSION && header->encoding == PCX_ENCODING)
        {

            if (header->bpp == 8 && header->nplanes == 1)
            {

                if ((unsigned short)header->bpl <= ROWSIZE && (unsigned short)header->xend - (unsigned short)header->xstart < (unsigned short)header->bpl)
                {

                    struct record record;

                    buffer_clear(colormap, 768);
                    buffer_copy(colormap, header->palette, 48);

                    if (fs_stat(filetarget, fileid, &record) && record.size > sizeof (struct pcx_header) + 768 + 1)
                    {

                        unsigned char magic;

                        fs_read_full(filetarget, fileid, &magic, 1, record.size - 768 - 1);

                        if (magic == PCX_COLORMAP_MAGIC)
                            fs_read_full(filetarget, fileid, colormap, 768, record.size - 768);

                    }

                    width = (unsigned short)header->xend - (unsigned short)header->xstart + 1;
                    height = (unsigned short)header->yend - (unsigned short)header->ystart + 1;

                }

                else
                {

                    return 0;

                }

            }

            else
            {

                return 0;

            }

        }

        else
        {

            return 0;

        }

    }

    else
    {

        return 0;

    }

    return 1;

}

static unsigned int decodepcx(struct pcx_header *header)
{

    unsigned int bpl = (unsigned short)header->bpl;
    unsigned int offset = sizeof (struct pcx_header);
    unsigned int x;
    unsigned int y;

    for (y = 0; y < height; y++)
    {

        unsigned int *row = pixels + y * width;

        fs_read_full(filetarget, fileid, rawline, bpl * 2, offset);

        offset += pcx_readline(rawline, bpl, line);

        for (x = 0; x < width; x++)
        {

            unsigned char *color = colormap + line[x] * 3;

            row[x] = 0xFF000000 | (color[0] << 16) | (color[1] << 8) | color[2];

        }

    }

    return 1;

}

static unsigned int opentoffee(void)
{

    if (toffee_parse(&toffee, text, fs_read_full(filetarget, fileid, text, TEXTSIZE, 0)))
    {

        width = config_getdecimal("width");
        height = config_getdecimal("height");

        if (width <= TOFFEE_SIZE && height <= TOFFEE_SIZE)
        {

            if (!width && !height)
            {

                width = toffee.width * config_getdecimal("scale") / 100;
                height = toffee.height * config_getdecimal("scale") / 100;

            }

            else if (!width)
            {

                width = height * toffee.width / toffee.height;

            }

            else if (!height)
            {

                height = width * toffee.height / toffee.width;

            }

        }

        else
        {

            return 0;

        }

    }

    else
    {

        return 0;

    }

    return width && height && width <= TOFFEE_SIZE && height <= TOFFEE_SIZE;

}

static unsigned int blend(unsigned int bg, unsigned int color)
{

    unsigned int a = color >> 24;
    unsigned int ba = (bg >> 24) * (255 - a) / 255;
    unsigned int oa = a + ba;
    unsigned int result = oa << 24;

    if (oa)
    {

        unsigned int shift;

        for (shift = 0; shift < 24; shift += 8)
            result |= ((((color >> shift) & 0xFF) * a + ((bg >> shift) & 0xFF) * ba) / oa) << shift;

    }

    else
    {

        return 0;

    }

    return result;

}

static void readpalette(void)
{

    char *value = config_getstring("palette");
    unsigned int length = cstring_length(value);
    unsigned int offset = 0;
    unsigned int i;

    for (i = 0; i < TOFFEE_SLOTS; i++)
    {

        unsigned int count = buffer_findbyte(value + offset, length - offset, ' ');

        palette[i] = (count) ? cstring_read_value(value + offset, count, 16) : 0;
        offset += (offset + count < length) ? count + 1 : count;

    }

}

static unsigned int decodetoffee(void)
{

    unsigned int y;

    readpalette();

    for (y = 0; y < height; y++)
    {

        unsigned int *row = pixels + y * width;
        unsigned int i;

        buffer_clear(row, width * 4);

        for (i = 0; i < toffee.nshapes; i++)
        {

            struct toffee_shape *shape = &toffee.shapes[i];
            unsigned int color = (shape->slot < TOFFEE_SLOTS) ? palette[shape->slot] : shape->color;
            struct toffee_line scan;
            unsigned int j;

            toffee_scanline(&toffee, &scan, i, width, height, y);

            for (j = 0; j < scan.count; j++)
            {

                int x;

                for (x = scan.spans[j].x0; x < scan.spans[j].x2; x++)
                    row[x] = blend(row[x], color);

            }

        }

    }

    return 1;

}

static unsigned int gettype(char *path)
{

    unsigned int length = cstring_length(path);

    if (length <= 4 || !cstring_match(path + length - 4, ".png"))
    {

        if (length <= 4 || !cstring_match(path + length - 4, ".tof"))
        {

            if (length <= 4 || !cstring_match(path + length - 4, ".gif"))
            {

                if ((length > 4 && cstring_match(path + length - 4, ".jpg")) || (length > 5 && cstring_match(path + length - 5, ".jpeg")))
                    return TYPE_JPEG;

            }

            else
            {

                return TYPE_GIF;

            }

        }

        else
        {

            return TYPE_TOFFEE;

        }

    }

    else
    {

        return TYPE_PNG;

    }

    return TYPE_PCX;

}

static unsigned int open(unsigned int type, struct pcx_header *header)
{

    switch (type)
    {

    case TYPE_PNG:
        return openpng();

    case TYPE_TOFFEE:
        return opentoffee();

    case TYPE_JPEG:
        return openjpeg();

    case TYPE_GIF:
        return opengif();

    }

    return openpcx(header);

}

static unsigned int decode(unsigned int type, struct pcx_header *header)
{

    switch (type)
    {

    case TYPE_PNG:
        return decodepng();

    case TYPE_TOFFEE:
        return decodetoffee();

    case TYPE_JPEG:
        return decodejpeg();

    case TYPE_GIF:
        return gif_decode(&gif, pixels);

    }

    return decodepcx(header);

}

static unsigned int findtarget(struct message_path *to)
{

    char *name = to->path + fs_dirlength(to->path);

    if (to->id)
        return to->id;

    return (to->parent && cstring_length(name)) ? fs_create(to->target, to->parent, RECORD_TYPE_NORMAL, name, cstring_length(name)) : 0;

}

static unsigned int fit(unsigned int target, unsigned int id)
{

    if (width && height && width <= 0x4000 && height <= 0x4000)
    {

        unsigned char zero = 0;

        return fs_write(target, id, &zero, 1, width * height * 4 - 1) == 1;

    }

    return 0;

}

static unsigned int resolveoutput(struct message_path *path)
{

    if (fs_absolute(path->path, MESSAGE_PATHSIZE, fs_getpwd(), config_getstring("output")) < MESSAGE_PATHSIZE - 1)
    {

        path->target = fs_auth(path->path);
        path->parent = (path->target) ? fs_walkparent(path->target, path->path) : 0;
        path->id = (path->target) ? fs_walk(path->target, 0, path->path) : 0;

    }

    else
    {

        return 0;

    }

    return 1;

}

static void convert(unsigned int reply, struct message_path *to)
{

    unsigned int type = gettype(from.path);
    unsigned int target = to->target;
    unsigned int id;

    filetarget = from.target;
    fileid = from.id;

    if (fileid)
    {

        struct pcx_header header;

        if (open(type, &header))
        {

            id = (target) ? findtarget(to) : 0;

            if (id && fit(target, id))
            {

                pixels = fs_mmap(target, id, 0);

                if (pixels)
                {

                    if (decode(type, &header))
                        channel_send_fmt(reply, MESSAGE_TYPE_DATA, "width \"%u\" height \"%u\"\n", &width, &height);
                    else
                        channel_notify(reply, MESSAGE_NOTIFY_ERROR, "Image could not be decoded: %s\n", from.path);

                    fs_munmap(target, id);

                }

                else
                {

                    channel_notify(reply, MESSAGE_NOTIFY_ERROR, "File could not be mapped: %s\n", to->path);

                }

            }

            else
            {

                channel_notify(reply, MESSAGE_NOTIFY_ERROR, "Image does not fit: %s\n", to->path);

            }

        }

        else
        {

            channel_notify(reply, MESSAGE_NOTIFY_ERROR, "Not an image: %s\n", from.path);

        }

    }

    else
    {

        channel_notify(reply, MESSAGE_NOTIFY_ERROR, "Path not found: %s\n", from.path);

    }

}

static void onpath(struct message *message)
{

    struct message_path *path = message_validate(MESSAGE_TYPE_PATH, message->data, message->length);

    if (path)
    {

        if (!paths)
            buffer_copy(&from, path, sizeof (struct message_path));

        paths++;

    }

}

static void onterm(struct message *message)
{

    struct message_path to;

    if (paths != 1 || !cstring_length(config_getstring("output")))
        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Usage: mapimage [-width <n>] [-height <n>] [-scale <percent>] [-palette <colors>] -output <file> <image>\n");
    else if (!resolveoutput(&to))
        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Path too long: %s\n", config_getstring("output"));
    else
        convert(message->source, &to);

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_PATH, onpath);
    channel_bind(MESSAGE_TYPE_TERM, onterm);

}

