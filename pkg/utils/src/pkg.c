#include <fudge.h>
#include <abi.h>

#define LINESIZE                        256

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

static void addrecord(unsigned int source, char *name, unsigned int base, char *volume)
{

    unsigned int length = cstring_length(volume);
    char *separator = (fs_dirlength(volume) == length) ? "" : "/";
    char path[MESSAGE_PATHSIZE];

    cstring_write_fmt(path, MESSAGE_PATHSIZE, 0, "%s%sdata\\0", volume, separator);
    createdirectory(path);
    cstring_write_fmt(path, MESSAGE_PATHSIZE, 0, "%s%sdata/pkg\\0", volume, separator);
    createdirectory(path);
    cstring_write_fmt(path, MESSAGE_PATHSIZE, 0, "%s%sdata/pkg/%w\\0", volume, separator, name, &base);

    if (!exists(path, RECORD_TYPE_NORMAL) && !create(path, RECORD_TYPE_NORMAL))
        channel_notify(source, MESSAGE_NOTIFY_ERROR, "File could not be created: %s\n", path);

}

static unsigned int getbase(char *name)
{

    unsigned int length = cstring_length(name);

    return (length > 4 && cstring_match(name + length - 4, ".pkg")) ? length - 4 : 0;

}

static void install(unsigned int source, char *package, char *volume)
{

    char *name = package + fs_dirlength(package);
    unsigned int base = getbase(name);

    if (exists(package, RECORD_TYPE_NORMAL))
    {

        if (exists(volume, RECORD_TYPE_DIRECTORY))
        {

            char temp[MESSAGE_PATHSIZE];

            cstring_write_fmt(temp, MESSAGE_PATHSIZE, 0, "mem:%w.tar\\0", name, &base);
            removefile(temp);
            system_run(0, "zip \"%s\" mem:", package);

            if (exists(temp, RECORD_TYPE_NORMAL))
            {

                if (system_run(source, "tar \"%s\" \"%s\"", temp, volume))
                    addrecord(source, name, base, volume);

            }

            else
            {

                channel_notify(source, MESSAGE_NOTIFY_ERROR, "Package could not be unpacked: %s\n", package);

            }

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

static void installname(unsigned int source, char *name, char *volume)
{

    char *repository = config_getstring("repository");
    char release[LINESIZE];

    getrelease(release);

    if (cstring_length(release) && release[0] != '/')
    {

        if (system_run(source, "fetch -url \"%s/files/%s/index.mq\" -output mem:pkg-index.mq", repository, release))
        {

            char check[LINESIZE];

            terminate(check, system_feed(0, 0, check, LINESIZE, "mq -query \".files[path=pkg/%s.pkg]\" -format \"-size {size} -sha256 {sha256}\" mem:pkg-index.mq", name));

            if (cstring_length(check))
            {

                char package[MESSAGE_PATHSIZE];

                cstring_write_fmt(package, MESSAGE_PATHSIZE, 0, "mem:%s.pkg\\0", name);

                if (system_run(source, "fetch -url \"%s/files/%s/pkg/%s.pkg\" -output \"%s\" %s", repository, release, name, package, check))
                    install(source, package, volume);

                removefile(package);

            }

            else
            {

                channel_notify(source, MESSAGE_NOTIFY_ERROR, "No package %s in %s\n", name, release);

            }

            removefile("mem:pkg-index.mq");

        }

    }

    else
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "This build has no release, choose one with -release <version>/<config>\n");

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

    else
    {

        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Usage: pkg -install <name>|<package>.pkg [-volume <volume>] [-release <version>/<config>]\n");

    }

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

