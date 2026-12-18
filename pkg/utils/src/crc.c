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

    unsigned int target = fs_auth(message->data);
    unsigned int id = (target) ? fs_walk(target, 0, message->data) : 0;
    char data[MESSAGE_SIZE];
    unsigned int offset;
    unsigned int count;

    if (!id)
    {

        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Path not found: %s\n", message->data);

        return;

    }

    for (offset = 0; (count = fs_read(target, id, data, MESSAGE_SIZE, offset)); offset += count)
        crc_read(&sum, data, count);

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

