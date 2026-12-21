#include <fudge.h>
#include <abi.h>
#include <hash.h>

static struct sha1 sum;

static void ondata(struct message *message)
{

    sha1_read(&sum, message->data, message->length);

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
                sha1_read(&sum, data, count);

        }

        else
        {

            channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Path not found: %s\n", path->path);

        }

    }

}

static void onterm(struct message *message)
{

    unsigned char digest[20];
    char output[40];
    unsigned int l = 40;
    unsigned int i;

    sha1_write(&sum, digest);

    for (i = 0; i < 20; i++)
        cstring_write_value(output, 40, digest[i], 16, 2, i * 2);

    channel_send_fmt(message->source, MESSAGE_TYPE_DATA, "%w\n", output, &l);

}

void init(void)
{

    sha1_init(&sum);
    channel_bind(MESSAGE_TYPE_DATA, ondata);
    channel_bind(MESSAGE_TYPE_PATH, onpath);
    channel_bind(MESSAGE_TYPE_TERM, onterm);

}

