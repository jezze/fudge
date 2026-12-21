#include <fudge.h>
#include <abi.h>

#define BUFFER_SIZE                     0x10000

static char buffer[BUFFER_SIZE];
static unsigned int start;
static unsigned int length;

static char getbyte(unsigned int offset)
{

    return buffer[(start + offset) % BUFFER_SIZE];

}

static void store(char *b, unsigned int count)
{

    unsigned int i;

    for (i = 0; i < count; i++)
    {

        buffer[(start + length) % BUFFER_SIZE] = b[i];

        if (length < BUFFER_SIZE)
            length++;
        else
            start = (start + 1) % BUFFER_SIZE;

    }

}

static void flush(unsigned int source)
{

    unsigned int max = config_getdecimal("n");
    unsigned int lines = 0;
    unsigned int offset = length;

    if (max && offset && getbyte(offset - 1) == '\n')
        offset--;

    while (max && offset > 0)
    {

        if (getbyte(offset - 1) == '\n' && ++lines == max)
            break;

        offset--;

    }

    while (offset < length)
    {

        unsigned int index = (start + offset) % BUFFER_SIZE;
        unsigned int count = length - offset;

        if (count > BUFFER_SIZE - index)
            count = BUFFER_SIZE - index;

        if (count > MESSAGE_SIZE)
            count = MESSAGE_SIZE;

        channel_send(source, MESSAGE_TYPE_DATA, count, buffer + index);

        offset += count;

    }

    start = 0;
    length = 0;

}

static void ondata(struct message *message)
{

    store(message->data, message->length);

}

static void onpath(struct message *message)
{

    struct message_path *path = message_validate(MESSAGE_TYPE_PATH, message->data, message->length);

    if (path)
    {

        if (path->id)
        {

            char data[MESSAGE_SIZE];
            unsigned int offset;
            unsigned int count;

            for (offset = 0; (count = fs_read(path->target, path->id, data, MESSAGE_SIZE, offset)); offset += count)
                store(data, count);

            flush(message->source);

        }

        else
        {

            channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Path not found: %s\n", path->path);

        }

    }

}

static void onterm(struct message *message)
{

    flush(message->source);

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_DATA, ondata);
    channel_bind(MESSAGE_TYPE_PATH, onpath);
    channel_bind(MESSAGE_TYPE_TERM, onterm);

}

