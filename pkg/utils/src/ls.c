#include <fudge.h>
#include <abi.h>

static unsigned int paths;

static void list(unsigned int source, unsigned int target, unsigned int id, char *path)
{

    if (id)
    {

        unsigned char data[MESSAGE_SIZE];
        unsigned int count;
        unsigned int offset = 0;

        while ((count = fs_read(target, id, data, MESSAGE_SIZE, offset)))
        {

            unsigned int i;

            for (i = 0; i < count; i += sizeof (struct record))
            {

                struct record *record = (struct record *)(data + i);

                if (record->type == RECORD_TYPE_DIRECTORY)
                    channel_send_fmt(source, MESSAGE_TYPE_DATA, "%w/\n", record->name, &record->length);
                else
                    channel_send_fmt(source, MESSAGE_TYPE_DATA, "%w\n", record->name, &record->length);

                offset = record->offset;

            }

        }

    }

    else
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Path not found: %s\n", path);

    }

}

static void onpath(struct message *message)
{

    struct message_path *path = message_validate(MESSAGE_TYPE_PATH, message->data, message->length);

    if (path)
    {

        paths++;

        list(message->source, path->target, path->id, path->path);

    }

}

static void onterm(struct message *message)
{

    if (!paths)
    {

        char *pwd = fs_getpwd();
        unsigned int target = fs_auth(pwd);

        list(message->source, target, (target) ? fs_walk(target, 0, pwd) : 0, pwd);

    }

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_PATH, onpath);
    channel_bind(MESSAGE_TYPE_TERM, onterm);

}

