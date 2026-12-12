#include <fudge.h>
#include <abi.h>
#include <disk.h>

#define VOLUMES                         8
#define VOLUMENAMESIZE                  32
#define VOLUMELISTSIZE                  1024
#define PATHSIZE                        256
#define RECORDS                         8
#define CHUNKSIZE                       0x1000
#define ARCHIVESIZE                     0x10000
#define MODE_DIRECTORY                  0040755
#define MODE_FILE                       0100644

struct archive
{

    unsigned int target;
    unsigned int id;
    unsigned int offset;
    unsigned int count;
    unsigned int ino;
    char *failed;

};

static char volumes[VOLUMES][VOLUMENAMESIZE];
static unsigned int nvolumes;
static unsigned int volume;
static unsigned char archivebuffer[ARCHIVESIZE];
static unsigned char chunk[CHUNKSIZE];

static unsigned int createfile(unsigned int target, char *path)
{

    char *name = path + fs_dirlength(path);
    unsigned int parent = fs_walkparent(target, path);
    unsigned int id;

    if (!parent)
        return 0;

    id = fs_walk(target, 0, path);

    if (id && !fs_remove(target, parent, id))
        return 0;

    return fs_create(target, parent, RECORD_TYPE_NORMAL, name, cstring_length(name));

}

static void flush(struct archive *archive)
{

    if (archive->count && fs_write_all(archive->target, archive->id, archivebuffer, archive->count, archive->offset) != archive->count)
        archive->failed = "write failed";

    archive->offset += archive->count;
    archive->count = 0;

}

static void emit(struct archive *archive, unsigned char *data, unsigned int count)
{

    unsigned int done = 0;

    while (done < count)
    {

        unsigned int length = (count - done < ARCHIVESIZE - archive->count) ? count - done : ARCHIVESIZE - archive->count;

        buffer_copy(archivebuffer + archive->count, data + done, length);

        archive->count += length;
        done += length;

        if (archive->count == ARCHIVESIZE)
            flush(archive);

    }

}

static void align(struct archive *archive)
{

    unsigned char zero[4] = {0, 0, 0, 0};
    unsigned int position = archive->offset + archive->count;

    emit(archive, zero, (4 - position % 4) % 4);

}

static void writeheader(struct archive *archive, unsigned int mode, unsigned int size, char *name)
{

    char header[sizeof (struct cpio_header) + 1];
    unsigned int namesize = cstring_length_zero(name);
    unsigned int nlink = ((mode & 0xF000) == 0x4000) ? 2 : 1;
    unsigned int ino = ++archive->ino;
    unsigned int zero = 0;

    cstring_write_fmt(header, sizeof (struct cpio_header) + 1, 0, "070701%H8u%H8u%H8u%H8u%H8u%H8u%H8u%H8u%H8u%H8u%H8u%H8u%H8u\\0", &ino, &mode, &zero, &zero, &nlink, &zero, &size, &zero, &zero, &zero, &zero, &namesize, &zero);
    emit(archive, (unsigned char *)header, sizeof (struct cpio_header));
    emit(archive, (unsigned char *)name, namesize);
    align(archive);

}

static void writefile(struct archive *archive, unsigned int source, unsigned int id, unsigned int size, char *name)
{

    unsigned int offset = 0;

    writeheader(archive, MODE_FILE, size, name);

    while (offset < size)
    {

        unsigned int count = fs_read_full(source, id, chunk, (size - offset < CHUNKSIZE) ? size - offset : CHUNKSIZE, offset);

        if (!count)
        {

            archive->failed = "read failed";

            return;

        }

        emit(archive, chunk, count);

        offset += count;

    }

    align(archive);

}

static unsigned int isdot(struct record *record)
{

    return (record->length == 1 && record->name[0] == '.') || (record->length == 2 && record->name[0] == '.' && record->name[1] == '.');

}

static void writedirectory(struct archive *archive, unsigned int source, unsigned int id, char *name)
{

    struct record records[RECORDS];
    unsigned int offset = 0;
    unsigned int count;

    while (!archive->failed && (count = fs_read(source, id, records, sizeof (struct record) * RECORDS, offset)))
    {

        unsigned int i;

        for (i = 0; i < count / sizeof (struct record) && !archive->failed; i++)
        {

            struct record *record = &records[i];
            char path[PATHSIZE];

            offset = record->offset;

            if (isdot(record))
                continue;

            cstring_write_fmt(path, PATHSIZE, 0, "%s/%w\\0", name, record->name, &record->length);

            if (record->type == RECORD_TYPE_DIRECTORY)
                writedirectory(archive, source, record->id, path);
            else
                writefile(archive, source, record->id, record->size, path);

        }

    }

    writeheader(archive, MODE_DIRECTORY, 0, name);

}

