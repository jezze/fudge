#include <fudge.h>
#include <abi.h>
#include "config.h"
#include "util.h"
#include "text.h"
#include "attr.h"
#include "widget.h"
#include "strpool.h"
#include "pool.h"
#include "record.h"
#include "blit.h"
#include "render.h"
#include "parser.h"
#include "cmap.h"
#include "bind.h"

#define STATE_NORMAL        0
#define STATE_GRABBED       1
#define TEXTBOX_SIZE        4096
#define EVENTPAIRS_SIZE     MESSAGE_TEXTSIZE
#define RENDERFILE_SIZE     4096
#define BIND_PASSES         3
#define FOLLOW_KEYSIZE      256
#define LAYOUT_DEFAULT      0
#define LAYOUT_TILING       1
#define NUM_FOCUSABLE       256
#define ROW_FAR             0x40000000
#define MOUSE_NORMAL        4
#define MOUSE_FASTEST       16
#define SCROLL_NORMAL       4
#define SCROLL_FASTEST      16
#define SCROLL_STEP         4
#define MOUSE_RAMP          8
#define FONTS               4
#define CLOCK_TIMER         1
#define ROOT                1
#define ROOTRECORDS         2
#define VIDEOS              4
#define ANYVIDEO            VIDEOS
#define INPUTS              16
#define KEYMAPS             4
#define INPUT_KEYBOARD      1
#define INPUT_MOUSE         2
#define INPUT_TOUCH         3
#define DOUBLETAP_DRAG      0
#define DOUBLETAP_RIGHT     1
#define DEVICENAME          32
#define REFERENCESIZE       256
#define KEYMAP_DEFAULT      "initrd:data/keys/en_US.mq"
#define TOUCH_PADCOUNTS     1600
#define TOUCH_WHEELCOUNTS   24
#define TOUCH_TAPTICKS      12
#define TOUCH_AREAHEIGHT    5
#define TOUCH_AREAS         3
#define TOUCH_CONTACTS      5
#define LINEBUFFER          3840
#define FLUSHES             16

struct listing
{

    struct record records[ROOTRECORDS];

};

struct statresult
{

    struct message_statresponse response;
    struct record record;

};

struct video
{

    struct message_videoconf videoconf;
    struct blit_display blit;
    unsigned int channel;
    char device[DEVICENAME];

};

struct videoconfig
{

    struct message_videoconf videoconf;
    unsigned int enabled;
    char device[DEVICENAME];

};

struct input
{

    char name[DEVICENAME];
    unsigned int type;
    unsigned int enabled;
    unsigned int target;
    unsigned int speed;
    unsigned int scroll;
    unsigned int invert;
    unsigned int doubletap;
    unsigned int areas[TOUCH_AREAS];
    unsigned int keymap;

};

struct touchcontact
{

    unsigned int active;
    unsigned int id;
    unsigned int area;
    unsigned int zone;
    unsigned int pressed;
    unsigned int downtime;
    unsigned int travel;
    int lastx;
    int lasty;

};

struct inputs
{

    struct input list[INPUTS];
    unsigned int count;

};

struct linked
{

    unsigned int targets[INPUTS];
    unsigned int count;

};

struct keymap
{

    char path[256];
    struct keys_map map[KEYS_MAPSIZE];
    unsigned int count;
    struct keys keys;

};

struct state
{

    unsigned int state;
    struct util_position mouseposition;
    struct util_position mousemovement;
    struct util_position mouseremainder;
    unsigned int mousebuttonleft;
    unsigned int mousebuttonright;
    struct widget *rootwidget;
    struct widget *hoverwidget;
    struct widget *focusedwindow;
    struct widget *focusedwidget;
    struct keys keys;
    unsigned int layout;
    unsigned int windows;
    struct video video[VIDEOS];
    struct widget *roots[VIDEOS];
    unsigned int nvideos;
    struct videoconfig videoconfig[VIDEOS];
    unsigned int nvideoconfigs;
    struct inputs inputs;
    struct linked linked;
    struct keymap keymaps[KEYMAPS];
    struct keys plainkeys;
    unsigned int active;
    unsigned int opaque;
    unsigned int cursorscale;
    struct blit_image cursors[BLIT_MOUSES];
    struct blit_image icons[BLIT_ICONS];
    struct widget *draggedthumb;
    unsigned int clock;
    unsigned int timer;
    int scrollgrab;
    unsigned int pressedsources[KEYS_MAPSIZE];
    unsigned int drawpending;
    unsigned int flushes[FLUSHES];
    unsigned int nflushes;
    unsigned int owner;
    char theme[REFERENCESIZE];
    char binding[REFERENCESIZE];

};

static void onvideoinfo(struct message *message);

static struct state state;
static struct {struct touchcontact contacts[TOUCH_CONTACTS]; unsigned int pointer; unsigned int downtime; unsigned int travel; unsigned int fingers; unsigned int button; unsigned int pressed; unsigned int speed; unsigned int time; unsigned int tapped; unsigned int taptime; unsigned int dragging; unsigned int secondtap; int accx; int accy; int accw; int motionx; int motiony; int wheel;} touch;
static unsigned int linebuffer[LINEBUFFER];
static char *fontn[FONTS] = {
    "initrd:data/font/ter-112n.pcf",
    "initrd:data/font/ter-114n.pcf",
    "initrd:data/font/ter-116n.pcf",
    "initrd:data/font/ter-118n.pcf",
};
static char *fontb[FONTS] = {
    "initrd:data/font/ter-112b.pcf",
    "initrd:data/font/ter-114b.pcf",
    "initrd:data/font/ter-116b.pcf",
    "initrd:data/font/ter-118b.pcf",
};

static struct videoconfig *findvideoconfig(char *device)
{

    unsigned int i;

    for (i = 0; i < state.nvideoconfigs; i++)
    {

        if (cstring_match(state.videoconfig[i].device, device))
            return &state.videoconfig[i];

    }

    return 0;

}

static void addvideo(char *device, struct message_videoconf *videoconf)
{

    struct video *video = &state.video[state.nvideos];

    cstring_write_fmt(video->device, DEVICENAME, 0, "%s\\0", device);

    video->videoconf.width = videoconf->width;
    video->videoconf.height = videoconf->height;
    video->videoconf.bpp = videoconf->bpp;
    state.nvideos++;

}

static void selectvideos(void)
{

    struct message_videoconf preferred;
    struct message_videoconf off;
    unsigned int i;

    preferred.width = 0;
    preferred.height = 0;
    preferred.bpp = 4;
    off.width = 0;
    off.height = 0;
    off.bpp = 0;
    state.nvideos = 0;

    for (i = 0; i < VIDEOS; i++)
    {

        char device[DEVICENAME];
        struct videoconfig *config;
        unsigned int channel;

        cstring_write_fmt(device, DEVICENAME, 0, "video/%u\\0", &i);

        config = findvideoconfig(device);
        channel = channel_lookup(device);

        if (channel && (!config || config->enabled))
            addvideo(device, (config) ? &config->videoconf : &preferred);
        else if (channel)
            channel_send(channel, MESSAGE_TYPE_VIDEOCONF, sizeof (struct message_videoconf), &off);

    }

    if (!state.nvideos)
        addvideo("video/0", &preferred);

}

static void requestvideoinfo(unsigned int channel)
{

    struct message_videoinfo videoinfo;
    struct message message;

    if (channel_request(channel, MESSAGE_TYPE_INFO, 0, 0, MESSAGE_TYPE_VIDEOINFO, sizeof (struct message_videoinfo), &videoinfo))
    {

        message_init(&message, MESSAGE_TYPE_VIDEOINFO, channel, sizeof (struct message_videoinfo), &videoinfo);

        message.page = 0;

        onvideoinfo(&message);

    }

}

static void configurevideo(unsigned int channel)
{

    unsigned char black[768];

    buffer_clear(black, 768);
    channel_send(channel, MESSAGE_TYPE_VIDEOCMAP, 768, &black);
    channel_send(channel, MESSAGE_TYPE_VIDEOCONF, sizeof (struct message_videoconf), &state.video[0].videoconf);
    requestvideoinfo(channel);

}

static void setupvideos(void)
{

    unsigned int i;

    for (i = 1; i < state.nvideos; i++)
    {

        unsigned int channel = channel_lookup(state.video[i].device);

        state.video[i].channel = channel;

        if (channel)
        {

            channel_send(channel, MESSAGE_TYPE_VIDEOCONF, sizeof (struct message_videoconf), &state.video[i].videoconf);
            requestvideoinfo(channel);

        }

    }

}

static unsigned int findword(char *data, unsigned int count, unsigned int index)
{

    unsigned int start = 0;
    unsigned int i;

    for (i = 0; i <= count; i++)
    {

        if (i == count || data[i] == ' ' || data[i] == '\n')
        {

            if (i > start && !index--)
                return start;

            start = i + 1;

        }

    }

    return count;

}

static unsigned int measureword(char *data, unsigned int count, unsigned int start)
{

    unsigned int i;

    for (i = start; i < count; i++)
    {

        if (data[i] == ' ' || data[i] == '\n')
            break;

    }

    return i - start;

}

static unsigned int getnumber(char *data, unsigned int count, unsigned int index, unsigned int base, unsigned int fallback)
{

    unsigned int start = findword(data, count, index);
    unsigned int length = measureword(data, count, start);

    return (length) ? cstring_read_value(data + start, length, base) : fallback;

}

static unsigned int readnumber(char *line, unsigned int length, char *key, unsigned int base, unsigned int fallback)
{

    struct line_value value = line_getvalue(line, length, key);

    return (value.length) ? cstring_read_value(value.start, value.length, base) : fallback;

}

static void loadbackground(char *path, unsigned int length)
{

    if (length && length < 256)
    {

        char name[256];
        char size[64];
        unsigned int count;

        buffer_copy(name, path, length);

        name[length] = 0;
        count = system_feed(0, 0, size, 63, "mapimage %s mem:background", name);
        size[count] = 0;

        if (count)
        {

            char data[128];

            unsigned int i;

            parser_parse(0, "root", cstring_write_fmt(data, 128, 0, "= background mimetype \"image/raw\" %s", size), data);

            for (i = 1; i < VIDEOS; i++)
                parser_parse(0, "root", cstring_write_fmt(data, 128, 0, "= background%u mimetype \"image/raw\" %s", &i, size), data);

            pool_loadresources();

        }

    }

}

static unsigned int getquotednumber(char *data, unsigned int count, unsigned int index)
{

    unsigned int offset = 0;
    unsigned int i;

    for (i = 0; i < index * 2 + 1; i++)
    {

        offset += buffer_findbyte(data + offset, count - offset, '"') + 1;

        if (offset >= count)
            return 0;

    }

    return cstring_read_value(data + offset, buffer_findbyte(data + offset, count - offset, '"'), 10);

}

static void loadimage(struct blit_image *image, char *directory, char *name, unsigned int scale, char *palette)
{

    char path[64];
    char reply[64];
    unsigned int target;
    unsigned int id;
    unsigned int count;
    struct record record;

    cstring_write_fmt(path, 64, 0, "mem:%s-%s\\0", directory, name);

    target = fs_auth(path);

    if (image->pixels)
        fs_munmap(target, fs_walk(target, 0, path));

    count = system_feed(0, 0, reply, 63, "mapimage -scale %u -palette \"%s\" initrd:data/toffee/%s.tof %s", &scale, palette, name, path);
    image->pixels = 0;
    image->width = getquotednumber(reply, count, 0);
    image->height = getquotednumber(reply, count, 1);
    id = (target) ? fs_walk(target, 0, path) : 0;

    if (id && image->width && image->height && fs_stat(target, id, &record) && record.size / 4 / image->width >= image->height)
        image->pixels = fs_mmap(target, id, 0);

    if (!image->pixels)
        channel_send_fmt(state.owner, MESSAGE_TYPE_ERROR, "Could not load image: initrd:data/toffee/%s.tof\n", name);

}

static void loadcursor(unsigned int type, char *name, int hotx, int hoty)
{

    unsigned int shadow = cmap_get(CMAP_CURSORSHADOW);
    unsigned int body = cmap_get(CMAP_CURSORBODY);
    unsigned int dark = 0;
    unsigned int light = cmap_get(CMAP_CURSORLIGHT);
    char palette[64];

    cstring_write_fmt(palette, 64, 0, "%H8u %H8u %H8u %H8u\\0", &shadow, &body, &dark, &light);
    loadimage(&state.cursors[type], "cursor", name, state.cursorscale, palette);
    blit_setmouse(type, &state.cursors[type], hotx * (int)state.cursorscale / 100, hoty * (int)state.cursorscale / 100);

}

static void loadcursors(void)
{

    loadcursor(BLIT_MOUSE_ARROW, "arrow", 0, 0);
    loadcursor(BLIT_MOUSE_TEXT, "text", 3, 10);
    loadcursor(BLIT_MOUSE_HAND, "hand", 8, 0);

}

static void loadicon(unsigned int type, char *name)
{

    loadimage(&state.icons[type], "icon", name, 50, "FFFFFFFF");
    blit_seticon(type, &state.icons[type]);

}

static void loadicons(void)
{

    loadicon(BLIT_ICON_ARROWDOWN, "arrowdown");
    loadicon(BLIT_ICON_ARROWLEFT, "arrowleft");
    loadicon(BLIT_ICON_ARROWRIGHT, "arrowright");
    loadicon(BLIT_ICON_DIRECTORY, "directory");
    loadicon(BLIT_ICON_FILE, "file");
    loadicon(BLIT_ICON_HAMBURGER, "hamburger");
    loadicon(BLIT_ICON_MINIMIZE, "minimize");
    loadicon(BLIT_ICON_X, "x");

}

static void setkey(struct keymap *keymap, char *line, unsigned int length)
{

    unsigned int scancode = getnumber(line, length, 0, 16, KEYS_MAPSIZE);

    if (scancode < KEYS_MAPSIZE)
    {

        unsigned int i;

        for (i = 0; i < 4; i++)
        {

            struct keys_code *code = &keymap->map[scancode].code[i];

            code->length = utf8_write((char *)code->value, 4, getnumber(line, length, i + 1, 16, 0));

        }

        keymap->count++;

    }

}

static void loadkeymap(struct keymap *keymap, char *path)
{

    static char data[0x2000];
    unsigned int count = 0;
    unsigned int linelength;
    char *line;

    buffer_clear(keymap->map, KEYS_MAPSIZE * sizeof (struct keys_map));
    cstring_write_fmt(keymap->path, 256, 0, "%s\\0", path);

    keymap->count = 0;

    if (cstring_length(path))
        count = system_feed(0, 0, data, 0x2000, "mq -query .keys -format \"{scancode} {levels}\" %s", path);

    for (line = data; line < data + count; line += linelength + 1)
    {

        linelength = buffer_findbyte(line, data + count - line, '\n');

        if (linelength)
            setkey(keymap, line, linelength);

    }

    keys_init(&keymap->keys, KEYS_LAYOUT_QWERTY_US, (keymap->count) ? keymap->map : (void *)0);

}

/* the nth keyboard keeps its map in the nth slot, reloaded only when its path changes */
static unsigned int getkeymap(unsigned int index, char *path)
{

    unsigned int slot = 0;
    unsigned int i;

    for (i = 0; i < index; i++)
    {

        if (state.inputs.list[i].type == INPUT_KEYBOARD)
            slot++;

    }

    if (slot >= KEYMAPS)
        return KEYMAPS;

    if (!cstring_match(state.keymaps[slot].path, path) || !state.keymaps[slot].keys.map)
        loadkeymap(&state.keymaps[slot], path);

    return slot;

}

static unsigned int findinputname(char *name)
{

    unsigned int i;

    for (i = 0; i < state.inputs.count; i++)
    {

        if (cstring_match(state.inputs.list[i].name, name))
            return i;

    }

    return state.inputs.count;

}

