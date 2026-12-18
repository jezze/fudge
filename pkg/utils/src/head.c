#include <fudge.h>
#include <abi.h>

static unsigned int lines;

static void output(unsigned int source, char *data, unsigned int count)
{

    unsigned int max = config_getdecimal("n");
    unsigned int i;

    for (i = 0; i < count && lines < max; i++)
    {

        if (data[i] == '\n')
            lines++;

    }

    if (i)
        channel_send(source, MESSAGE_TYPE_DATA, i, data);

}

static void ondata(struct message *message)
{

    output(message->source, message->data, message->length);

}

static void onpath(struct message *message)
{

    unsigned int target = fs_auth(message->data);
    unsigned int id = (target) ? fs_walk(target, 0, message->data) : 0;
    char data[MESSAGE_SIZE];
    unsigned int offset;
    unsigned int count;

    lines = 0;

    if (!id)
    {

        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Path not found: %s\n", message->data);

        return;

    }

    for (offset = 0; (count = fs_read(target, id, data, MESSAGE_SIZE, offset)); offset += count)
        output(message->source, data, count);

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_DATA, ondata);
    channel_bind(MESSAGE_TYPE_PATH, onpath);

}

