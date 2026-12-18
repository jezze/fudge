#include <fudge.h>
#include <abi.h>

static unsigned int paths;

static void onpath(struct message *message)
{

    char *path = message->data;
    unsigned int target = fs_auth(path);

    paths++;

    if (!target)
    {

        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Path not found: %s\n", path);

    }

    else if (!fs_walk(target, 0, path))
    {

        unsigned int parent = fs_walkparent(target, path);
        char *name = path + fs_dirlength(path);

        if (!parent)
            channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Path not found: %s\n", path);
        else if (!cstring_length(name) || !fs_create(target, parent, RECORD_TYPE_NORMAL, name, cstring_length(name)))
            channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "File could not be created: %s\n", path);

    }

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

