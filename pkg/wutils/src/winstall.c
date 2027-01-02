#include <fudge.h>
#include <abi.h>

#define VOLUMES                         8
#define VOLUMENAMESIZE                  32
#define VOLUMELISTSIZE                  1024
#define PATHSIZE                        256
#define PACKAGES                        32
#define PACKAGELISTSIZE                 2048
#define DIALOGSIZE                      2048
#define CHUNKSIZE                       0x1000

static char volumes[VOLUMES][VOLUMENAMESIZE];
static unsigned int nvolumes;
static unsigned int bootvolume;
static unsigned int rootvolume;
static char packages[PACKAGES][RECORD_NAMESIZE + 1];
static unsigned int selected[PACKAGES];
static unsigned int sizes[PACKAGES];
static unsigned int npackages;
static unsigned int busy;
static unsigned int showing;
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

    cstring_write_fmt(path, PATHSIZE, 0, "%s:%s\\0", volumes[bootvolume], name);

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

    cstring_write_fmt(path, PATHSIZE, 0, "%s:%s\\0", volumes[bootvolume], name);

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

    cstring_write_fmt(path, PATHSIZE, 0, "%s:fudge.release\\0", volumes[bootvolume]);

    target = fs_auth(path);
    parent = (target) ? fs_walkparent(target, path) : 0;
    id = (parent) ? fs_walk(target, 0, path) : 0;

    if (id)
        fs_remove(target, parent, id);

}

static void setmode(unsigned int wm, char *id, unsigned int enabled)
{

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= %s mode \"%s\"\n", id, (enabled) ? "normal" : "disabled");

}

static void openprogress(unsigned int wm)
{

    char dialog[DIALOGSIZE];
    unsigned int count = 0;

    count += cstring_write_fmt(dialog, DIALOGSIZE, count, "+ window id \"progress-window\" label \"Installing\" onclose \"progressclose\"\n+ panel id \"progress-base\" in \"progress-window\" flow \"vertical-stretch\" padding \"2\" spacing \"2\" span \"1\"\n");
    count += cstring_write_fmt(dialog, DIALOGSIZE, count, "+ layout id \"current-row\" in \"progress-base\" flow \"horizontal-stretch\" spacing \"2\"\n+ panel id \"current-label\" in \"current-row\" flow \"stretch\" padding \"3\" span \"1\"\n+ text in \"current-label\" valign \"middle\" label \"Installing\"\n+ panel id \"current-value\" in \"current-row\" flow \"stretch\" padding \"3\" span \"2\"\n+ text id \"current\" in \"current-value\" valign \"middle\"\n");
    count += cstring_write_fmt(dialog, DIALOGSIZE, count, "+ layout id \"done-row\" in \"progress-base\" flow \"horizontal-stretch\" spacing \"2\"\n+ panel id \"done-label\" in \"done-row\" flow \"stretch\" padding \"3\" span \"1\"\n+ text in \"done-label\" valign \"middle\" label \"Packages installed\"\n+ panel id \"done-value\" in \"done-row\" flow \"stretch\" padding \"3\" span \"2\"\n+ text id \"done\" in \"done-value\" valign \"middle\"\n");
    count += cstring_write_fmt(dialog, DIALOGSIZE, count, "+ layout id \"left-row\" in \"progress-base\" flow \"horizontal-stretch\" spacing \"2\"\n+ panel id \"left-label\" in \"left-row\" flow \"stretch\" padding \"3\" span \"1\"\n+ text in \"left-label\" valign \"middle\" label \"Packages left\"\n+ panel id \"left-value\" in \"left-row\" flow \"stretch\" padding \"3\" span \"2\"\n+ text id \"left\" in \"left-value\" valign \"middle\"\n");
    count += cstring_write_fmt(dialog, DIALOGSIZE, count, "+ layout id \"progress-space\" in \"progress-base\" span \"1\"\n+ layout id \"progress-bottom\" in \"progress-base\" flow \"horizontal\" spacing \"2\"\n+ button id \"progress-close\" in \"progress-bottom\" mode \"disabled\" label \"Close\" onclick \"progressclose\"\n");

    channel_send(wm, MESSAGE_TYPE_DATA, count, dialog);

    showing = 1;

}

static void closeprogress(unsigned int wm)
{

    if (showing)
        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "- progress-window\n");

    showing = 0;

}

static void showcount(unsigned int wm, unsigned int done, unsigned int total)
{

    unsigned int left = total - done;

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= done label \"%u of %u\"\n= left label \"%u\"\n", &done, &total, &left);

}

static unsigned int installboot(unsigned int wm)
{

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= current label \"Boot files\"\n");
    removerelease();

    return installfile(config_getstring("kernel"), "fudge") && installfile(config_getstring("ramdisk"), "fudge.cpio") && installdirectory("bin") && installfile(config_getstring("init"), "bin/init");

}

static unsigned int installpackage(unsigned int wm, unsigned int index)
{

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= current label \"%s (%u KB)\"\n", packages[index], &sizes[index]);

    return system_run(0, "pkg -install \"%s/%s.pkg\" -volume \"%s:\"", config_getstring("packages"), packages[index], volumes[rootvolume]);

}

