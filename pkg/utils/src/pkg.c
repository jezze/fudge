#include <fudge.h>
#include <abi.h>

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

static void install(unsigned int source, char *package, char *volume)
{

    char *name = package + fs_dirlength(package);
    unsigned int length = cstring_length(name);
    unsigned int base = (length > 4) ? length - 4 : 0;

    if (base && cstring_match(name + base, ".pkg"))
    {

        if (exists(package, RECORD_TYPE_NORMAL))
        {

            if (exists(volume, RECORD_TYPE_DIRECTORY))
            {

                char temp[MESSAGE_PATHSIZE];

                cstring_write_fmt(temp, MESSAGE_PATHSIZE, 0, "mem:%w.tar\\0", name, &base);
                removefile(temp);
                system_run(0, "zip \"%s\" mem:", package);

                if (exists(temp, RECORD_TYPE_NORMAL))
                    system_run(source, "tar \"%s\" \"%s\"", temp, volume);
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

    }

    else
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Name does not end with .pkg: %s\n", package);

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

                install(message->source, package, volume);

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

        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Usage: pkg -install <package>.pkg [-volume <volume>]\n");

    }

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

