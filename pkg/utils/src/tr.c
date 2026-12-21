#include <fudge.h>
#include <abi.h>

static char from;
static char to;

static char parsechar(char *s)
{

    if (s[0] == '\\')
    {

        switch (s[1])
        {

        case 'n':
            return '\n';

        case 't':
            return '\t';

        case '0':
            return '\0';

        default:
            return s[1];

        }

    }

    else
    {

        return s[0];

    }

}

static void replace(char *buffer, unsigned int count)
{

    unsigned int i;

    for (i = 0; i < count; i++)
    {

        if (buffer[i] == from)
            buffer[i] = to;

    }

}

static void ondata(struct message *message)
{

    replace(message->data, message->length);
    channel_forward(message->source, MESSAGE_TYPE_DATA, message);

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
            {

                replace(data, count);
                channel_send(message->source, MESSAGE_TYPE_DATA, count, data);

            }

        }

        else
        {

            channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Path not found: %s\n", path->path);

        }

    }

}

static void onmain(struct message *message)
{

    from = parsechar(config_getstring("f"));
    to = parsechar(config_getstring("t"));

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_DATA, ondata);
    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_PATH, onpath);

}

