#include <fudge.h>
#include <abi.h>

#define NUM_MODES                       2
#define NUM_NAMES                       16
#define NUM_MEMS                        2
#define NUM_CHANNELS                    4
#define NUM_CRCS                        256
#define CHOOSE_OPEN                     1
#define CHOOSE_SAVE                     2
#define WRITESIZE                       0x1000
#define BLOCKSIZE                       0x8000

struct writer
{

    unsigned int target;
    unsigned int id;
    unsigned int offset;
    unsigned int count;
    unsigned int failed;
    unsigned int crc;
    unsigned int adlera;
    unsigned int adlerb;
    unsigned int *pixels;
    unsigned int pixel;
    unsigned int column;
    unsigned int stride;
    unsigned char buffer[WRITESIZE];

};

static char path[256];
static unsigned int wm;
static unsigned int config;
static char *modes[NUM_MODES] = {"normal", "stretch"};
static char *flows[NUM_MODES] = {"vertical", "stretch"};
static unsigned int shifts[NUM_CHANNELS] = {16, 8, 0, 24};
static unsigned int crcs[NUM_CRCS];
static unsigned int mode;
static unsigned int memtarget;
static unsigned int memparent;
static unsigned int memids[NUM_MEMS];
static char memnames[NUM_MEMS][32];
static unsigned int front;
static unsigned int width;
static unsigned int height;
static unsigned int loaded;
static unsigned int busy;
static unsigned int choosing;
static struct writer output;

static void createcrcs(void)
{

    unsigned int i;

    for (i = 0; i < NUM_CRCS; i++)
    {

        unsigned int c = i;
        unsigned int k;

        for (k = 0; k < 8; k++)
            c = (c & 1) ? 0xEDB88320 ^ (c >> 1) : c >> 1;

        crcs[i] = c;

    }

}

static void createmem(void)
{

    unsigned int i;

    memtarget = fs_auth("mem:");
    memparent = (memtarget) ? fs_walk(memtarget, 0, "mem:") : 0;

    for (i = 0; i < NUM_NAMES && memparent && !memids[1]; i++)
    {

        unsigned int slot = (memids[0]) ? 1 : 0;

        cstring_write_fmt(memnames[slot], 32, 0, "wimage%u\\0", &i);

        memids[slot] = fs_create(memtarget, memparent, RECORD_TYPE_NORMAL, memnames[slot], cstring_length(memnames[slot]));

    }

    if (!memids[1])
        channel_notify(0, MESSAGE_NOTIFY_ERROR, "Could not create mem: files for the image\n");

}

static unsigned int ispng(char *name)
{

    unsigned int length = cstring_length(name);

    return length > 4 && cstring_match(name + length - 4, ".png");

}

static void setbuttons(void)
{

    char *state = (loaded) ? "normal" : "disabled";

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= save mode \"%s\"\n= saveas mode \"%s\"\n= rotateleft mode \"%s\"\n= rotateright mode \"%s\"\n", (loaded && ispng(path)) ? "normal" : "disabled", state, state, state);

}

static void settitle(void)
{

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= window label \"Image Viewer (%s)\"\n", path + fs_dirlength(path));

}

static void setsource(void)
{

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= image source \"mem:%s\" width \"%u\" height \"%u\"\n", memnames[front], &width, &height);

}

static unsigned int readquoted(char *text, unsigned int count, unsigned int index)
{

    unsigned int offset = 0;
    unsigned int i;

    for (i = 0; i < index * 2 + 1 && offset < count; i++)
        offset += buffer_findbyte(text + offset, count - offset, '"') + 1;

    return (offset < count) ? cstring_read_value(text + offset, buffer_findbyte(text + offset, count - offset, '"'), 10) : 0;

}

static void showimage(void)
{

    if (wm && path[0])
    {

        settitle();

        loaded = 0;

        if (memids[1])
        {

            char size[64];
            unsigned int count = system_feed(0, 0, size, 64, "mapimage -output mem:%s %s", memnames[front], path);

            width = readquoted(size, count, 0);
            height = readquoted(size, count, 1);
            loaded = width && height;

            if (loaded)
                setsource();

        }

        setbuttons();

    }

}

static void rotate(unsigned int right)
{

    unsigned int back = (front) ? 0 : 1;

    if (loaded && !busy)
    {

        unsigned int *source;
        unsigned int *target;

        busy = 1;
        source = fs_mmap(memtarget, memids[front], 0);
        target = fs_mmap(memtarget, memids[back], width * height * 4);

        if (source && target)
        {

            unsigned int x;
            unsigned int y;

            for (y = 0; y < height; y++)
            {

                for (x = 0; x < width; x++)
                {

                    if (right)
                        target[x * height + height - 1 - y] = source[y * width + x];
                    else
                        target[(width - 1 - x) * height + y] = source[y * width + x];

                }

            }

        }

        if (source)
            fs_munmap(memtarget, memids[front]);

        if (target)
            fs_munmap(memtarget, memids[back]);

        if (source && target)
        {

            unsigned int old = width;

            width = height;
            height = old;
            front = back;

            setsource();

        }

        else
        {

            channel_notify(0, MESSAGE_NOTIFY_ERROR, "Could not rotate the image\n");

        }

        busy = 0;

    }

}

