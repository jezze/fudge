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

    unsigned int starget = from.target;
    unsigned int dtarget = to->target;
    unsigned int sid = from.id;
    unsigned int did = to->id;
    unsigned int parent;
    char *name;
    char buffer[0x800];
    unsigned int offset;
    unsigned int count;
    unsigned int id;

    if (!sid)
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Path not found: %s\n", from.path);

        return 0;

    }

    if (isdirectory(starget, sid))
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Directory can not be copied: %s\n", from.path);

        return 0;

    }

    if (did && isdirectory(dtarget, did))
    {

        parent = did;
        name = from.path + fs_dirlength(from.path);
        did = fs_walk(dtarget, parent, name);

    }

    else
    {

        parent = to->parent;
        name = to->path + fs_dirlength(to->path);

    }

    if (!parent)
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Path not found: %s\n", to->path);

        return 0;

    }

    if (did)
    {

        if (isdirectory(dtarget, did))
        {

            channel_notify(source, MESSAGE_NOTIFY_ERROR, "File could not be replaced: %s\n", to->path);

            return 0;

        }

        if (dtarget == starget && did == sid)
        {

            channel_notify(source, MESSAGE_NOTIFY_ERROR, "Same file: %s\n", from.path);

            return 0;

        }

        if (!fs_remove(dtarget, parent, did))
        {

            channel_notify(source, MESSAGE_NOTIFY_ERROR, "File could not be replaced: %s\n", to->path);

            return 0;

        }

    }

    id = fs_create(dtarget, parent, RECORD_TYPE_NORMAL, name, cstring_length(name));

    if (!id)
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "File could not be created: %s\n", name);

        return 0;

    }

    for (offset = 0; (count = fs_read(starget, sid, buffer, 0x800, offset)); offset += count)
    {

        if (fs_write(dtarget, id, buffer, count, offset) != count)
        {

            channel_notify(source, MESSAGE_NOTIFY_ERROR, "File could not be written: %s\n", name);

            return 0;

        }

    }

    return 1;

}

static void onpath(struct message *message)
{

    struct message_path *path = message_validate(MESSAGE_TYPE_PATH, message->data, message->length);

    if (!path)
        return;

    if (!paths)
        buffer_copy(&from, path, sizeof (struct message_path));
    else if (paths == 1)
        copy(message->source, path);

    paths++;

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

