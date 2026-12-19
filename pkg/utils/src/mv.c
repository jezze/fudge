#include <fudge.h>
#include <abi.h>

static char from[1024];
static unsigned int paths;

static void onpath(struct message *message)
{

    struct message_path *path = message_validate(MESSAGE_TYPE_PATH, message->data, message->length);

    if (!path)
        return;

    paths++;

    if (paths == 1)
        buffer_write(from, 1024, path->path, cstring_length_zero(path->path), 0);
    else if (paths == 2 && system_run(message->source, "cp \"%s\" \"%s\"", from, path->path))
        system_run(message->source, "rm \"%s\"", from);

}

static void onterm(struct message *message)
{

    if (paths != 2)
        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Usage: mv <source> <destination>\n");

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_PATH, onpath);
    channel_bind(MESSAGE_TYPE_TERM, onterm);

}

