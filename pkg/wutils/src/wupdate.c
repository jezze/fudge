#include <fudge.h>
#include <abi.h>

#define CHANNELS                        2
#define RELEASESIZE                     128
#define DIALOGSIZE                      2048

static char *channels[CHANNELS] = {"stable", "nightly"};
static unsigned int channel;
static unsigned int busy;
static unsigned int showing;

static void showstatus(unsigned int wm, char *id, char *text, unsigned int count)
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

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= %s label \"%w\"\n", id, line, &length);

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

static void openprogress(unsigned int wm)
{

    char dialog[DIALOGSIZE];
    unsigned int count = 0;

    count += cstring_write_fmt(dialog, DIALOGSIZE, count, "+ window id \"progress-window\" label \"Updating\" onclose \"progressclose\"\n+ panel id \"progress-base\" in \"progress-window\" flow \"vertical-stretch\" padding \"2\" spacing \"2\" span \"1\"\n");
    count += cstring_write_fmt(dialog, DIALOGSIZE, count, "+ layout id \"number-row\" in \"progress-base\" flow \"horizontal-stretch\" spacing \"2\"\n+ panel id \"number-left\" in \"number-row\" flow \"stretch\" padding \"3\" span \"1\"\n+ text id \"number-label\" in \"number-left\" valign \"middle\" label \"Package\"\n+ panel id \"number-right\" in \"number-row\" flow \"stretch\" padding \"3\" span \"2\"\n+ text id \"number\" in \"number-right\" valign \"middle\"\n");
    count += cstring_write_fmt(dialog, DIALOGSIZE, count, "+ layout id \"current-row\" in \"progress-base\" flow \"horizontal-stretch\" spacing \"2\"\n+ panel id \"current-left\" in \"current-row\" flow \"stretch\" padding \"3\" span \"1\"\n+ text id \"current-label\" in \"current-left\" valign \"middle\" label \"Downloading\"\n+ panel id \"current-right\" in \"current-row\" flow \"stretch\" padding \"3\" span \"2\"\n+ text id \"current\" in \"current-right\" valign \"middle\"\n");
    count += cstring_write_fmt(dialog, DIALOGSIZE, count, "+ layout id \"written-row\" in \"progress-base\" flow \"horizontal-stretch\" spacing \"2\"\n+ panel id \"written-left\" in \"written-row\" flow \"stretch\" padding \"3\" span \"1\"\n+ text id \"written-label\" in \"written-left\" valign \"middle\" label \"Written\"\n+ panel id \"written-right\" in \"written-row\" flow \"stretch\" padding \"3\" span \"2\"\n+ text id \"written\" in \"written-right\" valign \"middle\"\n");
    count += cstring_write_fmt(dialog, DIALOGSIZE, count, "+ layout id \"note-row\" in \"progress-base\" flow \"vertical-stretch\" padding \"3\" span \"1\"\n+ text id \"note\" in \"note-row\" label \"Do not turn off the computer\"\n+ layout id \"progress-bottom\" in \"progress-base\" flow \"horizontal\" spacing \"2\"\n+ button id \"progress-close\" in \"progress-bottom\" mode \"disabled\" label \"Close\" onclick \"progressclose\"\n");

    channel_send(wm, MESSAGE_TYPE_DATA, count, dialog);

    showing = 1;

}

static void closeprogress(unsigned int wm)
{

    if (showing)
        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "- progress-window\n");

    showing = 0;

}

static void showwritten(unsigned int wm, unsigned int count, unsigned int total)
{

    unsigned int written = count / 1024;
    unsigned int size = (total + 1023) / 1024;

    if (count == total)
        written = size;

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= written label \"%u of %u KB\"\n", &written, &size);

}

static unsigned int getdecimal(char *line, unsigned int length, char *key)
{

    struct line_value value = line_getvalue(line, length, key);

    return (value.length) ? cstring_read_value(value.start, value.length, 10) : 0;

}

static void showstep(unsigned int wm, char *line, unsigned int length)
{

    struct line_value action = line_getvalue(line, length, "action");
    struct line_value name = line_getvalue(line, length, "name");
    unsigned int size = getdecimal(line, length, "size");
    unsigned int number = getdecimal(line, length, "number");
    unsigned int total = getdecimal(line, length, "total");

    if (!showing)
        openprogress(wm);

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= number label \"%u of %u\"\n= current-label label \"%w\"\n= written label \"\"\n", &number, &total, action.start, &action.length);

    if (size)
        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= current label \"%w (%u KB)\"\n", name.start, &name.length, &size);
    else
        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= current label \"%w\"\n", name.start, &name.length);

}

static void update(unsigned int wm)
{

    unsigned int pkg = config_spawn("initrd:bin/pkg");

    if (pkg)
    {

        struct message *message;
        struct message_notify *notify;
        struct message_status *status;
        unsigned int running = 1;
        unsigned int ok = 0;

        busy = 1;

        setmode(wm, "disabled");
        closeprogress(wm);
        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= status label \"\"\n= channel mode \"disabled\"\n");
        channel_send_fmt(pkg, MESSAGE_TYPE_CONFIG, "{ update \"%s\" boot \"%s\" volume \"%s\" progress \"1\" }", channels[channel], config_getstring("boot"), config_getstring("volume"));
        channel_send(pkg, MESSAGE_TYPE_MAIN, 0, 0);
        channel_send(pkg, MESSAGE_TYPE_TERM, 0, 0);

        while (running && (message = channel_poll(pkg, 0)))
        {

            char *line = message->data;

            switch (message->type)
            {

            case MESSAGE_TYPE_DATA:
                if (line_iskind(line, message->length, "step"))
                    showstep(wm, line, message->length);
                else if (line_iskind(line, message->length, "written"))
                    showwritten(wm, getdecimal(line, message->length, "count"), getdecimal(line, message->length, "total"));

                break;

            case MESSAGE_TYPE_NOTIFY:
                notify = message_validate(message);

                if (notify)
                    showstatus(wm, (showing) ? "note" : "status", notify->text, cstring_length(notify->text));

                break;

            case MESSAGE_TYPE_STATUS:
                status = message_validate(message);
                ok = status && status->code == MESSAGE_STATUS_OK;
                running = 0;

                break;

            }

        }

        if (showing)
        {

            /* what failed is still shown as the current one */
            if (ok)
                channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= progress-window label \"Updated\"\n= current label \"Done\"\n= written label \"\"\n");
            else
                channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= progress-window label \"Update failed\"\n");

            channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= progress-close mode \"normal\"\n");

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

        else if (line_iskind(data, length, "progressclose"))
        {

            if (!busy)
                closeprogress(message->source);

        }

        else if (line_iskind(data, length, "close"))
        {

            if (!busy || !showing)
                channel_close();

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

