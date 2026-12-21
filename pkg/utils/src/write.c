#include <fudge.h>
#include <abi.h>

static unsigned int target;
static unsigned int id;
static unsigned int offset;

static unsigned int event;

static void store(unsigned int source, void *data, unsigned int count)
{

    if (id)
    {

        unsigned int written = fs_write(target, id, data, count, offset);

        offset += written;

        if (written < count)
        {

            id = 0;

            channel_notify(source, MESSAGE_NOTIFY_ERROR, "File could not be written\n");

        }

    }

}

static void ondata(struct message *message)
{

    store(message->source, message->data, message->length);

}

static void onrecord(struct message *message)
{

    if (message->type == MESSAGE_TYPE_NOTIFY)
    {

        struct message_notify *notify = message_validate(MESSAGE_TYPE_NOTIFY, message->data, message->length);

        if (notify)
            store(message->source, notify->text, cstring_length(notify->text));

    }

    else
    {

        char data[MESSAGE_SIZE + 8];
        unsigned int *header = (unsigned int *)data;

        header[0] = message->type;
        header[1] = message->length;

        store(message->source, data, 8 + buffer_write(data, MESSAGE_SIZE + 8, message->data, message->length, 8));

    }

}

static void onmain(struct message *message)
{

    event = config_getdecimal("event");

    if (event && event != MESSAGE_TYPE_DATA)
    {

        switch (event)
        {

        case MESSAGE_TYPE_MAIN:
        case MESSAGE_TYPE_PATH:
            channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Event can not be recorded\n");

            break;

        default:
            channel_bind(event, onrecord);

            break;

        }

    }

}

static void onpath(struct message *message)
{

    struct message_path *argument = message_validate(MESSAGE_TYPE_PATH, message->data, message->length);

    if (argument)
    {

        unsigned int create = config_getdecimal("create");
        unsigned int append = config_getdecimal("append");
        char *path;
        char *name;

        path = argument->path;
        name = path + fs_dirlength(path);
        target = argument->target;
        id = argument->id;
        offset = 0;

        if (create || append)
        {

            unsigned int parent;

            parent = argument->parent;

            if (parent)
            {

                if (!id || !append)
                {

                    if (!id || fs_remove(target, parent, id))
                    {

                        id = (cstring_length(name)) ? fs_create(target, parent, RECORD_TYPE_NORMAL, name, cstring_length(name)) : 0;

                        if (!id)
                            channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "File could not be created: %s\n", path);

                    }

                    else
                    {

                        id = 0;

                        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "File could not be replaced: %s\n", path);

                    }

                }

                else
                {

                    struct record record;

                    if (fs_stat(target, id, &record))
                        offset = record.size;

                }

            }

            else
            {

                id = 0;

                channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Path not found: %s\n", path);

            }

        }

        else
        {

            if (!id)
                channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Path not found: %s\n", path);

        }

    }

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_DATA, ondata);
    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_PATH, onpath);

}