/* a device listed again (a config sent in several messages) keeps its place */
static unsigned int isword(char *data, unsigned int count, char *word)
{

    return count == cstring_length(word) && buffer_match(data, word, count);

}

static unsigned int readarea(struct line_value value, unsigned int fallback)
{

    if (isword(value.start, value.length, "left"))
        return 1;

    if (isword(value.start, value.length, "right"))
        return 2;

    if (isword(value.start, value.length, "middle"))
        return 3;

    if (isword(value.start, value.length, "off"))
        return 0;

    return fallback;

}

static unsigned int readspeed(struct line_value value)
{

    return util_clamp((value.length) ? cstring_read_value(value.start, value.length, 10) : MOUSE_NORMAL, 1, MOUSE_FASTEST);

}

static void addinput(unsigned int type, char *line, unsigned int length)
{

    struct line_value device = line_getvalue(line, length, "device");
    struct line_value enabled = line_getvalue(line, length, "enabled");
    struct line_value scroll = line_getvalue(line, length, "scroll");
    struct line_value invert = line_getvalue(line, length, "invert");
    struct line_value value;
    char name[DEVICENAME];
    struct input *input;
    unsigned int index;

    if (!device.length || device.length >= DEVICENAME)
        return;

    cstring_write_fmt(name, DEVICENAME, 0, "%w\\0", device.start, &device.length);

    index = findinputname(name);

    if (index == INPUTS)
        return;

    if (index == state.inputs.count)
        state.inputs.count++;

    input = &state.inputs.list[index];

    buffer_clear(input, sizeof (struct input));
    cstring_write_fmt(input->name, DEVICENAME, 0, "%s\\0", name);

    input->type = type;
    input->enabled = !isword(enabled.start, enabled.length, "off");
    input->speed = MOUSE_NORMAL;
    input->scroll = util_clamp((scroll.length) ? cstring_read_value(scroll.start, scroll.length, 10) : SCROLL_NORMAL, 1, SCROLL_FASTEST);
    input->invert = isword(invert.start, invert.length, "on");
    input->keymap = KEYMAPS;

    switch (type)
    {

    case INPUT_KEYBOARD:
        value = line_getvalue(line, length, "map");

        if (value.length && value.length < 256)
        {

            char path[256];

            cstring_write_fmt(path, 256, 0, "%w\\0", value.start, &value.length);
            input->keymap = getkeymap(index, path);

        }

        else
        {

            input->keymap = getkeymap(index, KEYMAP_DEFAULT);

        }

        break;

    case INPUT_MOUSE:
        input->speed = readspeed(line_getvalue(line, length, "speed"));

        break;

    case INPUT_TOUCH:
        value = line_getvalue(line, length, "doubletap");
        input->doubletap = isword(value.start, value.length, "right") ? DOUBLETAP_RIGHT : DOUBLETAP_DRAG;
        input->areas[0] = readarea(line_getvalue(line, length, "bottomleft"), 1);
        input->areas[1] = readarea(line_getvalue(line, length, "bottommiddle"), 3);
        input->areas[2] = readarea(line_getvalue(line, length, "bottomright"), 2);
        input->speed = readspeed(line_getvalue(line, length, "speed"));

        break;

    }

}

/* devices present but not in the config get the defaults */
static void adddefaultinputs(unsigned int type, char *kind)
{

    unsigned int i;

    for (i = 0; i < INPUTS; i++)
    {

        char name[DEVICENAME];
        char line[DEVICENAME * 2];

        cstring_write_fmt(name, DEVICENAME, 0, "%s/%u\\0", kind, &i);

        if (!channel_lookup(name))
            break;

        if (findinputname(name) == state.inputs.count)
            addinput(type, line, cstring_write_fmt(line, DEVICENAME * 2, 0, "%s device \"%s\"", kind, name));

    }

}

static void adddefaults(void)
{

    adddefaultinputs(INPUT_KEYBOARD, "keyboard");
    adddefaultinputs(INPUT_MOUSE, "mouse");
    adddefaultinputs(INPUT_TOUCH, "touch");

}

static void setreference(char *out, struct line_value value)
{

    if (value.length < REFERENCESIZE)
        cstring_write_fmt(out, REFERENCESIZE, 0, "%w\\0", value.start, &value.length);

}

static void setwm(char *line, unsigned int length)
{

    struct line_value layout = line_getvalue(line, length, "layout");
    struct line_value background = line_getvalue(line, length, "background");
    struct line_value transparency = line_getvalue(line, length, "transparency");
    unsigned int scale = readnumber(line, length, "cursor", 10, 100);
    unsigned int i;

    state.layout = (isword(layout.start, layout.length, "tiling")) ? LAYOUT_TILING : LAYOUT_DEFAULT;
    state.opaque = isword(transparency.start, transparency.length, "off");
    state.cursorscale = (scale >= 50 && scale <= 400) ? scale : 100;

    for (i = 0; i < VIDEOS; i++)
        state.video[i].blit.opaque = state.opaque;

    loadbackground(background.start, background.length);
    setreference(state.theme, line_getvalue(line, length, "theme"));
    setreference(state.binding, line_getvalue(line, length, "binding"));

}

static struct message_videoconf readmode(char *line, unsigned int length)
{

    struct line_value value = line_getvalue(line, length, "mode");
    unsigned int x1 = buffer_findbyte(value.start, value.length, 'x');
    unsigned int x2 = (x1 < value.length) ? x1 + 1 + buffer_findbyte(value.start + x1 + 1, value.length - x1 - 1, 'x') : value.length;
    struct message_videoconf mode;

    mode.width = 0;
    mode.height = 0;
    mode.bpp = 4;

    if (x2 < value.length)
    {

        unsigned int width = cstring_read_value(value.start, x1, 10);
        unsigned int height = cstring_read_value(value.start + x1 + 1, x2 - x1 - 1, 10);
        unsigned int bpp = cstring_read_value(value.start + x2 + 1, value.length - x2 - 1, 10) / 8;

        if (width && height && bpp)
        {

            mode.width = width;
            mode.height = height;
            mode.bpp = bpp;

        }

    }

    return mode;

}

static void readvideo(char *line, unsigned int length)
{

    struct line_value device = line_getvalue(line, length, "device");
    struct line_value enabled = line_getvalue(line, length, "enabled");
    struct message_videoconf mode = readmode(line, length);
    struct videoconfig *config;

    if (state.nvideoconfigs >= VIDEOS)
        return;

    config = &state.videoconfig[state.nvideoconfigs];
    config->videoconf.width = mode.width;
    config->videoconf.height = mode.height;
    config->videoconf.bpp = mode.bpp;
    config->enabled = !isword(enabled.start, enabled.length, "off");

    if (device.length && device.length < DEVICENAME)
        cstring_write_fmt(config->device, DEVICENAME, 0, "%w\\0", device.start, &device.length);
    else
        cstring_write_fmt(config->device, DEVICENAME, 0, "video/%u\\0", &state.nvideoconfigs);

    state.nvideoconfigs++;

}

static void setcolor(char *line, unsigned int length)
{

    struct line_value name = line_getvalue(line, length, "name");
    struct line_value value = line_getvalue(line, length, "value");

    if (name.length && name.length < 64 && value.length)
    {

        char text[64];

        cstring_write_fmt(text, 64, 0, "%w\\0", name.start, &name.length);
        cmap_set(text, cstring_read_value(value.start, value.length, 16));

    }

}

static void removeinputs(unsigned int type)
{

    unsigned int count = 0;
    unsigned int i;

    for (i = 0; i < state.inputs.count; i++)
    {

        if (state.inputs.list[i].type != type)
            buffer_copy(&state.inputs.list[count++], &state.inputs.list[i], sizeof (struct input));

    }

    state.inputs.count = count;

}

static void configline(char *line, unsigned int length)
{

    if (line_iskind(line, length, "wm"))
        setwm(line, length);
    else if (line_iskind(line, length, "videos"))
        state.nvideoconfigs = 0;
    else if (line_iskind(line, length, "video"))
        readvideo(line, length);
    else if (line_iskind(line, length, "keyboards"))
        removeinputs(INPUT_KEYBOARD);
    else if (line_iskind(line, length, "mice"))
        removeinputs(INPUT_MOUSE);
    else if (line_iskind(line, length, "touches"))
        removeinputs(INPUT_TOUCH);
    else if (line_iskind(line, length, "keyboard"))
        addinput(INPUT_KEYBOARD, line, length);
    else if (line_iskind(line, length, "mouse"))
        addinput(INPUT_MOUSE, line, length);
    else if (line_iskind(line, length, "touch"))
        addinput(INPUT_TOUCH, line, length);
    else if (line_iskind(line, length, "color"))
        setcolor(line, length);
    else if (line_iskind(line, length, "bindings"))
        bind_reset();
    else if (line_iskind(line, length, "binding"))
        bind_add(line, length);

}

static void configlines(char *data, unsigned int count)
{

    unsigned int length;
    char *line;

    for (line = data; line < data + count; line += length + 1)
    {

        length = buffer_findbyte(line, data + count - line, '\n');

        if (length)
            configline(line, length);

    }

}

static void loadreference(char *data, char *path, char *query, char *kind)
{

    if (cstring_length(path))
        configlines(data, system_feed(0, 0, data, 0x4000, "mq -query %s -kind %s %s", query, kind, path));

}

static void loadconfig(unsigned int config)
{

    static char data[0x4000];

    if (config)
    {

        unsigned int count = 0;
        struct message *message;

        channel_send_fmt(config, MESSAGE_TYPE_QUERYREQUEST, "wm video keyboard mouse touch");

        /* handling a line can wait for other messages, so the lines are kept until the response says there are no more */
        while ((message = channel_poll(config, 0)) && message->type == MESSAGE_TYPE_CONFIG)
            count += buffer_write(data, 0x4000, message->data, message->length, count);

        configlines(data, count);

    }

    adddefaults();

    /* the theme and bindings are files the wm config names */
    loadreference(data, state.theme, ".colors", "color");
    loadreference(data, state.binding, ".binding", "binding");

}

static unsigned int islinked(struct linked *linked, unsigned int target)
{

    unsigned int i;

    for (i = 0; i < linked->count; i++)
    {

        if (linked->targets[i] == target)
            return 1;

    }

    return 0;

}

static struct input *findinput(unsigned int source)
{

    unsigned int i;

    for (i = 0; i < state.inputs.count; i++)
    {

        if (state.inputs.list[i].target == source)
            return &state.inputs.list[i];

    }

    return 0;

}

static void applyinputs(void)
{

    struct linked linked;
    unsigned int i;

    linked.count = 0;

    for (i = 0; i < state.inputs.count; i++)
    {

        struct input *input = &state.inputs.list[i];

        input->target = (input->enabled) ? channel_lookup(input->name) : 0;

        if (input->target && !islinked(&linked, input->target))
            linked.targets[linked.count++] = input->target;

    }

    for (i = 0; i < state.linked.count; i++)
    {

        if (!islinked(&linked, state.linked.targets[i]))
            channel_send(state.linked.targets[i], MESSAGE_TYPE_UNLINK, 0, 0);

    }

    for (i = 0; i < linked.count; i++)
    {

        if (!islinked(&state.linked, linked.targets[i]))
            channel_send(linked.targets[i], MESSAGE_TYPE_LINK, 0, 0);

    }

    buffer_copy(state.linked.targets, linked.targets, linked.count * sizeof (unsigned int));

    state.linked.count = linked.count;

}

static unsigned int intersectsrows(struct widget *widget, int x, int y)
{

    struct text_font *font = pool_getfont(widget->attributes.weight);
    int rx = x - widget->placement.position.x;
    int ry = y - widget->placement.position.y;

    if (widget->attributes.display != ATTR_DISPLAY_INLINE)
        return 1;

    if (ry < (int)font->lineheight && rx < widget->rowstart.x)
        return 0;

    if (ry >= widget->rowstop.y && rx >= widget->rowstop.x)
        return 0;

    return 1;

}

static struct widget *getinteractivewidgetat(int x, int y)
{

    struct list_item *current = 0;

    while ((current = pool_prev(current)))
    {

        struct widget *child = current->data;

        if (widget_isinteractive(child) && widget_intersects(child, x, y) && (!widget_islink(child) || intersectsrows(child, x, y)))
            return child;

    }

    return 0;

}

static struct widget *getparent(struct widget *widget)
{

    return (widget->parent && widget->parent->source == widget->source) ? widget->parent : 0;

}

static struct widget *getitem(struct widget *widget)
{

    if (widget->type != WIDGET_TYPE_ITEM)
    {

        struct widget *parent;

        parent = getparent(widget);

        return (parent && parent->type == WIDGET_TYPE_ITEM) ? parent : 0;

    }

    return widget;

}

static struct widget *getselecteditem(struct widget *widget)
{

    struct widget *item = getitem(widget);

    if (!item)
    {

        struct list_item *current = 0;

        while ((current = pool_nextin(current, widget)))
        {

            struct widget *child = current->data;

            if (child->type == WIDGET_TYPE_ITEM && child->anchor)
                return child;

        }

        return 0;

    }

    return item;

}

static struct widget *gethoverwidgetat(int x, int y)
{

    struct widget *widget = getinteractivewidgetat(x, y);
    struct widget *item = (widget) ? getitem(widget) : 0;

    return (item) ? item : widget;

}

static unsigned int getmousetype(int x, int y)
{

    struct widget *widget = getinteractivewidgetat(x, y);

    if (widget)
    {

        unsigned int button;

        switch (widget->type)
        {

        case WIDGET_TYPE_BUTTON:
        case WIDGET_TYPE_CYCLE:
        case WIDGET_TYPE_ICON:
        case WIDGET_TYPE_ITEM:
        case WIDGET_TYPE_SELECT:
        case WIDGET_TYPE_TAB:
            return BLIT_MOUSE_HAND;

        case WIDGET_TYPE_TEXT:
            if (widget_islink(widget))
                return BLIT_MOUSE_HAND;

            break;

        case WIDGET_TYPE_BOX:
            if (widget->attributes.mode == ATTR_MODE_EDIT)
                return BLIT_MOUSE_TEXT;

            break;

        case WIDGET_TYPE_WINDOW:
            for (button = RENDER_WINDOWBUTTON_MENU; button <= RENDER_WINDOWBUTTON_CLOSE; button++)
            {

                struct util_region region = render_getwindowbutton(widget, button);

                if (util_region_intersects(&region, x, y))
                    return BLIT_MOUSE_HAND;

            }

            break;

        }

    }

    return BLIT_MOUSE_ARROW;

}

static struct widget *getscrollablewidgetat(int x, int y)
{

    struct list_item *current = 0;

    while ((current = pool_prev(current)))
    {

        struct widget *child = current->data;

        if (widget_isscrollable(child) && widget_intersects(child, x, y))
            return child;

    }

    return 0;

}

static struct widget *getwidgetoftypeat(unsigned int type, int x, int y)
{

    struct list_item *current = 0;

    while ((current = pool_prev(current)))
    {

        struct widget *child = current->data;

        if (child->type == type && widget_intersects(child, x, y))
            return child;

    }

    return 0;

}

static struct util_region getactiveregion(void)
{

    return state.video[state.active].blit.region;

}

static struct util_region getarea(void)
{

    struct util_region area = util_region(0, 0, 0, 0);
    unsigned int i;

    for (i = 0; i < VIDEOS; i++)
    {

        struct util_region *region = &state.video[i].blit.region;

        if (state.video[i].blit.framebuffer)
        {

            area.size.w = util_max(area.size.w, region->position.x + region->size.w);
            area.size.h = util_max(area.size.h, region->position.y + region->size.h);

        }

    }

    return area;

}

