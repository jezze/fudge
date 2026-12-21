#include <fudge.h>
#include <abi.h>

#define CHUNKSIZE                       768
#define MAXSIZE                         0x40000
#define SAVESIZE                        0x80000
#define NUM_WRAPS                       3
#define CHOOSE_OPEN                     1
#define CHOOSE_SAVE                     2

static char path[256];
static unsigned int wm;
static unsigned int config;
static char *wraps[NUM_WRAPS] = {"none", "word", "char"};
static unsigned int wrap = 0;
static unsigned int chunks;
static unsigned int loaded;
static unsigned int exists;
static unsigned int saving;
static unsigned int choosing;
static char savedata[SAVESIZE];

static void sendcursor(unsigned int position)
{

    struct {struct message_wmcursor wmcursor; char id[MESSAGE_IDSIZE];} message;

    buffer_clear(&message, sizeof (message));
    buffer_copy(message.id, "content", 7);

    message.wmcursor.position = position;

    channel_send(wm, MESSAGE_TYPE_WMCURSOR, sizeof (message), &message);

}

static void sendchunk(char *data, unsigned int count)
{

    char buffer[MESSAGE_SIZE];
    unsigned int offset = cstring_write_fmt(buffer, MESSAGE_SIZE, 0, "+ text id \"chunk%u\" in \"content\" display \"inline\" wrap \"%s\" label \"", &chunks, wraps[wrap]);
    unsigned int i;

    for (i = 0; i < count; i++)
    {

        if (data[i] == '"')
            offset += buffer_write(buffer, MESSAGE_SIZE, "\"\\\"\"", 4, offset);
        else
            offset += buffer_write(buffer, MESSAGE_SIZE, &data[i], 1, offset);

    }

    offset += buffer_write(buffer, MESSAGE_SIZE, "\"\n", 2, offset);

    channel_send(wm, MESSAGE_TYPE_DATA, offset, buffer);

    chunks++;

}

static void setwrap(void)
{

    char buffer[MESSAGE_SIZE];
    unsigned int offset = 0;
    unsigned int i;

    for (i = 0; i < chunks; i++)
        offset += cstring_write_fmt(buffer, MESSAGE_SIZE, offset, "= chunk%u wrap \"%s\"\n", &i, wraps[wrap]);

    if (offset)
        channel_send(wm, MESSAGE_TYPE_DATA, offset, buffer);

}

static void setbuttons(void)
{

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= save mode \"%s\"\n= saveas mode \"%s\"\n", (loaded && exists) ? "normal" : "disabled", (loaded) ? "normal" : "disabled");

}

static void settitle(void)
{

    if (path[0])
        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= window label \"Text Editor (%s)\"\n", path + fs_dirlength(path));
    else
        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= window label \"Text Editor\"\n");

}

static void clearfile(void)
{

    char buffer[MESSAGE_SIZE];
    unsigned int offset = 0;
    unsigned int i;

    for (i = 0; i < chunks; i++)
        offset += cstring_write_fmt(buffer, MESSAGE_SIZE, offset, "- chunk%u\n", &i);

    if (offset)
        channel_send(wm, MESSAGE_TYPE_DATA, offset, buffer);

    chunks = 0;
    loaded = 0;
    exists = 0;

}

static void setpwd(void)
{

    char directory[256];
    unsigned int length = fs_dirlength(path);

    cstring_write_fmt(directory, 256, 0, "%w\\0", path, &length);
    fs_setpwd(directory);

}

static void showfile(void)
{

    unsigned int goal = config_getdecimal("line");

    if (wm)
    {

        unsigned int line = 1;
        unsigned int cursor = 0;

        settitle();

        if (path[0])
        {

            unsigned int target = fs_auth(path);
            unsigned int id = (target) ? fs_walk(target, 0, path) : 0;

            if (id)
            {

                char data[CHUNKSIZE];
                unsigned int offset = 0;
                unsigned int count;

                while (offset < MAXSIZE && (count = fs_read(target, id, data, CHUNKSIZE, offset)))
                {

                    unsigned int i;

                    for (i = 0; i < count && line < goal; i++)
                    {

                        if (data[i] == '\n')
                        {

                            line++;
                            cursor = offset + i + 1;

                        }

                    }

                    sendchunk(data, count);

                    offset += count;

                }

                if (offset >= MAXSIZE)
                {

                    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "+ text id \"chunk%u\" in \"content\" weight \"bold\" label \"(only the first 256 KB are shown)\"\n", &chunks);
                    channel_notify(0, MESSAGE_NOTIFY_WARNING, "%s is larger than 256 KB, opened read-only\n", path);

                    chunks++;

                }

                loaded = offset < MAXSIZE;
                exists = 1;

                setpwd();

            }

            else
            {

                channel_notify(0, MESSAGE_NOTIFY_ERROR, "Could not open %s\n", path);
                setbuttons();

                return;

            }

        }

        else
        {

            loaded = 1;

        }

        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "+ text id \"chunk%u\" in \"content\" display \"inline\" wrap \"%s\"\n", &chunks, wraps[wrap]);
        sendcursor(cursor);

        chunks++;

        setbuttons();

    }

}

