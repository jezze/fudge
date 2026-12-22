#include <fudge.h>
#include <abi.h>

static struct message_path from;
static unsigned int paths;

static unsigned int isdirectory(unsigned int target, unsigned int id)
{

    struct record record;

    return fs_stat(target, id, &record) && record.type == RECORD_TYPE_DIRECTORY;

}

static unsigned int copy(unsigned int source, struct message_path *to)
{

    unsigned int did = to->id;
    unsigned int id;

    if (from.id)
    {

        struct record record;

        if (!fs_stat(from.target, from.id, &record))
        {

            channel_notify(source, MESSAGE_NOTIFY_ERROR, "File could not be read: %s\n", from.path);

            return 0;

        }

        if (record.type != RECORD_TYPE_DIRECTORY)
        {

            unsigned int parent;
            char *name;

            if (did && isdirectory(to->target, did))
            {

                parent = did;
                name = from.path + fs_dirlength(from.path);
                did = fs_walk(to->target, parent, name);

            }

            else
            {

                parent = to->parent;
                name = to->path + fs_dirlength(to->path);

            }

            if (parent)
            {

                if (did)
                {

                    if (isdirectory(to->target, did))
                    {

                        channel_notify(source, MESSAGE_NOTIFY_ERROR, "File could not be replaced: %s\n", to->path);

                        return 0;

                    }

                    if (to->target == from.target && did == from.id)
                    {

                        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Same file: %s\n", from.path);

                        return 0;

                    }

                    if (!fs_remove(to->target, parent, did))
                    {

                        channel_notify(source, MESSAGE_NOTIFY_ERROR, "File could not be replaced: %s\n", to->path);

                        return 0;

                    }

                }

                id = fs_create(to->target, parent, RECORD_TYPE_NORMAL, name, cstring_length(name));

                if (id)
                {

                    char buffer[0x800];
                    unsigned int offset;
                    unsigned int count;

                    for (offset = 0; (count = fs_read(from.target, from.id, buffer, 0x800, offset)); offset += count)
                    {

                        if (fs_write(to->target, id, buffer, count, offset) != count)
                        {

                            channel_notify(source, MESSAGE_NOTIFY_ERROR, "File could not be written: %s\n", name);

                            return 0;

                        }

                    }

                    if (offset < record.size)
                    {

                        channel_notify(source, MESSAGE_NOTIFY_ERROR, "File could not be read: %s\n", from.path);

                        return 0;

                    }

                }

                else
                {

                    channel_notify(source, MESSAGE_NOTIFY_ERROR, "File could not be created: %s\n", name);

                    return 0;

                }

            }

            else
            {

                channel_notify(source, MESSAGE_NOTIFY_ERROR, "Path not found: %s\n", to->path);

                return 0;

            }

        }

        else
        {

            channel_notify(source, MESSAGE_NOTIFY_ERROR, "Directory can not be copied: %s\n", from.path);

            return 0;

        }

    }

    else
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Path not found: %s\n", from.path);

        return 0;

    }

    return 1;

}

static void onpath(struct message *message)
{

    struct message_path *path = message_validate(message);

    if (path)
    {

        if (!paths)
            buffer_copy(&from, path, sizeof (struct message_path));
        else if (paths == 1)
            copy(message->source, path);

        paths++;

    }

}

static void onterm(struct message *message)
{

    if (paths != 2)
        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Usage: cp <source> <destination>\n");

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_PATH, onpath);
    channel_bind(MESSAGE_TYPE_TERM, onterm);

}