static unsigned int findvideoat(int x, int y)
{

    unsigned int i;

    for (i = 0; i < VIDEOS; i++)
    {

        struct util_region *region = &state.video[i].blit.region;

        if (state.video[i].blit.framebuffer && x >= region->position.x && x < region->position.x + (int)region->size.w && y >= region->position.y && y < region->position.y + (int)region->size.h)
            return i;

    }

    return VIDEOS;

}

static unsigned int getvideoat(int x, int y)
{

    unsigned int video = findvideoat(x, y);

    return (video == VIDEOS) ? 0 : video;

}

static unsigned int getvideoof(struct widget *widget)
{

    return getvideoat(widget->position.x + (int)widget->size.w / 2, widget->position.y + (int)widget->size.h / 2);

}

static void update(void)
{

    unsigned int i;

    for (i = 0; i < VIDEOS; i++)
    {

        struct video *video = &state.video[i];
        struct util_region updated;

        if (!video->blit.framebuffer)
            continue;

        updated = render_update(&video->blit);

        if (updated.size.w && updated.size.h)
        {

            struct message_videoflush videoflush;

            videoflush.x = updated.position.x;
            videoflush.y = updated.position.y;
            videoflush.width = updated.size.w;
            videoflush.height = updated.size.h;

            channel_send(video->channel, MESSAGE_TYPE_VIDEOFLUSH, sizeof (struct message_videoflush), &videoflush);

        }

    }

    render_undamage();

}

static void damage(struct widget *widget)
{

    struct util_region area = getarea();
    int x0 = util_clamp(widget->position.x, 0, area.size.w);
    int y0 = util_clamp(widget->position.y, 0, area.size.h);
    int x2 = util_clamp(widget->position.x + widget->size.w, 0, area.size.w);
    int y2 = util_clamp(widget->position.y + widget->size.h, 0, area.size.h);

    render_damage(x0, y0, x2, y2);

    x0 = util_clamp(widget->placement.position.x, 0, area.size.w);
    y0 = util_clamp(widget->placement.position.y, 0, area.size.h);
    x2 = util_clamp(widget->placement.position.x + widget->placement.size.w, 0, area.size.w);
    y2 = util_clamp(widget->placement.position.y + widget->placement.size.h, 0, area.size.h);

    render_damage(x0, y0, x2, y2);

}

static void damageall(struct widget *widget)
{

    damage(widget);

    if (widget->type != WIDGET_TYPE_WINDOW)
    {

        struct list_item *current = 0;

        while ((current = pool_nextin(current, widget)))
            damageall(current->data);

    }

}

static void translatewindow(struct widget *window, int x, int y)
{

    damage(window);

    window->position.x += x;
    window->position.y += y;

    damage(window);

}

static void scalewidget(struct widget *widget, unsigned int w, unsigned int h)
{

    damageall(widget);

    widget->size.w = w;
    widget->size.h = h;

    damageall(widget);

}

static void scrollwidget(struct widget *widget, int y)
{

    if (widget_isscrollable(widget))
        widget->scroll.y += y;

    damage(widget);

}

static void bump(struct widget *widget)
{

    pool_bump(widget);
    damageall(widget);

}

static void bumpchildren(struct widget *widget)
{

    struct list_item *current = 0;

    while ((current = pool_nextin(current, widget)))
        bump(current->data);

}

static void launch(char *command)
{

    system_run(0, "%s &", command);

}

/* apply from these settings goes only to the task that owns the window */
static void opensettings(struct widget *window)
{

    char *path = strpool_getstring(window->settings);
    unsigned int target = fs_auth(path);

    if (target && fs_walk(target, 0, path))
    {

        unsigned int settings = fs_spawn(option_getstring("settings"));

        if (settings)
        {

            char instance[16];

            cstring_write_fmt(instance, 16, 0, "%u\\0", &window->source);
            channel_sendoption(settings, "instance", instance);
            channel_sendpath(settings, path);
            channel_send(settings, MESSAGE_TYPE_MAIN, 0, 0);
            channel_send(settings, MESSAGE_TYPE_TERM, 0, 0);

        }

    }

}

static struct widget *getlist(struct widget *item)
{

    struct widget *parent = getparent(item);

    return (parent && parent->type == WIDGET_TYPE_EACH && item->instance) ? parent : 0;

}

static struct dataentry *getrecord(struct widget *item)
{

    return record_find(item->source, widget_getdata(getlist(item)), strpool_getstring(item->instance));

}

/* text the user typed follows the line after a newline */
static void sendwmevent(unsigned int source, char *action, char *id, struct dataentry *record, char *pairs, char *text)
{

    struct {struct message_wmevent wmevent; char data[MESSAGE_TEXTSIZE];} message;
    unsigned int count = 0;

    if (!source)
    {

        char *run = (record) ? record_getfield(record, "run", 3) : "";

        if (cstring_match(action, "run") && cstring_length(run))
            launch(run);

        return;

    }

    buffer_clear(&message, sizeof (message));

    count += cstring_write_fmt(message.data, MESSAGE_TEXTSIZE, count, "%s", action);

    if (cstring_length(id))
        count += cstring_write_fmt(message.data, MESSAGE_TEXTSIZE, count, " id \"%s\"", id);

    count += cstring_write_fmt(message.data, MESSAGE_TEXTSIZE, count, "%s", pairs);

    if (record)
        count += cstring_write_fmt(message.data, MESSAGE_TEXTSIZE, count, " key \"%s\"", record_getkey(record));

    if (cstring_length(text))
        count += cstring_write_fmt(message.data, MESSAGE_TEXTSIZE, count, "\n");

    count += cstring_write_fmt(message.data, MESSAGE_TEXTSIZE, count, "%s", text);

    /* a control message of fixed size: an event that does not fit fails rather than losing its end */
    if (count >= MESSAGE_TEXTSIZE)
    {

        channel_toolong();

        return;

    }

    message.wmevent.length = count + 1;

    channel_send(source, MESSAGE_TYPE_WMEVENT, sizeof (message), &message);

}

static struct dataentry *findrecord(struct widget *widget)
{

    for (; widget; widget = getparent(widget))
    {

        if (getlist(widget))
            return getrecord(widget);

    }

    return 0;

}

static void sendevent(struct widget *widget, unsigned int action, char *pairs, char *text)
{

    sendwmevent(widget->source, strpool_getstring(action), strpool_getstring(widget->attributes.id), findrecord(widget), pairs, text);

}

static unsigned int iscopyof(struct widget *widget, struct dataentry *record)
{

    return widget_isshown(widget) && widget_iscopyof(widget, record_getkey(record));

}

static struct widget *getcopy(struct widget *each, struct dataentry *record)
{

    struct list_item *current = 0;

    while ((current = pool_nextin(current, each)))
    {

        struct widget *child = current->data;

        if (child->type == WIDGET_TYPE_ITEM && iscopyof(child, record))
            return child;

    }

    return 0;

}

static struct widget *gettemplateitem(struct widget *each)
{

    struct list_item *current = 0;

    while ((current = pool_nextin(current, each)))
    {

        struct widget *child = current->data;

        if (child->type == WIDGET_TYPE_ITEM && widget_istemplate(child))
            return child;

    }

    return 0;

}

static void selectrecord(struct widget *each, struct dataentry *record, unsigned int selected)
{

    struct widget *copy = getcopy(each, record);
    struct widget *item = (copy) ? copy : gettemplateitem(each);

    if (record_isselected(record) == selected)
        return;

    record_select(record, selected);

    if (copy)
    {

        copy->selected = selected;

        damage(copy);

    }

    if (item && item->attributes.onselect)
        sendwmevent(each->source, strpool_getstring(item->attributes.onselect), strpool_getstring(item->attributes.id), record, (selected) ? " value \"1\"" : " value \"0\"", "");

}

static void anchorrecord(struct widget *each, struct dataentry *record)
{

    struct list_item *current = 0;

    record_setanchor(record, each->source, widget_getdata(each));

    while ((current = pool_nextin(current, each)))
    {

        struct widget *child = current->data;

        child->anchor = iscopyof(child, record);

    }

}

static void selectrecords(struct widget *item, unsigned int range, unsigned int toggle)
{

    struct widget *each = getlist(item);
    struct dataentry *target = getrecord(item);
    struct dataentry *anchor = 0;
    struct dataentry *record = 0;
    unsigned int inside = 0;

    if (!target)
        return;

    while (range && (record = record_next(record, each->source, widget_getdata(each))) && !anchor)
        anchor = (record_isanchor(record)) ? record : 0;

    if (toggle)
    {

        selectrecord(each, target, !record_isselected(target));

    }

    else
    {

        record = 0;

        while ((record = record_next(record, each->source, widget_getdata(each))))
        {

            unsigned int edge = (record == target) + (record == anchor);

            if (!anchor)
                selectrecord(each, record, record == target);
            else if (edge)
                selectrecord(each, record, 1);
            else
                selectrecord(each, record, inside);

            if (anchor && edge)
                inside = !inside && edge == 1;

        }

    }

    if (!anchor)
        anchorrecord(each, target);

}

static void setselected(struct widget *item, unsigned int selected)
{

    if (item->selected != selected)
    {

        item->selected = selected;

        damage(item);

        if (item->attributes.onselect)
            sendevent(item, item->attributes.onselect, (selected) ? " value \"1\"" : " value \"0\"", "");

    }

}

static void notifyselection(struct widget *parent)
{

    if (parent && parent->attributes.onselect)
    {

        struct list_item *current = 0;
        struct dataentry *record = 0;
        unsigned int count = 0;
        char pairs[EVENTPAIRS_SIZE];

        if (parent->type == WIDGET_TYPE_EACH)
        {

            while ((record = record_next(record, parent->source, widget_getdata(parent))))
                count += record_isselected(record);

        }

        else
        {

            while ((current = pool_nextin(current, parent)))
            {

                struct widget *child = current->data;

                if (child->type == WIDGET_TYPE_ITEM && child->selected)
                    count++;

            }

        }

        cstring_write_fmt(pairs, EVENTPAIRS_SIZE, 0, " value \"%u\"\\0", &count);
        sendevent(parent, parent->attributes.onselect, pairs, "");

    }

}

static void setanchor(struct widget *item)
{

    struct widget *parent = getparent(item);
    struct list_item *current = 0;

    if (getlist(item))
    {

        if (getrecord(item))
            anchorrecord(getlist(item), getrecord(item));

        return;

    }

    while (parent && (current = pool_nextin(current, parent)))
    {

        struct widget *child = current->data;

        child->anchor = 0;

    }

    item->anchor = 1;

}

static void selectitem(struct widget *item)
{

    struct widget *parent = getparent(item);
    struct list_item *current = 0;

    if (getlist(item))
    {

        selectrecords(item, 0, 0);
        notifyselection(parent);

        return;

    }

    while (parent && (current = pool_nextin(current, parent)))
    {

        struct widget *child = current->data;

        if (child->type == WIDGET_TYPE_ITEM)
            setselected(child, child == item);

    }

    setanchor(item);
    notifyselection(parent);

}

static void toggleitem(struct widget *item)
{

    if (getlist(item))
    {

        selectrecords(item, 0, 1);
        notifyselection(getparent(item));

        return;

    }

    setselected(item, !item->selected);
    setanchor(item);
    notifyselection(getparent(item));

}

static void selectrange(struct widget *item)
{

    struct widget *parent = getparent(item);
    struct list_item *current = 0;
    unsigned int inside = 0;

    if (getlist(item))
    {

        selectrecords(item, 1, 0);
        notifyselection(parent);

        return;

    }

    while (parent && (current = pool_nextin(current, parent)))
    {

        struct widget *child = current->data;

        if (child->anchor)
            break;

    }

    if (!current)
    {

        selectitem(item);

        return;

    }

    current = 0;

    while ((current = pool_nextin(current, parent)))
    {

        struct widget *child = current->data;
        unsigned int edge;

        if (child->type != WIDGET_TYPE_ITEM || !widget_isshown(child))
            continue;

        edge = (child == item) + child->anchor;

        if (edge)
        {

            setselected(child, 1);

            inside = !inside && edge == 1;

        }

        else
        {

            setselected(child, inside);

        }

    }

    notifyselection(parent);

}

static void scrollto(struct widget *widget, struct util_region *region)
{

    widget_scrollto(widget, region);
    damage(widget);

}

static void showwidget(struct widget *widget)
{

    struct widget *parent = getparent(widget);

    while (parent && !widget_isscrollable(parent))
        parent = getparent(parent);

    if (parent)
        scrollto(parent, &widget->placement);

}

static unsigned int gettextlength(struct widget *text)
{

    return strpool_getcstringlength(text->attributes.label);

}

static unsigned int gettextoffsetat(struct widget *text, int x, int y)
{

    struct text_font *font = pool_getfont(text->attributes.weight);

    return text_getoffsetat(font, strpool_getstring(text->attributes.label), gettextlength(text), text->attributes.wrap, text->attributes.halign, text->placement.size.w, text->rowstart.x, x - text->placement.position.x, y - text->placement.position.y);

}

static unsigned int getmarkindex(struct widget *textbox, int x, int y)
{

    struct list_item *current = 0;
    unsigned int base = 0;

    while ((current = pool_nextin(current, textbox)))
    {

        struct widget *child = current->data;

        if (child->type == WIDGET_TYPE_TEXT)
        {

            unsigned int offset = gettextoffsetat(child, x, y);

            if (offset < gettextlength(child))
                return base + offset;

            base += gettextlength(child);

        }

    }

    return base;

}

static unsigned int stepleft(struct widget *widget, unsigned int index)
{

    if (index)
    {

        unsigned int offset;
        struct widget *text;

        text = pool_gettextat(widget, index - 1);
        offset = pool_gettextoffset(widget, index - 1);

        return (text) ? index - 1 - offset + utf8_prev(strpool_getstring(text->attributes.label), offset + 1) : index - 1;

    }

    return 0;

}

static unsigned int stepright(struct widget *widget, unsigned int index)
{

    unsigned int offset = pool_gettextoffset(widget, index);
    struct widget *text = pool_gettextat(widget, index);

    if (text && offset < gettextlength(text))
    {

        unsigned int codepoint;

        return index + utf8_read(strpool_getstring(text->attributes.label) + offset, gettextlength(text) - offset, &codepoint);

    }

    return index;

}

static unsigned int keepcolumn(struct widget *widget, int x, unsigned int index)
{

    widget->sticky = 1;
    widget->stickyindex = index;
    widget->stickyx = x;

    return index;

}

static unsigned int moveindex(struct widget *widget, unsigned int index, unsigned int id)
{

    struct util_region cursor = render_getcursor(widget, index);
    int x = (widget->sticky && widget->stickyindex == index) ? widget->stickyx : cursor.position.x;
    int y = cursor.position.y + (int)cursor.size.h / 2;

    widget->sticky = 0;

    switch (id)
    {

    case KEYS_KEY_CURSORLEFT:
        return stepleft(widget, index);

    case KEYS_KEY_CURSORRIGHT:
        return stepright(widget, index);

    }

    if (!cursor.size.h)
        return index;

    switch (id)
    {

    case KEYS_KEY_CURSORUP:
        return keepcolumn(widget, x, getmarkindex(widget, x, y - (int)cursor.size.h));

    case KEYS_KEY_CURSORDOWN:
        return keepcolumn(widget, x, getmarkindex(widget, x, y + (int)cursor.size.h));

    case KEYS_KEY_HOME:
        return getmarkindex(widget, -ROW_FAR, y);

    case KEYS_KEY_END:
        return getmarkindex(widget, ROW_FAR, y);

    }

    return index;

}

