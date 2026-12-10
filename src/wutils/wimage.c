#include <fudge.h>
#include <abi.h>

#define NUM_MODES                       2
#define NUM_NAMES                       16

static char path[256];
static unsigned int wm;
static unsigned int config;
static char *modes[NUM_MODES] = {"normal", "stretch"};
static char *flows[NUM_MODES] = {"vertical", "stretch"};
static unsigned int mode;
static unsigned int memtarget;
static unsigned int memparent;
static unsigned int memid;
static char memname[32];

static void createmem(void)
{

    unsigned int i;

    memtarget = fs_auth("mem:");
    memparent = (memtarget) ? fs_walk(memtarget, 0, "mem:") : 0;

    for (i = 0; i < NUM_NAMES && memparent && !memid; i++)
    {

        cstring_write_fmt(memname, 32, 0, "wimage%u\\0", &i);

        memid = fs_create(memtarget, memparent, memname, cstring_length(memname));

    }

    if (!memid)
        channel_notify(0, MESSAGE_NOTIFY_ERROR, "Could not create a mem: file for the image\n");

}

static void showimage(void)
{

    if (!wm || !path[0])
        return;

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= window label \"Image Viewer (%s)\"\n", path + fs_dirlength(path));

    if (memid)
    {

        char size[64];
        unsigned int count;

        count = system_feed(0, 0, size, 63, "mapimage %s mem:%s", path, memname);
        size[count] = 0;

        if (count)
            channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= image source \"mem:%s\" %s", memname, size);

    }

}

static void choose(void)
{

    unsigned int target = config_spawn("initrd:bin/wfile");

    if (target)
    {

        channel_send_fmt(target, MESSAGE_TYPE_CONFIG, "{ mode \"select\" wm-service \"%s\" }", config_getstring("wm-service"));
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

        char *alfi = "initrd:data/alfi/wimage.alfi";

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

        if (memid)
            fs_remove(memtarget, memparent, memid);

    }

}

static void onpath(struct message *message)
{

    if (path[0])
        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= image source \"\"\n");

    cstring_write_fmt(path, 256, 0, "%s\\0", message->data);
    showimage();

}

static void onwmevent(struct message *message)
{

    struct message_wmevent *event = message_validate(MESSAGE_TYPE_WMEVENT, message->data, message->length);

    if (event)
    {

        char *data = (char *)(event + 1);
        unsigned int length = buffer_findbyte(data, event->length - 1, '\n');

        if (line_iskind(data, length, "open"))
            choose();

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

