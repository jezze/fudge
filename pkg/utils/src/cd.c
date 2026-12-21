#include <fudge.h>
#include <abi.h>

static void onpath(struct message *message)
{

    struct message_path *path = message_validate(MESSAGE_TYPE_PATH, message->data, message->length);

    if (path)
    {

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
                char pwd[MESSAGE_PATHSIZE];

                cstring_write_fmt(pwd, MESSAGE_PATHSIZE, 0, "%s%s\\0", path->path, slash);
                fs_sendpwd(message->source, pwd);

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

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_PATH, onpath);

}