static char *writeinitrd(char *path)
{

    unsigned int source = fs_auth("initrd:");
    unsigned int root = (source) ? fs_walk(source, 0, "initrd:") : 0;
    struct archive archive;

    archive.target = fs_auth(path);
    archive.id = (archive.target) ? createfile(archive.target, path) : 0;
    archive.offset = 0;
    archive.count = 0;
    archive.ino = 0;
    archive.failed = 0;

    if (!root)
        return "initrd not found";

    if (!archive.id)
        return "file could not be created";

    writedirectory(&archive, source, root, "initrd");
    writeheader(&archive, 0, 0, "TRAILER!!!");
    flush(&archive);

    return archive.failed;

}

static char *copyfile(char *from, char *to)
{

    unsigned int source = fs_auth(from);
    unsigned int sourceid = (source) ? fs_walk(source, 0, from) : 0;
    unsigned int target = fs_auth(to);
    unsigned int targetid = (target && sourceid) ? createfile(target, to) : 0;
    unsigned int offset = 0;
    unsigned int count;

    if (!sourceid)
        return "kernel not found";

    if (!targetid)
        return "file could not be created";

    while ((count = fs_read(source, sourceid, chunk, CHUNKSIZE, offset)))
    {

        if (fs_write_all(target, targetid, chunk, count, offset) != count)
            return "write failed";

        offset += count;

    }

    return (offset) ? 0 : "kernel is empty";

}

static void install(unsigned int wm)
{

    char kernel[PATHSIZE];
    char initrd[PATHSIZE];
    char *failed;

    cstring_write_fmt(kernel, PATHSIZE, 0, "%s:fudge\\0", volumes[volume]);
    cstring_write_fmt(initrd, PATHSIZE, 0, "%s:fudge.cpio\\0", volumes[volume]);
    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= install mode \"disabled\"\n");

    failed = copyfile(config_getstring("kernel"), kernel);

    if (failed)
    {

        channel_notify(0, MESSAGE_NOTIFY_ERROR, "Could not install %s (%s)\n", kernel, failed);

    }

    else
    {

        failed = writeinitrd(initrd);

        if (failed)
            channel_notify(0, MESSAGE_NOTIFY_ERROR, "Could not install %s (%s)\n", initrd, failed);
        else
            channel_notify(0, MESSAGE_NOTIFY_INFO, "Installed to %s:\n", volumes[volume]);

    }

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= install mode \"normal\"\n");

}

static unsigned int getline(char *data, unsigned int count, unsigned int index, char *out, unsigned int size)
{

    char *line = buffer_tindex(data, count, '\n', index);

    if (line && line < data + count)
    {

        unsigned int length = buffer_findbyte(line, data + count - line, '\n');

        if (length >= size)
            length = size - 1;

        buffer_write(out, size, line, length, 0);

        out[length] = '\0';

        return 1;

    }

    return 0;

}

static void sendvolumes(unsigned int wm)
{

    char list[VOLUMELISTSIZE];
    unsigned int count = system_feed(0, 0, list, VOLUMELISTSIZE, "mq -query .mounts -format \"{name}\" %s", config_getstring("mounts"));
    char name[VOLUMENAMESIZE];
    unsigned int i;

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "@- volumes\n");

    for (i = 0; nvolumes < VOLUMES && getline(list, count, i, name, VOLUMENAMESIZE - 1); i++)
    {

        char path[VOLUMENAMESIZE + 1];

        cstring_write_fmt(path, VOLUMENAMESIZE + 1, 0, "%s:\\0", name);

        if (!fs_auth(path))
            continue;

        cstring_write_fmt(volumes[nvolumes], VOLUMENAMESIZE, 0, "%s\\0", name);
        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "@ volumes %u label \"%s:\"\n", &nvolumes, name);

        if (!nvolumes)
            channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= target label \"%s:\"\n", name);

        nvolumes++;

    }

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= install mode \"%s\"\n", (nvolumes) ? "normal" : "disabled");

    if (!nvolumes)
        channel_notify(0, MESSAGE_NOTIFY_WARNING, "No mounted volumes to install to\n");

}

static void onmain(struct message *message)
{

    unsigned int wm = channel_lookup(config_getstring("wm-service"));

    if (wm)
    {

        char *alfi = "initrd:data/alfi/winstall.alfi";

        channel_send(wm, MESSAGE_TYPE_WMRENDERFILE, cstring_length_zero(alfi), alfi);
        sendvolumes(wm);
        channel_hold();
        channel_send(wm, MESSAGE_TYPE_WMUNMAP, 0, 0);

    }

}

static void onwmevent(struct message *message)
{

    struct message_wmevent *event = message_validate(MESSAGE_TYPE_WMEVENT, message->data, message->length);

    if (event)
    {

        char *data = (char *)(event + 1);
        unsigned int length = buffer_findbyte(data, event->length - 1, '\n');
        struct line_value key = line_getvalue(data, length, "key");
        unsigned int index = (key.length) ? cstring_read_value(key.start, key.length, 10) : VOLUMES;

        if (line_iskind(data, length, "target"))
        {

            if (index < nvolumes)
                volume = index;

        }

        else if (line_iskind(data, length, "install"))
        {

            if (nvolumes)
                install(message->source);

        }

    }

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_WMEVENT, onwmevent);

}

