#include <fudge.h>
#include <abi.h>

#define LINESIZE                        256
#define LISTSIZE                        2048
#define BOOTFILES                       3
#define INDEX                           "mem:pkg-index.mq"

static struct bootfile {char *name; char *temp;} bootfiles[BOOTFILES] = {
    {"fudge", "mem:pkg-fudge"},
    {"fudge.cpio", "mem:pkg-fudge.cpio"},
    {"bin/init", "mem:pkg-init"}
};
static char list[LISTSIZE];
static struct step {unsigned int number; unsigned int total;} step;

static unsigned int exists(char *path, unsigned int type)
{

    unsigned int target = fs_auth(path);
    unsigned int id = (target) ? fs_walk(target, 0, path) : 0;
    struct record record;

    return id && fs_stat(target, id, &record) && record.type == type;

}

static void removefile(char *path)
{

    unsigned int target = fs_auth(path);
    unsigned int parent = (target) ? fs_walkparent(target, path) : 0;
    unsigned int id = (parent) ? fs_walk(target, 0, path) : 0;

    if (id)
        fs_remove(target, parent, id);

}

static unsigned int create(char *path, unsigned int type)
{

    char *name = path + fs_dirlength(path);
    unsigned int target = fs_auth(path);
    unsigned int parent = (target) ? fs_walkparent(target, path) : 0;

    return (parent) ? fs_create(target, parent, type, name, cstring_length(name)) : 0;

}

static void createdirectory(char *path)
{

    if (!exists(path, RECORD_TYPE_DIRECTORY))
        create(path, RECORD_TYPE_DIRECTORY);

}

static char *getprogress(void)
{

    return (cstring_length(config_getstring("progress"))) ? "-progress 1" : "";

}

static void showstep(unsigned int source, char *action, char *name, unsigned int size)
{

    unsigned int kilobytes = (size + 1023) / 1024;

    channel_send_fmt(source, MESSAGE_TYPE_DATA, "step action \"%s\" name \"%s\" size \"%u\" number \"%u\" total \"%u\"\n", action, name, &kilobytes, &step.number, &step.total);

}

static unsigned int getsize(char *path)
{

    unsigned int target = fs_auth(path);
    unsigned int id = (target) ? fs_walk(target, 0, path) : 0;
    struct record record;

    return (id && fs_stat(target, id, &record)) ? record.size : 0;

}

static unsigned int addrecord(unsigned int source, char *name, unsigned int base, char *volume)
{

    unsigned int length = cstring_length(volume);
    char *separator = (fs_dirlength(volume) == length) ? "" : "/";
    char path[MESSAGE_PATHSIZE];

    cstring_write_fmt(path, MESSAGE_PATHSIZE, 0, "%s%sdata\\0", volume, separator);
    createdirectory(path);
    cstring_write_fmt(path, MESSAGE_PATHSIZE, 0, "%s%sdata/pkg\\0", volume, separator);
    createdirectory(path);
    cstring_write_fmt(path, MESSAGE_PATHSIZE, 0, "%s%sdata/pkg/%w\\0", volume, separator, name, &base);

    if (exists(path, RECORD_TYPE_NORMAL) || create(path, RECORD_TYPE_NORMAL))
        return 1;

    channel_notify(source, MESSAGE_NOTIFY_ERROR, "File could not be created: %s\n", path);

    return 0;

}

static unsigned int getbase(char *name)
{

    unsigned int length = cstring_length(name);

    return (length > 4 && cstring_match(name + length - 4, ".pkg")) ? length - 4 : 0;

}

