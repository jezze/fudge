#include <fudge.h>
#include <abi.h>

static void onpath(struct message *message)
{

    struct message_path *path = message_validate(MESSAGE_TYPE_PATH, message->data, message->length);

    if (path)
    {

        unsigned int event = config_getdecimal("event");

        if (path->id)
        {

            char data[MESSAGE_SIZE];
            unsigned int offset = 0;
            unsigned int count;

            if (event && event != MESSAGE_TYPE_DATA && event != MESSAGE_TYPE_NOTIFY)
            {

                unsigned int header[2];

                while (fs_read_full(path->target, path->id, header, 8, offset) == 8 && header[1] <= MESSAGE_SIZE)
                {

                    if (fs_read_full(path->target, path->id, data, header[1], offset + 8) != header[1])
                        break;

                    channel_send(message->source, event, header[1], data);

                    offset += 8 + header[1];

                }

            }

            else
            {

                for (offset = 0; (count = fs_read(path->target, path->id, data, MESSAGE_SIZE, offset)); offset += count)
                {

                    if (event == MESSAGE_TYPE_NOTIFY)
                        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "%w", data, &count);
                    else
                        channel_send(message->source, MESSAGE_TYPE_DATA, count, data);

                }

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

