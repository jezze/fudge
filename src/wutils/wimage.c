#include <fudge.h>
#include <abi.h>

#define NUM_MODES                       2
#define NUM_NAMES                       16

static char path[256];
static unsigned int wm;
static char *labels[NUM_MODES] = {"Normal", "Stretched"};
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

}

static void showimage(void)
{

    if (!wm || !path[0])
        return;

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= window label \"Image Viewer (%s)\"\n= frame flow \"%s\"\n", path + fs_dirlength(path), flows[mode]);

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

    unsigned int target = fs_spawn("initrd:bin/wfile");

    if (target)
    {

        struct message_pipe pipe;

        channel_sendoption(target, "mode", "select");
        channel_sendoption(target, "wm-service", option_getstring("wm-service"));
        message_initpipe(&pipe);
        channel_send(target, MESSAGE_TYPE_MAIN, sizeof (struct message_pipe), &pipe);
        channel_send(target, MESSAGE_TYPE_TERM, 0, 0);

    }

}

static void onmain(struct message *message)
{

    wm = channel_lookup(option_getstring("wm-service"));

    if (wm)
    {

        char *alfi = "initrd:data/alfi/wimage.alfi";

        createmem();
        channel_send(wm, MESSAGE_TYPE_WMRENDERFILE, cstring_length_zero(alfi), alfi);
        showimage();
        channel_hold();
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
        unsigned int length = buffer_findbyte(data, buffer_findbyte(data, event->length, '\0'), '\n');

        if (line_iskind(data, length, "mode"))
        {

            struct line_value label = line_getvalue(data, length, "value");
            unsigned int i;

            for (i = 0; i < NUM_MODES; i++)
            {

                if (label.length == cstring_length(labels[i]) && buffer_match(label.start, labels[i], label.length))
                    mode = i;

            }

            channel_send_fmt(message->source, MESSAGE_TYPE_DATA, "= mode label \"%s\"\n= frame flow \"%s\"\n", labels[mode], flows[mode]);

        }

        if (line_iskind(data, length, "open"))
            choose();

    }

}

void init(void)
{

    option_add("wm-service", "wm");
    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_PATH, onpath);
    channel_bind(MESSAGE_TYPE_WMEVENT, onwmevent);

}

