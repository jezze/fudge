#include <fudge.h>
#include <abi.h>

#define PATHSIZE                        1024

static unsigned int paths;

static unsigned int isdirectory(unsigned int target, unsigned int id)
{

    struct record record;

    return fs_stat(target, id, &record) && record.type == RECORD_TYPE_DIRECTORY;

}

static unsigned int makeparents(unsigned int target, char *path, unsigned int length)
{

    unsigned int parent = fs_walk(target, 0, "");
    unsigned int start = buffer_eachbyte(path, length, ':', 0);

    while (start < length)
    {

        unsigned int end = buffer_eachbyte(path + start, length - start, '/', 0);
        unsigned int count = (end) ? end - 1 : length - start;

        if (count)
        {

            char component[RECORD_NAMESIZE];
            unsigned int id;

            if (count >= RECORD_NAMESIZE)
                return 0;

            buffer_write(component, RECORD_NAMESIZE, path + start, count, 0);

            component[count] = '\0';
            id = fs_walk(target, parent, component);

            if (!id)
                id = fs_create(target, parent, RECORD_TYPE_DIRECTORY, component, count);

            if (!id || !isdirectory(target, id))
                return 0;

            parent = id;

        }

        start += count + 1;

    }

    return parent;

}

static void makedirectory(unsigned int source, char *input)
{

    char path[PATHSIZE];
    unsigned int length = buffer_write(path, PATHSIZE - 1, input, cstring_length(input), 0);
    unsigned int target;
    unsigned int parent;
    char *name;

    while (length > 1 && path[length - 1] == '/' && path[length - 2] != ':')
        length--;

    path[length] = '\0';
    target = fs_auth(path);
    name = path + fs_dirlength(path);

    if (!target || !cstring_length(name))
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Path not found: %s\n", path);

        return;

    }

    if (cstring_match(config_getstring("parents"), "on"))
    {

        if (!makeparents(target, path, length))
            channel_notify(source, MESSAGE_NOTIFY_ERROR, "Directory could not be created: %s\n", path);

        return;

    }

    if (fs_walk(target, 0, path))
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Path already exists: %s\n", path);

        return;

    }

    parent = fs_walkparent(target, path);

    if (!parent)
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Path not found: %s\n", path);

        return;

    }

    if (!fs_create(target, parent, RECORD_TYPE_DIRECTORY, name, cstring_length(name)))
        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Directory could not be created: %s\n", path);

}

static void onpath(struct message *message)
{

    paths++;

    makedirectory(message->source, message->data);

}

static void onterm(struct message *message)
{

    if (!paths)
        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Usage: mkdir [-parents on] <path>...\n");

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_PATH, onpath);
    channel_bind(MESSAGE_TYPE_TERM, onterm);

}

