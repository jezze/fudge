#include <fudge.h>
#include <abi.h>

#define CHANNELS                        2
#define RELEASESIZE                     128

static char *channels[CHANNELS] = {"stable", "nightly"};
static unsigned int channel;
static unsigned int busy;

static void showstatus(unsigned int wm, char *text, unsigned int count)
{

    char line[MESSAGE_TEXTSIZE];
    unsigned int start;
    unsigned int length;
    unsigned int i;

    while (count && text[count - 1] == '\n')
        count--;

    start = buffer_lastbyte(text, count, '\n');
    length = buffer_write(line, MESSAGE_TEXTSIZE, text + start, count - start, 0);

    for (i = 0; i < length; i++)
    {

        if (line[i] == '"')
            line[i] = '\'';

    }

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= status label \"%w\"\n", line, &length);

}

static void showrelease(unsigned int wm, char *id, char *release, unsigned int count, char *missing)
{

    unsigned int length = buffer_findbyte(release, count, '\n');

    if (length && release[0] != '/')
        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= %s label \"%w\"\n", id, release, &length);
    else
        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= %s label \"%s\"\n", id, missing);

}

static void setmode(unsigned int wm, char *mode)
{

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= update mode \"%s\"\n", mode);

}

static void check(unsigned int wm)
{

    char release[RELEASESIZE];
    unsigned int checked;
    unsigned int count;

    busy = 1;

    setmode(wm, "disabled");

    /* the channel can be changed while waiting for the answer */
    do
    {

        checked = channel;

        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= latest label \"Checking...\"\n");

        count = system_feed(0, 0, release, RELEASESIZE, "pkg -latest %s", channels[checked]);

    } while (checked != channel);

    showrelease(wm, "latest", release, count, "Not available");
    setmode(wm, (count) ? "normal" : "disabled");

    busy = 0;

}

static void update(unsigned int wm)
{

    unsigned int pkg = config_spawn("initrd:bin/pkg");

    if (pkg)
    {

        struct message *message;
        struct message_notify *notify;
        unsigned int running = 1;

        busy = 1;

        setmode(wm, "disabled");
        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= channel mode \"disabled\"\n");
        channel_send_fmt(pkg, MESSAGE_TYPE_CONFIG, "{ update \"%s\" boot \"%s\" volume \"%s\" }", channels[channel], config_getstring("boot"), config_getstring("volume"));
        channel_send(pkg, MESSAGE_TYPE_MAIN, 0, 0);
        channel_send(pkg, MESSAGE_TYPE_TERM, 0, 0);

        while (running && (message = channel_poll(pkg, 0)))
        {

            switch (message->type)
            {

            case MESSAGE_TYPE_DATA:
                showstatus(wm, message->data, message->length);

                break;

            case MESSAGE_TYPE_NOTIFY:
                notify = message_validate(message);

                if (notify)
                    showstatus(wm, notify->text, cstring_length(notify->text));

                break;

            case MESSAGE_TYPE_STATUS:
                running = 0;

                break;

            }

        }

        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= channel mode \"normal\"\n");
        setmode(wm, "normal");

        busy = 0;

    }

}

static void onmain(struct message *message)
{

    unsigned int wm = channel_lookup(config_getstring("wm-service"));

    if (wm)
    {

        char *alfi = "initrd:data/wutils/alfi/wupdate.alfi";
        char release[RELEASESIZE];

        channel_send(wm, MESSAGE_TYPE_WMRENDERFILE, cstring_length_zero(alfi), alfi);
        showrelease(wm, "running", release, system_feed(0, 0, release, RELEASESIZE, "mq -query . -format \"{version}/{config}\" \"%s\"", config_getstring("version")), "A local build");
        check(wm);
        channel_hold();
        channel_send(wm, MESSAGE_TYPE_WMUNMAP, 0, 0);

    }

}

static void onwmevent(struct message *message)
{

    struct message_wmevent *event = message_validate(message);

    if (event)
    {

        char *data = (char *)(event + 1);
        unsigned int length = buffer_findbyte(data, event->length - 1, '\n');
        struct line_value key = line_getvalue(data, length, "key");
        unsigned int index = (key.length) ? cstring_read_value(key.start, key.length, 10) : CHANNELS;

        if (line_iskind(data, length, "channel"))
        {

            if (index < CHANNELS)
            {

                channel = index;

                if (!busy)
                    check(message->source);

            }

        }

        else if (line_iskind(data, length, "update"))
        {

            if (!busy)
                update(message->source);

        }

    }

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_WMEVENT, onwmevent);

}

