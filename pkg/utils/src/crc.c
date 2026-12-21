#include <fudge.h>
#include <abi.h>
#include <hash.h>

static struct crc sum;

static void ondata(struct message *message)
{

    crc_read(&sum, message->data, message->length);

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
                crc_read(&sum, data, count);

        }

        else
        {

            channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Path not found: %s\n", path->path);

        }

    }

}

static void onterm(struct message *message)
{

    unsigned int crc = crc_finalize(&sum);

    channel_send_fmt(message->source, MESSAGE_TYPE_DATA, "%u\n", &crc);

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_DATA, ondata);
    channel_bind(MESSAGE_TYPE_PATH, onpath);
    channel_bind(MESSAGE_TYPE_TERM, onterm);

}

