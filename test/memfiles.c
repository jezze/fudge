#include <fudge.h>
#include <abi.h>

#define FILES                           3
#define CHUNK                           1000
#define CHUNKS                          25
#define SIZE                            (CHUNK * CHUNKS)
#define RECORDS                         4
#define WRAPOFFSET                      0xFFFFFF00

static unsigned int target;
static unsigned int parent;
static unsigned int ids[FILES];
static unsigned char buffer[CHUNK];
static struct record records[RECORDS];

static unsigned char getvalue(unsigned int file, unsigned int offset)
{

    return offset * 7 + offset / 251 + file * 31;

}

static unsigned int create(unsigned int in, unsigned int type, char *name)
{

    return fs_create(target, in, type, name, cstring_length(name));

}

static unsigned int writeall(void)
{

    unsigned int chunk;
    unsigned int file;
    unsigned int i;

    for (chunk = 0; chunk < CHUNKS; chunk++)
    {

        for (file = 0; file < FILES; file++)
        {

            for (i = 0; i < CHUNK; i++)
                buffer[i] = getvalue(file, chunk * CHUNK + i);

            if (fs_write(target, ids[file], buffer, CHUNK, chunk * CHUNK) != CHUNK)
                return 0;

        }

    }

    return 1;

}

static unsigned int checkfile(unsigned int file)
{

    unsigned int chunk;
    unsigned int i;

    for (chunk = CHUNKS; chunk; chunk--)
    {

        unsigned int offset = (chunk - 1) * CHUNK;

        if (fs_read_full(target, ids[file], buffer, CHUNK, offset) != CHUNK)
            return 0;

        for (i = 0; i < CHUNK; i++)
        {

            if (buffer[i] != getvalue(file, offset + i))
                return 0;

        }

    }

    return !fs_read(target, ids[file], buffer, CHUNK, SIZE);

}

static unsigned int checkmapping(unsigned int file)
{

    unsigned char *mapping = fs_mmap(target, ids[file], 0);
    unsigned int i;

    for (i = 0; mapping && i < SIZE; i++)
    {

        if (mapping[i] != getvalue(file, i))
            return 0;

    }

    return mapping && fs_mmap(target, ids[file], 0) == mapping && fs_munmap(target, ids[file]) && !fs_munmap(target, ids[file]);

}

static unsigned int checkrecords(void)
{

    unsigned int matched = 0;
    unsigned int offset = 0;
    unsigned int count;

    while ((count = fs_read(target, parent, records, sizeof (struct record) * RECORDS, offset) / sizeof (struct record)))
    {

        unsigned int file;
        unsigned int i;

        for (i = 0; i < count; i++)
        {

            if (records[i].offset != offset + i + 1)
                return 0;

            for (file = 0; file < FILES; file++)
            {

                if (records[i].id == ids[file] && records[i].size == SIZE)
                    matched++;

            }

        }

        offset += count;

    }

    return offset == FILES + 2 && matched == FILES;

}

static unsigned int checknames(void)
{

    struct record record;

    return !create(parent, RECORD_TYPE_NORMAL, "file0") && !create(parent, RECORD_TYPE_NORMAL, "..") && !create(parent, RECORD_TYPE_NORMAL, "a/b") && !create(ids[0], RECORD_TYPE_NORMAL, "child") && fs_walk(target, parent, "./../memfiles/file1") == ids[1] && !fs_walk(target, ids[0], "child") && !fs_walk(target, parent, "missing/file") && fs_stat(target, ids[2], &record) && record.size == SIZE;

}

static unsigned int checkwrap(void)
{

    unsigned int id = create(parent, RECORD_TYPE_NORMAL, "wrap");
    struct record record;

    return id && !fs_write(target, id, buffer, 0xFF, WRAPOFFSET) && fs_stat(target, id, &record) && !record.size && fs_remove(target, parent, id);

}

static unsigned int removeall(void)
{

    unsigned int root = fs_walk(target, 0, "mem:");
    unsigned int file;

    if (fs_remove(target, root, parent))
        return 0;

    for (file = 0; file < FILES; file++)
    {

        if (!fs_remove(target, parent, ids[file]) || fs_remove(target, parent, ids[file]))
            return 0;

    }

    return fs_remove(target, root, parent) && !fs_walk(target, 0, "mem:memfiles");

}

static void check(unsigned int source, unsigned int ok, char *name)
{

    if (!ok)
        channel_notify(source, MESSAGE_NOTIFY_ERROR, "%s failed\n", name);

}

static void onmain(struct message *message)
{

    target = fs_auth("mem:");
    parent = (target) ? create(0, RECORD_TYPE_DIRECTORY, "memfiles") : 0;
    ids[0] = (parent) ? create(parent, RECORD_TYPE_NORMAL, "file0") : 0;
    ids[1] = (parent) ? create(parent, RECORD_TYPE_NORMAL, "file1") : 0;
    ids[2] = (parent) ? create(parent, RECORD_TYPE_NORMAL, "file2") : 0;

    check(message->source, ids[0] && ids[1] && ids[2], "create");
    check(message->source, writeall(), "write");
    check(message->source, checkfile(0) && checkfile(1) && checkfile(2), "read");
    check(message->source, checkrecords(), "records");
    check(message->source, checknames(), "names");
    check(message->source, checkmapping(0), "mmap");
    check(message->source, fs_map(target, ids[1]) != 0, "map");
    check(message->source, checkfile(0) && checkfile(1) && checkfile(2), "read after map");
    check(message->source, !fs_write(target, ids[1], buffer, CHUNK, SIZE * 2), "growing a mapped file");
    check(message->source, checkwrap(), "wrap");
    check(message->source, removeall(), "remove");

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}
