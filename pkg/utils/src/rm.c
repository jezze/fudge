#include <fudge.h>
#include <abi.h>

static void onpath(struct message *message)
{

    struct message_path *path = message_validate(MESSAGE_TYPE_PATH, message->data, message->length);

    if (path)
    {

        if (path->target)
        {

            if (path->id)
            {

                if (!fs_remove(path->target, path->parent, path->id))
                    channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "File could not be removed: %s\n", path->path);

            }

            else
            {

                channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Path not found: %s\n", path->path);

            }

        }

    }

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_PATH, onpath);

}