static void setmark(struct widget *widget, unsigned int anchor, unsigned int point)
{

    struct list_item *current = 0;
    unsigned int start = util_min(anchor, point);
    unsigned int end = util_max(anchor, point);
    unsigned int base = 0;

    widget->markstart = anchor;
    widget->markend = point;

    while ((current = pool_nextin(current, widget)))
    {

        struct widget *child = current->data;

        if (child->type == WIDGET_TYPE_TEXT)
        {

            unsigned int length = gettextlength(child);

            child->markstart = util_clamp((int)start - (int)base, 0, length);
            child->markend = util_clamp((int)end - (int)base, 0, length);
            base += length;

        }

    }

}

static unsigned int ismarkkey(unsigned int id)
{

    return id == KEYS_KEY_CURSORLEFT || id == KEYS_KEY_CURSORRIGHT || id == KEYS_KEY_CURSORUP || id == KEYS_KEY_CURSORDOWN || id == KEYS_KEY_HOME || id == KEYS_KEY_END;

}

static void extendmark(struct widget *textbox, unsigned int id)
{

    setmark(textbox, textbox->markstart, moveindex(textbox, textbox->markend, id));
    damageall(textbox);

}

static void setfocus(struct widget *widget)
{

    if (state.focusedwidget)
    {

        setmark(state.focusedwidget, 0, 0);
        damageall(state.focusedwidget);

        state.focusedwidget = 0;

    }

    if (widget && widget != state.focusedwindow)
    {

        state.focusedwidget = widget;

        damageall(state.focusedwidget);

        if (state.focusedwidget->type == WIDGET_TYPE_SELECT)
        {

            bumpchildren(state.focusedwidget);

        }

    }

    render_setstate(state.hoverwidget, state.focusedwidget, state.focusedwindow);

}

static void setfocuswindow(struct widget *widget)
{

    if (state.focusedwindow)
        damageall(state.focusedwindow);

    state.focusedwindow = widget;

    if (state.focusedwindow)
        bump(state.focusedwindow);

    render_setstate(state.hoverwidget, state.focusedwidget, state.focusedwindow);

}

static void sethover(struct widget *widget)
{

    if (widget == state.hoverwidget)
        return;

    if (state.hoverwidget)
        damageall(state.hoverwidget);

    state.hoverwidget = widget;

    if (state.hoverwidget)
        damageall(state.hoverwidget);

    render_setstate(state.hoverwidget, state.focusedwidget, state.focusedwindow);

}

static void placewindows(unsigned int source)
{

    struct list_item *current = 0;

    while ((current = pool_nextsource(current, source)))
    {

        struct widget *widget = current->data;

        if (widget->type == WIDGET_TYPE_WINDOW)
        {

            widget->attributes.display = ATTR_DISPLAY_FIXED;

            if (widget->size.w == 0 && widget->size.h == 0)
            {

                struct util_region region = getactiveregion();
                struct util_size limit = util_size(region.size.w - region.size.w / 8 * 2, region.size.h - region.size.h / 8 * 2);

                widget->position.x = region.position.x + region.size.w / 8;
                widget->position.y = region.position.y + region.size.h / 8;
                widget->size = render_getwindowsize(widget, &limit);
                widget->size.w = util_min(util_max(widget->size.w, region.size.w / 2), limit.w);
                widget->size.h = util_min(util_max(widget->size.h, region.size.h / 2), limit.h);

                widget->serial = ++state.windows;

                setfocuswindow(widget);
                setfocus(0);
                damageall(widget);

            }

            else if (state.layout == LAYOUT_DEFAULT)
            {

                struct util_region region = getactiveregion();
                struct util_size minimum = render_getwindowminsize(widget, &region.size);

                if (widget->size.w < minimum.w || widget->size.h < minimum.h)
                    scalewidget(widget, util_max(widget->size.w, minimum.w), util_max(widget->size.h, minimum.h));

            }

        }

    }

}

static struct widget *getadjacentwindow(unsigned int serial, int direction, unsigned int video)
{

    struct list_item *current = 0;
    struct widget *nearest = 0;
    int distance = 0;

    while ((current = pool_next(current)))
    {

        struct widget *widget = current->data;
        int d = ((int)widget->serial - (int)serial) * direction;

        if (widget->type == WIDGET_TYPE_WINDOW && !widget->destroyed && d > 0 && (!nearest || d < distance) && (video == ANYVIDEO || getvideoof(widget) == video))
        {

            nearest = widget;
            distance = d;

        }

    }

    return nearest;

}

static void cyclewindow(unsigned int older)
{

    struct widget *window = 0;

    if (state.focusedwindow)
        window = getadjacentwindow(state.focusedwindow->serial, (older) ? -1 : 1, state.active);

    if (!window)
        window = (older) ? getadjacentwindow(state.windows + 1, -1, state.active) : getadjacentwindow(0, 1, state.active);

    if (window)
    {

        setfocuswindow(window);
        setfocus(0);

    }

}

static void swapwindow(void)
{

    struct widget *first = getadjacentwindow(state.windows + 1, -1, state.active);

    if (state.focusedwindow && first && first != state.focusedwindow)
    {

        unsigned int serial = first->serial;

        first->serial = state.focusedwindow->serial;
        state.focusedwindow->serial = serial;

    }

}

static void placewindow(struct widget *widget, int x, int y, unsigned int w, unsigned int h)
{

    if (widget->position.x != x || widget->position.y != y || widget->size.w != w || widget->size.h != h)
    {

        damageall(widget);

        widget->position.x = x;
        widget->position.y = y;
        widget->size.w = w;
        widget->size.h = h;

        damageall(widget);

    }

}

static unsigned int getadjacentvideo(int direction)
{

    unsigned int i;

    for (i = 1; i < VIDEOS; i++)
    {

        unsigned int video = (state.active + ((direction > 0) ? i : VIDEOS - i)) % VIDEOS;

        if (state.video[video].blit.framebuffer)
            return video;

    }

    return state.active;

}

static void switchvideo(unsigned int video)
{

    struct util_region region;

    if (video == state.active)
        return;

    state.active = video;
    region = getactiveregion();
    state.mouseposition.x = region.position.x + region.size.w / 2;
    state.mouseposition.y = region.position.y + region.size.h / 2;

    setfocuswindow(getadjacentwindow(state.windows + 1, -1, video));
    setfocus(0);

}

static void movetovideo(unsigned int video)
{

    struct widget *window = state.focusedwindow;

    if (window && video != state.active)
    {

        struct util_region from = state.video[getvideoof(window)].blit.region;
        struct util_region to = state.video[video].blit.region;
        unsigned int w = util_min(window->size.w, to.size.w);
        unsigned int h = util_min(window->size.h, to.size.h);
        int x = util_clamp(to.position.x + window->position.x - from.position.x, to.position.x, to.position.x + (int)(to.size.w - w));
        int y = util_clamp(to.position.y + window->position.y - from.position.y, to.position.y, to.position.y + (int)(to.size.h - h));

        placewindow(window, x, y, w, h);

        window->serial = ++state.windows;

        switchvideo(video);

    }

}

static void tilevideo(unsigned int video)
{

    struct util_region region = state.video[video].blit.region;
    struct widget *menu = (video) ? 0 : pool_getwidgetbyid(0, "menu");
    int top = (menu) ? menu->placement.position.y + (int)menu->placement.size.h : region.position.y;
    unsigned int w = region.size.w / 2;
    struct widget *first = getadjacentwindow(state.windows + 1, -1, video);

    if (first)
    {

        unsigned int h = util_max(region.position.y + (int)region.size.h - top, 0);
        struct widget *widget;
        unsigned int count = 0;
        unsigned int i = 0;

        for (widget = getadjacentwindow(first->serial, -1, video); widget; widget = getadjacentwindow(widget->serial, -1, video))
            count++;

        placewindow(first, region.position.x, top, w, h);

        for (widget = getadjacentwindow(first->serial, -1, video); widget; widget = getadjacentwindow(widget->serial, -1, video), i++)
            placewindow(widget, region.position.x + w, top + h * i / count, region.size.w - w, h * (i + 1) / count - h * i / count);

    }

}

static void tilewindows(void)
{

    unsigned int i;

    for (i = 0; i < VIDEOS; i++)
    {

        if (state.video[i].blit.framebuffer)
            tilevideo(i);

    }

}

static struct widget *gettextchild(struct widget *widget)
{

    struct list_item *current = 0;
    struct widget *text = 0;

    while ((current = pool_nextin(current, widget)))
    {

        struct widget *child = current->data;

        if (child->type == WIDGET_TYPE_TEXT)
            text = child;

    }

    return text;

}

static char textbuffer[TEXTBOX_SIZE];

static unsigned int copytext(struct widget *text)
{

    return cstring_write_fmt(textbuffer, TEXTBOX_SIZE, 0, "%s\\0", strpool_getstring(text->attributes.label)) - 1;

}

static void copytexts(struct widget *widget)
{

    struct list_item *current = 0;
    unsigned int offset = 0;

    while ((current = pool_nextin(current, widget)))
    {

        struct widget *child = current->data;

        if (child->type == WIDGET_TYPE_TEXT)
            offset += cstring_write_fmt(textbuffer, TEXTBOX_SIZE - 1, offset, "%s", strpool_getstring(child->attributes.label));

    }

    textbuffer[offset] = '\0';

}

static unsigned int getmarkstart(struct widget *widget)
{

    return util_min(util_min(widget->markstart, widget->markend), pool_gettextlength(widget));

}

static unsigned int getmarkend(struct widget *widget)
{

    return util_min(util_max(widget->markstart, widget->markend), pool_gettextlength(widget));

}

static unsigned int hasmarked(struct widget *widget)
{

    return getmarkstart(widget) < getmarkend(widget);

}

static unsigned int removemarked(struct widget *widget, unsigned int cursor)
{

    unsigned int start = getmarkstart(widget);
    unsigned int end = getmarkend(widget);

    if (start < end)
    {

        struct list_item *current = 0;
        unsigned int base = 0;

        while ((current = pool_nextin(current, widget)))
        {

            struct widget *child = current->data;

            if (child->type == WIDGET_TYPE_TEXT)
            {

                unsigned int length = copytext(child);
                unsigned int from = util_clamp((int)start - (int)base, 0, length);
                unsigned int to = util_clamp((int)end - (int)base, 0, length);

                if (from < to)
                {

                    buffer_copy(textbuffer + from, textbuffer + to, length - to + 1);

                    child->attributes.label = strpool_updatestring(child->attributes.label, textbuffer);

                }

                base += length;

            }

        }

        setmark(widget, 0, 0);

        return start;

    }

    return cursor;

}

static unsigned int inserttext(struct widget *widget, unsigned int index, char *data, unsigned int count)
{

    unsigned int offset = pool_gettextoffset(widget, index);
    struct widget *text = pool_gettextat(widget, index);
    unsigned int length = copytext(text);
    unsigned int i;

    count = utf8_fit(data, count, TEXTBOX_SIZE - 1 - length);

    for (i = length + 1; i > offset; i--)
        textbuffer[i - 1 + count] = textbuffer[i - 1];

    buffer_copy(textbuffer + offset, data, count);

    text->attributes.label = strpool_updatestring(text->attributes.label, textbuffer);

    return count;

}

static void removetext(struct widget *widget, unsigned int index, unsigned int count)
{

    unsigned int offset = pool_gettextoffset(widget, index);
    struct widget *text = pool_gettextat(widget, index);
    unsigned int length = copytext(text);

    buffer_copy(textbuffer + offset, textbuffer + offset + count, length - offset - count + 1);

    text->attributes.label = strpool_updatestring(text->attributes.label, textbuffer);

}

static void notifychange(struct widget *widget)
{

    if (widget->attributes.onchange)
    {

        copytexts(widget);
        sendevent(widget, widget->attributes.onchange, "", textbuffer);

    }

}

static void edittextbox(struct widget *widget, unsigned int id)
{

    struct widget *text = pool_gettextat(widget, widget->cursor);
    unsigned int printable = state.keys.code.length && state.keys.code.value[0] >= 0x20 && state.keys.code.value[0] != 0x7F;
    char *data = (char *)state.keys.code.value;
    unsigned int count = (printable) ? state.keys.code.length : 0;
    unsigned int previous = util_min(widget->cursor, pool_gettextlength(widget));
    unsigned int cursor = previous;
    unsigned int changed = 0;
    unsigned int moved = 0;
    unsigned int removed = 0;
    unsigned int start;
    unsigned int end;

    if (!text)
        return;

    if (id == KEYS_KEY_ENTER)
    {

        if (widget->attributes.onenter)
        {

            copytexts(widget);
            sendevent(widget, widget->attributes.onenter, "", textbuffer);

            return;

        }

        if (!widget_isscrollable(widget))
            return;

        data = "\n";
        count = 1;

    }

    start = getmarkstart(widget);
    end = getmarkend(widget);

    if (start < end && (count || id == KEYS_KEY_BACKSPACE || id == KEYS_KEY_DELETE))
    {

        cursor = removemarked(widget, cursor);
        changed = 1;
        removed = 1;

    }

    switch (id)
    {

    case KEYS_KEY_BACKSPACE:
        if (!removed && cursor > 0)
        {

            unsigned int left = stepleft(widget, cursor);

            removetext(widget, left, cursor - left);

            cursor = left;

            changed = 1;

        }

        break;

    case KEYS_KEY_DELETE:
        if (!removed && cursor < pool_gettextlength(widget))
        {

            removetext(widget, cursor, stepright(widget, cursor) - cursor);

            changed = 1;

        }

        break;

    case KEYS_KEY_CURSORLEFT:
    case KEYS_KEY_CURSORRIGHT:
    case KEYS_KEY_CURSORUP:
    case KEYS_KEY_CURSORDOWN:
    case KEYS_KEY_HOME:
    case KEYS_KEY_END:
        cursor = moveindex(widget, cursor, id);
        moved = 1;

        break;

    default:
        if (count && inserttext(widget, cursor, data, count) == count)
        {

            cursor += count;
            changed = 1;

        }

        break;

    }

    if (moved && (state.keys.mod & KEYS_MOD_SHIFT))
    {

        setmark(widget, (hasmarked(widget)) ? widget->markstart : previous, cursor);

    }

    else if (moved || changed)
    {

        setmark(widget, 0, 0);

    }

    widget->cursor = cursor;
    widget->followcursor = 1;

    if (changed)
        notifychange(widget);

    damageall(widget);

}

static unsigned int createclipboard(unsigned int target, char *path)
{

    char *name = path + fs_dirlength(path);
    unsigned int parent = (target) ? fs_walkparent(target, path) : 0;

    if (parent)
    {

        unsigned int id;

        id = fs_walk(target, 0, path);

        if (id && !fs_remove(target, parent, id))
            return 0;

        return fs_create(target, parent, name, cstring_length(name));

    }

    return 0;

}

static unsigned int copymarked(struct widget *widget)
{

    unsigned int start = getmarkstart(widget);
    unsigned int end = getmarkend(widget);

    if (start < end)
    {

        struct list_item *current = 0;
        unsigned int base = 0;
        unsigned int count = 0;
        unsigned int target;
        unsigned int id;

        target = fs_auth(option_getstring("clipboard"));
        id = createclipboard(target, option_getstring("clipboard"));

        if (!id)
            return 0;

        while ((current = pool_nextin(current, widget)))
        {

            struct widget *child = current->data;

            if (child->type == WIDGET_TYPE_TEXT)
            {

                char *label = strpool_getstring(child->attributes.label);
                unsigned int length = gettextlength(child);
                unsigned int offset = util_clamp((int)start - (int)base, 0, length);
                unsigned int stop = util_clamp((int)end - (int)base, 0, length);

                if (offset < stop)
                    count += fs_write_all(target, id, label + offset, stop - offset, count);

                base += length;

            }

        }

        return 1;

    }

    return 0;

}

