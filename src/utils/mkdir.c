#include <fudge.h>
#include <abi.h>

#define PATHSIZE                        1024

static unsigned int paths;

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
        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Usage: mkdir <path>...\n");

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_PATH, onpath);
    channel_bind(MESSAGE_TYPE_TERM, onterm);

}