static unsigned int countselected(void)
{

    unsigned int total = 0;
    unsigned int i;

    for (i = 0; i < npackages; i++)
    {

        if (selected[i])
            total++;

    }

    return total;

}

static unsigned int installall(unsigned int wm)
{

    unsigned int total = countselected();
    unsigned int done = 0;
    unsigned int ok;
    unsigned int i;

    showcount(wm, done, total);

    ok = installboot(wm);

    for (i = 0; ok && i < npackages; i++)
    {

        if (selected[i])
        {

            ok = installpackage(wm, i);

            if (ok)
                showcount(wm, ++done, total);

        }

    }

    return ok;

}

static void install(unsigned int wm)
{

    unsigned int ok;

    busy = 1;

    setmode(wm, "install", 0);
    setmode(wm, "update", 0);
    setmode(wm, "bootvolume", 0);
    setmode(wm, "rootvolume", 0);
    closeprogress(wm);
    openprogress(wm);

    ok = installall(wm);

    /* what failed is still shown as the current one */
    if (ok)
        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= progress-window label \"Installed\"\n= current label \"Done\"\n");
    else
        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= progress-window label \"Installation failed\"\n");

    setmode(wm, "progress-close", 1);
    setmode(wm, "install", 1);
    setmode(wm, "update", ok);
    setmode(wm, "bootvolume", 1);
    setmode(wm, "rootvolume", 1);

    busy = 0;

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

        if (cstring_match(name, "boot"))
            bootvolume = nvolumes;

        if (cstring_match(name, "root"))
            rootvolume = nvolumes;

        nvolumes++;

    }

    if (nvolumes)
        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= bootvolume label \"%s:\"\n= rootvolume label \"%s:\"\n", volumes[bootvolume], volumes[rootvolume]);
    else
        channel_notify(0, MESSAGE_NOTIFY_WARNING, "No mounted volumes to install to\n");

}

static void sendpackage(unsigned int wm, unsigned int index)
{

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "@ packages %u mark \"%s\" name \"%s\" size \"%u KB\"\n", &index, (selected[index]) ? "[x]" : "[ ]", packages[index], &sizes[index]);

}

static unsigned int getsize(char *name)
{

    char path[PATHSIZE];
    struct record record;
    unsigned int target;
    unsigned int id;

    cstring_write_fmt(path, PATHSIZE, 0, "%s/%s.pkg\\0", config_getstring("packages"), name);

    target = fs_auth(path);
    id = (target) ? fs_walk(target, 0, path) : 0;

    return (id && fs_stat(target, id, &record)) ? (record.size + 1023) / 1024 : 0;

}

static void sendpackages(unsigned int wm)
{

    char list[PACKAGELISTSIZE];
    unsigned int count = system_feed(0, 0, list, PACKAGELISTSIZE, "ls \"%s\"", config_getstring("package-list"));
    unsigned int i;

    for (i = 0; npackages < PACKAGES && getline(list, count, i, packages[npackages], RECORD_NAMESIZE + 1); i++)
    {

        unsigned int length = cstring_length(packages[npackages]);

        /* ls lists directories too, with a slash */
        if (length && packages[npackages][length - 1] != '/')
        {

            selected[npackages] = 1;
            sizes[npackages] = getsize(packages[npackages]);

            sendpackage(wm, npackages);

            npackages++;

        }

    }

}

static void onmain(struct message *message)
{

    unsigned int wm = channel_lookup(config_getstring("wm-service"));

    if (wm)
    {

        char *alfi = "initrd:data/wutils/alfi/winstall.alfi";

        channel_send(wm, MESSAGE_TYPE_WMRENDERFILE, cstring_length_zero(alfi), alfi);
        sendvolumes(wm);
        sendpackages(wm);
        setmode(wm, "install", nvolumes);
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
        unsigned int index = (key.length) ? cstring_read_value(key.start, key.length, 10) : VOLUMES + PACKAGES;

        if (line_iskind(data, length, "bootvolume"))
        {

            if (!busy && index < nvolumes)
                bootvolume = index;

        }

        else if (line_iskind(data, length, "rootvolume"))
        {

            if (!busy && index < nvolumes)
                rootvolume = index;

        }

        else if (line_iskind(data, length, "package"))
        {

            if (!busy && index < npackages)
            {

                selected[index] = !selected[index];

                sendpackage(message->source, index);

            }

        }

        else if (line_iskind(data, length, "install"))
        {

            if (!busy && nvolumes)
                install(message->source);

        }

        else if (line_iskind(data, length, "progressclose"))
        {

            if (!busy)
                closeprogress(message->source);

        }

        else if (line_iskind(data, length, "close"))
        {

            if (!busy)
                channel_close();

        }

        else if (line_iskind(data, length, "update"))
        {

            if (!busy && nvolumes)
                system_run(0, "initrd:bin/wupdate -boot \"%s:\" -volume \"%s:\" &", volumes[bootvolume], volumes[rootvolume]);

        }

    }

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_WMEVENT, onwmevent);

}