static void pastetext(struct widget *widget)
{

    char *path = option_getstring("clipboard");
    unsigned int cursor = util_min(widget->cursor, pool_gettextlength(widget));
    unsigned int multiline = widget_isscrollable(widget);
    unsigned int target = fs_auth(path);
    unsigned int id = (target) ? fs_walk(target, 0, path) : 0;

    if (id && pool_gettextat(widget, cursor))
    {

        unsigned int position = 0;
        unsigned int stopped = 0;
        char data[MESSAGE_SIZE];
        unsigned int count;

        cursor = removemarked(widget, cursor);

        while (!stopped && (count = fs_read(target, id, data, MESSAGE_SIZE, position)))
        {

            unsigned int length = (multiline) ? count : buffer_findbyte(data, count, '\n');

            cursor += inserttext(widget, cursor, data, length);
            position += count;

            if (length < count)
                stopped = 1;

        }

        widget->cursor = cursor;
        widget->followcursor = 1;

        notifychange(widget);
        damageall(widget);

    }

}

static void movecursor(struct widget *widget)
{

    struct widget *first = pool_gettextat(widget, 0);
    struct widget *last = pool_gettextat(widget, pool_gettextlength(widget));

    if (first && last)
    {

        int y = util_clamp(state.mouseposition.y, first->placement.position.y, last->placement.position.y + util_max((int)last->placement.size.h - 1, 0));

        widget->cursor = getmarkindex(widget, state.mouseposition.x, y);
        widget->followcursor = 1;

        damageall(widget);

    }

}

static struct widget *getselect(struct widget *widget)
{

    while (widget && widget->type != WIDGET_TYPE_WINDOW)
    {

        if (widget->type == WIDGET_TYPE_SELECT)
            return widget;

        widget = getparent(widget);

    }

    return 0;

}

static void sendselect(struct widget *item)
{

    struct widget *select = getselect(item);
    struct widget *text = gettextchild(item);

    if (select && select->attributes.onselect)
    {

        char pairs[EVENTPAIRS_SIZE];

        /* a label that fills the pairs could not fit in the event either */
        if (cstring_write_fmt(pairs, EVENTPAIRS_SIZE, 0, " value \"%s\"\\0", (text) ? strpool_getstring(text->attributes.label) : "") < EVENTPAIRS_SIZE)
            sendevent(select, select->attributes.onselect, pairs, "");
        else
            channel_toolong();

    }

}

static void checktab(struct widget *tab)
{

    struct widget *parent = getparent(tab);
    struct list_item *current = 0;

    while (parent && (current = pool_nextin(current, parent)))
    {

        struct widget *child = current->data;

        if (child->type == WIDGET_TYPE_TAB && child->attributes.checked != (child == tab))
        {

            child->attributes.checked = (child == tab);

            damage(child);

        }

    }

}

static void closewindow(struct widget *window)
{

    /* a window with onclose is closed by its task, so a task can have windows besides its main one */
    if (window->attributes.onclose)
        sendevent(window, window->attributes.onclose, "", "");
    else
        channel_send(window->source, MESSAGE_TYPE_INTERRUPT, 0, 0);

}

static void clickwidget(struct widget *widget)
{

    switch (widget->type)
    {

    case WIDGET_TYPE_ITEM:
        if (state.mousebuttonleft)
            sendselect(widget);

        break;

    case WIDGET_TYPE_TAB:
        if (state.mousebuttonleft)
            checktab(widget);

        break;

    case WIDGET_TYPE_BOX:
        if (state.mousebuttonleft && widget->attributes.mode == ATTR_MODE_EDIT)
            movecursor(widget);

        break;

    case WIDGET_TYPE_CYCLE:
        return;

    case WIDGET_TYPE_WINDOW:
        if (state.mousebuttonleft)
        {

            struct util_region rclose = render_getwindowbutton(widget, RENDER_WINDOWBUTTON_CLOSE);
            struct util_region rmenu = render_getwindowbutton(widget, RENDER_WINDOWBUTTON_MENU);

            if (util_region_intersects(&rclose, state.mouseposition.x, state.mouseposition.y))
                closewindow(widget);
            else if (widget->settings && util_region_intersects(&rmenu, state.mouseposition.x, state.mouseposition.y))
                opensettings(widget);

        }

        break;

    }

    if (state.mousebuttonleft && widget->attributes.onclick)
    {

        if (widget->type == WIDGET_TYPE_BOX)
        {

            unsigned int x = util_max(state.mouseposition.x - widget->cplacement.position.x, 0);
            unsigned int y = util_max(state.mouseposition.y - widget->cplacement.position.y + ((widget->attributes.extent) ? widget->scroll.y : 0), 0);
            char pairs[EVENTPAIRS_SIZE];

            cstring_write_fmt(pairs, EVENTPAIRS_SIZE, 0, " x \"%u\" y \"%u\"\\0", &x, &y);
            sendevent(widget, widget->attributes.onclick, pairs, "");

        }

        else
        {

            sendevent(widget, widget->attributes.onclick, "", "");

        }

    }

}

static void purge(unsigned int source)
{

    struct list_item *current = pool_nextsource(0, source);

    while (current)
    {

        struct widget *widget = current->data;

        current = pool_nextsource(current, source);

        if (widget->destroyed)
        {

            if (state.hoverwidget == widget)
                sethover(0);

            if (state.focusedwidget == widget)
                setfocus(0);

            if (state.focusedwindow == widget)
                setfocuswindow(0);

            if (state.draggedthumb == widget)
                state.draggedthumb = 0;

            damageall(widget);
            pool_destroy(widget);

        }

    }

    if (!state.focusedwindow && state.layout == LAYOUT_TILING)
        setfocuswindow(getadjacentwindow(state.windows + 1, -1, state.active));

}

static void damageregion(struct util_region *region)
{

    if (region->size.w && region->size.h)
        render_damage(region->position.x, region->position.y, region->position.x + region->size.w, region->position.y + region->size.h);

}

static void copyregion(struct util_region *to, struct util_region *from)
{

    to->position.x = from->position.x;
    to->position.y = from->position.y;
    to->size.w = from->size.w;
    to->size.h = from->size.h;

}

static unsigned int isdifferent(struct util_region *a, struct util_region *b)
{

    return a->position.x != b->position.x || a->position.y != b->position.y || a->size.w != b->size.w || a->size.h != b->size.h;

}

static void damagechanged(void)
{

    struct list_item *current = 0;

    while ((current = pool_next(current)))
    {

        struct widget *widget = current->data;
        struct util_region visible = util_region_intersection(&widget->placement, &widget->clip);
        struct util_region cursor = util_region(widget->cursorposition.x, widget->cursorposition.y, widget->cursorsize.w, widget->cursorsize.h);

        cursor = util_region_intersection(&cursor, &visible);

        if (widget->changed || isdifferent(&visible, &widget->drawn) || widget->scroll.x != widget->drawnscroll.x || widget->scroll.y != widget->drawnscroll.y || widget->scrollmax != widget->drawnscrollmax)
        {

            damageregion(&widget->drawn);
            damageregion(&visible);

            copyregion(&widget->drawn, &visible);
            widget->drawnscroll.x = widget->scroll.x;
            widget->drawnscroll.y = widget->scroll.y;
            widget->drawnscrollmax = widget->scrollmax;
            widget->changed = 0;

        }

        if (isdifferent(&cursor, &widget->drawncursor))
        {

            damageregion(&widget->drawncursor);
            damageregion(&cursor);

            copyregion(&widget->drawncursor, &cursor);

        }

    }

}

static void reportscrolls(void)
{

    struct list_item *current = 0;

    /* like sizes, a thumb drag is reported when it ends */
    if (state.mousebuttonleft || state.mousebuttonright)
        return;

    while ((current = pool_next(current)))
    {

        struct widget *widget = current->data;

        if (widget->attributes.onscroll && widget->source && widget->scroll.y != widget->reportedscroll)
        {

            char pairs[EVENTPAIRS_SIZE];

            widget->reportedscroll = widget->scroll.y;

            cstring_write_fmt(pairs, EVENTPAIRS_SIZE, 0, " y \"%u\"\\0", &widget->scroll.y);
            sendevent(widget, widget->attributes.onscroll, pairs, "");

        }

    }

}

static void reportsizes(void)
{

    struct list_item *current = 0;

    /* sizes go out when the drag ends: a report per step fills a slow client, and the wm retries sending to it until it catches up (KERN-0023) */
    if (state.mousebuttonleft || state.mousebuttonright)
        return;

    while ((current = pool_next(current)))
    {

        struct widget *widget = current->data;

        if (widget->attributes.onresize && widget->source)
        {

            struct text_font *font = pool_getfont(widget->attributes.weight);
            struct util_region view = widget_getview(widget);
            unsigned int width = util_max(text_getatlas(font, 'M')->width, 1);
            unsigned int columns = util_max((int)view.size.w - CONFIG_CURSOR_WIDTH, 0) / width;
            unsigned int rows = view.size.h / font->lineheight;

            if (columns != widget->columns || rows != widget->rows || view.size.w != widget->viewwidth || view.size.h != widget->viewheight)
            {

                char pairs[EVENTPAIRS_SIZE];

                widget->columns = columns;
                widget->rows = rows;
                widget->viewwidth = view.size.w;
                widget->viewheight = view.size.h;

                cstring_write_fmt(pairs, EVENTPAIRS_SIZE, 0, " columns \"%u\" rows \"%u\" width \"%u\" height \"%u\"\\0", &columns, &rows, &view.size.w, &view.size.h);
                sendevent(widget, widget->attributes.onresize, pairs, "");

            }

        }

    }

}

static void placeroots(void)
{

    unsigned int i;

    for (i = 1; i < VIDEOS; i++)
    {

        if (state.roots[i] && state.video[i].blit.framebuffer)
            render_place(state.roots[i], &state.video[i].blit.region, &state.video[i].blit.region);

    }

}

static struct widget *getcopyroot(struct widget *widget)
{

    while (widget && !(widget->instance && getlist(widget)))
        widget = getparent(widget);

    return widget;

}

static struct widget *walkcopy(struct widget *widget, struct widget *target, unsigned int *index)
{

    struct list_item *current = 0;

    if (widget == target || !*index)
        return widget;

    (*index)--;

    while ((current = pool_nextin(current, widget)))
    {

        struct widget *found = walkcopy(current->data, target, index);

        if (found)
            return found;

    }

    return 0;

}

static unsigned int countto(struct widget *widget, struct widget *target, unsigned int *index)
{

    struct list_item *current = 0;

    if (widget == target)
        return 1;

    (*index)++;

    while ((current = pool_nextin(current, widget)))
    {

        if (countto(current->data, target, index))
            return 1;

    }

    return 0;

}

static void restorefocus(struct widget *each, char *key, unsigned int index)
{

    struct list_item *current = 0;

    while ((current = pool_nextin(current, each)))
    {

        struct widget *child = current->data;

        if (child->instance && widget_isshown(child) && cstring_match(strpool_getstring(child->instance), key))
        {

            struct widget *widget = walkcopy(child, 0, &index);

            if (widget != state.focusedwidget)
                setfocus(widget);

            return;

        }

    }

    setfocus(0);

}

static void bindall(struct util_region *area)
{

    struct widget *root = (state.focusedwidget) ? getcopyroot(state.focusedwidget) : 0;
    struct widget *each = (root) ? getlist(root) : 0;
    char key[FOLLOW_KEYSIZE];
    unsigned int index = 0;
    unsigned int passes;

    if (root)
    {

        cstring_write_fmt(key, FOLLOW_KEYSIZE, 0, "%s\\0", strpool_getstring(root->instance));
        countto(root, state.focusedwidget, &index);

    }

    for (passes = 0; passes < BIND_PASSES && parser_bindall(); passes++)
    {

        render_place(state.rootwidget, &state.video[0].blit.region, area);
        placeroots();

    }

    if (passes)
    {

        if (each)
            restorefocus(each, key, index);

        sethover(gethoverwidgetat(state.mouseposition.x, state.mouseposition.y));

    }

}

static void redraw(unsigned int relayout)
{

    if (state.state == STATE_NORMAL && state.video[0].blit.framebuffer)
    {

        if (relayout)
        {

            struct util_region area = getarea();

            if (state.layout == LAYOUT_TILING)
                tilewindows();

            render_place(state.rootwidget, &state.video[0].blit.region, &area);
            placeroots();
            bindall(&area);
            reportsizes();
            reportscrolls();
            damagechanged();
            render_setmouse(state.mouseposition.x, state.mouseposition.y, getmousetype(state.mouseposition.x, state.mouseposition.y));

        }

        state.drawpending = 1;

    }

}

static void draw(void)
{

    unsigned int i;

    if (state.drawpending && state.state == STATE_NORMAL && state.video[0].blit.framebuffer)
        update();

    state.drawpending = 0;

    for (i = 0; i < state.nflushes; i++)
        channel_send(state.flushes[i], MESSAGE_TYPE_WMACK, 0, 0);

    state.nflushes = 0;

}

static void scrollpage(int direction)
{

    struct widget *scrollablewidget = getscrollablewidgetat(state.mouseposition.x, state.mouseposition.y);

    if (scrollablewidget)
        scrollwidget(scrollablewidget, direction * util_max((int)widget_getview(scrollablewidget).size.h, 16));

    sethover(gethoverwidgetat(state.mouseposition.x, state.mouseposition.y));

}

static void moveselection(struct widget *item, unsigned int forward)
{

    struct widget *parent = getparent(item);
    struct widget *previous = 0;
    struct widget *next = 0;
    struct widget *target;
    struct list_item *current = 0;
    unsigned int found = 0;

    while (parent && (current = pool_nextin(current, parent)))
    {

        struct widget *child = current->data;

        if (child->type != WIDGET_TYPE_ITEM || !widget_isshown(child))
            continue;

        if (child == item)
            found = 1;
        else if (!found)
            previous = child;
        else if (!next)
            next = child;

    }

    target = (forward) ? next : previous;

    if (target)
    {

        if ((state.keys.mod & KEYS_MOD_SHIFT))
            selectrange(target);
        else
            selectitem(target);

        setfocus(target);
        showwidget(target);

    }

}

static struct widget *getgroupitem(struct widget *parent)
{

    struct list_item *current = 0;
    struct widget *first = 0;

    while ((current = pool_nextin(current, parent)))
    {

        struct widget *child = current->data;

        if (child->type != WIDGET_TYPE_ITEM || !widget_isshown(child))
            continue;

        if (child->anchor)
            return child;

        if (!first)
            first = child;

    }

    return first;

}

static unsigned int isfocusable(struct widget *widget)
{

    struct widget *parent = getparent(widget);

    if (widget->attributes.mode == ATTR_MODE_DISABLED)
        return 0;

    if (getselect(widget) && getselect(widget) != widget)
        return 0;

    if (parent && parent->type == WIDGET_TYPE_ITEM)
        return 0;

    switch (widget->type)
    {

    case WIDGET_TYPE_BUTTON:
    case WIDGET_TYPE_CYCLE:
    case WIDGET_TYPE_SELECT:
    case WIDGET_TYPE_TAB:
        return 1;

    case WIDGET_TYPE_TEXT:
        return widget_islink(widget);

    case WIDGET_TYPE_ITEM:
        return parent && widget == getgroupitem(parent);

    case WIDGET_TYPE_BOX:
        return widget->attributes.mode == ATTR_MODE_EDIT;

    }

    return 0;

}

static unsigned int collectfocusable(struct widget *widget, struct widget **list, unsigned int count)
{

    struct list_item *current = 0;

    while ((current = pool_nextin(current, widget)))
    {

        struct widget *child = current->data;

        if (!widget_isshown(child))
            continue;

        if (count < NUM_FOCUSABLE && isfocusable(child))
            list[count++] = child;

        count = collectfocusable(child, list, count);

    }

    return count;

}

