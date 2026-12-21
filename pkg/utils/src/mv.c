#include <fudge.h>
#include <abi.h>

static struct message_path from;
static unsigned int paths;

static void onpath(struct message *message)
{

    struct message_path *path = message_validate(MESSAGE_TYPE_PATH, message->data, message->length);

    if (path)
    {

        paths++;

        if (paths == 1)
            buffer_copy(&from, path, sizeof (struct message_path));
        else if (paths == 2 && system_run(message->source, "cp \"%s\" \"%s\"", from.path, path->path))
            system_run(message->source, "rm \"%s\"", from.path);

    }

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

