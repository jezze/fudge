#include <fudge.h>
#include <abi.h>

static unsigned int page;

static void print(unsigned int source, unsigned char *b, unsigned int count)
{

    unsigned int i;

    for (i = 0; i < count; i += 16)
    {

        char data[120];
        unsigned int offset = 0;
        unsigned int j;

        offset += cstring_write_fmt(data, 120, offset, "%H8u  ", &page);

        for (j = i; j < i + 16; j++)
        {

            if (j < count)
                offset += cstring_write_fmt(data, 120, offset, "%H2c ", &b[j]);
            else
                offset += cstring_write_fmt(data, 120, offset, "   ");

        }

        offset += cstring_write_fmt(data, 120, offset, " |");

        for (j = i; j < i + 16; j++)
        {

            if (j < count)
            {

                char c = b[j];

                if (!(c >= 0x20 && c <= 0x7e))
                    c = ' ';

                offset += buffer_write(data, 120, &c, 1, offset);

            }

            else
            {

                offset += cstring_write_fmt(data, 120, offset, " ");

            }

        }

        offset += cstring_write_fmt(data, 120, offset, "|\n");
        page += 16;

        channel_send(source, MESSAGE_TYPE_DATA, offset, data);

    }

}

static void ondata(struct message *message)
{

    print(message->source, message->data, message->length);

}

static void onpath(struct message *message)
{

    struct message_path *path = message_validate(MESSAGE_TYPE_PATH, message->data, message->length);

    page = 0;

    if (path)
    {

        if (path->id)
        {

            unsigned char data[MESSAGE_SIZE];
            unsigned int offset;
            unsigned int count;

            for (offset = 0; (count = fs_read(path->target, path->id, data, MESSAGE_SIZE, offset)); offset += count)
                print(message->source, data, count);

        }

        else
        {

            channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Path not found: %s\n", path->path);

        }

    }

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_DATA, ondata);
    channel_bind(MESSAGE_TYPE_PATH, onpath);

}