static unsigned int cyclefocus(unsigned int forward)
{

    static struct widget *list[NUM_FOCUSABLE];
    struct widget *item = (state.focusedwidget) ? getitem(state.focusedwidget) : 0;
    unsigned int count;
    unsigned int current;
    unsigned int i;

    if (!state.focusedwindow)
        return 0;

    count = collectfocusable(state.focusedwindow, list, 0);

    if (!count)
        return 0;

    for (current = 0; current < count; current++)
    {

        if (list[current] == state.focusedwidget || (item && list[current]->type == WIDGET_TYPE_ITEM && getparent(list[current]) == getparent(item)))
            break;

    }

    if (current == count)
        i = (forward) ? 0 : count - 1;
    else
        i = (current + ((forward) ? 1 : count - 1)) % count;

    setfocus(list[i]);
    showwidget(list[i]);

    return 1;

}

static unsigned int collectitems(struct widget *widget, struct widget **list, unsigned int count)
{

    struct list_item *current = 0;

    while ((current = pool_nextin(current, widget)))
    {

        struct widget *child = current->data;

        if (!widget_isshown(child))
            continue;

        if (count < NUM_FOCUSABLE && child->type == WIDGET_TYPE_ITEM && child->attributes.mode != ATTR_MODE_DISABLED)
            list[count++] = child;

        count = collectitems(child, list, count);

    }

    return count;

}

static void stepitem(struct widget *select, unsigned int forward)
{

    static struct widget *list[NUM_FOCUSABLE];
    unsigned int count = collectitems(select, list, 0);
    unsigned int current;

    if (!count)
        return;

    for (current = 0; current < count; current++)
    {

        if (list[current] == state.hoverwidget)
            break;

    }

    if (current == count)
        current = (forward) ? 0 : count - 1;
    else if (forward && current + 1 < count)
        current++;
    else if (!forward && current > 0)
        current--;

    sethover(list[current]);
    showwidget(list[current]);

}

static void chooseitem(struct widget *select)
{

    struct widget *item = (state.hoverwidget) ? getitem(state.hoverwidget) : 0;

    if (!item || getselect(item) != select)
        return;

    setfocus(item);
    sendselect(item);

    if (item->attributes.onclick)
        sendevent(item, item->attributes.onclick, "", "");

}

static void stepcycle(struct widget *cycle, unsigned int forward)
{

    char *set = widget_getdata(cycle);
    char *label = strpool_getstring(cycle->attributes.label);
    unsigned int count = record_count(cycle->source, set);
    struct dataentry *record = 0;
    unsigned int current = 0;

    if (!count)
        return;

    while ((record = record_next(record, cycle->source, set)) && !cstring_match(record_getfield(record, "label", 5), label))
        current++;

    if (current == count)
        current = (forward) ? 0 : count - 1;
    else
        current = (current + ((forward) ? 1 : count - 1)) % count;

    record = record_at(cycle->source, set, current);

    if (!record)
        return;

    if (cycle->attributes.onclick)
        sendwmevent(cycle->source, strpool_getstring(cycle->attributes.onclick), strpool_getstring(cycle->attributes.id), record, "", "");

    cstring_write_fmt(textbuffer, TEXTBOX_SIZE, 0, "%s\\0", record_getfield(record, "label", 5));

    cycle->attributes.label = strpool_updatestring(cycle->attributes.label, textbuffer);

    damage(cycle);

}

static void clickcycle(struct widget *select)
{

    struct util_region rprev = render_getcyclearrow(select, 0);
    struct util_region rnext = render_getcyclearrow(select, 1);

    if (util_region_intersects(&rprev, state.mouseposition.x, state.mouseposition.y))
        stepcycle(select, 0);
    else if (util_region_intersects(&rnext, state.mouseposition.x, state.mouseposition.y))
        stepcycle(select, 1);

}

static unsigned int markall(struct widget *widget)
{

    if (widget && widget->type == WIDGET_TYPE_BOX)
    {

        unsigned int total;

        total = pool_gettextlength(widget);

        setmark(widget, 0, total);

        if (widget_iseditable(widget))
        {

            widget->cursor = total;
            widget->followcursor = 1;

        }

        damageall(widget);

        return 1;

    }

    return 0;

}

static unsigned int sendaction(unsigned int type)
{

    if (!state.focusedwindow)
        return 0;

    channel_send(state.focusedwindow->source, type, 0, 0);

    return 1;

}

static unsigned int dobinding(struct bind_binding *binding)
{

    switch (binding->action)
    {

    case BIND_ACTION_CLOSE:
        if (state.focusedwindow)
            closewindow(state.focusedwindow);

        break;

    case BIND_ACTION_NEXT:
        cyclewindow(1);

        break;

    case BIND_ACTION_PREVIOUS:
        cyclewindow(0);

        break;

    case BIND_ACTION_NEXTVIDEO:
        switchvideo(getadjacentvideo(1));

        break;

    case BIND_ACTION_PREVIOUSVIDEO:
        switchvideo(getadjacentvideo(-1));

        break;

    case BIND_ACTION_MOVENEXTVIDEO:
        movetovideo(getadjacentvideo(1));

        break;

    case BIND_ACTION_MOVEPREVIOUSVIDEO:
        movetovideo(getadjacentvideo(-1));

        break;

    case BIND_ACTION_RUN:
        launch(binding->command);

        break;

    case BIND_ACTION_SCROLLDOWN:
        scrollpage(1);

        break;

    case BIND_ACTION_SCROLLUP:
        scrollpage(-1);

        break;

    case BIND_ACTION_SWAP:
        if (state.layout == LAYOUT_TILING)
            swapwindow();

        break;

    case BIND_ACTION_FOCUSNEXT:
        return cyclefocus(1);

    case BIND_ACTION_FOCUSPREVIOUS:
        return cyclefocus(0);

    case BIND_ACTION_MARKALL:
        return markall(state.focusedwidget);

    case BIND_ACTION_COPY:
        if (state.focusedwidget && state.focusedwidget->type == WIDGET_TYPE_BOX && copymarked(state.focusedwidget))
            return 1;

        return sendaction(MESSAGE_TYPE_WMCOPY);

    case BIND_ACTION_CUT:
        if (!state.focusedwidget || !widget_iseditable(state.focusedwidget) || !copymarked(state.focusedwidget))
            return sendaction(MESSAGE_TYPE_WMCUT);

        edittextbox(state.focusedwidget, KEYS_KEY_DELETE);

        break;

    case BIND_ACTION_PASTE:
        if (!state.focusedwidget || !widget_iseditable(state.focusedwidget))
            return sendaction(MESSAGE_TYPE_WMPASTE);

        pastetext(state.focusedwidget);

        break;

    }

    return 1;

}

static struct keys *usekeymap(unsigned int source)
{

    struct input *input = findinput(source);
    struct keys *keys = (input && input->keymap < KEYMAPS) ? &state.keymaps[input->keymap].keys : &state.plainkeys;

    state.keys.map = keys->map;
    state.keys.altgr = keys->altgr;

    return &state.keys;

}

static void onkeypress(struct message *message)
{

    struct message_keypress *keypress = message_validate(MESSAGE_TYPE_KEYPRESS, message->data, message->length);

    if (keypress)
    {

        unsigned int id = keys_getcode(usekeymap(message->source), keypress->scancode);
        struct widget *selecteditem = (state.focusedwidget) ? getselecteditem(state.focusedwidget) : 0;
        struct bind_binding *binding = bind_find(id, state.keys.mod);

        if (id && (!binding || !dobinding(binding)))
        {

            if (state.focusedwidget && state.focusedwidget->type == WIDGET_TYPE_CYCLE && (id == KEYS_KEY_CURSORLEFT || id == KEYS_KEY_CURSORRIGHT))
            {

                stepcycle(state.focusedwidget, id == KEYS_KEY_CURSORRIGHT);

            }

            else if (state.focusedwidget && state.focusedwidget->type == WIDGET_TYPE_SELECT && (id == KEYS_KEY_CURSORUP || id == KEYS_KEY_CURSORDOWN))
            {

                stepitem(state.focusedwidget, id == KEYS_KEY_CURSORDOWN);

            }

            else if (state.focusedwidget && state.focusedwidget->type == WIDGET_TYPE_SELECT && id == KEYS_KEY_ENTER)
            {

                chooseitem(state.focusedwidget);

            }

            else if (selecteditem && id == KEYS_KEY_ENTER && selecteditem->attributes.onenter)
            {

                sendevent(selecteditem, selecteditem->attributes.onenter, "", "");

            }

            else if (selecteditem && id == KEYS_KEY_CURSORUP)
            {

                moveselection(selecteditem, 0);

            }

            else if (selecteditem && id == KEYS_KEY_CURSORDOWN)
            {

                moveselection(selecteditem, 1);

            }

            else if (state.focusedwidget && widget_iseditable(state.focusedwidget))
            {

                edittextbox(state.focusedwidget, id);

            }

            else if (state.focusedwidget && state.focusedwidget->type == WIDGET_TYPE_BOX && (state.keys.mod & KEYS_MOD_SHIFT) && ismarkkey(id))
            {

                extendmark(state.focusedwidget, id);

            }

            else
            {

                if (state.focusedwindow)
                {

                    struct message_wmkeypress wmkeypress;

                    wmkeypress.id = state.keys.id;
                    wmkeypress.scancode = keypress->scancode;
                    wmkeypress.unicode = 0;
                    wmkeypress.length = state.keys.code.length;

                    buffer_copy(&wmkeypress.unicode, state.keys.code.value, wmkeypress.length);
                    wmkeypress.keymod = state.keys.mod;

                    channel_send(state.focusedwindow->source, MESSAGE_TYPE_WMKEYPRESS, sizeof (struct message_wmkeypress), &wmkeypress);

                    state.pressedsources[keypress->scancode & 0x7F] = state.focusedwindow->source;

                }

            }

        }

        redraw(1);

    }

}

static void onkeyrelease(struct message *message)
{

    struct message_keyrelease *keyrelease = message_validate(MESSAGE_TYPE_KEYRELEASE, message->data, message->length);

    if (keyrelease)
    {

        unsigned int id = keys_getcode(usekeymap(message->source), keyrelease->scancode);
        unsigned int offset = keyrelease->scancode & 0x7F;
        unsigned int target = (state.pressedsources[offset]) ? state.pressedsources[offset] : (state.focusedwindow) ? state.focusedwindow->source : 0;

        state.pressedsources[offset] = 0;

        if (id && target)
        {

            struct message_wmkeyrelease wmkeyrelease;

            wmkeyrelease.id = id;
            wmkeyrelease.scancode = keyrelease->scancode;
            wmkeyrelease.keymod = state.keys.mod;
            wmkeyrelease.unicode = 0;
            wmkeyrelease.length = 0;

            channel_send(target, MESSAGE_TYPE_WMKEYRELEASE, sizeof (struct message_wmkeyrelease), &wmkeyrelease);

        }

    }

}

static void requestclock(unsigned int ms)
{

    struct message_timerrequest timerrequest;

    timerrequest.id = CLOCK_TIMER;
    timerrequest.ms = ms;
    timerrequest.repeat = 0;

    channel_send(state.timer, MESSAGE_TYPE_TIMERREQUEST, sizeof (struct message_timerrequest), &timerrequest);

}

static void showclock(void)
{

    struct message_clockinfo clockinfo;

    if (channel_request(state.clock, MESSAGE_TYPE_INFO, 0, 0, MESSAGE_TYPE_CLOCKINFO, sizeof (struct message_clockinfo), &clockinfo))
    {

        unsigned char hours;
        char data[64];

        hours = (clockinfo.hours % 12) ? clockinfo.hours % 12 : 12;

        parser_parse(0, "root", cstring_write_fmt(data, 64, 0, "= clock label \"%2c:%2c %s\"\n", &hours, &clockinfo.minutes, (clockinfo.hours < 12) ? "AM" : "PM"), data);
        redraw(1);
        requestclock((60 - util_min(clockinfo.seconds, 59)) * 1000);

    }

}

static void hideclock(void)
{

    char *data = "- clock-panel\n";

    parser_parse(0, "root", cstring_length(data), data);
    purge(0);

}

static void ontimerexpire(struct message *message)
{

    struct message_timerexpire timerexpire;

    buffer_copy(&timerexpire, message->data, sizeof (struct message_timerexpire));

    if (message->source == state.timer && timerexpire.id == CLOCK_TIMER)
        showclock();

}

static unsigned int walk(unsigned int parent, unsigned int length, char *path)
{

    if (!parent || parent == ROOT)
    {

        unsigned int offset = 0;

        while (offset < length)
        {

            char *cp = path + offset;
            unsigned int cl = buffer_findbyte(cp, length - offset, '/');

            if (cl > 2 || (cl && !buffer_match(cp, "..", cl)))
                return 0;

            offset += cl + 1;

        }

        return ROOT;

    }

    return 0;

}

/* the records go in the page the reader handed over with the request, which goes back filled */
static void onreadrequest(struct message *message)
{

    struct message_readrequest *request = message_validate(MESSAGE_TYPE_READREQUEST, message->data, message->length);
    struct listing *listing = (request) ? page_address(request->page) : 0;
    unsigned int c = 0;
    unsigned int i;

    if (!listing)
        return;

    for (i = request->offset; request->id == ROOT && i < ROOTRECORDS && (c + 1) * sizeof (struct record) <= request->count; i++)
        record_init(&listing->records[c++], ROOT, RECORD_TYPE_DIRECTORY, 0, i + 1, i + 1, "..");

    channel_give(message->source, MESSAGE_TYPE_DATA, c * sizeof (struct record), listing);

}

static void onstatrequest(struct message *message)
{

    struct message_statrequest *request = message_validate(MESSAGE_TYPE_STATREQUEST, message->data, message->length);
    struct statresult result;

    if (request)
    {

        record_init(&result.record, ROOT, RECORD_TYPE_DIRECTORY, 0, 1, 1, ".");

        result.response.count = (request->id == ROOT) ? sizeof (struct record) : 0;

        channel_send(message->source, MESSAGE_TYPE_STATRESPONSE, sizeof (struct message_statresponse) + result.response.count, &result);

    }

}

static void onwalkrequest(struct message *message)
{

    struct message_walkrequest *request = message_validate(MESSAGE_TYPE_WALKREQUEST, message->data, message->length);
    struct message_walkresponse response;

    if (request)
    {

        response.id = walk(request->parent, request->length, (char *)(request + 1));

        channel_send(message->source, MESSAGE_TYPE_WALKRESPONSE, sizeof (struct message_walkresponse), &response);

    }

}

static void onmain(struct message *message)
{

    unsigned int config = channel_lookup(option_getstring("config-service"));

    state.owner = message->source;

    loadconfig(config);
    loadcursors();
    loadicons();

    selectvideos();

    state.video[0].channel = channel_lookup(state.video[0].device);

    if (!channel_announce(option_getstring("service")))
    {

        channel_send_fmt(message->source, MESSAGE_TYPE_ERROR, "Could not announce service: %s\n", option_getstring("service"));

        return;

    }

    if (config)
        channel_send(config, MESSAGE_TYPE_LINK, 0, 0);

    applyinputs();
    configurevideo(state.video[0].channel);
    setupvideos();

    state.clock = channel_lookup(option_getstring("clock-service"));
    state.timer = channel_lookup(option_getstring("timer-service"));

    if (state.clock && state.timer)
        showclock();
    else
        hideclock();

    draw();

    while (channel_process() && channel_drain())
        draw();

    if (state.clock && state.timer)
        requestclock(0);

    state.inputs.count = 0;

    applyinputs();

    if (config)
        channel_send(config, MESSAGE_TYPE_UNLINK, 0, 0);

}

static void dragthumb(struct widget *widget)
{

    int track = util_max((int)widget->placement.size.h - CONFIG_FRAME_HEIGHT * 2, 0);
    int free = track - (int)widget->thumb.size.h;

    if (widget->scrollmax > 0 && free > 0)
    {

        int thumb = state.mouseposition.y - state.scrollgrab - (widget->placement.position.y + CONFIG_FRAME_HEIGHT);

        widget->scroll.y = util_clamp(thumb, 0, free) * widget->scrollmax / free;

        damage(widget);

    }

}

