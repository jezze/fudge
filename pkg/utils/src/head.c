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

    struct message_path *path = message_validate(MESSAGE_TYPE_PATH, message->data, message->length);

    lines = 0;

    if (path)
    {

        char data[MESSAGE_SIZE];
        unsigned int offset;
        unsigned int count;

        if (!path->id)
        {

            channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Path not found: %s\n", path->path);

            return;

        }

        for (offset = 0; (count = fs_read(path->target, path->id, data, MESSAGE_SIZE, offset)); offset += count)
            output(message->source, data, count);

    }

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_DATA, ondata);
    channel_bind(MESSAGE_TYPE_PATH, onpath);

}

