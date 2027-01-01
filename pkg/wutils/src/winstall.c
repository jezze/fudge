#include <fudge.h>
#include <abi.h>

#define VOLUMES                         8
#define VOLUMENAMESIZE                  32
#define VOLUMELISTSIZE                  1024
#define PATHSIZE                        256
#define CHUNKSIZE                       0x1000

static char volumes[VOLUMES][VOLUMENAMESIZE];
static unsigned int nvolumes;
static unsigned int volume;
static unsigned char chunk[CHUNKSIZE];

static unsigned int createfile(unsigned int target, char *path)
{

    char *name = path + fs_dirlength(path);
    unsigned int parent = fs_walkparent(target, path);

    if (parent)
    {

        unsigned int id;

        id = fs_walk(target, 0, path);

        if (id && !fs_remove(target, parent, id))
            return 0;

    }

    else
    {

        return 0;

    }

    return fs_create(target, parent, RECORD_TYPE_NORMAL, name, cstring_length(name));

}

static char *copyfile(char *from, char *to)
{

    unsigned int source = fs_auth(from);
    unsigned int sourceid = (source) ? fs_walk(source, 0, from) : 0;
    unsigned int target = fs_auth(to);
    unsigned int targetid = (target && sourceid) ? createfile(target, to) : 0;
    unsigned int offset = 0;

    if (sourceid)
    {

        if (targetid)
        {

            unsigned int count;

            while ((count = fs_read(source, sourceid, chunk, CHUNKSIZE, offset)))
            {

                if (fs_write(target, targetid, chunk, count, offset) != count)
                    return "write failed";

                offset += count;

            }

        }

        else
        {

            return "file could not be created";

        }

    }

    else
    {

        return "not found";

    }

    return (offset) ? 0 : "empty";

}

static unsigned int installdirectory(char *name)
{

    char path[PATHSIZE];
    unsigned int target;
    unsigned int parent;
    unsigned int id;

    cstring_write_fmt(path, PATHSIZE, 0, "%s:%s\\0", volumes[volume], name);

    target = fs_auth(path);
    parent = (target) ? fs_walkparent(target, path) : 0;
    id = (parent) ? fs_walk(target, 0, path) : 0;

    if (parent && !id)
        id = fs_create(target, parent, RECORD_TYPE_DIRECTORY, name, cstring_length(name));

    if (!id)
        channel_notify(0, MESSAGE_NOTIFY_ERROR, "Could not create %s\n", path);

    return id;

}

static unsigned int installfile(char *from, char *name)
{

    char path[PATHSIZE];
    char *failed;

    cstring_write_fmt(path, PATHSIZE, 0, "%s:%s\\0", volumes[volume], name);

    failed = copyfile(from, path);

    if (failed)
        channel_notify(0, MESSAGE_NOTIFY_ERROR, "Could not install %s from %s (%s)\n", path, from, failed);

    return !failed;

}

static void removerelease(void)
{

    char path[PATHSIZE];
    unsigned int target;
    unsigned int parent;
    unsigned int id;

    cstring_write_fmt(path, PATHSIZE, 0, "%s:fudge.release\\0", volumes[volume]);

    target = fs_auth(path);
    parent = (target) ? fs_walkparent(target, path) : 0;
    id = (parent) ? fs_walk(target, 0, path) : 0;

    if (id)
        fs_remove(target, parent, id);

}

static void install(unsigned int wm)
{

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= install mode \"disabled\"\n");
    removerelease();

    if (installfile(config_getstring("kernel"), "fudge") && installfile(config_getstring("ramdisk"), "fudge.cpio") && installdirectory("bin") && installfile(config_getstring("init"), "bin/init"))
        channel_notify(0, MESSAGE_NOTIFY_INFO, "Installed to %s:\n", volumes[volume]);

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= install mode \"normal\"\n");

}

static unsigned int getline(char *data, unsigned int count, unsigned int index, char *out, unsigned int size)
{

    char *line = buffer_tindex(data, count, '\n', index);

    if (line && line < data + count)
    {

        unsigned int length = buffer_findbyte(line, data + count - line, '\n');

        if (length >= size)
            length = size - 1;

        buffer_write(out, size, line, length, 0);

        out[length] = '\0';

        return 1;

    }

    return 0;

}

static void sendvolumes(unsigned int wm)
{

    char list[VOLUMELISTSIZE];
    unsigned int count = system_feed(0, 0, list, VOLUMELISTSIZE, "mq -query .mounts -format \"{name}\" %s", config_getstring("mounts"));
    char name[VOLUMENAMESIZE];
    unsigned int i;

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "@- volumes\n");

    for (i = 0; nvolumes < VOLUMES && getline(list, count, i, name, VOLUMENAMESIZE - 1); i++)
    {

        char path[VOLUMENAMESIZE + 1];

        cstring_write_fmt(path, VOLUMENAMESIZE + 1, 0, "%s:\\0", name);

        if (!fs_auth(path) || buffer_match(config_getstring("kernel"), path, cstring_length(path)))
            continue;

        cstring_write_fmt(volumes[nvolumes], VOLUMENAMESIZE, 0, "%s\\0", name);
        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "@ volumes %u label \"%s:\"\n", &nvolumes, name);

        if (!nvolumes)
            channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= target label \"%s:\"\n", name);

        nvolumes++;

    }

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= install mode \"%s\"\n", (nvolumes) ? "normal" : "disabled");

    if (!nvolumes)
        channel_notify(0, MESSAGE_NOTIFY_WARNING, "No mounted volumes to install to\n");

}

static void onmain(struct message *message)
{

    unsigned int wm = channel_lookup(config_getstring("wm-service"));

    if (wm)
    {

        char *alfi = "initrd:data/wutils/alfi/winstall.alfi";

        channel_send(wm, MESSAGE_TYPE_WMRENDERFILE, cstring_length_zero(alfi), alfi);
        sendvolumes(wm);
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
        unsigned int index = (key.length) ? cstring_read_value(key.start, key.length, 10) : VOLUMES;

        if (line_iskind(data, length, "target"))
        {

            if (index < nvolumes)
                volume = index;

        }

        else if (line_iskind(data, length, "install"))
        {

            if (nvolumes)
                install(message->source);

        }

    }

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_WMEVENT, onwmevent);

}