static int scalemove(int total)
{

    return (total < 0) ? -(-total / MOUSE_NORMAL) : total / MOUSE_NORMAL;

}

static int getquarters(int relx, int rely, unsigned int speed)
{

    if (speed > MOUSE_NORMAL)
    {

        int size = util_max((relx < 0) ? -relx : relx, (rely < 0) ? -rely : rely);

        return MOUSE_NORMAL + (int)(speed - MOUSE_NORMAL) * util_min(size - 1, MOUSE_RAMP) / MOUSE_RAMP;

    }

    return speed;

}

static void releasebutton(unsigned int button)
{

    switch (button)
    {

    case 1:
        state.mousebuttonleft = 0;
        state.draggedthumb = 0;

        break;

    case 2:
        state.mousebuttonright = 0;

        break;

    }

}

static void movemouse(int x, int y, unsigned int buttons)
{

    unsigned int video = findvideoat(x, y);
    unsigned int relayout;

    if (video == VIDEOS)
    {

        struct util_region region = getactiveregion();

        x = util_clamp(x, region.position.x, region.position.x + (int)region.size.w - 1);
        y = util_clamp(y, region.position.y, region.position.y + (int)region.size.h - 1);

    }

    else
    {

        state.active = video;

    }

    relayout = state.mousebuttonleft || state.mousebuttonright;

    /* a release dropped by a full mailbox shows up as a cleared bit */
    if (state.mousebuttonleft && !(buttons & 1))
        releasebutton(1);

    if (state.mousebuttonright && !(buttons & 2))
        releasebutton(2);

    state.mousemovement.x = x - state.mouseposition.x;
    state.mousemovement.y = y - state.mouseposition.y;
    state.mouseposition.x = x;
    state.mouseposition.y = y;

    sethover(gethoverwidgetat(state.mouseposition.x, state.mouseposition.y));
    render_setmouse(state.mouseposition.x, state.mouseposition.y, getmousetype(state.mouseposition.x, state.mouseposition.y));

    if (state.mousebuttonleft)
    {

        if (state.draggedthumb)
            dragthumb(state.draggedthumb);
        else if (state.focusedwidget)
        {

            if (state.focusedwidget->type == WIDGET_TYPE_BOX)
                setmark(state.focusedwidget, state.focusedwidget->markstart, getmarkindex(state.focusedwidget, state.mouseposition.x, state.mouseposition.y));

            if (widget_iseditable(state.focusedwidget))
                movecursor(state.focusedwidget);
            else if (widget_isscrollable(state.focusedwidget))
            {

                struct util_region point = util_region(state.mouseposition.x, state.mouseposition.y, 0, 0);

                scrollto(state.focusedwidget, &point);

            }

        }

        if (!state.draggedthumb && !state.focusedwidget && state.focusedwindow)
        {

            if (state.layout == LAYOUT_DEFAULT && widget_isdragable(state.focusedwindow))
                translatewindow(state.focusedwindow, state.mousemovement.x, state.mousemovement.y);

        }

    }

    if (state.mousebuttonright)
    {

        if (state.focusedwindow)
        {

            if (state.layout == LAYOUT_DEFAULT && widget_isresizable(state.focusedwindow))
            {

                struct util_region region = getactiveregion();
                struct util_size minimum = render_getwindowminsize(state.focusedwindow, &region.size);

                scalewidget(state.focusedwindow, util_max((int)(state.focusedwindow->placement.size.w) + state.mousemovement.x, minimum.w), util_max((int)(state.focusedwindow->placement.size.h) + state.mousemovement.y, minimum.h));

            }

        }

    }

    redraw(relayout);

}

static void moverelative(int relx, int rely, unsigned int buttons, unsigned int speed)
{

    int quarters = getquarters(relx, rely, speed);
    int totalx = state.mouseremainder.x + relx * quarters;
    int totaly = state.mouseremainder.y + rely * quarters;
    int pixelsx = scalemove(totalx);
    int pixelsy = scalemove(totaly);
    struct util_region area = getarea();
    int x = util_clamp(state.mouseposition.x + pixelsx, 0, (int)area.size.w - 1);
    int y = util_clamp(state.mouseposition.y + pixelsy, 0, (int)area.size.h - 1);
    state.mouseremainder.x = totalx - pixelsx * MOUSE_NORMAL;
    state.mouseremainder.y = totaly - pixelsy * MOUSE_NORMAL;

    movemouse(x, y, buttons);

}

static void onmousemove(struct message *message)
{

    struct message_mousemove *mousemove = message_validate(MESSAGE_TYPE_MOUSEMOVE, message->data, message->length);

    if (mousemove)
    {

        struct input *input = findinput(message->source);

        moverelative(mousemove->relx, mousemove->rely, mousemove->buttons, (input) ? input->speed : MOUSE_NORMAL);

    }

}

/* an absolute position covers the first video, the built-in screen a touchscreen sits on */
static void onmouseposition(struct message *message)
{

    struct message_mouseposition *mouseposition = message_validate(MESSAGE_TYPE_MOUSEPOSITION, message->data, message->length);

    if (mouseposition)
    {

        struct util_region region = (state.video[0].blit.framebuffer) ? state.video[0].blit.region : getarea();
        int x = region.position.x + (int)((unsigned int)mouseposition->x * (region.size.w - 1) / 65535);
        int y = region.position.y + (int)((unsigned int)mouseposition->y * (region.size.h - 1) / 65535);

        state.mouseremainder.x = 0;
        state.mouseremainder.y = 0;

        movemouse(x, y, mouseposition->buttons);

    }

}

static void grabthumb(void)
{

    struct widget *widget = getscrollablewidgetat(state.mouseposition.x, state.mouseposition.y);

    state.draggedthumb = (widget && widget_hasscrollbar(widget) && util_region_intersects(&widget->thumb, state.mouseposition.x, state.mouseposition.y)) ? widget : 0;

    if (state.draggedthumb)
        state.scrollgrab = state.mouseposition.y - widget->thumb.position.y;

}

static void pressbutton(unsigned int button)
{

    struct widget *window = getwidgetoftypeat(WIDGET_TYPE_WINDOW, state.mouseposition.x, state.mouseposition.y);
    struct widget *interactivewidget = getinteractivewidgetat(state.mouseposition.x, state.mouseposition.y);

    {

        switch (button)
        {

        case 1:
            state.mousebuttonleft = 1;

            setfocuswindow(window);
            grabthumb();

            if (!state.draggedthumb)
                setfocus(interactivewidget);

            if (interactivewidget)
            {

                struct widget *item = getitem(interactivewidget);

                if (item && getselect(item))
                    item = 0;

                if (item && (state.keys.mod & KEYS_MOD_SHIFT))
                    selectrange(item);
                else if (item && (state.keys.mod & KEYS_MOD_CTRL))
                    toggleitem(item);
                else if (item)
                    selectitem(item);

                if (!item || !(state.keys.mod & (KEYS_MOD_SHIFT | KEYS_MOD_CTRL)))
                    clickwidget(interactivewidget);

                if (interactivewidget->type == WIDGET_TYPE_CYCLE)
                    clickcycle(interactivewidget);

                if (interactivewidget->type == WIDGET_TYPE_BOX)
                {

                    unsigned int index = getmarkindex(interactivewidget, state.mouseposition.x, state.mouseposition.y);

                    setmark(interactivewidget, index, index);

                }

            }

            break;

        case 2:
            state.mousebuttonright = 1;

            break;

        }

        redraw(1);

    }

}

static void onmousepress(struct message *message)
{

    struct message_mousepress *mousepress = message_validate(MESSAGE_TYPE_MOUSEPRESS, message->data, message->length);

    if (mousepress)
        pressbutton(mousepress->button);

}

static int getscroll(struct input *input, int relz)
{

    if (!input)
        return relz * SCROLL_NORMAL * SCROLL_STEP;

    return ((input->invert) ? -relz : relz) * (int)input->scroll * SCROLL_STEP;

}

static void scrollby(int y)
{

    struct widget *scrollablewidget = getscrollablewidgetat(state.mouseposition.x, state.mouseposition.y);

    if (scrollablewidget)
        scrollwidget(scrollablewidget, y);

    sethover(gethoverwidgetat(state.mouseposition.x, state.mouseposition.y));

    redraw(1);

}

static void onmousescroll(struct message *message)
{

    struct message_mousescroll *mousescroll = message_validate(MESSAGE_TYPE_MOUSESCROLL, message->data, message->length);

    if (mousescroll)
        scrollby(getscroll(findinput(message->source), mousescroll->relz));

}

static void onmouserelease(struct message *message)
{

    struct message_mouserelease *mouserelease = message_validate(MESSAGE_TYPE_MOUSERELEASE, message->data, message->length);

    if (mouserelease)
    {

        releasebutton(mouserelease->button);
        redraw(1);

    }

}

/* surface units to pointer counts, the whole range being counts; the remainder is kept so slow movement is not lost */
static int scaletouch(int delta, int *accumulator, unsigned int range, unsigned int counts)
{

    int quotient;

    if (!range)
        return 0;

    *accumulator += delta * (int)counts;
    quotient = (*accumulator >= 0) ? *accumulator / (int)range : -(-*accumulator / (int)range);
    *accumulator -= quotient * (int)range;

    return quotient;

}

static unsigned int getbuttons(void)
{

    return (state.mousebuttonleft ? 1 : 0) | (state.mousebuttonright ? 2 : 0);

}

/* motion is gathered per driver tick and moved at once, so the acceleration sees what a mouse report would */
static void flushtouch(void)
{

    while (touch.motionx || touch.motiony)
    {

        int x = util_clamp(touch.motionx, -127, 127);
        int y = util_clamp(touch.motiony, -127, 127);

        moverelative(x, y, getbuttons(), touch.speed);

        touch.motionx -= x;
        touch.motiony -= y;

    }

    if (touch.wheel)
        scrollby(touch.wheel);

    touch.wheel = 0;

}

static void clicktouch(unsigned int button)
{

    flushtouch();
    pressbutton(button);
    releasebutton(button);
    redraw(1);

}

static unsigned int findcontact(unsigned int id, unsigned int active)
{

    unsigned int i;

    for (i = 0; i < TOUCH_CONTACTS; i++)
    {

        struct touchcontact *slot = &touch.contacts[i];

        if (slot->active == active && (!active || slot->id == id))
            return i;

    }

    return TOUCH_CONTACTS;

}

static unsigned int countfingers(void)
{

    unsigned int count = 0;
    unsigned int i;

    for (i = 0; i < TOUCH_CONTACTS; i++)
    {

        if (touch.contacts[i].active && !touch.contacts[i].area)
            count++;

    }

    return count;

}

static unsigned int gettoucharea(struct input *input, struct message_touchcontact *contact)
{

    if (!input || !contact->xmax || contact->y < contact->ymax - contact->ymax / TOUCH_AREAHEIGHT)
        return 0;

    return input->areas[util_min(contact->x * TOUCH_AREAS / (contact->xmax + 1), TOUCH_AREAS - 1)];

}

static unsigned int getpressed(void)
{

    unsigned int i;

    for (i = 0; i < TOUCH_CONTACTS; i++)
    {

        struct touchcontact *slot = &touch.contacts[i];

        if (slot->active && slot->zone)
            return slot->zone;

    }

    return 1;

}

static void endtap(unsigned int time, unsigned int fingers)
{

    clicktouch((fingers >= 2 || touch.secondtap) ? 2 : 1);

    touch.tapped = fingers < 2 && !touch.secondtap;
    touch.taptime = time;

}

/* fingers that touch down in a bottom area set to a button are kept apart: they never move the pointer, scroll or count as fingers, and pressing the surface clicks the button of the area such a finger rests in, else the left button, so another finger can move the pointer while one holds the button; such a finger that leaves the area while the surface is not pressed becomes an ordinary one, and a short touch of one alone is a tap; of the others, the first moves the pointer and two scroll; a short touch that barely moves is a tap, one finger a left click and two a right click; a touch soon after a one-finger tap either holds the left button until it lifts (drag, a quick second tap being a double click) or, set to right, makes that second tap a right click */
static void ontouchcontact(struct message *message)
{

    struct message_touchcontact *contact = message_validate(MESSAGE_TYPE_TOUCHCONTACT, message->data, message->length);
    struct input *input = findinput(message->source);
    struct touchcontact *slot;
    unsigned int index;
    unsigned int zone;
    int dx = 0;
    int dy = 0;

    if (!contact)
        return;

    touch.speed = (input) ? input->speed : MOUSE_NORMAL;

    if (contact->time != touch.time)
        flushtouch();

    touch.time = contact->time;
    zone = gettoucharea(input, contact);
    index = findcontact(contact->id, 1);

    if (index == TOUCH_CONTACTS && contact->tip)
    {

        index = findcontact(0, 0);

        if (index < TOUCH_CONTACTS)
        {

            slot = &touch.contacts[index];
            slot->active = 1;
            slot->id = contact->id;
            slot->area = zone != 0;
            slot->pressed = 0;
            slot->downtime = contact->time;
            slot->travel = 0;
            slot->lastx = contact->x;
            slot->lasty = contact->y;

        }

    }

    if (contact->tip && contact->count == 1)
    {

        unsigned int i;

        for (i = 0; i < TOUCH_CONTACTS; i++)
        {

            if (i != index)
                touch.contacts[i].active = 0;

        }

        if (touch.pointer != index)
            touch.pointer = TOUCH_CONTACTS;

    }

    if (index < TOUCH_CONTACTS)
    {

        slot = &touch.contacts[index];
        dx = (int)contact->x - slot->lastx;
        dy = (int)contact->y - slot->lasty;
        slot->lastx = contact->x;
        slot->lasty = contact->y;
        slot->travel += ((dx < 0) ? -dx : dx) + ((dy < 0) ? -dy : dy);
        slot->zone = zone;

        if (slot->area && !zone && !touch.button)
            slot->area = 0;

    }

    if (contact->button != touch.button)
    {

        flushtouch();

        if (contact->button)
        {

            unsigned int i;

            touch.pressed = getpressed();

            for (i = 0; i < TOUCH_CONTACTS; i++)
                touch.contacts[i].pressed = 1;

            pressbutton(touch.pressed);

        }

        else
        {

            releasebutton(touch.pressed);

        }

        touch.button = contact->button;

        redraw(1);

    }

    if (index == TOUCH_CONTACTS)
        return;

    slot = &touch.contacts[index];

    if (!contact->tip)
        slot->active = 0;

    if (slot->area)
    {

        if (!contact->tip && !slot->pressed && !touch.button && touch.pointer == TOUCH_CONTACTS && !countfingers() && contact->time - slot->downtime <= TOUCH_TAPTICKS && slot->travel <= contact->xmax / 50u)
        {

            touch.secondtap = 0;

            endtap(contact->time, 1);

        }

        return;

    }

    if (touch.pointer == TOUCH_CONTACTS)
    {

        if (contact->tip)
        {

            touch.pointer = index;
            touch.downtime = contact->time;
            touch.travel = 0;
            touch.fingers = countfingers();
            touch.accx = 0;
            touch.accy = 0;
            touch.accw = 0;

            touch.secondtap = touch.tapped && contact->time - touch.taptime <= TOUCH_TAPTICKS && !touch.button;

            if (touch.secondtap && !(input && input->doubletap == DOUBLETAP_RIGHT))
            {

                touch.dragging = 1;
                touch.secondtap = 0;

                pressbutton(1);
                redraw(1);

            }

            touch.tapped = 0;

        }

        return;

    }

    if (countfingers() > touch.fingers)
        touch.fingers = countfingers();

    if (index != touch.pointer)
        return;

    if (contact->tip)
    {

        touch.travel += ((dx < 0) ? -dx : dx) + ((dy < 0) ? -dy : dy);

        if (touch.fingers >= 2)
        {

            touch.wheel += getscroll(input, -scaletouch(dy, &touch.accw, contact->ymax, TOUCH_WHEELCOUNTS));

        }

        else
        {

            touch.motionx += scaletouch(dx, &touch.accx, contact->xmax, TOUCH_PADCOUNTS);
            touch.motiony += scaletouch(dy, &touch.accy, contact->xmax, TOUCH_PADCOUNTS);

        }

        return;

    }

    touch.pointer = TOUCH_CONTACTS;

    flushtouch();

    if (touch.dragging)
    {

        releasebutton(1);
        redraw(1);

        touch.dragging = 0;

        return;

    }

    if (contact->time - touch.downtime <= TOUCH_TAPTICKS && touch.travel <= contact->xmax / 50u && !slot->pressed && !touch.button)
        endtap(contact->time, touch.fingers);

}

