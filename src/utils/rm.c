#include <fudge.h>
#include <abi.h>

static void onpath(struct message *message)
{

    char *path = message->data;
    unsigned int length = cstring_length(path);
    unsigned int target;

    if (length && path[length - 1] == '/')
        path[length - 1] = '\0';

    target = fs_auth(path);

    if (target)
    {

        unsigned int id = fs_walk(target, 0, path);

        if (id)
        {

            if (!fs_remove(target, fs_walkparent(target, path), id))
                channel_send_fmt(message->source, MESSAGE_TYPE_ERROR, "File could not be removed: %s\n", path);

        }

        else
        {

            channel_send_fmt(message->source, MESSAGE_TYPE_ERROR, "Path not found: %s\n", path);

        }

    }

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_PATH, onpath);

}