static unsigned int install(unsigned int source, char *package, char *volume)
{

    char *name = package + fs_dirlength(package);
    unsigned int base = getbase(name);
    unsigned int ok = 0;

    if (exists(package, RECORD_TYPE_NORMAL))
    {

        if (exists(volume, RECORD_TYPE_DIRECTORY))
        {

            char temp[MESSAGE_PATHSIZE];

            cstring_write_fmt(temp, MESSAGE_PATHSIZE, 0, "mem:%w.tar\\0", name, &base);
            removefile(temp);
            system_run(0, "zip \"%s\" mem:", package);

            if (exists(temp, RECORD_TYPE_NORMAL))
                ok = system_run(source, "tar \"%s\" \"%s\" %s", temp, volume, getprogress()) && addrecord(source, name, base, volume);
            else
                channel_notify(source, MESSAGE_NOTIFY_ERROR, "Package could not be unpacked: %s\n", package);

            removefile(temp);

        }

        else
        {

            channel_notify(source, MESSAGE_NOTIFY_ERROR, "Volume not found: %s\n", volume);

        }

    }

    else
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Package not found: %s\n", package);

    }

    return ok;

}

static void terminate(char *line, unsigned int count)
{

    unsigned int length = buffer_findbyte(line, count, '\n');

    line[(length < LINESIZE) ? length : LINESIZE - 1] = '\0';

}

static void getrelease(char *release)
{

    char *option = config_getstring("release");

    if (cstring_length(option))
        cstring_write_fmt(release, LINESIZE, 0, "%s\\0", option);
    else
        terminate(release, system_feed(0, 0, release, LINESIZE, "mq -query . -format \"{version}/{config}\" \"%s\"", config_getstring("version")));

}

static unsigned int hasrelease(unsigned int source, char *release)
{

    if (cstring_length(release) && release[0] != '/')
        return 1;

    channel_notify(source, MESSAGE_NOTIFY_ERROR, "This build has no release, choose one with -release <version>/<config>\n");

    return 0;

}

static unsigned int fetchindex(unsigned int source, char *directory, char *name)
{

    return system_run(source, "fetch -url \"%s/%s/%s/index.mq\" -output " INDEX, config_getstring("repository"), directory, name);

}

static unsigned int fetchfile(unsigned int source, char *release, char *name, char *label, char *path)
{

    char check[LINESIZE];

    terminate(check, system_feed(0, 0, check, LINESIZE, "mq -query \".files[path=%s]\" -format \"-size {size} -sha256 {sha256}\" " INDEX, name));

    if (cstring_length(check))
    {

        char *digits = check + cstring_length("-size ");
        unsigned int size = cstring_read_value(digits, buffer_findbyte(digits, cstring_length(digits), ' '), 10);

        if (cstring_length(getprogress()))
        {

            showstep(source, "Downloading", label, size);

        }

        else
        {

            size = (size + 1023) / 1024;

            channel_send_fmt(source, MESSAGE_TYPE_DATA, "Fetching %s (%u KB)\n", name, &size);

        }

        return system_run(source, "fetch -url \"%s/files/%s/%s\" -output \"%s\" %s %s", config_getstring("repository"), release, name, path, check, getprogress());

    }

    channel_notify(source, MESSAGE_NOTIFY_ERROR, "No %s in %s\n", name, release);

    return 0;

}

static unsigned int fetchpackage(unsigned int source, char *release, char *name, char *path)
{

    char file[MESSAGE_PATHSIZE];

    cstring_write_fmt(file, MESSAGE_PATHSIZE, 0, "pkg/%s.pkg\\0", name);
    cstring_write_fmt(path, MESSAGE_PATHSIZE, 0, "mem:%s.pkg\\0", name);

    return fetchfile(source, release, file, name, path);

}

static void installname(unsigned int source, char *name, char *volume)
{

    char release[LINESIZE];

    getrelease(release);

    if (hasrelease(source, release))
    {

        char package[MESSAGE_PATHSIZE];

        if (fetchindex(source, "files", release) && fetchpackage(source, release, name, package))
        {

            install(source, package, volume);
            removefile(package);

        }

        removefile(INDEX);

    }

}

static unsigned int getname(unsigned int count, unsigned int index, char *name)
{

    char *line = buffer_tindex(list, count, '\n', index);

    if (line && line < list + count)
    {

        unsigned int length = buffer_findbyte(line, list + count - line, '\n');

        name[buffer_write(name, RECORD_NAMESIZE, line, length, 0)] = '\0';

        return length;

    }

    return 0;

}

