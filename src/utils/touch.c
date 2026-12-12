#include <fudge.h>
#include <abi.h>

static unsigned int paths;

static void touch(unsigned int source, char *path)
{

    unsigned int target = fs_auth(path);
    char *name = path + fs_dirlength(path);

    if (!target)
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Path not found: %s\n", path);

        return;

    }

    if (!fs_walk(target, 0, path))
    {

        unsigned int parent;

        parent = fs_walkparent(target, path);

        if (!parent)
        {

            channel_notify(source, MESSAGE_NOTIFY_ERROR, "Path not found: %s\n", path);

            return;

        }

        if (!cstring_length(name) || !fs_create(target, parent, RECORD_TYPE_NORMAL, name, cstring_length(name)))
            channel_notify(source, MESSAGE_NOTIFY_ERROR, "File could not be created: %s\n", path);

    }

}

static void onpath(struct message *message)
{

    paths++;

    touch(message->source, message->data);

}

static void onterm(struct message *message)
{

    if (!paths)
        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Usage: touch <path>\n");

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_PATH, onpath);
    channel_bind(MESSAGE_TYPE_TERM, onterm);

}

