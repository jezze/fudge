#include <fudge.h>
#include <abi.h>

#define FILES                           2
#define SIZE                            40000
#define WRITTEN                         9000
#define WAITS                           50000

struct block
{

    unsigned char bytes[PAGE_SIZE];

};

static char *paths[FILES] = {
    "tfat:pattern.txt",
    "text2:pattern.txt"
};

static struct block buffer;

static unsigned int matches(unsigned int target, unsigned int id, unsigned int size)
{

    unsigned int offset = 0;
    unsigned int count;

    while ((count = fs_read(target, id, buffer.bytes, PAGE_SIZE, offset)))
    {

        unsigned int i;

        for (i = 0; i < count; i++)
        {

            if (buffer.bytes[i] != 'a' + (offset + i) % 26)
                return 0;

        }

        offset += count;

    }

    return offset == size;

}

static unsigned int rewrite(unsigned int target, unsigned int id)
{

    /* what follows has been read ahead by now */
    if (!fs_read(target, id, buffer.bytes, PAGE_SIZE, 0))
        return 0;

    buffer.bytes[0] = '!';

    if (!fs_write(target, id, buffer.bytes, 1, PAGE_SIZE))
        return 0;

    buffer.bytes[0] = '\0';

    return fs_read(target, id, buffer.bytes, PAGE_SIZE, PAGE_SIZE) && buffer.bytes[0] == '!';

}

static unsigned int writeback(char *path)
{

    unsigned int target = fs_auth(path);
    unsigned int parent = (target) ? fs_walk(target, 0, "tfat:") : 0;
    unsigned int id = (parent) ? fs_create(target, parent, RECORD_TYPE_NORMAL, "written.txt", 11) : 0;
    unsigned int offset;

    if (!id)
        return 0;

    for (offset = 0; offset < WRITTEN; offset += PAGE_SIZE)
    {

        unsigned int count = (WRITTEN - offset < PAGE_SIZE) ? WRITTEN - offset : PAGE_SIZE;
        unsigned int i;

        for (i = 0; i < count; i++)
            buffer.bytes[i] = 'a' + (offset + i) % 26;

        if (fs_write(target, id, buffer.bytes, count, offset) != count)
            return 0;

    }

    return matches(target, id, WRITTEN) && rewrite(target, id);

}

static unsigned int check(char *path)
{

    unsigned int target = fs_auth(path);
    unsigned int id = (target) ? fs_walk(target, 0, path) : 0;

    return id && matches(target, id, SIZE);

}

static unsigned int countmounted(void)
{

    unsigned int found = 0;
    unsigned int i;

    for (i = 0; i < FILES; i++)
    {

        if (fs_auth(paths[i]))
            found++;

    }

    return found;

}

static void onmain(struct message *message)
{

    unsigned int found = 0;
    unsigned int i;

    for (i = 0; i < WAITS && found < FILES; i++)
        found = countmounted();

    if (!found)
    {

        channel_send_fmt(message->source, MESSAGE_TYPE_DATA, "skipped: no disk\n");

        return;

    }

    for (i = 0; i < FILES; i++)
    {

        if (!check(paths[i]))
            channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "%s did not read back\n", paths[i]);

    }

    if (!writeback("tfat:written.txt"))
        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "tfat:written.txt did not read back\n");

    if (!writeback("text2:written.txt"))
        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "text2:written.txt did not read back\n");

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