static unsigned int listpackages(char *volume)
{

    unsigned int count = system_feed(0, 0, list, LISTSIZE, "ls \"%sdata/pkg\"", volume);
    unsigned int total = 0;
    unsigned int offset;
    unsigned int length;

    /* ls lists directories too, with a slash */
    for (offset = 0; offset < count; offset += length)
    {

        length = buffer_findbyte(list + offset, count - offset, '\n') + 1;

        if (length > 1 && offset + length <= count && list[offset + length - 2] != '/')
        {

            unsigned int i;

            for (i = 0; i < length; i++)
                list[total++] = list[offset + i];

        }

    }

    return total;

}

static void startsteps(unsigned int count)
{

    char name[RECORD_NAMESIZE + 1];

    step.number = 0;

    for (step.total = 0; getname(count, step.total, name); step.total++);

}

static unsigned int fetchall(unsigned int source, char *release, unsigned int count)
{

    char name[RECORD_NAMESIZE + 1];
    unsigned int ok = 1;
    unsigned int i;

    startsteps(count);

    for (i = 0; ok && i < BOOTFILES; i++)
        ok = fetchfile(source, release, bootfiles[i].name, bootfiles[i].name, bootfiles[i].temp);

    for (i = 0; ok && getname(count, i, name); i++)
    {

        char package[MESSAGE_PATHSIZE];

        step.number++;

        ok = fetchpackage(source, release, name, package);

    }

    return ok;

}

static void removeall(unsigned int count)
{

    char name[RECORD_NAMESIZE + 1];
    unsigned int i;

    for (i = 0; i < BOOTFILES; i++)
        removefile(bootfiles[i].temp);

    for (i = 0; getname(count, i, name); i++)
    {

        char package[MESSAGE_PATHSIZE];

        cstring_write_fmt(package, MESSAGE_PATHSIZE, 0, "mem:%s.pkg\\0", name);
        removefile(package);

    }

}

static unsigned int writerelease(unsigned int source, char *path, char *release)
{

    unsigned int length = cstring_length(release);
    unsigned int id;

    removefile(path);

    id = create(path, RECORD_TYPE_NORMAL);

    if (id && fs_write(fs_auth(path), id, release, length, 0) == length)
        return 1;

    channel_notify(source, MESSAGE_NOTIFY_ERROR, "File could not be written: %s\n", path);

    return 0;

}

static unsigned int keepbootfiles(unsigned int source, char *boot)
{

    unsigned int ok = 1;
    unsigned int i;

    for (i = 0; ok && i < BOOTFILES; i++)
        ok = system_run(source, "cp \"%s%s\" \"%s%s.old\"", boot, bootfiles[i].name, boot, bootfiles[i].name);

    return ok;

}

static unsigned int replacebootfiles(unsigned int source, char *boot)
{

    unsigned int ok = 1;
    unsigned int i;

    for (i = 0; ok && i < BOOTFILES; i++)
        ok = system_run(source, "cp \"%s\" \"%s%s\"", bootfiles[i].temp, boot, bootfiles[i].name);

    return ok;

}

static unsigned int installall(unsigned int source, unsigned int count, char *volume)
{

    char name[RECORD_NAMESIZE + 1];
    unsigned int ok = 1;
    unsigned int i;

    startsteps(count);

    for (i = 0; ok && getname(count, i, name); i++)
    {

        char package[MESSAGE_PATHSIZE];

        cstring_write_fmt(package, MESSAGE_PATHSIZE, 0, "mem:%s.pkg\\0", name);

        step.number++;

        if (cstring_length(getprogress()))
            showstep(source, "Installing", name, getsize(package));

        ok = install(source, package, volume);

    }

    return ok;

}

static unsigned int fetchlatest(unsigned int source, char *channel, char *running, char *latest)
{

    if (hasrelease(source, running) && fetchindex(source, channel, running + buffer_findbyte(running, cstring_length(running), '/') + 1))
    {

        terminate(latest, system_feed(0, 0, latest, LINESIZE, "mq -query . -format \"{version}/{config}\" " INDEX));

        return 1;

    }

    return 0;

}

