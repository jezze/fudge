#include <fudge.h>
#include <abi.h>

static void onpath(struct message *message)
{

    unsigned int event = config_getdecimal("event");
    unsigned int target = fs_auth(message->data);
    unsigned int id = (target) ? fs_walk(target, 0, message->data) : 0;
    char data[MESSAGE_SIZE];
    unsigned int header[2];
    unsigned int offset = 0;
    unsigned int count;

    if (!id)
    {

        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Path not found: %s\n", message->data);

        return;

    }

    if (!event || event == MESSAGE_TYPE_DATA || event == MESSAGE_TYPE_NOTIFY)
    {

        for (offset = 0; (count = fs_read(target, id, data, MESSAGE_SIZE, offset)); offset += count)
        {

            if (event == MESSAGE_TYPE_NOTIFY)
                channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "%w", data, &count);
            else
                channel_send(message->source, MESSAGE_TYPE_DATA, count, data);

        }

        return;

    }

    while (fs_read_full(target, id, header, 8, offset) == 8 && header[1] <= MESSAGE_SIZE)
    {

        if (fs_read_full(target, id, data, header[1], offset + 8) != header[1])
            break;

        channel_send(message->source, event, header[1], data);

        offset += 8 + header[1];

    }

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_PATH, onpath);

}

