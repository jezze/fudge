#include <fudge.h>
#include <abi.h>
#include <hash.h>

static struct md5 sum;

static void ondata(struct message *message)
{

    md5_read(&sum, message->data, message->length);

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
        md5_read(&sum, data, count);

}

static void onterm(struct message *message)
{

    unsigned char digest[16];
    char output[32];
    unsigned int l = 32;
    unsigned int i;

    md5_write(&sum, digest);

    for (i = 0; i < 16; i++)
        cstring_write_value(output, 32, digest[i], 16, 2, i * 2);

    channel_send_fmt(message->source, MESSAGE_TYPE_DATA, "%w\n", output, &l);

}

void init(void)
{

    md5_init(&sum);
    channel_bind(MESSAGE_TYPE_DATA, ondata);
    channel_bind(MESSAGE_TYPE_PATH, onpath);
    channel_bind(MESSAGE_TYPE_TERM, onterm);

}

