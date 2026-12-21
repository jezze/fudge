#include <fudge.h>
#include <abi.h>

static void onpath(struct message *message)
{

    struct message_path *path = message_validate(MESSAGE_TYPE_PATH, message->data, message->length);

    if (path)
    {

        if (path->id)
        {

            struct record record;

            if (fs_stat(path->target, path->id, &record))
            {

                channel_send_fmt(message->source, MESSAGE_TYPE_DATA, "{\n");
                channel_send_fmt(message->source, MESSAGE_TYPE_DATA, "  id \"%u\"\n", &record.id);
                channel_send_fmt(message->source, MESSAGE_TYPE_DATA, "  name \"%w\"\n", record.name, &record.length);
                channel_send_fmt(message->source, MESSAGE_TYPE_DATA, "  type \"%s\"\n", (record.type == RECORD_TYPE_DIRECTORY) ? "directory" : "file");
                channel_send_fmt(message->source, MESSAGE_TYPE_DATA, "  size \"%u\"\n", &record.size);
                channel_send_fmt(message->source, MESSAGE_TYPE_DATA, "}\n");

            }

        }

        else
        {

            channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Path not found: %s\n", path->path);

        }

    }

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_PATH, onpath);

}