static void flush(struct writer *writer)
{

    if (writer->count && !writer->failed)
    {

        if (fs_write(writer->target, writer->id, writer->buffer, writer->count, writer->offset) != writer->count)
            writer->failed = 1;

    }

    writer->offset += writer->count;
    writer->count = 0;

}

static void putbyte(struct writer *writer, unsigned int value)
{

    value &= 0xFF;

    if (writer->count == WRITESIZE)
        flush(writer);

    writer->buffer[writer->count] = value;
    writer->count++;
    writer->crc = crcs[(writer->crc ^ value) & 0xFF] ^ (writer->crc >> 8);

}

static void putword(struct writer *writer, unsigned int value)
{

    putbyte(writer, value >> 24);
    putbyte(writer, value >> 16);
    putbyte(writer, value >> 8);
    putbyte(writer, value);

}

static void beginchunk(struct writer *writer, unsigned int length, char *type)
{

    unsigned int i;

    putword(writer, length);

    writer->crc = 0xFFFFFFFF;

    for (i = 0; i < 4; i++)
        putbyte(writer, type[i]);

}

static void endchunk(struct writer *writer)
{

    putword(writer, writer->crc ^ 0xFFFFFFFF);

}

static void putraw(struct writer *writer)
{

    unsigned int value = 0;

    if (writer->column)
    {

        unsigned int channel = (writer->column - 1) % NUM_CHANNELS;

        value = (writer->pixels[writer->pixel] >> shifts[channel]) & 0xFF;

        if (channel == NUM_CHANNELS - 1)
            writer->pixel++;

    }

    writer->column = (writer->column + 1 < writer->stride) ? writer->column + 1 : 0;
    writer->adlera = (writer->adlera + value) % 65521;
    writer->adlerb = (writer->adlerb + writer->adlera) % 65521;

    putbyte(writer, value);

}

static void encodepng(struct writer *writer)
{

    unsigned int remaining = height * writer->stride;
    unsigned int first = 1;

    putword(writer, 0x89504E47);
    putword(writer, 0x0D0A1A0A);
    beginchunk(writer, 13, "IHDR");
    putword(writer, width);
    putword(writer, height);
    putbyte(writer, 8);
    putbyte(writer, 6);
    putbyte(writer, 0);
    putbyte(writer, 0);
    putbyte(writer, 0);
    endchunk(writer);

    while (remaining)
    {

        unsigned int block = (remaining < BLOCKSIZE) ? remaining : BLOCKSIZE;
        unsigned int last = block == remaining;
        unsigned int i;

        beginchunk(writer, ((first) ? 2 : 0) + 5 + block + ((last) ? 4 : 0), "IDAT");

        if (first)
        {

            putbyte(writer, 0x78);
            putbyte(writer, 0x01);

        }

        putbyte(writer, last);
        putbyte(writer, block);
        putbyte(writer, block >> 8);
        putbyte(writer, ~block);
        putbyte(writer, ~block >> 8);

        for (i = 0; i < block; i++)
            putraw(writer);

        if (last)
            putword(writer, (writer->adlerb << 16) | writer->adlera);

        endchunk(writer);

        remaining -= block;
        first = 0;

    }

    beginchunk(writer, 0, "IEND");
    endchunk(writer);
    flush(writer);

}

