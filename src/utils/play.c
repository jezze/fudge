#include <fudge.h>
#include <abi.h>

static unsigned int event;

static void senddata(unsigned int source, struct message *message)
{

    if (event == MESSAGE_TYPE_NOTIFY)
        channel_notify(source, MESSAGE_NOTIFY_ERROR, "%w", message->data, &message->length);
    else
        channel_forward(source, event, message);

}

static void onpath(struct message *message)
{

    unsigned int target;
    unsigned int id;
    char data[MESSAGE_SIZE];
    unsigned int header[2];
    unsigned int offset = 0;

    event = config_getdecimal("event");

    if (!event || event == MESSAGE_TYPE_DATA || event == MESSAGE_TYPE_NOTIFY)
    {

        event = (event) ? event : MESSAGE_TYPE_DATA;

        fs_read_each(message->source, message->data, senddata);

        return;

    }

    target = fs_auth(message->data);
    id = (target) ? fs_walk(target, 0, message->data) : 0;

    if (!id)
    {

        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Path not found: %s\n", message->data);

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