static unsigned int replacefile(unsigned int target, unsigned int parent, char *name, char *data, unsigned int count)
{

    unsigned int id = fs_walk(target, parent, name);

    if (!id || fs_remove(target, parent, id))
    {

        id = fs_create(target, parent, RECORD_TYPE_NORMAL, name, cstring_length(name));

    }

    else
    {

        return 0;

    }

    return id && fs_write(target, id, data, count, 0) == count;

}

static unsigned int writefile(void)
{

    unsigned int count = 0;
    unsigned int total = 0;
    unsigned int saved = 0;
    struct message *message;

    channel_sendtext(wm, MESSAGE_TYPE_WMREAD, "content");

    while ((message = channel_poll(wm, MESSAGE_TYPE_WMTEXT)) && message->length)
    {

        count += buffer_write(savedata, SAVESIZE, message->data, message->length, count);
        total += message->length;

    }

    if (total == count)
    {

        char *name = path + fs_dirlength(path);
        char backup[256];
        unsigned int target;
        unsigned int parent;

        cstring_write_fmt(backup, 256, 0, "%s~\\0", name);

        target = fs_auth(path);
        parent = (target) ? fs_walkparent(target, path) : 0;

        if (parent && replacefile(target, parent, backup, savedata, count) && replacefile(target, parent, name, savedata, count))
        {

            unsigned int id = fs_walk(target, parent, backup);

            if (id)
                fs_remove(target, parent, id);

            saved = 1;

        }

    }

    if (total != count)
        channel_notify(0, MESSAGE_NOTIFY_ERROR, "Could not save %s, the text is too large\n", path);
    else if (!saved)
        channel_notify(0, MESSAGE_NOTIFY_ERROR, "Could not save %s\n", path);
    else
        channel_notify(0, MESSAGE_NOTIFY_INFO, "Saved %s\n", path);

    return saved;

}

static void save(void)
{

    if (loaded && exists && !saving)
    {

        saving = 1;
        writefile();
        saving = 0;

    }

}

static void saveas(char *newpath)
{

    if (loaded && !saving)
    {

        char oldpath[256];

        saving = 1;

        cstring_write_fmt(oldpath, 256, 0, "%s\\0", path);
        cstring_write_fmt(path, 256, 0, "%s\\0", newpath);

        if (writefile())
        {

            exists = 1;

            setpwd();

        }

        else
        {

            cstring_write_fmt(path, 256, 0, "%s\\0", oldpath);

        }

        saving = 0;

        settitle();
        setbuttons();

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

static void readconfig(void)
{

    char *value = config_getstring("wrap");
    unsigned int i;

    for (i = 0; i < NUM_WRAPS; i++)
    {

        if (cstring_match(value, wraps[i]))
            wrap = i;

    }

}

static void onconfig(struct message *message)
{

    unsigned int old = wrap;

    readconfig();

    if (wm && wrap != old)
        setwrap();

}

static void onchange(struct message *message)
{

    if (message->source == config)
        channel_send(config, MESSAGE_TYPE_QUERYREQUEST, 0, 0);

}

static void onmain(struct message *message)
{

    config = channel_lookup(config_getstring("config-service"));

    readconfig();

    wm = channel_lookup(config_getstring("wm-service"));

    if (wm)
    {

        char *alfi = "initrd:data/wutils/alfi/wedit.alfi";

        channel_send(wm, MESSAGE_TYPE_WMRENDERFILE, cstring_length_zero(alfi), alfi);
        channel_sendtext(wm, MESSAGE_TYPE_WMFOCUS, "content");
        showfile();

        if (config)
            channel_send(config, MESSAGE_TYPE_LINK, cstring_length("wedit"), "wedit");

        channel_hold();

        if (config)
            channel_send(config, MESSAGE_TYPE_UNLINK, 0, 0);

        channel_send(wm, MESSAGE_TYPE_WMUNMAP, 0, 0);

    }

}

static void onpath(struct message *message)
{

    struct message_path *argument = message_validate(MESSAGE_TYPE_PATH, message->data, message->length);

    if (argument && !saving && (!path[0] || choosing))
    {

        if (choosing != CHOOSE_SAVE)
        {

            choosing = 0;

            clearfile();
            cstring_write_fmt(path, 256, 0, "%s\\0", argument->path);
            showfile();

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

