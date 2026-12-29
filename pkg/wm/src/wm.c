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
#define CONFIGPATHSIZE      128
#define THEMESIZE           0x2000
#define THEMENODES          256
#define SCHEMASIZE          0x2000
#define SCHEMANODES         512
#define KEYMAP_DEFAULT      "initrd:data/keys/en_US.mq"
#define TOUCH_PADCOUNTS     1600
#define TOUCH_WHEELCOUNTS   24
#define TOUCH_TAPTICKS      12
#define TOUCH_TAPTRAVEL     50
#define TOUCH_AREAHEIGHT    5
#define TOUCH_AREAS         3
#define TOUCH_CONTACTS      5
#define LINEBUFFER          3840
#define BUTTON_LEFT         1
#define BUTTON_RIGHT        2
#define BUTTON_MIDDLE       3
#define IDSIZE              64
#define REPLYSIZE           64
#define IMAGEPATHSIZE       64
#define PALETTESIZE         64
#define COLORNAMESIZE       64
#define COMMANDSIZE         128
#define PLUMBSIZE           160
#define CMAPSIZE            768
#define KEYMAPSIZE          0x2000
#define KEYLEVELS           4
#define KEYCODESIZE         4
#define FONT_LINEHEIGHT     12
#define FONT_LINESTEP       4
#define ICON_MINSIZE        12
#define SCREEN_REFHEIGHT    1080
#define CURSOR_REFSCALE     100
#define CURSOR_MAXSCALE     400
#define MOUSE_MOVEMAX       127
#define MOUSE_POSITIONMAX   65535
#define SCROLL_PAGEMIN      16
#define CONFIG_LINKS        "wm video keyboard mouse touch wm-bindings"
#define BINDINGS_LIST       "wm-bindings.binding"

struct video
{

    struct message_videoconf videoconf;
    struct blit_display blit;
    unsigned int channel;
    char device[DEVICENAME];
    unsigned int connected;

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
    struct mouse_state *mouse;
    struct mouse_state seen;
    struct touch_state *touch;
    struct touch_state touched;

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

    char path[REFERENCESIZE];
    struct keys_map map[KEYS_MAPSIZE];
    unsigned int count;
    struct keys keys;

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

struct touchevent
{

    unsigned int x;
    unsigned int y;
    unsigned int xmax;
    unsigned int ymax;
    unsigned int id;
    unsigned int tip;
    unsigned int time;

};

struct touch
{

    struct touchcontact contacts[TOUCH_CONTACTS];
    unsigned int pointer;
    unsigned int fingers;
    unsigned int downtime;
    unsigned int travel;
    unsigned int button;
    unsigned int pressed;
    unsigned int dragging;
    unsigned int tapped;
    unsigned int taptime;
    unsigned int secondtap;
    unsigned int speed;
    int accx;
    int accy;
    int accw;
    int motionx;
    int motiony;
    int wheel;

};

struct state
{

