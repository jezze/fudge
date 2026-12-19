#include <fudge.h>
#include <abi.h>

static unsigned int paths;

static void onpath(struct message *message)
{

    struct message_path *path = message_validate(MESSAGE_TYPE_PATH, message->data, message->length);

    if (!path)
        return;

    paths++;

    if (!path->target)
    {

        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Path not found: %s\n", path->path);

    }

    else if (!path->id)
    {

        char *name = path->path + fs_dirlength(path->path);

        if (!path->parent)
            channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Path not found: %s\n", path->path);
        else if (!cstring_length(name) || !fs_create(path->target, path->parent, RECORD_TYPE_NORMAL, name, cstring_length(name)))
            channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "File could not be created: %s\n", path->path);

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