static void showlatest(unsigned int source, char *channel)
{

    char running[LINESIZE];
    char latest[LINESIZE];

    getrelease(running);

    if (fetchlatest(source, channel, running, latest))
    {

        channel_send_fmt(source, MESSAGE_TYPE_DATA, "%s\n", latest);
        removefile(INDEX);

    }

}

static void update(unsigned int source, char *channel, char *volume)
{

    char *boot = config_getstring("boot");
    char running[LINESIZE];
    char installed[LINESIZE];
    char latest[LINESIZE];
    char path[MESSAGE_PATHSIZE];
    char old[MESSAGE_PATHSIZE];

    getrelease(running);
    cstring_write_fmt(path, MESSAGE_PATHSIZE, 0, "%sfudge.release\\0", boot);
    cstring_write_fmt(old, MESSAGE_PATHSIZE, 0, "%sfudge.old\\0", boot);

    /* without the file the disk is taken to hold what is running, an empty one is from an update that was cut off */
    if (exists(path, RECORD_TYPE_NORMAL))
        terminate(installed, fs_read_path(path, installed, LINESIZE));
    else
        cstring_write_fmt(installed, LINESIZE, 0, "%s\\0", running);

    if (!exists(boot, RECORD_TYPE_DIRECTORY))
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Volume not found: %s\n", boot);

    }

    else if (fetchlatest(source, channel, running, latest))
    {

        if (cstring_match(latest, installed))
        {

            channel_notify(source, MESSAGE_NOTIFY_INFO, (cstring_match(latest, running)) ? "Already at %s\n" : "%s is installed, restart to use it\n", latest);

        }

        else
        {

            unsigned int count = listpackages(volume);
            unsigned int keep = cstring_match(installed, running) || (cstring_length(installed) && !exists(old, RECORD_TYPE_NORMAL));

            if (fetchall(source, latest, count))
            {

                startsteps(count);

                if (cstring_length(getprogress()))
                    showstep(source, "Installing", "Boot files", 0);
                else
                    channel_send_fmt(source, MESSAGE_TYPE_DATA, "Installing %s, do not turn off\n", latest);

                if ((!keep || keepbootfiles(source, boot)) && writerelease(source, path, "") && replacebootfiles(source, boot) && installall(source, count, volume) && writerelease(source, path, latest))
                    channel_notify(source, MESSAGE_NOTIFY_INFO, "Updated to %s, restart to use it\n", latest);

            }

            removeall(count);

        }

        removefile(INDEX);

    }

}

static void onmain(struct message *message)
{

    char package[MESSAGE_PATHSIZE];
    char volume[MESSAGE_PATHSIZE];

    if (cstring_length(config_getstring("install")))
    {

        if (fs_absolute(package, MESSAGE_PATHSIZE, fs_getpwd(), config_getstring("install")) < MESSAGE_PATHSIZE - 1 && fs_absolute(volume, MESSAGE_PATHSIZE, fs_getpwd(), config_getstring("volume")) < MESSAGE_PATHSIZE - 1)
        {

            if (buffer_findbyte(package, cstring_length(package), '"') >= cstring_length(package) && buffer_findbyte(volume, cstring_length(volume), '"') >= cstring_length(volume))
            {

                if (getbase(package))
                    install(message->source, package, volume);
                else
                    installname(message->source, config_getstring("install"), volume);

            }

            else
            {

                channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Path contains a quote\n");

            }

        }

        else
        {

            channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Path too long\n");

        }

    }

    else if (cstring_length(config_getstring("update")))
    {

        update(message->source, config_getstring("update"), config_getstring("volume"));

    }

    else if (cstring_length(config_getstring("latest")))
    {

        showlatest(message->source, config_getstring("latest"));

    }

    else
    {

        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Usage: pkg -install <name>|<package>.pkg [-volume <volume>] [-release <version>/<config>] or pkg -update|-latest stable|nightly\n");

    }

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

