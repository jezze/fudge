#include <fudge.h>
#include <abi.h>

#define PATHSIZE                        1024

static unsigned int paths;

static void onpath(struct message *message)
{

    struct message_path *argument = message_validate(MESSAGE_TYPE_PATH, message->data, message->length);
    char path[PATHSIZE];
    unsigned int length;
    char *name;

    if (!argument)
        return;

    paths++;
    length = buffer_write(path, PATHSIZE - 1, argument->path, cstring_length(argument->path), 0);

    while (length > 1 && path[length - 1] == '/' && path[length - 2] != ':')
        length--;

    path[length] = '\0';
    name = path + fs_dirlength(path);

    if (!argument->target || !cstring_length(name))
    {

        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Path not found: %s\n", path);

    }

    else if (argument->id)
    {

        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Path already exists: %s\n", path);

    }

    else if (!argument->parent)
    {

        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Path not found: %s\n", path);

    }

    else if (!fs_create(argument->target, argument->parent, RECORD_TYPE_DIRECTORY, name, cstring_length(name)))
    {

        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Directory could not be created: %s\n", path);

    }

}

static void onterm(struct message *message)
{

    if (!paths)
        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Usage: mkdir <path>...\n");

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_PATH, onpath);
    channel_bind(MESSAGE_TYPE_TERM, onterm);

}

