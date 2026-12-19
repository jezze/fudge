#include <fudge.h>
#include <abi.h>

static void onpath(struct message *message)
{

    struct message_path *path = message_validate(MESSAGE_TYPE_PATH, message->data, message->length);

    if (!path)
        return;

    if (path->target)
    {

        struct record record;

        if (path->id && fs_stat(path->target, path->id, &record) && record.type != RECORD_TYPE_DIRECTORY)
        {

            channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Not a directory: %s\n", path->path);

        }

        else if (path->id)
        {

            unsigned int length = cstring_length(path->path);
            char *slash = (length && path->path[length - 1] != '/' && path->path[length - 1] != ':') ? "/" : "";

            channel_send_fmt(message->source, MESSAGE_TYPE_CONFIG, "{ pwd \"%s%s\" }", path->path, slash);

        }

        else
        {

            channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Directory not found: %s\n", path->path);

        }

    }

    else
    {

        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Service not found: %s\n", path->path);

    }

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_PATH, onpath);

}

