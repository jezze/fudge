#include <fudge.h>
#include <abi.h>
#include <binary.h>

#define NAMESIZE                        64

static char mapdata[4096];
static unsigned int mapcount;
static unsigned int width;

static unsigned int marksymbols(char from, char to)
{

    unsigned int offset = 0;
    unsigned int total = 0;
    unsigned int i;

    for (i = 0; (offset = buffer_eachbyte(mapdata, mapcount, '\n', offset)); i = offset)
    {

        if (mapdata[i + width + 1] == from)
        {

            mapdata[i + width + 1] = to;

            total++;

        }

    }

    return total;

}

static void onpath(struct message *message)
{

    struct message_path *argument = message_validate(MESSAGE_TYPE_PATH, message->data, message->length);

    if (argument)
    {

        char copyname[NAMESIZE];
        char mapname[NAMESIZE];
        unsigned int target;
        unsigned int id;
        char *path;
        char *name;

        path = argument->path;
        name = path + fs_dirlength(path);

        cstring_write_fmt(copyname, NAMESIZE, 0, "mem:%s\\0", name);
        cstring_write_fmt(mapname, NAMESIZE, 0, "mem:%s.map\\0", name);

        target = fs_auth(copyname);
        id = (target) ? fs_walk(target, 0, copyname) : 0;
        mapcount = (id) ? fs_read_path(mapname, mapdata, 4096) : 0;

        if (!mapcount || !marksymbols('L', 'X'))
            channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Not loaded: %s\n", path);
        else if (call_unload(target, id) == MESSAGE_OK)
            fs_write(target, fs_walk(target, 0, mapname), mapdata, mapcount, 0);

    }

}

void init(void)
{

    width = sizeof (void *) * 2;

    channel_bind(MESSAGE_TYPE_PATH, onpath);

}