static unsigned int findvideo(unsigned int channel)
{

    unsigned int i;

    for (i = 0; i < VIDEOS; i++)
    {

        if (state.video[i].channel == channel)
            return i;

    }

    return VIDEOS;

}

static int getorigin(unsigned int index)
{

    int x = 0;
    unsigned int i;

    for (i = 0; i < index; i++)
    {

        if (state.video[i].blit.framebuffer)
            x += state.video[i].blit.region.size.w;

    }

    return x;

}

static void movewindows(struct util_region *from, int x, int y)
{

    struct list_item *current = 0;

    while ((current = pool_next(current)))
    {

        struct widget *widget = current->data;
        int cx = widget->position.x + (int)widget->size.w / 2;
        int cy = widget->position.y + (int)widget->size.h / 2;

        if (widget->type == WIDGET_TYPE_WINDOW && !widget->destroyed && cx >= from->position.x && cx < from->position.x + (int)from->size.w && cy >= from->position.y && cy < from->position.y + (int)from->size.h)
            translatewindow(widget, x, y);

    }

}

static void movevideo(unsigned int index, int x)
{

    struct blit_display *blit = &state.video[index].blit;

    if (blit->framebuffer && blit->region.position.x != x)
    {

        struct util_region from = blit->region;

        movewindows(&from, x - from.position.x, 0);

        blit->region.position.x = x;

    }

}

static void arrangevideos(void)
{

    unsigned int i;

    for (i = 1; i < VIDEOS; i++)
        movevideo(i, getorigin(i));

}

static void setupvideo(unsigned int index, struct message_videoinfo *videoinfo)
{

    struct blit_display *blit = &state.video[index].blit;
    int x = getorigin(index);

    movevideo(index, x);
    blit_initdisplay(blit, (void *)(unsigned long)videoinfo->framebuffer, x, 0, videoinfo->width, videoinfo->height, videoinfo->bpp, linebuffer);

    blit->opaque = state.opaque;

}

static void hidevideo(unsigned int index)
{

    struct video *video = &state.video[index];

    if (video->blit.framebuffer)
    {

        struct util_region from = video->blit.region;

        movewindows(&from, -from.position.x, -from.position.y);

        video->blit.framebuffer = 0;

        if (state.active == index)
            state.active = 0;

    }

}

static void removevideo(unsigned int index)
{

    hidevideo(index);

    state.video[index].channel = 0;

}

static void applyconfig(struct message_videoconf *videoconf, unsigned int channel)
{

    unsigned int i;

    selectvideos();

    state.video[0].channel = channel_lookup(state.video[0].device);

    applyinputs();
    setupvideos();

    for (i = 1; i < VIDEOS; i++)
    {

        if (i >= state.nvideos || !state.video[i].channel)
            removevideo(i);

    }

    arrangevideos();

    if (state.video[0].channel != channel || videoconf->width != state.video[0].videoconf.width || videoconf->height != state.video[0].videoconf.height || videoconf->bpp != state.video[0].videoconf.bpp)
    {

        configurevideo(state.video[0].channel);

    }

    else
    {

        struct util_region area = getarea();

        render_damage(0, 0, area.size.w, area.size.h);
        redraw(1);

    }

}

static void onvideoinfo(struct message *message)
{

    struct message_videoinfo videoinfo;
    unsigned int index = findvideo(message->source);
    unsigned int factor;
    unsigned int lineheight;

    buffer_copy(&videoinfo, message->data, sizeof (struct message_videoinfo));

    if (index == VIDEOS || videoinfo.width > LINEBUFFER)
        return;

    if (index)
    {

        struct util_region area;

        if (videoinfo.framebuffer && videoinfo.connected)
            setupvideo(index, &videoinfo);
        else
            hidevideo(index);

        arrangevideos();

        area = getarea();

        render_damage(0, 0, area.size.w, area.size.h);
        redraw(1);

        return;

    }

    factor = util_min(videoinfo.height / 320, FONTS - 1);
    lineheight = 12 + factor * 4;

    setupvideo(0, &videoinfo);
    arrangevideos();
    pool_loadfont(0, fontn[factor]);
    pool_setfont(0, lineheight);
    pool_loadfont(1, fontb[factor]);
    pool_setfont(1, lineheight);
    render_setunit(factor + 1);

    state.active = 0;
    state.mouseposition.x = videoinfo.width / 4;
    state.mouseposition.y = videoinfo.height / 4;

    render_setmouse(state.mouseposition.x, state.mouseposition.y, BLIT_MOUSE_ARROW);

    {

        struct util_region area = getarea();

        render_damage(0, 0, area.size.w, area.size.h);
        render_place(state.rootwidget, &state.video[0].blit.region, &area);
        placeroots();

    }

    update();

}

static void bindinput(unsigned int on)
{

    channel_bind(MESSAGE_TYPE_KEYPRESS, (on) ? onkeypress : 0);
    channel_bind(MESSAGE_TYPE_KEYRELEASE, (on) ? onkeyrelease : 0);
    channel_bind(MESSAGE_TYPE_MOUSEMOVE, (on) ? onmousemove : 0);
    channel_bind(MESSAGE_TYPE_MOUSEPOSITION, (on) ? onmouseposition : 0);
    channel_bind(MESSAGE_TYPE_TOUCHCONTACT, (on) ? ontouchcontact : 0);
    channel_bind(MESSAGE_TYPE_MOUSEPRESS, (on) ? onmousepress : 0);
    channel_bind(MESSAGE_TYPE_MOUSESCROLL, (on) ? onmousescroll : 0);
    channel_bind(MESSAGE_TYPE_MOUSERELEASE, (on) ? onmouserelease : 0);
    channel_bind(MESSAGE_TYPE_VIDEOINFO, (on) ? onvideoinfo : 0);

}

static void onwmgrab(struct message *message)
{

    state.state = STATE_GRABBED;

    bindinput(0);
    channel_send(message->source, MESSAGE_TYPE_WMACK, 0, 0);

}

static void finishrender(unsigned int source)
{

    pool_loadresources();
    placewindows(source);
    purge(source);

    if (state.hoverwidget && widget_ishidden(state.hoverwidget))
        sethover(0);

    if (state.focusedwidget && widget_ishidden(state.focusedwidget))
        setfocus(0);

    redraw(1);

}

static void render(unsigned int source, unsigned int count, void *data)
{

    parser_parse(source, "root", count, data);
    finishrender(source);

}

/* what a client gives in a page is its markup */
static void onwmrenderdata(struct message *message)
{

    render(message->source, message->length, message->data);

}

static void onconfig(struct message *message)
{

    struct message_videoconf videoconf = state.video[0].videoconf;
    unsigned int channel = state.video[0].channel;

    configlines(message->data, message->length);
    adddefaults();
    loadcursors();

    if (channel)
        applyconfig(&videoconf, channel);

}

static struct widget *getaddressed(struct message *message, unsigned int size)
{

    char id[64];
    unsigned int length;

    if (message->length <= size)
        return 0;

    length = message->length - size;

    cstring_write_fmt(id, 64, 0, "%w\\0", (char *)message->data + size, &length);

    return pool_getwidgetbyid(message->source, id);

}

static void onwmcursor(struct message *message)
{

    struct widget *widget = getaddressed(message, sizeof (struct message_wmcursor));

    if (widget)
    {

        struct message_wmcursor *wmcursor = message->data;

        widget->cursor = util_min(wmcursor->position, pool_gettextlength(widget));
        widget->appcursor = 1;
        widget->followcursor = 1;

        damage(widget);
        placewindows(message->source);
        redraw(1);

    }

}

static void onwmselect(struct message *message)
{

    struct widget *widget = getaddressed(message, sizeof (struct message_wmselect));

    if (widget)
    {

        struct message_wmselect *wmselect = message->data;

        setmark(widget, wmselect->anchor, wmselect->end);
        damageall(widget);
        redraw(1);

    }

}

static void onwmread(struct message *message)
{

    unsigned int source = message->source;
    char id[64];
    struct widget *widget;

    cstring_write_fmt(id, 64, 0, "%s\\0", message->data);

    widget = pool_getwidgetbyid(source, id);

    if (widget)
    {

        struct list_item *current = 0;

        while ((current = pool_nextin(current, widget)))
        {

            struct widget *child = current->data;

            if (child->type == WIDGET_TYPE_TEXT)
            {

                char *label = strpool_getstring(child->attributes.label);
                unsigned int length = strpool_getcstringlength(child->attributes.label);
                unsigned int offset;

                for (offset = 0; offset < length; offset += MESSAGE_SIZE)
                    channel_send(source, MESSAGE_TYPE_WMTEXT, util_min(length - offset, MESSAGE_SIZE), label + offset);

            }

        }

    }

    channel_send(source, MESSAGE_TYPE_WMTEXT, 0, 0);

}

static void parsefile(unsigned int source, char *path)
{

    char data[RENDERFILE_SIZE];
    unsigned int target = fs_auth(path);
    unsigned int id = (target) ? fs_walk(target, 0, path) : 0;
    unsigned int offset = 0;
    unsigned int kept = 0;
    unsigned int count;

    while (id && (count = fs_read(target, id, data + kept, RENDERFILE_SIZE - kept, offset)))
    {

        unsigned int total = kept + count;
        unsigned int length = buffer_lastbyte(data, total, '\n');
        unsigned int i;

        if (!length && total == RENDERFILE_SIZE)
            length = total;

        parser_parse(source, "root", length, data);

        kept = total - length;
        offset += count;

        for (i = 0; i < kept; i++)
            data[i] = data[length + i];

    }

    if (kept)
        parser_parse(source, "root", kept, data);

}

static void setsettings(unsigned int source, char *data, unsigned int count)
{

    char alfi[256];
    char path[256];
    struct list_item *current = 0;
    unsigned int length = buffer_findbyte(data, count, '\0');
    unsigned int colon = buffer_findbyte(data, length, ':');
    unsigned int volume = (colon < length) ? colon + 1 : 0;
    unsigned int dir;
    unsigned int name;

    cstring_write_fmt(alfi, 256, 0, "%w\\0", data, &length);

    dir = fs_dirlength(alfi);
    name = cstring_length(alfi) - dir;

    if (name > 5 && buffer_match(alfi + dir + name - 5, ".alfi", 5))
        name -= 5;

    cstring_write_fmt(path, 256, 0, "%wdata/config/%w.mqs\\0", alfi, &volume, alfi + dir, &name);

    while ((current = pool_nextsource(current, source)))
    {

        struct widget *widget = current->data;

        if (widget->type == WIDGET_TYPE_WINDOW)
            widget->settings = strpool_updatestring(widget->settings, path);

    }

}

static void onwmrenderfile(struct message *message)
{

    parsefile(message->source, message->data);
    setsettings(message->source, message->data, message->length);
    finishrender(message->source);

}

static void onwmflush(struct message *message)
{

    char id[64];
    struct widget *widget;

    cstring_write_fmt(id, 64, 0, "%s\\0", message->data);

    widget = pool_getwidgetbyid(message->source, id);

    /* any widget, so images copied from a template can be redrawn through a parent with an id */
    if (widget)
    {

        struct util_region visible = util_region_intersection(&widget->placement, &widget->clip);

        damageregion(&visible);
        redraw(0);

    }

    /* the ack waits for the draw, so the program does not write the next frame while this one is read */
    if (state.nflushes < FLUSHES)
        state.flushes[state.nflushes++] = message->source;
    else
        channel_send(message->source, MESSAGE_TYPE_WMACK, 0, 0);

}

static void onwmungrab(struct message *message)
{

    state.state = STATE_NORMAL;
    state.keys.mod = 0;

    bindinput(1);
    channel_send(message->source, MESSAGE_TYPE_WMACK, 0, 0);
    configurevideo(state.video[0].channel);

}

static void onwmunmap(struct message *message)
{

    struct list_item *current = 0;

    while ((current = pool_nextsource(current, message->source)))
    {

        struct widget *widget = current->data;

        widget->destroyed = 1;

    }

    record_removesource(message->source);
    purge(message->source);
    redraw(1);

}

static void setupwidgets(void)
{

    char *data0 = "+ layout id \"root\" flow \"stretch\"\n";
    unsigned int i;

    parser_parse(0, "", cstring_length(data0), data0);
    parsefile(0, "initrd:data/alfi/wm.alfi");
    pool_loadresources();

    state.rootwidget = pool_getwidgetbyid(0, "root");

    for (i = 1; i < VIDEOS; i++)
    {

        char data2[128];
        char id[16];

        parser_parse(0, "", cstring_write_fmt(data2, 128, 0, "+ layout id \"root%u\" flow \"stretch\"\n", &i), data2);
        parser_parse(0, "", cstring_write_fmt(data2, 128, 0, "+ media id \"background%u\" in \"root%u\" source \"mem:background\"\n", &i, &i), data2);
        cstring_write_fmt(id, 16, 0, "root%u\\0", &i);

        state.roots[i] = pool_getwidgetbyid(0, id);

    }

}

void init(void)
{

    touch.pointer = TOUCH_CONTACTS;
    touch.speed = MOUSE_NORMAL;

    keys_init(&state.keys, KEYS_LAYOUT_QWERTY_US, (void *)0);
    keys_init(&state.plainkeys, KEYS_LAYOUT_QWERTY_US, (void *)0);
    state.cursorscale = 100;
    pool_setup();
    setupwidgets();
    render_init();
    option_add("service", "wm");
    option_add("config-service", "config");
    option_add("settings", "initrd:bin/wsettings");
    option_add("clock-service", "clock/0");
    option_add("timer-service", "timer/0");
    option_add("clipboard", "mem:clipboard");
    bindinput(1);
    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_READREQUEST, onreadrequest);
    channel_bind(MESSAGE_TYPE_STATREQUEST, onstatrequest);
    channel_bind(MESSAGE_TYPE_TIMEREXPIRE, ontimerexpire);
    channel_bind(MESSAGE_TYPE_WALKREQUEST, onwalkrequest);
    channel_bind(MESSAGE_TYPE_CONFIG, onconfig);
    channel_bind(MESSAGE_TYPE_WMFLUSH, onwmflush);
    channel_bind(MESSAGE_TYPE_WMGRAB, onwmgrab);
    channel_bind(MESSAGE_TYPE_WMREAD, onwmread);
    channel_bind(MESSAGE_TYPE_WMCURSOR, onwmcursor);
    channel_bind(MESSAGE_TYPE_WMSELECT, onwmselect);
    channel_bind(MESSAGE_TYPE_DATA, onwmrenderdata);
    channel_bind(MESSAGE_TYPE_WMRENDERFILE, onwmrenderfile);
    channel_bind(MESSAGE_TYPE_WMUNGRAB, onwmungrab);
    channel_bind(MESSAGE_TYPE_WMUNMAP, onwmunmap);

}