static unsigned int writefile(unsigned int target, unsigned int parent, char *name, unsigned int *pixels)
{

    unsigned int id = fs_walk(target, parent, name);

    if (!id || fs_remove(target, parent, id))
    {

        id = fs_create(target, parent, RECORD_TYPE_NORMAL, name, cstring_length(name));

        if (id)
        {

            buffer_clear(&output, sizeof (struct writer));

            output.target = target;
            output.id = id;
            output.adlera = 1;
            output.pixels = pixels;
            output.stride = width * 4 + 1;

            encodepng(&output);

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

    return !output.failed;

}

static unsigned int writeimage(char *name)
{

    char *base = name + fs_dirlength(name);
    char backup[256];
    unsigned int target = fs_auth(name);
    unsigned int parent = (target) ? fs_walkparent(target, name) : 0;
    unsigned int *pixels = fs_mmap(memtarget, memids[front], 0);
    unsigned int saved = 0;

    cstring_write_fmt(backup, 256, 0, "%s~\\0", base);

    if (pixels && parent)
    {

        if (writefile(target, parent, backup, pixels) && writefile(target, parent, base, pixels))
        {

            unsigned int id = fs_walk(target, parent, backup);

            if (id)
                fs_remove(target, parent, id);

            saved = 1;

        }

    }

    if (pixels)
        fs_munmap(memtarget, memids[front]);

    if (saved)
        channel_notify(0, MESSAGE_NOTIFY_INFO, "Saved %s\n", name);
    else
        channel_notify(0, MESSAGE_NOTIFY_ERROR, "Could not save %s\n", name);

    return saved;

}

static void save(void)
{

    if (loaded && !busy && ispng(path))
    {

        busy = 1;
        writeimage(path);
        busy = 0;

    }

}

static void saveas(char *newpath)
{

    if (loaded && !busy)
    {

        char name[256];

        busy = 1;

        if (ispng(newpath))
            cstring_write_fmt(name, 256, 0, "%s\\0", newpath);
        else
            cstring_write_fmt(name, 256, 0, "%s.png\\0", newpath);

        if (writeimage(name))
        {

            cstring_write_fmt(path, 256, 0, "%s\\0", name);
            settitle();
            setbuttons();

        }

        busy = 0;

    }

}

static void choose(char *mode)
{

    unsigned int target = config_spawn("initrd:bin/wfile");

    if (target)
    {

        choosing = (cstring_match(mode, "save")) ? CHOOSE_SAVE : CHOOSE_OPEN;

        channel_send_fmt(target, MESSAGE_TYPE_CONFIG, "{ mode \"%s\" wm-service \"%s\" }", mode, config_getstring("wm-service"));
        channel_send(target, MESSAGE_TYPE_MAIN, 0, 0);
        channel_send(target, MESSAGE_TYPE_TERM, 0, 0);

    }

}

static unsigned int readmode(void)
{

    char *value = config_getstring("mode");
    unsigned int i;

    for (i = 0; i < NUM_MODES; i++)
    {

        if (cstring_match(value, modes[i]))
            return i;

    }

    return 0;

}

static void onconfig(struct message *message)
{

    unsigned int old = mode;

    mode = readmode();

    if (wm && mode != old)
        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= frame flow \"%s\"\n", flows[mode]);

}

static void onchange(struct message *message)
{

    if (message->source == config)
        channel_send(config, MESSAGE_TYPE_QUERYREQUEST, 0, 0);

}

static void onmain(struct message *message)
{

    mode = readmode();
    config = channel_lookup(config_getstring("config-service"));
    wm = channel_lookup(config_getstring("wm-service"));

    if (wm)
    {

        char *alfi = "initrd:data/wutils/alfi/wimage.alfi";
        unsigned int i;

        createcrcs();
        createmem();
        channel_send(wm, MESSAGE_TYPE_WMRENDERFILE, cstring_length_zero(alfi), alfi);
        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= frame flow \"%s\"\n", flows[mode]);
        showimage();

        if (config)
            channel_send(config, MESSAGE_TYPE_LINK, cstring_length("wimage"), "wimage");

        channel_hold();

        if (config)
            channel_send(config, MESSAGE_TYPE_UNLINK, 0, 0);

        channel_send(wm, MESSAGE_TYPE_WMUNMAP, 0, 0);

        for (i = 0; i < NUM_MEMS; i++)
        {

            if (memids[i])
                fs_remove(memtarget, memparent, memids[i]);

        }

    }

}

static void onpath(struct message *message)
{

    struct message_path *argument = message_validate(MESSAGE_TYPE_PATH, message->data, message->length);

    if (argument && !busy)
    {

        if (choosing != CHOOSE_SAVE)
        {

            choosing = 0;

            if (loaded)
                channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= image source \"\"\n");

            cstring_write_fmt(path, 256, 0, "%s\\0", argument->path);
            showimage();

        }

        else
        {

            choosing = 0;

            saveas(argument->path);

        }

    }

}

static void onwmevent(struct message *message)
{

    struct message_wmevent *event = message_validate(MESSAGE_TYPE_WMEVENT, message->data, message->length);

    if (event)
    {

        char *data = (char *)(event + 1);
        unsigned int length = buffer_findbyte(data, event->length - 1, '\n');

        if (line_iskind(data, length, "open"))
            choose("select");

        if (line_iskind(data, length, "saveas"))
            choose("save");

        if (line_iskind(data, length, "save"))
            save();

        if (line_iskind(data, length, "rotateleft"))
            rotate(0);

        if (line_iskind(data, length, "rotateright"))
            rotate(1);

    }

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_CHANGE, onchange);
    channel_bind(MESSAGE_TYPE_CONFIG, onconfig);
    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_PATH, onpath);
    channel_bind(MESSAGE_TYPE_WMEVENT, onwmevent);

}