    unsigned int state;
    unsigned int grabsource;
    struct util_position mouseposition;
    struct util_position mousemovement;
    struct util_position mouseremainder;
    unsigned int mousebuttonleft;
    unsigned int mousebuttonright;
    unsigned int mouserightmoved;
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
    unsigned int cursorsize;
    unsigned int cursorscale;
    unsigned int fontfactor;
    struct blit_image cursors[BLIT_MOUSES];
    struct blit_image icons[BLIT_ICONS];
    struct widget *draggedthumb;
    int scrollgrab;
    unsigned int pressedsources[KEYS_MAPSIZE];
    unsigned int drawpending;
    unsigned int owner;
    char theme[REFERENCESIZE];
    char background[REFERENCESIZE];
    unsigned int reconfigure;
    unsigned int rescan;
    unsigned int videounit;
    unsigned int config;
    unsigned int videochanged;
    struct linked videolinks;

};

static void applyvideoinfo(unsigned int index, struct message_videoinfo *videoinfo);
static void reconfigure(void);
static void rescan(void);
static void refreshvideos(void);

static struct state state;
static struct touch touch;
static unsigned int linebuffer[LINEBUFFER];
static char textbuffer[TEXTBOX_SIZE];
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

static void requestvideoinfo(unsigned int index)
{

    struct message_videoinfo videoinfo;

    if (channel_request(state.video[index].channel, MESSAGE_TYPE_INFO, 0, 0, MESSAGE_TYPE_VIDEOINFO, sizeof (struct message_videoinfo), &videoinfo))
    {

        state.video[index].connected = videoinfo.connected;

        applyvideoinfo(index, &videoinfo);

    }

}

static void configurevideo(unsigned int index)
{

    unsigned int channel = state.video[index].channel;

    if (!index)
    {

        unsigned char black[CMAPSIZE];

        buffer_clear(black, CMAPSIZE);
        channel_send(channel, MESSAGE_TYPE_VIDEOCMAP, CMAPSIZE, &black);

    }

    channel_send(channel, MESSAGE_TYPE_VIDEOCONF, sizeof (struct message_videoconf), &state.video[index].videoconf);
    requestvideoinfo(index);

}

static void setupvideos(void)
{

    unsigned int i;

    for (i = 1; i < state.nvideos; i++)
    {

        state.video[i].channel = channel_lookup(state.video[i].device);

        if (state.video[i].channel)
            configurevideo(i);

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

static unsigned int readnumber(char *value, unsigned int base, unsigned int fallback)
{

    return (value[0]) ? cstring_read_value(value, cstring_length(value), base) : fallback;

}

static char *getfield(char *list, unsigned int index, char *key)
{

    char path[CONFIGPATHSIZE];

    cstring_write_fmt(path, CONFIGPATHSIZE, 0, "%s[%u].%s\\0", list, &index, key);

    return config_getstring(path);

}

static void loadbackground(char *path, unsigned int length)
{

    if (length && length < REFERENCESIZE)
    {

        char name[REFERENCESIZE];
        char size[REPLYSIZE];
        unsigned int count;

        buffer_copy(name, path, length);

        name[length] = 0;
        count = system_feed(0, 0, size, REPLYSIZE - 1, "mapimage -output mem:background %s", name);
        size[count] = 0;

        if (count)
        {

            char data[COMMANDSIZE];
            unsigned int i;

            parser_parse(0, "root", cstring_write_fmt(data, COMMANDSIZE, 0, "= background %s", size), data);

            for (i = 1; i < VIDEOS; i++)
                parser_parse(0, "root", cstring_write_fmt(data, COMMANDSIZE, 0, "= background%u %s", &i, size), data);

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

static void loadimage(struct blit_image *image, char *directory, char *name, unsigned int size, unsigned int scale, char *palette)
{

    char path[IMAGEPATHSIZE];
    char reply[REPLYSIZE];
    unsigned int target;
    unsigned int id;
    unsigned int count;

    cstring_write_fmt(path, IMAGEPATHSIZE, 0, "mem:%s-%s\\0", directory, name);

    target = fs_auth(path);

    if (image->pixels)
        fs_munmap(target, fs_walk(target, 0, path));

    count = system_feed(0, 0, reply, REPLYSIZE - 1, "mapimage -width %u -scale %u -palette \"%s\" -output %s initrd:data/wm/toffee/%s.tof", &size, &scale, palette, path, name);
    image->pixels = 0;
    image->width = getquotednumber(reply, count, 0);
    image->height = getquotednumber(reply, count, 1);
    id = (target) ? fs_walk(target, 0, path) : 0;

    if (id && image->width && image->height)
    {

        struct record record;

        if (fs_stat(target, id, &record) && record.size / 4 / image->width >= image->height)
            image->pixels = fs_mmap(target, id, 0);

    }

    if (!image->pixels)
        channel_notify(state.owner, MESSAGE_NOTIFY_ERROR, "Could not load image: initrd:data/wm/toffee/%s.tof\n", name);

}

static void loadcursor(unsigned int type, char *name, int hotx, int hoty)
{

    unsigned int shadow = cmap_get(CMAP_SHADOW);
    unsigned int body = cmap_get(CMAP_CURSORBODY);
    unsigned int dark = 0;
    unsigned int light = cmap_get(CMAP_CURSORLIGHT);
    char palette[PALETTESIZE];

    cstring_write_fmt(palette, PALETTESIZE, 0, "%H8u %H8u %H8u %H8u\\0", &shadow, &body, &dark, &light);
    loadimage(&state.cursors[type], "cursor", name, 0, state.cursorscale, palette);
    blit_setmouse(type, &state.cursors[type], hotx * (int)state.cursorscale / 100, hoty * (int)state.cursorscale / 100);

}

static unsigned int getcursorscale(void)
{

    if (state.cursorsize)
        return state.cursorsize;

    return util_min(CURSOR_REFSCALE * util_max((state.video[0].blit.region.size.h + SCREEN_REFHEIGHT / 2) / SCREEN_REFHEIGHT, 1), CURSOR_MAXSCALE);

}

static void loadcursors(void)
{

    state.cursorscale = getcursorscale();

    loadcursor(BLIT_MOUSE_ARROW, "arrow", 0, 0);
    loadcursor(BLIT_MOUSE_TEXT, "text", 3, 10);
    loadcursor(BLIT_MOUSE_HAND, "hand", 8, 0);

}

static void loadicon(unsigned int type, char *name, unsigned int size)
{

    loadimage(&state.icons[type], "icon", name, size, 100, "FFFFFFFF");
    blit_seticon(type, &state.icons[type]);

}

static void loadicons(unsigned int size)
{

    loadicon(BLIT_ICON_ARROWDOWN, "arrowdown", size);
    loadicon(BLIT_ICON_ARROWLEFT, "arrowleft", size);
    loadicon(BLIT_ICON_ARROWRIGHT, "arrowright", size);
    loadicon(BLIT_ICON_CRITICAL, "critical", size);
    loadicon(BLIT_ICON_DIRECTORY, "directory", size);
    loadicon(BLIT_ICON_ERROR, "error", size);
    loadicon(BLIT_ICON_FILE, "file", size);
    loadicon(BLIT_ICON_HAMBURGER, "hamburger", size);
    loadicon(BLIT_ICON_INFO, "info", size);
    loadicon(BLIT_ICON_MAXIMIZE, "maximize", size);
    loadicon(BLIT_ICON_POWER, "power", size);
    loadicon(BLIT_ICON_SETTINGS, "settings", size);
    loadicon(BLIT_ICON_WARNING, "warning", size);
    loadicon(BLIT_ICON_X, "x", size);

}

static void setkey(struct keymap *keymap, char *line, unsigned int length)
{

    unsigned int scancode = getnumber(line, length, 0, 16, KEYS_MAPSIZE);

    if (scancode < KEYS_MAPSIZE)
    {

        unsigned int i;

        for (i = 0; i < KEYLEVELS; i++)
        {

            struct keys_code *code = &keymap->map[scancode].code[i];

            code->length = utf8_write((char *)code->value, KEYCODESIZE, getnumber(line, length, i + 1, 16, 0));

        }

        keymap->count++;

    }

}

static void loadkeymap(struct keymap *keymap, char *path)
{

    static char data[KEYMAPSIZE];
    unsigned int count = 0;
    unsigned int linelength;
    char *line;

    buffer_clear(keymap->map, KEYS_MAPSIZE * sizeof (struct keys_map));
    cstring_write_fmt(keymap->path, REFERENCESIZE, 0, "%s\\0", path);

    keymap->count = 0;

    if (cstring_length(path))
        count = system_feed(0, 0, data, KEYMAPSIZE, "mq -query .keys -format \"{scancode} {levels}\" %s", path);

    for (line = data; line < data + count; line += linelength + 1)
    {

        linelength = buffer_findbyte(line, data + count - line, '\n');

        if (linelength)
            setkey(keymap, line, linelength);

    }

    keys_init(&keymap->keys, KEYS_LAYOUT_QWERTY_US, (keymap->count) ? keymap->map : (void *)0);

}

static unsigned int getkeymap(unsigned int index, char *path)
{

    unsigned int slot = 0;
    unsigned int i;

    for (i = 0; i < index; i++)
    {

        if (state.inputs.list[i].type == INPUT_KEYBOARD)
            slot++;

    }

    if (slot < KEYMAPS)
    {

        if (!cstring_match(state.keymaps[slot].path, path) || !state.keymaps[slot].keys.map)
            loadkeymap(&state.keymaps[slot], path);

    }

    else
    {

        return KEYMAPS;

    }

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

static unsigned int readarea(char *value, unsigned int fallback)
{

    if (!cstring_match(value, "left"))
    {

        if (!cstring_match(value, "right"))
        {

            if (!cstring_match(value, "middle"))
            {

                if (cstring_match(value, "off"))
                    return 0;

            }

            else
            {

                return BUTTON_MIDDLE;

            }

        }

        else
        {

            return BUTTON_RIGHT;

        }

    }

    else
    {

        return BUTTON_LEFT;

    }

    return fallback;

}

static unsigned int readspeed(char *value)
{

    return util_clamp(readnumber(value, 10, MOUSE_NORMAL), 1, MOUSE_FASTEST);

}

static unsigned int addinput(unsigned int type, char *name)
{

    unsigned int index;

    if (name[0] && cstring_length(name) < DEVICENAME)
    {

        index = findinputname(name);

        if (index != INPUTS)
        {

            struct input *input;

            if (index == state.inputs.count)
                state.inputs.count++;

            input = &state.inputs.list[index];

            buffer_clear(input, sizeof (struct input));
            cstring_write_fmt(input->name, DEVICENAME, 0, "%s\\0", name);

            input->type = type;
            input->enabled = 1;
            input->speed = MOUSE_NORMAL;
            input->scroll = SCROLL_NORMAL;
            input->keymap = KEYMAPS;
            input->doubletap = DOUBLETAP_DRAG;
            input->areas[0] = BUTTON_LEFT;
            input->areas[1] = BUTTON_MIDDLE;
            input->areas[2] = BUTTON_RIGHT;

        }

        else
        {

            return INPUTS;

        }

    }

    else
    {

        return INPUTS;

    }

    return index;

}

static void readinput(unsigned int type, char *list, unsigned int i)
{

    unsigned int index = addinput(type, getfield(list, i, "device"));

    if (index != INPUTS)
    {

        struct input *input;
        char *map;

        input = &state.inputs.list[index];
        input->enabled = !cstring_match(getfield(list, i, "enabled"), "off");
        input->scroll = util_clamp(readnumber(getfield(list, i, "scroll"), 10, SCROLL_NORMAL), 1, SCROLL_FASTEST);
        input->invert = cstring_match(getfield(list, i, "invert"), "on");

        switch (type)
        {

        case INPUT_KEYBOARD:
            map = getfield(list, i, "map");
            input->keymap = getkeymap(index, (map[0] && cstring_length(map) < REFERENCESIZE) ? map : KEYMAP_DEFAULT);

            break;

        case INPUT_MOUSE:
            input->speed = readspeed(getfield(list, i, "speed"));

            break;

        case INPUT_TOUCH:
            input->doubletap = cstring_match(getfield(list, i, "doubletap"), "right") ? DOUBLETAP_RIGHT : DOUBLETAP_DRAG;
            input->areas[0] = readarea(getfield(list, i, "bottomleft"), BUTTON_LEFT);
            input->areas[1] = readarea(getfield(list, i, "bottommiddle"), BUTTON_MIDDLE);
            input->areas[2] = readarea(getfield(list, i, "bottomright"), BUTTON_RIGHT);
            input->speed = readspeed(getfield(list, i, "speed"));

            break;

        }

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

static void readinputs(unsigned int type, char *list)
{

    unsigned int i;

    removeinputs(type);

    for (i = 0; i < INPUTS && getfield(list, i, "device")[0]; i++)
        readinput(type, list, i);

}

static void adddefaultinputs(unsigned int type, char *kind)
{

    unsigned int i;

    for (i = 0; i < INPUTS; i++)
    {

        char name[DEVICENAME];
        unsigned int index;

        cstring_write_fmt(name, DEVICENAME, 0, "%s/%u\\0", kind, &i);

        if (!channel_lookup(name))
            break;

        if (findinputname(name) < state.inputs.count)
            continue;

        index = addinput(type, name);

        if (index < INPUTS && type == INPUT_KEYBOARD)
            state.inputs.list[index].keymap = getkeymap(index, KEYMAP_DEFAULT);

    }

}

static void linkunits(unsigned int event)
{

    unsigned int keyboard = channel_lookup("keyboard");
    unsigned int mouse = channel_lookup("mouse");
    unsigned int touch = channel_lookup("touch");
    unsigned int video = channel_lookup("video");
    unsigned int kernel = channel_lookup("kernel");

    if (keyboard)
        channel_send(keyboard, event, 0, 0);

    if (mouse)
        channel_send(mouse, event, 0, 0);

    if (touch)
        channel_send(touch, event, 0, 0);

    if (video)
        channel_send(video, event, 0, 0);

    if (kernel)
        channel_send(kernel, event, 0, 0);

    state.videounit = (event == MESSAGE_TYPE_LINK) ? video : 0;

}

static void adddefaults(void)
{

    adddefaultinputs(INPUT_KEYBOARD, "keyboard");
    adddefaultinputs(INPUT_MOUSE, "mouse");
    adddefaultinputs(INPUT_TOUCH, "touch");

}

static void setreference(char *out, char *value)
{

    if (cstring_length(value) < REFERENCESIZE)
        cstring_write_fmt(out, REFERENCESIZE, 0, "%s\\0", value);

}

static void setwm(void)
{

    char *background = config_getstring("background");
    unsigned int scale = readnumber(config_getstring("cursor"), 10, 0);
    unsigned int i;

    state.layout = (cstring_match(config_getstring("layout"), "tiling")) ? LAYOUT_TILING : LAYOUT_DEFAULT;
    state.opaque = cstring_match(config_getstring("transparency"), "off");
    state.cursorsize = (scale >= 50 && scale <= CURSOR_MAXSCALE) ? scale : 0;

    for (i = 0; i < VIDEOS; i++)
        state.video[i].blit.opaque = state.opaque;

    if (!cstring_match(state.background, background))
    {

        setreference(state.background, background);
        loadbackground(state.background, cstring_length(state.background));

    }

    setreference(state.theme, config_getstring("theme"));

}

static struct message_videoconf readmode(char *value)
{

    unsigned int length = cstring_length(value);
    unsigned int x1 = buffer_findbyte(value, length, 'x');
    unsigned int x2 = (x1 < length) ? x1 + 1 + buffer_findbyte(value + x1 + 1, length - x1 - 1, 'x') : length;
    struct message_videoconf mode;

    mode.width = 0;
    mode.height = 0;
    mode.bpp = 4;

    if (x2 < length)
    {

        unsigned int width = cstring_read_value(value, x1, 10);
        unsigned int height = cstring_read_value(value + x1 + 1, x2 - x1 - 1, 10);
        unsigned int bpp = cstring_read_value(value + x2 + 1, length - x2 - 1, 10) / 8;

        if (width && height && bpp)
        {

            mode.width = width;
            mode.height = height;
            mode.bpp = bpp;

        }

    }

    return mode;

}

static void readvideos(void)
{

    state.nvideoconfigs = 0;

    while (state.nvideoconfigs < VIDEOS)
    {

        char *device = getfield("video.devices", state.nvideoconfigs, "device");
        struct videoconfig *config = &state.videoconfig[state.nvideoconfigs];
        struct message_videoconf mode;

        if (!device[0] || cstring_length(device) >= DEVICENAME)
            break;

        mode = readmode(getfield("video.devices", state.nvideoconfigs, "mode"));
        config->videoconf.width = mode.width;
        config->videoconf.height = mode.height;
        config->videoconf.bpp = mode.bpp;
        config->enabled = !cstring_match(getfield("video.devices", state.nvideoconfigs, "enabled"), "off");

        cstring_write_fmt(config->device, DEVICENAME, 0, "%s\\0", device);

        state.nvideoconfigs++;

    }

}

static void readbindings(void)
{

    unsigned int i;

    bind_reset();

    for (i = 0; getfield(BINDINGS_LIST, i, "key")[0]; i++)
        bind_add(getfield(BINDINGS_LIST, i, "key"), getfield(BINDINGS_LIST, i, "mod"), getfield(BINDINGS_LIST, i, "action"), getfield(BINDINGS_LIST, i, "command"));

}

static void loadtheme(char *path)
{

    static char data[THEMESIZE];
    static struct mq_node nodes[THEMENODES];
    struct mq_document document;
    unsigned int colors;
    unsigned int color;
    unsigned int i;

    document.data = data;
    document.count = fs_read_path(path, data, THEMESIZE);
    document.nodes = nodes;
    document.maxnodes = THEMENODES;

    if (document.count < THEMESIZE && mq_parse(&document))
    {

        colors = mq_find(&document, "colors");

        for (i = 0; (color = mq_getchild(&document, colors, i)) != MQ_NONE; i++)
        {

            unsigned int name = mq_findchild(&document, color, mq_maketext("name"));
            unsigned int value = mq_findchild(&document, color, mq_maketext("value"));

            if (mq_istyped(&document, name, MQ_NODE_SCALAR) && mq_istyped(&document, value, MQ_NODE_SCALAR))
            {

                struct mq_text n = mq_gettext(&document, name);
                struct mq_text v = mq_gettext(&document, value);

                if (n.length && n.length < COLORNAMESIZE && v.length)
                {

                    char text[COLORNAMESIZE];

                    cstring_write_fmt(text, COLORNAMESIZE, 0, "%w\\0", n.start, &n.length);
                    cmap_set(text, cstring_read_value(v.start, v.length, 16));

                }

            }

        }

    }

}

static void readconfig(void)
{

    setwm();
    readvideos();
    readinputs(INPUT_KEYBOARD, "keyboard.devices");
    readinputs(INPUT_MOUSE, "mouse.devices");
    readinputs(INPUT_TOUCH, "touch.devices");
    readbindings();
    adddefaults();
    loadtheme(state.theme);

}

static void loadconfig(unsigned int config)
{

    if (config)
    {

        struct message *message;

        channel_send(config, MESSAGE_TYPE_LINK, cstring_length(CONFIG_LINKS), CONFIG_LINKS);
        channel_send(config, MESSAGE_TYPE_QUERYREQUEST, 0, 0);

        while ((message = channel_poll(config, 0)) && message->type == MESSAGE_TYPE_CONFIG)
            config_store(message->data, message->length);

    }

    readconfig();

    state.reconfigure = 0;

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

static void synclinks(struct linked *current, struct linked *wanted)
{

    unsigned int i;

    for (i = 0; i < current->count; i++)
    {

        if (!islinked(wanted, current->targets[i]))
            channel_send(current->targets[i], MESSAGE_TYPE_UNLINK, 0, 0);

    }

    for (i = 0; i < wanted->count; i++)
    {

        if (!islinked(current, wanted->targets[i]))
            channel_send(wanted->targets[i], MESSAGE_TYPE_LINK, 0, 0);

    }

    buffer_copy(current->targets, wanted->targets, wanted->count * sizeof (unsigned int));

    current->count = wanted->count;

}

static void skipmouse(struct input *input)
{

    unsigned int i;

    input->seen.point.x = input->mouse->point.x;
    input->seen.point.y = input->mouse->point.y;
    input->seen.z = input->mouse->z;
    input->seen.point.positionx = input->mouse->point.positionx;
    input->seen.point.positiony = input->mouse->point.positiony;

    for (i = 0; i < MOUSE_BUTTONS; i++)
        input->seen.buttons[i].count = input->mouse->buttons[i].count;

}

static void skiptouch(struct input *input)
{

    unsigned int i;

    input->touched.button = input->touch->button;

    for (i = 0; i < TOUCH_FINGERS; i++)
        input->touched.fingers[i].count = input->touch->fingers[i].count;

}

static void applyinputs(void)
{

    struct linked linked;
    unsigned int i;

    linked.count = 0;

    for (i = 0; i < state.inputs.count; i++)
    {

        struct input *input = &state.inputs.list[i];

        unsigned int target = (input->enabled) ? channel_lookup(input->name) : 0;

        if (input->target != target)
        {

            input->target = target;
            input->mouse = (target && input->type == INPUT_MOUSE) ? page_state(target) : 0;
            input->touch = (target && input->type == INPUT_TOUCH) ? page_state(target) : 0;

            if (input->mouse)
                skipmouse(input);

            if (input->touch)
                skiptouch(input);

        }

        if (input->target && !islinked(&linked, input->target))
            linked.targets[linked.count++] = input->target;

    }

    synclinks(&state.linked, &linked);

}

static void linkvideos(unsigned int on)
{

    struct linked linked;
    unsigned int i;

    linked.count = 0;

    for (i = 0; on && i < VIDEOS; i++)
    {

        if (state.video[i].channel && !islinked(&linked, state.video[i].channel))
            linked.targets[linked.count++] = state.video[i].channel;

    }

    synclinks(&state.videolinks, &linked);

}

static struct widget *getinteractivewidgetat(int x, int y)
{

    struct list_item *current = 0;

    while ((current = pool_prev(current)))
    {

        struct widget *child = current->data;

        if (widget_isinteractive(child) && widget_intersects(child, x, y))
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

static struct widget *gethoverwidget(struct widget *widget)
{

    struct widget *item = (widget) ? getitem(widget) : 0;

    return (item) ? item : widget;

}

static struct widget *gethoverwidgetat(int x, int y)
{

    return gethoverwidget(getinteractivewidgetat(x, y));

}

static unsigned int getmousetypeof(struct widget *widget, int x, int y)
{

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
            return BLIT_MOUSE_HAND;

        case WIDGET_TYPE_BOX:
            if (widget->attributes.mode == ATTR_MODE_EDIT)
                return BLIT_MOUSE_TEXT;

            break;

        case WIDGET_TYPE_WINDOW:
            for (button = RENDER_WINDOWBUTTON_MAXIMIZE; button <= RENDER_WINDOWBUTTON_CLOSE; button++)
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

        if (state.video[i].blit.framebuffer && util_region_intersects(region, x, y))
            return i;

    }

    return VIDEOS;

}

static unsigned int getvideoof(struct widget *widget)
{

    unsigned int video = findvideoat(widget->position.x + (int)widget->size.w / 2, widget->position.y + (int)widget->size.h / 2);

    return (video == VIDEOS) ? 0 : video;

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

static void damagescreen(void)
{

    struct util_region area = getarea();

    render_damage(0, 0, area.size.w, area.size.h);

}

static void damageclamped(struct util_region *area, struct util_position *position, struct util_size *size)
{

    render_damage(util_clamp(position->x, 0, area->size.w), util_clamp(position->y, 0, area->size.h), util_clamp(position->x + size->w, 0, area->size.w), util_clamp(position->y + size->h, 0, area->size.h));

}

static void damage(struct widget *widget)
{

    struct util_region area = getarea();

    damageclamped(&area, &widget->position, &widget->size);
    damageclamped(&area, &widget->placement.position, &widget->placement.size);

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

static void opensettings(struct widget *window)
{

    unsigned int settings = config_spawn(config_getstring("settings"));

    if (settings)
    {

        channel_send_fmt(settings, MESSAGE_TYPE_CONFIG, "{ instance \"%u\" }", &window->source);
        channel_sendpath(settings, strpool_getstring(window->settings));
        channel_send(settings, MESSAGE_TYPE_MAIN, 0, 0);
        channel_send(settings, MESSAGE_TYPE_TERM, 0, 0);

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

static void sendwmevent(unsigned int source, char *action, char *id, struct dataentry *record, char *pairs, char *text)
{

    struct {struct message_wmevent wmevent; char data[MESSAGE_TEXTSIZE];} message;
    unsigned int count = 0;

    if (source)
    {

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

        if (count < MESSAGE_TEXTSIZE)
        {

            message.wmevent.length = count + 1;

            channel_send(source, MESSAGE_TYPE_WMEVENT, sizeof (message), &message);

        }

        else
        {

            channel_notify(0, MESSAGE_NOTIFY_ERROR, "Control message too long\n");

        }

    }

    else
    {

        char *run = (record) ? record_getfield(record, "run", 3) : "";

        if (cstring_match(action, "run") && cstring_length(run))
            launch(run);

    }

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

    if (record_isselected(record) != selected)
    {

        record_select(record, selected);

        if (copy)
        {

            copy->selected = selected;

            damage(copy);

        }

        if (item && item->attributes.onselect)
            sendwmevent(each->source, strpool_getstring(item->attributes.onselect), strpool_getstring(item->attributes.id), record, (selected) ? " value \"1\"" : " value \"0\"", "");

    }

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

    if (target)
    {

        struct dataentry *anchor = 0;
        struct dataentry *record = 0;

        while (range && (record = record_next(record, each->source, widget_getdata(each))) && !anchor)
            anchor = (record_isanchor(record)) ? record : 0;

        if (toggle)
        {

            selectrecord(each, target, !record_isselected(target));

        }

        else
        {

            unsigned int inside = 0;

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
    struct widget *each = getlist(item);

    if (!each)
    {

        struct list_item *current = 0;

        while (parent && (current = pool_nextin(current, parent)))
        {

            struct widget *child = current->data;

            child->anchor = 0;

        }

        item->anchor = 1;

    }

    else
    {

        struct dataentry *record = getrecord(item);

        if (record)
            anchorrecord(each, record);

    }

}

static unsigned int selectinlist(struct widget *item, unsigned int range, unsigned int toggle)
{

    if (getlist(item))
    {

        selectrecords(item, range, toggle);
        notifyselection(getparent(item));

    }

    else
    {

        return 0;

    }

    return 1;

}

static void selectitem(struct widget *item)
{

    struct widget *parent = getparent(item);

    if (!selectinlist(item, 0, 0))
    {

        struct list_item *current = 0;

        while (parent && (current = pool_nextin(current, parent)))
        {

            struct widget *child = current->data;

            if (child->type == WIDGET_TYPE_ITEM)
                setselected(child, child == item);

        }

        setanchor(item);
        notifyselection(parent);

    }

}

static void toggleitem(struct widget *item)
{

    if (!selectinlist(item, 0, 1))
    {

        setselected(item, !item->selected);
        setanchor(item);
        notifyselection(getparent(item));

    }

}

static void selectrange(struct widget *item)
{

    struct widget *parent = getparent(item);

    if (!selectinlist(item, 1, 0))
    {

        struct list_item *current = 0;

        while (parent && (current = pool_nextin(current, parent)))
        {

            struct widget *child = current->data;

            if (child->anchor)
                break;

        }

        if (current)
        {

            unsigned int inside = 0;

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

        else
        {

            selectitem(item);

        }

    }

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

    if (cursor.size.h)
    {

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

    switch (id)
    {

    case KEYS_KEY_CURSORLEFT:
    case KEYS_KEY_CURSORRIGHT:
    case KEYS_KEY_CURSORUP:
    case KEYS_KEY_CURSORDOWN:
    case KEYS_KEY_HOME:
    case KEYS_KEY_END:
        return 1;

    }

    return 0;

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
            bumpchildren(state.focusedwidget);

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

    if (widget != state.hoverwidget)
    {

        if (state.hoverwidget)
            damageall(state.hoverwidget);

        state.hoverwidget = widget;

        if (state.hoverwidget)
            damageall(state.hoverwidget);

        render_setstate(state.hoverwidget, state.focusedwidget, state.focusedwindow);

    }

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

        if (widget->type == WIDGET_TYPE_WINDOW && !widget->destroyed && d > 0)
        {

            if ((!nearest || d < distance) && (video == ANYVIDEO || getvideoof(widget) == video))
            {

                nearest = widget;
                distance = d;

            }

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

    if (video != state.active)
    {

        struct util_region region;

        state.active = video;
        region = getactiveregion();
        state.mouseposition.x = region.position.x + region.size.w / 2;
        state.mouseposition.y = region.position.y + region.size.h / 2;

        setfocuswindow(getadjacentwindow(state.windows + 1, -1, video));
        setfocus(0);

    }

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

static struct util_region getdesktop(unsigned int video)
{

    struct util_region region = state.video[video].blit.region;
    struct widget *menu = (video) ? 0 : pool_getwidgetbyid(0, "menu");
    int top = (menu) ? menu->placement.position.y + (int)menu->placement.size.h : region.position.y;

    return util_region(region.position.x, top, region.size.w, util_max(region.position.y + (int)region.size.h - top, 0));

}

static void tilevideo(unsigned int video)
{

    struct widget *first = getadjacentwindow(state.windows + 1, -1, video);

    if (first)
    {

        struct util_region desktop = getdesktop(video);
        unsigned int w = desktop.size.w / 2;
        unsigned int h = desktop.size.h;
        struct widget *widget;
        unsigned int count = 0;
        unsigned int i = 0;

        for (widget = getadjacentwindow(first->serial, -1, video); widget; widget = getadjacentwindow(widget->serial, -1, video))
            count++;

        placewindow(first, desktop.position.x, desktop.position.y, w, h);

        for (widget = getadjacentwindow(first->serial, -1, video); widget; widget = getadjacentwindow(widget->serial, -1, video), i++)
            placewindow(widget, desktop.position.x + w, desktop.position.y + h * i / count, desktop.size.w - w, h * (i + 1) / count - h * i / count);

    }

}

static void maximizewindow(struct widget *window)
{

    struct util_region desktop = getdesktop(getvideoof(window));
    unsigned int filled = window->position.x == desktop.position.x && window->position.y == desktop.position.y && window->size.w == desktop.size.w && window->size.h == desktop.size.h;

    if (window->restore.size.w && filled)
    {

        placewindow(window, window->restore.position.x, window->restore.position.y, window->restore.size.w, window->restore.size.h);

    }

    else
    {

        window->restore.position.x = window->position.x;
        window->restore.position.y = window->position.y;
        window->restore.size.w = window->size.w;
        window->restore.size.h = window->size.h;

        placewindow(window, desktop.position.x, desktop.position.y, desktop.size.w, desktop.size.h);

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

static unsigned int edittextbox(struct widget *widget, unsigned int id)
{

    struct widget *text = pool_gettextat(widget, widget->cursor);
    unsigned int printable = !(state.keys.mod & KEYS_MOD_CTRL) && state.keys.code.length && state.keys.code.value[0] >= 0x20 && state.keys.code.value[0] != 0x7F;
    char *data = (char *)state.keys.code.value;
    unsigned int count = (printable) ? state.keys.code.length : 0;
    unsigned int previous = util_min(widget->cursor, pool_gettextlength(widget));
    unsigned int cursor = previous;

    if (text)
    {

        unsigned int changed = 0;
        unsigned int moved = 0;
        unsigned int removed = 0;
        unsigned int start;
        unsigned int end;

        if (id == KEYS_KEY_ENTER)
        {

            if (widget->attributes.onenter)
            {

                copytexts(widget);
                sendevent(widget, widget->attributes.onenter, "", textbuffer);

                return 1;

            }

            if (!widget_isscrollable(widget))
                return 0;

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
            if (!count)
                return 0;

            if (inserttext(widget, cursor, data, count) == count)
            {

                cursor += count;
                changed = 1;

            }

            break;

        }

        if (moved && (state.keys.mod & KEYS_MOD_SHIFT))
            setmark(widget, (getmarkstart(widget) < getmarkend(widget)) ? widget->markstart : previous, cursor);
        else if (moved || changed)
            setmark(widget, 0, 0);

        widget->cursor = cursor;
        widget->followcursor = 1;

        if (changed)
            notifychange(widget);

        damageall(widget);

    }

    else
    {

        return 0;

    }

    return 1;

}

static unsigned int createclipboard(unsigned int target, char *path)
{

    char *name = path + fs_dirlength(path);
    unsigned int parent = (target) ? fs_walkparent(target, path) : 0;

    if (parent)
    {

        unsigned int id = fs_walk(target, 0, path);

        if (!id || fs_remove(target, parent, id))
            return fs_create(target, parent, RECORD_TYPE_NORMAL, name, cstring_length(name));

    }

    return 0;

}

static unsigned int copymarked(struct widget *widget)
{

    unsigned int start = getmarkstart(widget);
    unsigned int end = getmarkend(widget);

    if (start < end)
    {

        unsigned int target;
        unsigned int id;

        target = fs_auth(config_getstring("clipboard"));
        id = createclipboard(target, config_getstring("clipboard"));

        if (id)
        {

            struct list_item *current = 0;
            unsigned int base = 0;
            unsigned int count = 0;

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
                        count += fs_write(target, id, label + offset, stop - offset, count);

                    base += length;

                }

            }

            return count == end - start;

        }

    }

    return 0;

}

static unsigned int copytextrange(struct widget *widget, unsigned int start, unsigned int end, char *buffer)
{

    struct list_item *current = 0;
    unsigned int base = 0;
    unsigned int count = 0;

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
            {

                buffer_copy(buffer + count, label + offset, stop - offset);

                count += stop - offset;

            }

            base += length;

        }

    }

    return count;

}

static unsigned int isplumbchar(unsigned char c)
{

    return c > ' ' && c != '"' && c != '\'' && c != '`';

}

static void runplumb(struct widget *widget, char *data, unsigned int count)
{

    if (count && count <= PLUMBSIZE && buffer_findbyte(data, count, '"') == count && buffer_findbyte(data, count, '\n') == count)
    {

        unsigned int plumb = config_spawn("initrd:bin/plumb");

        if (plumb)
        {

            channel_send_fmt(plumb, MESSAGE_TYPE_CONFIG, "{ data \"%w\" pwd-from \"%u\" }", data, &count, &widget->source);
            channel_send(plumb, MESSAGE_TYPE_MAIN, 0, 0);
            channel_send(plumb, MESSAGE_TYPE_TERM, 0, 0);

        }

    }

}

static void plumbword(struct widget *widget, char *data, unsigned int length, unsigned int clicked)
{

    unsigned int start = clicked;
    unsigned int end = clicked;

    if (clicked < length && isplumbchar(data[clicked]))
    {

        while (start > 0 && isplumbchar(data[start - 1]))
            start--;

        while (end < length && isplumbchar(data[end]))
            end++;

        runplumb(widget, data + start, end - start);

    }

}

static void plumbbox(struct widget *box, int x, int y)
{

    unsigned int index = getmarkindex(box, x, y);
    unsigned int start = getmarkstart(box);
    unsigned int end = getmarkend(box);
    char data[PLUMBSIZE];

    if (start <= index && index < end && end - start <= PLUMBSIZE)
    {

        runplumb(box, data, copytextrange(box, start, end, data));

    }

    else
    {

        unsigned int first = (index > PLUMBSIZE / 2) ? index - PLUMBSIZE / 2 : 0;

        plumbword(box, data, copytextrange(box, first, first + PLUMBSIZE, data), index - first);

    }

}

static struct widget *getwindowof(struct widget *widget)
{

    while (widget && widget->type != WIDGET_TYPE_WINDOW)
        widget = getparent(widget);

    return widget;

}

static struct widget *getshowntextat(int x, int y)
{

    struct list_item *current = 0;

    while ((current = pool_prev(current)))
    {

        struct widget *child = current->data;

        if (child->type == WIDGET_TYPE_TEXT && widget_intersects(child, x, y) && !widget_ishidden(child))
            return child;

    }

    return 0;

}

static void plumbat(int x, int y)
{

    struct widget *window = getwidgetoftypeat(WIDGET_TYPE_WINDOW, x, y);
    struct widget *text = getshowntextat(x, y);
    struct widget *parent = (text) ? getparent(text) : 0;

    if (window && text && getwindowof(text) == window)
    {

        if (parent && parent->type == WIDGET_TYPE_BOX)
            plumbbox(parent, x, y);
        else
            plumbword(text, strpool_getstring(text->attributes.label), gettextlength(text), gettextoffsetat(text, x, y));

    }

}

static void pastetext(struct widget *widget)
{

    char *path = config_getstring("clipboard");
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

static unsigned int getpointerindex(struct widget *widget)
{

    struct widget *first = pool_gettextat(widget, 0);
    struct widget *last = pool_gettextat(widget, pool_gettextlength(widget));
    int y = state.mouseposition.y;

    if (first && last)
        y = util_clamp(y, first->placement.position.y, last->placement.position.y + util_max((int)last->placement.size.h - 1, 0));

    return getmarkindex(widget, state.mouseposition.x, y);

}

static void movecursor(struct widget *widget)
{

    if (pool_gettextat(widget, 0))
    {

        widget->cursor = getpointerindex(widget);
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

        if (cstring_write_fmt(pairs, EVENTPAIRS_SIZE, 0, " value \"%s\"\\0", (text) ? strpool_getstring(text->attributes.label) : "") < EVENTPAIRS_SIZE)
            sendevent(select, select->attributes.onselect, pairs, "");
        else
            channel_notify(0, MESSAGE_NOTIFY_ERROR, "Control message too long\n");

    }

}

static void closewindow(struct widget *window)
{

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

    case WIDGET_TYPE_BOX:
        if (state.mousebuttonleft && widget->attributes.mode == ATTR_MODE_EDIT)
            movecursor(widget);

        break;

    case WIDGET_TYPE_CYCLE:
        return;

    case WIDGET_TYPE_WINDOW:
        if (state.mousebuttonleft)
        {

            struct util_region rmaximize = render_getwindowbutton(widget, RENDER_WINDOWBUTTON_MAXIMIZE);
            struct util_region rmenu = render_getwindowbutton(widget, RENDER_WINDOWBUTTON_MENU);
            struct util_region rclose = render_getwindowbutton(widget, RENDER_WINDOWBUTTON_CLOSE);

            if (util_region_intersects(&rclose, state.mouseposition.x, state.mouseposition.y))
                closewindow(widget);
            else if (widget->settings && util_region_intersects(&rmenu, state.mouseposition.x, state.mouseposition.y))
                opensettings(widget);
            else if (util_region_intersects(&rmaximize, state.mouseposition.x, state.mouseposition.y))
                maximizewindow(widget);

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
        unsigned int scrolled = widget->scroll.x != widget->drawnscroll.x || widget->scroll.y != widget->drawnscroll.y || widget->scrollmax != widget->drawnscrollmax;

        cursor = util_region_intersection(&cursor, &visible);

        if (widget->changed || scrolled || isdifferent(&visible, &widget->drawn))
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

    if (!state.mousebuttonleft && !state.mousebuttonright)
    {

        struct list_item *current = 0;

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

}

static void reportsizes(void)
{

    if (!state.mousebuttonleft && !state.mousebuttonright)
    {

        struct list_item *current = 0;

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

    if (widget != target && *index)
    {

        struct list_item *current = 0;

        (*index)--;

        while ((current = pool_nextin(current, widget)))
        {

            struct widget *found = walkcopy(current->data, target, index);

            if (found)
                return found;

        }

    }

    else
    {

        return widget;

    }

    return 0;

}

static unsigned int countto(struct widget *widget, struct widget *target, unsigned int *index)
{

    if (widget != target)
    {

        struct list_item *current = 0;

        (*index)++;

        while ((current = pool_nextin(current, widget)))
        {

            if (countto(current->data, target, index))
                return 1;

        }

    }

    else
    {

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
            render_setmouse(state.mouseposition.x, state.mouseposition.y, getmousetypeof(getinteractivewidgetat(state.mouseposition.x, state.mouseposition.y), state.mouseposition.x, state.mouseposition.y));

        }

        state.drawpending = 1;

    }

}

static void draw(void)
{

    if (state.drawpending && state.state == STATE_NORMAL && state.video[0].blit.framebuffer)
        update();

    state.drawpending = 0;

}

static void scrollpage(int direction)
{

    struct widget *scrollablewidget = getscrollablewidgetat(state.mouseposition.x, state.mouseposition.y);

    if (scrollablewidget)
        scrollwidget(scrollablewidget, direction * util_max((int)widget_getview(scrollablewidget).size.h, SCROLL_PAGEMIN));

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
    struct widget *select = getselect(widget);

    if (widget->attributes.mode != ATTR_MODE_DISABLED)
    {

        if (!select || select == widget)
        {

            if (!parent || parent->type != WIDGET_TYPE_ITEM)
            {

                switch (widget->type)
                {

                case WIDGET_TYPE_BUTTON:
                case WIDGET_TYPE_CYCLE:
                case WIDGET_TYPE_SELECT:
                    return 1;

                case WIDGET_TYPE_ITEM:
                    return parent && widget == getgroupitem(parent);

                case WIDGET_TYPE_BOX:
                    return widget->attributes.mode == ATTR_MODE_EDIT;

                }

            }

        }

    }

    return 0;

}

static unsigned int stepwrap(unsigned int current, unsigned int count, unsigned int forward)
{

    if (current == count)
        return (forward) ? 0 : count - 1;

    return (current + ((forward) ? 1 : count - 1)) % count;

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

    if (state.focusedwindow)
    {

        count = collectfocusable(state.focusedwindow, list, 0);

        if (count)
        {

            for (current = 0; current < count; current++)
            {

                if (list[current] == state.focusedwidget || (item && list[current]->type == WIDGET_TYPE_ITEM && getparent(list[current]) == getparent(item)))
                    break;

            }

            i = stepwrap(current, count, forward);

            setfocus(list[i]);
            showwidget(list[i]);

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

    if (count)
    {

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

}

static void chooseitem(struct widget *select)
{

    struct widget *item = (state.hoverwidget) ? getitem(state.hoverwidget) : 0;

    if (item && getselect(item) == select)
    {

        setfocus(item);
        sendselect(item);

        if (item->attributes.onclick)
            sendevent(item, item->attributes.onclick, "", "");

    }

}

static void stepcycle(struct widget *cycle, unsigned int forward)
{

    char *set = widget_getdata(cycle);
    char *label = strpool_getstring(cycle->attributes.label);
    unsigned int count = record_count(cycle->source, set);

    if (count)
    {

        struct dataentry *record = 0;
        unsigned int current = 0;

        while ((record = record_next(record, cycle->source, set)) && !cstring_match(record_getfield(record, "label", 5), label))
            current++;

        record = record_at(cycle->source, set, stepwrap(current, count, forward));

        if (record)
        {

            if (cycle->attributes.onclick)
                sendwmevent(cycle->source, strpool_getstring(cycle->attributes.onclick), strpool_getstring(cycle->attributes.id), record, "", "");

            cstring_write_fmt(textbuffer, TEXTBOX_SIZE, 0, "%s\\0", record_getfield(record, "label", 5));

            cycle->attributes.label = strpool_updatestring(cycle->attributes.label, textbuffer);

            damage(cycle);

        }

    }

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

        unsigned int total = pool_gettextlength(widget);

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

    if (state.focusedwindow)
    {

        channel_send(state.focusedwindow->source, type, 0, 0);

    }

    else
    {

        return 0;

    }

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

static void sendkeypress(unsigned int scancode)
{

    if (state.focusedwindow)
    {

        struct message_wmkeypress wmkeypress;

        wmkeypress.id = state.keys.id;
        wmkeypress.scancode = scancode;
        wmkeypress.unicode = 0;
        wmkeypress.length = state.keys.code.length;

        buffer_copy(&wmkeypress.unicode, state.keys.code.value, wmkeypress.length);
        wmkeypress.keymod = state.keys.mod;

        channel_send(state.focusedwindow->source, MESSAGE_TYPE_WMKEYPRESS, sizeof (struct message_wmkeypress), &wmkeypress);

        state.pressedsources[scancode & (KEYS_MAPSIZE - 1)] = state.focusedwindow->source;

    }

}

static void onkeypress(struct message *message)
{

    struct message_keypress *keypress = message_validate(message);

    if (keypress)
    {

        unsigned int id = keys_getcode(usekeymap(message->source), keypress->scancode, keypress->locks);
        struct widget *selecteditem = (state.focusedwidget) ? getselecteditem(state.focusedwidget) : 0;
        struct bind_binding *binding = bind_find(id, state.keys.mod);

        if (id && (!binding || !dobinding(binding)))
        {

            struct widget *focused = state.focusedwidget;

            if (focused && focused->type == WIDGET_TYPE_CYCLE && (id == KEYS_KEY_CURSORLEFT || id == KEYS_KEY_CURSORRIGHT))
                stepcycle(focused, id == KEYS_KEY_CURSORRIGHT);
            else if (focused && focused->type == WIDGET_TYPE_SELECT && (id == KEYS_KEY_CURSORUP || id == KEYS_KEY_CURSORDOWN))
                stepitem(focused, id == KEYS_KEY_CURSORDOWN);
            else if (focused && focused->type == WIDGET_TYPE_SELECT && id == KEYS_KEY_ENTER)
                chooseitem(focused);
            else if (selecteditem && id == KEYS_KEY_ENTER && selecteditem->attributes.onenter)
                sendevent(selecteditem, selecteditem->attributes.onenter, "", "");
            else if (selecteditem && id == KEYS_KEY_CURSORUP)
                moveselection(selecteditem, 0);
            else if (selecteditem && id == KEYS_KEY_CURSORDOWN)
                moveselection(selecteditem, 1);
            else if (focused && widget_iseditable(focused))
            {

                if (!edittextbox(focused, id))
                    sendkeypress(keypress->scancode);

            }

            else if (focused && focused->type == WIDGET_TYPE_BOX && (state.keys.mod & KEYS_MOD_SHIFT) && ismarkkey(id))
                extendmark(focused, id);
            else
                sendkeypress(keypress->scancode);

        }

        redraw(1);

    }

}

static void onkeyrelease(struct message *message)
{

    struct message_keyrelease *keyrelease = message_validate(message);

    if (keyrelease)
    {

        unsigned int id = keys_getcode(usekeymap(message->source), keyrelease->scancode, keyrelease->locks);
        unsigned int offset = keyrelease->scancode & (KEYS_MAPSIZE - 1);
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

static void onmain(struct message *message)
{

    unsigned int config = channel_lookup(config_getstring("config-service"));

    state.owner = message->source;
    state.config = config;

    loadconfig(config);
    loadcursors();

    selectvideos();

    state.video[0].channel = channel_lookup(state.video[0].device);

    if (channel_announce(config_getstring("service")))
    {

        applyinputs();
        linkunits(MESSAGE_TYPE_LINK);
        configurevideo(0);
        setupvideos();
        linkvideos(1);

        draw();

        if (cstring_length(config_getstring("startup")))
            system_run(0, "sh %s &", config_getstring("startup"));

        while (channel_wait(MESSAGE_FLAG_BLOCK))
        {

            if (state.reconfigure)
                reconfigure();

            if (state.rescan)
                rescan();

            if (state.videochanged)
                refreshvideos();

            draw();

        }

        linkvideos(0);
        linkunits(MESSAGE_TYPE_UNLINK);

        state.inputs.count = 0;

        applyinputs();

        if (config)
            channel_send(config, MESSAGE_TYPE_UNLINK, 0, 0);

    }

    else
    {

        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Could not announce service: %s\n", config_getstring("service"));

        if (config)
            channel_send(config, MESSAGE_TYPE_UNLINK, 0, 0);

    }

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

        int size = util_max(util_abs(relx), util_abs(rely));

        return MOUSE_NORMAL + (int)(speed - MOUSE_NORMAL) * util_min(size - 1, MOUSE_RAMP) / MOUSE_RAMP;

    }

    return speed;

}

static void releasebutton(unsigned int button)
{

    switch (button)
    {

    case BUTTON_LEFT:
        state.mousebuttonleft = 0;
        state.draggedthumb = 0;

        break;

    case BUTTON_RIGHT:
        if (state.mousebuttonright && !state.mouserightmoved)
            plumbat(state.mouseposition.x, state.mouseposition.y);

        state.mousebuttonright = 0;

        break;

    }

}

static void movemouse(int x, int y)
{

    unsigned int video = findvideoat(x, y);
    struct widget *widget;
    struct widget *window;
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

    state.mousemovement.x = x - state.mouseposition.x;
    state.mousemovement.y = y - state.mouseposition.y;
    state.mouseposition.x = x;
    state.mouseposition.y = y;

    if (state.mousebuttonright && (state.mousemovement.x || state.mousemovement.y))
        state.mouserightmoved = 1;

    widget = getinteractivewidgetat(state.mouseposition.x, state.mouseposition.y);

    sethover(gethoverwidget(widget));
    render_setmouse(state.mouseposition.x, state.mouseposition.y, getmousetypeof(widget, state.mouseposition.x, state.mouseposition.y));

    window = (state.layout == LAYOUT_DEFAULT) ? state.focusedwindow : 0;

    if (state.mousebuttonleft)
    {

        if (state.draggedthumb)
            dragthumb(state.draggedthumb);
        else if (state.focusedwidget)
        {

            if (state.focusedwidget->type == WIDGET_TYPE_BOX)
                setmark(state.focusedwidget, state.focusedwidget->markstart, getpointerindex(state.focusedwidget));

            if (widget_iseditable(state.focusedwidget))
                movecursor(state.focusedwidget);
            else if (widget_isscrollable(state.focusedwidget))
            {

                struct util_region point = util_region(state.mouseposition.x, state.mouseposition.y, 0, 0);

                scrollto(state.focusedwidget, &point);

            }

        }

        else if (window && widget_isdragable(window))
        {

            translatewindow(window, state.mousemovement.x, state.mousemovement.y);

        }

    }

    if (state.mousebuttonright && window && widget_isresizable(window))
    {

        struct util_region region = getactiveregion();
        struct util_size minimum = render_getwindowminsize(window, &region.size);

        scalewidget(window, util_max((int)(window->placement.size.w) + state.mousemovement.x, minimum.w), util_max((int)(window->placement.size.h) + state.mousemovement.y, minimum.h));

    }

    redraw(relayout);

}

static void moverelative(int relx, int rely, unsigned int speed)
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

    movemouse(x, y);

}

static void moveabsolute(unsigned int positionx, unsigned int positiony)
{

    struct util_region region = (state.video[0].blit.framebuffer) ? state.video[0].blit.region : getarea();
    int x = region.position.x + (int)(positionx * (region.size.w - 1) / MOUSE_POSITIONMAX);
    int y = region.position.y + (int)(positiony * (region.size.h - 1) / MOUSE_POSITIONMAX);

    state.mouseremainder.x = 0;
    state.mouseremainder.y = 0;

    movemouse(x, y);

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

    switch (button)
    {

    case BUTTON_LEFT:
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

                unsigned int index = getpointerindex(interactivewidget);

                setmark(interactivewidget, index, index);

            }

        }

        break;

    case BUTTON_RIGHT:
        state.mousebuttonright = 1;
        state.mouserightmoved = 0;

        break;

    }

    redraw(1);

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

static int scaletouch(int delta, int *accumulator, unsigned int range, unsigned int counts)
{

    int quotient;

    if (range)
    {

        *accumulator += delta * (int)counts;
        quotient = (*accumulator >= 0) ? *accumulator / (int)range : -(-*accumulator / (int)range);
        *accumulator -= quotient * (int)range;

    }

    else
    {

        return 0;

    }

    return quotient;

}

static void flushtouch(void)
{

    while (touch.motionx || touch.motiony)
    {

        int x = util_clamp(touch.motionx, -MOUSE_MOVEMAX, MOUSE_MOVEMAX);
        int y = util_clamp(touch.motiony, -MOUSE_MOVEMAX, MOUSE_MOVEMAX);

        moverelative(x, y, touch.speed);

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

static unsigned int gettravel(int dx, int dy)
{

    return util_abs(dx) + util_abs(dy);

}

static unsigned int istap(struct touchevent *contact, unsigned int downtime, unsigned int travel)
{

    return contact->time - downtime <= TOUCH_TAPTICKS && travel <= contact->xmax / TOUCH_TAPTRAVEL;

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

static unsigned int gettoucharea(struct input *input, struct touchevent *contact)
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

    return BUTTON_LEFT;

}

static void endtap(unsigned int time, unsigned int fingers)
{

    clicktouch((fingers >= 2 || touch.secondtap) ? BUTTON_RIGHT : BUTTON_LEFT);

    touch.tapped = fingers < 2 && !touch.secondtap;
    touch.taptime = time;

}

static void handlecontact(struct input *input, struct touchevent *contact)
{

    struct touchcontact *slot;
    unsigned int index;
    unsigned int zone;
    int dx = 0;
    int dy = 0;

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

    if (index < TOUCH_CONTACTS)
    {

        slot = &touch.contacts[index];
        dx = (int)contact->x - slot->lastx;
        dy = (int)contact->y - slot->lasty;
        slot->lastx = contact->x;
        slot->lasty = contact->y;
        slot->travel += gettravel(dx, dy);
        slot->zone = zone;

        if (slot->area && !zone && !touch.button)
            slot->area = 0;

    }

    if (index != TOUCH_CONTACTS)
    {

        slot = &touch.contacts[index];

        if (!contact->tip)
            slot->active = 0;

        if (!slot->area)
        {

            if (touch.pointer != TOUCH_CONTACTS)
            {

                touch.fingers = util_max(touch.fingers, countfingers());

                if (index == touch.pointer)
                {

                    if (!contact->tip)
                    {

                        touch.pointer = TOUCH_CONTACTS;

                        flushtouch();

                        if (!touch.dragging)
                        {

                            if (istap(contact, touch.downtime, touch.travel) && !slot->pressed && !touch.button)
                                endtap(contact->time, touch.fingers);

                        }

                        else
                        {

                            releasebutton(BUTTON_LEFT);
                            redraw(1);

                            touch.dragging = 0;

                        }

                    }

                    else
                    {

                        touch.travel += gettravel(dx, dy);

                        if (touch.fingers >= 2)
                        {

                            touch.wheel += getscroll(input, -scaletouch(dy, &touch.accw, contact->ymax, TOUCH_WHEELCOUNTS));

                        }

                        else
                        {

                            touch.motionx += scaletouch(dx, &touch.accx, contact->xmax, TOUCH_PADCOUNTS);
                            touch.motiony += scaletouch(dy, &touch.accy, contact->xmax, TOUCH_PADCOUNTS);

                        }

                    }

                }

            }

            else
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
                        pressbutton(BUTTON_LEFT);
                        redraw(1);

                    }

                    touch.tapped = 0;

                }

            }

        }

        else
        {

            if (!contact->tip && !slot->pressed && !touch.button)
            {

                if (touch.pointer == TOUCH_CONTACTS && !countfingers() && istap(contact, slot->downtime, slot->travel))
                {

                    touch.secondtap = 0;

                    endtap(contact->time, 1);

                }

            }

        }

    }

}

static void handlebutton(unsigned int button)
{

    flushtouch();

    if (button)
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

    touch.button = button;

    redraw(1);

}

static void touchpoint(struct input *input, unsigned int id, unsigned int tip, struct touch_point *point)
{

    struct touchevent event;

    event.x = point->x;
    event.y = point->y;
    event.xmax = input->touch->xmax;
    event.ymax = input->touch->ymax;
    event.id = id;
    event.tip = tip;
    event.time = point->time;

    handlecontact(input, &event);

}

static void readtouchbutton(struct input *input)
{

    unsigned int count = input->touch->button;
    unsigned int held = input->touched.button & 1;
    unsigned int presses = (count + 1) / 2 - (input->touched.button + 1) / 2;

    if (count != input->touched.button)
    {

        input->touched.button = count;

        if (held)
            handlebutton(0);

        if (presses)
            handlebutton(1);

        if (presses && !(count & 1))
            handlebutton(0);

    }

}

static void readtouch(struct input *input)
{

    unsigned int counts[TOUCH_FINGERS];
    unsigned int landed[TOUCH_FINGERS];
    unsigned int i;

    touch.speed = input->speed;

    for (i = 0; i < TOUCH_FINGERS; i++)
    {

        struct touch_finger *finger = &input->touch->fingers[i];
        unsigned int seen = input->touched.fingers[i].count;

        counts[i] = finger->count;
        landed[i] = (counts[i] + 1) / 2 != (seen + 1) / 2;
        input->touched.fingers[i].count = counts[i];

        if (landed[i] && (seen & 1))
            touchpoint(input, i, 0, &finger->down);

    }

    for (i = 0; i < TOUCH_FINGERS; i++)
    {

        if (landed[i])
            touchpoint(input, i, 1, &input->touch->fingers[i].down);

    }

    for (i = 0; i < TOUCH_FINGERS; i++)
    {

        if ((counts[i] & 1) || findcontact(i, 1) < TOUCH_CONTACTS)
            touchpoint(input, i, 1, &input->touch->fingers[i].point);

    }

    /* read while the fingers that lifted still count as down, so the button finds the area it was pressed in and its finger is no tap */
    readtouchbutton(input);

    for (i = 0; i < TOUCH_FINGERS; i++)
    {

        if (!(counts[i] & 1))
            touchpoint(input, i, 0, &input->touch->fingers[i].point);

    }

    flushtouch();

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

        if (widget->type == WIDGET_TYPE_WINDOW && !widget->destroyed && util_region_intersects(from, cx, cy))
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
        {

            hidevideo(i);

            state.video[i].channel = 0;

        }

    }

    linkvideos(1);
    arrangevideos();

    if (state.video[0].channel != channel || videoconf->width != state.video[0].videoconf.width || videoconf->height != state.video[0].videoconf.height || videoconf->bpp != state.video[0].videoconf.bpp)
    {

        configurevideo(0);

    }

    else
    {

        damagescreen();
        redraw(1);

    }

}

static void rescan(void)
{

    state.rescan = 0;

    adddefaults();
    applyinputs();

}

static void followvideo(unsigned int index)
{

    struct video *video = &state.video[index];
    struct message_videoinfo videoinfo;

    if (channel_request(video->channel, MESSAGE_TYPE_INFO, 0, 0, MESSAGE_TYPE_VIDEOINFO, sizeof (struct message_videoinfo), &videoinfo))
    {

        if (videoinfo.connected != video->connected)
        {

            configurevideo(index);

        }

        else if (index || videoinfo.framebuffer != (unsigned long)video->blit.framebuffer || videoinfo.width != video->blit.region.size.w || videoinfo.height != video->blit.region.size.h || videoinfo.bpp != video->blit.bpp)
        {

            applyvideoinfo(index, &videoinfo);

        }

        else
        {

            damagescreen();
            redraw(1);

        }

    }

}

static void refreshvideos(void)
{

    unsigned int changed = state.videochanged;
    unsigned int i;

    state.videochanged = 0;

    for (i = 0; i < VIDEOS; i++)
    {

        if ((changed & (1u << i)) && state.video[i].channel && (i || state.state != STATE_GRABBED))
            followvideo(i);

    }

}

static unsigned int getfontfactor(unsigned int height)
{

    unsigned int target = (FONT_LINEHEIGHT + (FONTS - 1) * FONT_LINESTEP) * height / SCREEN_REFHEIGHT;

    return (target > FONT_LINEHEIGHT) ? util_min((target - FONT_LINEHEIGHT + FONT_LINESTEP / 2) / FONT_LINESTEP, FONTS - 1) : 0;

}

static void applyfonts(unsigned int height)
{

    unsigned int size = readnumber(config_getstring("size"), 10, 0);
    unsigned int factor = (size >= 1 && size <= FONTS) ? size - 1 : getfontfactor(height);
    unsigned int lineheight = FONT_LINEHEIGHT + factor * FONT_LINESTEP;

    if (factor != state.fontfactor)
    {

        state.fontfactor = factor;

        pool_loadfont(0, fontn[factor]);
        pool_setfont(0, lineheight);
        pool_loadfont(1, fontb[factor]);
        pool_setfont(1, lineheight);
        render_setunit(factor + 1);
        loadicons(util_max(lineheight / 2, ICON_MINSIZE));

    }

}

static void reconfigure(void)
{

    struct message_videoconf videoconf = state.video[0].videoconf;
    unsigned int channel = state.video[0].channel;

    state.reconfigure = 0;

    readconfig();
    loadcursors();
    applyinputs();

    if (state.video[0].blit.framebuffer)
        applyfonts(state.video[0].blit.region.size.h);

    if (channel)
        applyconfig(&videoconf, channel);

}

static void applyvideoinfo(unsigned int index, struct message_videoinfo *videoinfo)
{

    if (videoinfo->width <= LINEBUFFER)
    {

        if (!index)
        {

            struct util_region area;

            setupvideo(0, videoinfo);
            arrangevideos();
            applyfonts(videoinfo->height);

            if (getcursorscale() != state.cursorscale)
                loadcursors();

            state.active = 0;
            state.mouseposition.x = videoinfo->width / 4;
            state.mouseposition.y = videoinfo->height / 4;

            render_setmouse(state.mouseposition.x, state.mouseposition.y, BLIT_MOUSE_ARROW);

            area = getarea();

            render_damage(0, 0, area.size.w, area.size.h);
            render_place(state.rootwidget, &state.video[0].blit.region, &area);
            placeroots();
            update();

        }

        else
        {

            if (videoinfo->framebuffer && videoinfo->connected)
                setupvideo(index, videoinfo);
            else
                hidevideo(index);

            arrangevideos();
            damagescreen();
            redraw(1);

        }

    }

}

static void followmouse(struct input *input, struct mouse_point *point)
{

    struct mouse_point *seen = &input->seen.point;
    unsigned int positionx = point->positionx;
    unsigned int positiony = point->positiony;
    int relx = point->x - seen->x;
    int rely = point->y - seen->y;
    unsigned int moved = positionx != seen->positionx || positiony != seen->positiony;

    seen->x += relx;
    seen->y += rely;
    seen->positionx = positionx;
    seen->positiony = positiony;

    if (relx || rely)
        moverelative(relx, rely, input->speed);

    if (moved)
        moveabsolute(positionx, positiony);

}

static void readbutton(struct input *input, unsigned int button)
{

    struct mouse_button *current = &input->mouse->buttons[button - 1];
    struct mouse_button *seen = &input->seen.buttons[button - 1];
    unsigned int count = current->count;
    unsigned int held = seen->count & 1;
    unsigned int presses = (count + 1) / 2 - (seen->count + 1) / 2;
    unsigned int i;

    if (count != seen->count)
    {

        seen->count = count;

        for (i = 0; i < presses; i++)
        {

            if (held)
                releasebutton(button);

            followmouse(input, &current->press);
            pressbutton(button);

            held = 1;

        }

        if (!(count & 1))
        {

            followmouse(input, &current->release);
            releasebutton(button);
            redraw(1);

        }

    }

}

static void readmouse(struct input *input)
{

    unsigned int i;
    int relz;

    for (i = 1; i <= MOUSE_BUTTONS; i++)
        readbutton(input, i);

    followmouse(input, &input->mouse->point);

    relz = input->mouse->z - input->seen.z;
    input->seen.z += relz;

    if (relz)
        scrollby(getscroll(input, relz));

}

static void bindinput(unsigned int on)
{

    channel_bind(MESSAGE_TYPE_KEYPRESS, (on) ? onkeypress : 0);
    channel_bind(MESSAGE_TYPE_KEYRELEASE, (on) ? onkeyrelease : 0);

}

static void onwmgrab(struct message *message)
{

    state.state = STATE_GRABBED;
    state.grabsource = message->source;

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

static void onwmrenderdata(struct message *message)
{

    render(message->source, message->length, message->data);

}

static void onconfig(struct message *message)
{

    state.reconfigure = 1;

}

static void onchange(struct message *message)
{

    unsigned int index = findvideo(message->source);
    struct input *input = (page_state(message->source)) ? findinput(message->source) : 0;

    if (message->source == state.config)
        channel_send(state.config, MESSAGE_TYPE_QUERYREQUEST, 0, 0);
    else if (message->source == state.videounit)
        state.reconfigure = 1;
    else if (index < VIDEOS)
        state.videochanged |= 1u << index;
    else if (input && input->mouse && state.state == STATE_GRABBED)
        skipmouse(input);
    else if (input && input->mouse)
        readmouse(input);
    else if (input && input->touch && state.state == STATE_GRABBED)
        skiptouch(input);
    else if (input && input->touch)
        readtouch(input);
    else if (!input)
        state.rescan = 1;

}

static struct widget *getaddressed(struct message *message, unsigned int size)
{

    char id[IDSIZE];
    unsigned int length;

    if (message->length > size)
    {

        length = message->length - size;

        cstring_write_fmt(id, IDSIZE, 0, "%w\\0", (char *)message->data + size, &length);

    }

    else
    {

        return 0;

    }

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

static void onwmfocus(struct message *message)
{

    struct widget *widget = getaddressed(message, 0);

    if (widget && widget->type != WIDGET_TYPE_WINDOW)
    {

        if (widget_isinteractive(widget) && widget_isshown(widget))
        {

            if (state.focusedwindow && state.focusedwindow->source == message->source)
            {

                if (widget != state.focusedwidget)
                    setfocus(widget);

                showwidget(widget);
                redraw(0);

            }

        }

    }

}

static void onwmread(struct message *message)
{

    unsigned int source = message->source;
    char id[IDSIZE];
    struct widget *widget;

    cstring_write_fmt(id, IDSIZE, 0, "%s\\0", message->data);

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

static unsigned int hassettings(char *path)
{

    static char data[SCHEMASIZE];
    static struct mq_node nodes[SCHEMANODES];
    struct mq_document document;

    document.data = data;
    document.count = fs_read_path(path, data, SCHEMASIZE);
    document.nodes = nodes;
    document.maxnodes = SCHEMANODES;

    if (document.count && document.count < SCHEMASIZE)
        return mq_parse(&document) && mq_istyped(&document, mq_find(&document, "sections"), MQ_NODE_ARRAY);

    return 0;

}

static void setsettings(unsigned int source, char *data, unsigned int count)
{

    char alfi[REFERENCESIZE];
    char path[REFERENCESIZE];
    struct list_item *current = 0;
    unsigned int length = buffer_findbyte(data, count, '\0');
    unsigned int colon = buffer_findbyte(data, length, ':');
    unsigned int volume = (colon < length) ? colon + 1 : 0;
    unsigned int dir;
    unsigned int name;

    cstring_write_fmt(alfi, REFERENCESIZE, 0, "%w\\0", data, &length);

    dir = fs_dirlength(alfi);
    name = cstring_length(alfi) - dir;

    if (name > 5 && buffer_match(alfi + dir + name - 5, ".alfi", 5))
        name -= 5;

    cstring_write_fmt(path, REFERENCESIZE, 0, "%wdata/mq/%w.mqs\\0", alfi, &volume, alfi + dir, &name);

    if (!hassettings(path))
        path[0] = '\0';

    while ((current = pool_nextsource(current, source)))
    {

        struct widget *widget = current->data;

        if (widget->type == WIDGET_TYPE_WINDOW)
            widget->settings = strpool_updatestring(widget->settings, (path[0]) ? path : 0);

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

    char id[IDSIZE];
    struct widget *widget;

    cstring_write_fmt(id, IDSIZE, 0, "%s\\0", message->data);

    widget = pool_getwidgetbyid(message->source, id);

    if (widget)
    {

        struct util_region visible = util_region_intersection(&widget->placement, &widget->clip);

        pool_loadresources();
        damageregion(&visible);
        redraw(0);

    }

}

static void ungrab(void)
{

    unsigned int i;

    state.state = STATE_NORMAL;
    state.grabsource = 0;
    state.keys.mod = 0;
    state.mousebuttonleft = 0;
    state.mousebuttonright = 0;
    state.draggedthumb = 0;
    touch.pointer = TOUCH_CONTACTS;
    touch.button = 0;
    touch.dragging = 0;

    for (i = 0; i < TOUCH_CONTACTS; i++)
        touch.contacts[i].active = 0;

    bindinput(1);

}

static void onwmungrab(struct message *message)
{

    ungrab();
    channel_send(message->source, MESSAGE_TYPE_WMACK, 0, 0);
    configurevideo(0);

}

static void unmapsource(unsigned int source)
{

    struct list_item *current = 0;

    while ((current = pool_nextsource(current, source)))
    {

        struct widget *widget = current->data;

        widget->destroyed = 1;

    }

    record_removesource(source);
    purge(source);
    redraw(1);

}

static void onwmunmap(struct message *message)
{

    unmapsource(message->source);

}

static void ontaskexit(struct message *message)
{

    struct message_taskexit *taskexit = message_validate(message);

    if (taskexit)
    {

        if (state.state == STATE_GRABBED && state.grabsource == taskexit->source)
        {

            ungrab();
            configurevideo(0);

        }

        if (pool_nextsource(0, taskexit->source))
            unmapsource(taskexit->source);

    }

}

static void setupwidgets(void)
{

    char *data0 = "+ layout id \"root\" flow \"stretch\"\n";
    unsigned int i;

    parser_parse(0, "", cstring_length(data0), data0);
    parsefile(0, "initrd:data/wm/alfi/wm.alfi");
    pool_loadresources();

    state.rootwidget = pool_getwidgetbyid(0, "root");

    for (i = 1; i < VIDEOS; i++)
    {

        char data2[COMMANDSIZE];
        char id[IDSIZE];

        parser_parse(0, "", cstring_write_fmt(data2, COMMANDSIZE, 0, "+ layout id \"root%u\" flow \"stretch\"\n", &i), data2);
        parser_parse(0, "", cstring_write_fmt(data2, COMMANDSIZE, 0, "+ media id \"background%u\" in \"root%u\" source \"mem:background\"\n", &i, &i), data2);
        cstring_write_fmt(id, IDSIZE, 0, "root%u\\0", &i);

        state.roots[i] = pool_getwidgetbyid(0, id);

    }

}

void init(void)
{

    touch.pointer = TOUCH_CONTACTS;

    keys_init(&state.keys, KEYS_LAYOUT_QWERTY_US, (void *)0);
    keys_init(&state.plainkeys, KEYS_LAYOUT_QWERTY_US, (void *)0);
    state.cursorsize = 0;
    state.cursorscale = 100;
    state.fontfactor = FONTS;
    pool_setup();
    setupwidgets();
    render_init();
    bindinput(1);
    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_CONFIG, onconfig);
    channel_bind(MESSAGE_TYPE_CHANGE, onchange);
    channel_bind(MESSAGE_TYPE_WMFLUSH, onwmflush);
    channel_bind(MESSAGE_TYPE_WMGRAB, onwmgrab);
    channel_bind(MESSAGE_TYPE_WMREAD, onwmread);
    channel_bind(MESSAGE_TYPE_WMCURSOR, onwmcursor);
    channel_bind(MESSAGE_TYPE_WMFOCUS, onwmfocus);
    channel_bind(MESSAGE_TYPE_WMSELECT, onwmselect);
    channel_bind(MESSAGE_TYPE_DATA, onwmrenderdata);
    channel_bind(MESSAGE_TYPE_WMRENDERFILE, onwmrenderfile);
    channel_bind(MESSAGE_TYPE_WMUNGRAB, onwmungrab);
    channel_bind(MESSAGE_TYPE_WMUNMAP, onwmunmap);
    channel_bind(MESSAGE_TYPE_TASKEXIT, ontaskexit);

}

