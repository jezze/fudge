#include <fudge.h>
#include <abi.h>
#include <disk.h>

#define PATHS                           16
#define PATHSIZE                        1024
#define COPYSIZE                        0x1000
#define MODE_TYPE                       0xF000
#define MODE_DIRECTORY                  0x4000
#define MODE_REGULAR                    0x8000
#define TRAILER                         "TRAILER!!!"

static struct message_path paths[PATHS];
static unsigned int npaths;
static unsigned int source;
static unsigned int archivetarget;
static unsigned int archiveid;
static unsigned int archiveoffset;
static unsigned int inode;
static char name[PATHSIZE];
static char copybuffer[COPYSIZE];

static unsigned int isdirectory(unsigned int target, unsigned int id)
{

    struct record record;

    return fs_stat(target, id, &record) && record.type == RECORD_TYPE_DIRECTORY;

}

static unsigned int safename(char *path)
{

    if (path[0] && path[0] != '/' && !cstring_match(path, ".."))
    {

        unsigned int i;

        for (i = 0; path[i]; i++)
        {

            if (path[i] == ':' || path[i] == '\\')
                return 0;

            if (path[i] == '.' && path[i + 1] == '.' && (!i || path[i - 1] == '/') && (!path[i + 2] || path[i + 2] == '/'))
                return 0;

        }

        return 1;

    }

    return 0;

}

static unsigned int put(void *buffer, unsigned int count)
{

    if (fs_write(archivetarget, archiveid, buffer, count, archiveoffset) == count)
    {

        archiveoffset += count;

    }

    else
    {

        return 0;

    }

    return 1;

}

static unsigned int pad(void)
{

    char zeros[4];
    unsigned int count = (4 - (archiveoffset & 3)) & 3;

    buffer_clear(zeros, 4);

    return put(zeros, count);

}

static void writefield(char *field, unsigned int value)
{

    cstring_write_fmt(field, CPIO_FIELDSIZE, 0, "%H8u", &value);

}

static unsigned int writeheader(unsigned int mode, unsigned int size, unsigned int length)
{

    struct cpio_header header;

    buffer_copy(header.magic, "070701", 6);
    writefield(header.ino, ++inode);
    writefield(header.mode, mode);
    writefield(header.uid, 0);
    writefield(header.gid, 0);
    writefield(header.nlink, ((mode & MODE_TYPE) == MODE_DIRECTORY) ? 2 : 1);
    writefield(header.mtime, 0);
    writefield(header.filesize, size);
    writefield(header.devmajor, 0);
    writefield(header.devminor, 0);
    writefield(header.rdevmajor, 0);
    writefield(header.rdevminor, 0);
    writefield(header.namesize, length + 1);
    writefield(header.check, 0);

    name[length] = '\0';

    return put(&header, sizeof (struct cpio_header)) && put(name, length + 1) && pad();

}

static unsigned int addfile(unsigned int target, unsigned int id, unsigned int size, unsigned int length)
{

    if (writeheader(MODE_REGULAR | 0644, size, length))
    {

        unsigned int total = 0;

        while (total < size)
        {

            unsigned int count = fs_read_full(target, id, copybuffer, (size - total < COPYSIZE) ? size - total : COPYSIZE, total);

            if (!count)
            {

                channel_notify(source, MESSAGE_NOTIFY_ERROR, "File could not be read: %w\n", name, &length);

                return 0;

            }

            if (!put(copybuffer, count))
                return 0;

            total += count;

        }

    }

    else
    {

        return 0;

    }

    return pad();

}

static unsigned int adddirectory(unsigned int target, unsigned int id, unsigned int length)
{

    unsigned char data[MESSAGE_SIZE];
    unsigned int offset = 0;
    unsigned int count;

    while ((count = fs_read(target, id, data, MESSAGE_SIZE, offset)))
    {

        unsigned int i;

        for (i = 0; i < count; i += sizeof (struct record))
        {

            struct record record;
            unsigned int childlength;

            buffer_copy(&record, data + i, sizeof (struct record));

            offset = record.offset;

            if ((record.length == 1 && record.name[0] == '.') || (record.length == 2 && record.name[0] == '.' && record.name[1] == '.'))
                continue;

            if (length + 1 + record.length >= PATHSIZE)
            {

                channel_notify(source, MESSAGE_NOTIFY_ERROR, "Name too long: %w\n", name, &length);

                return 0;

            }

            childlength = buffer_write(name, PATHSIZE, "/", 1, length);
            childlength += buffer_write(name, PATHSIZE, record.name, record.length, length + childlength);
            childlength += length;

            if (record.type == RECORD_TYPE_DIRECTORY)
            {

                if (!adddirectory(target, record.id, childlength))
                    return 0;

            }

            else
            {

                if (!addfile(target, record.id, record.size, childlength))
                    return 0;

            }

        }

    }

    return writeheader(MODE_DIRECTORY | 0755, 0, length);

}

static unsigned int addpath(unsigned int index)
{

    char *path = paths[index].path;
    unsigned int target = paths[index].target;
    unsigned int id = paths[index].id;
    unsigned int service = buffer_eachbyte(path, cstring_length(path), ':', 0);
    unsigned int length = buffer_write(name, PATHSIZE, path + service, cstring_length(path + service), 0);
    struct record record;

    if (id && fs_stat(target, id, &record))
    {

        while (length && name[length - 1] == '/')
            length--;

        if (!length)
            length = buffer_write(name, PATHSIZE, ".", 1, 0);

        if (record.type == RECORD_TYPE_DIRECTORY)
            return adddirectory(target, id, length);

    }

    else
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Path not found: %s\n", path);

        return 0;

    }

    return addfile(target, id, record.size, length);

}

static unsigned int resolveoutput(struct message_path *path)
{

    if (fs_absolute(path->path, MESSAGE_PATHSIZE, fs_getpwd(), config_getstring("output")) < MESSAGE_PATHSIZE - 1)
    {

        path->target = fs_auth(path->path);
        path->parent = (path->target) ? fs_walkparent(path->target, path->path) : 0;
        path->id = (path->target) ? fs_walk(path->target, 0, path->path) : 0;

    }

    else
    {

        return 0;

    }

    return 1;

}

static void createarchive(void)
{

    struct message_path output;
    char *path = output.path;

    if (resolveoutput(&output))
    {

        char *base;
        unsigned int parent;

        base = path + fs_dirlength(path);
        archivetarget = output.target;
        parent = output.parent;
        archiveid = output.id;

        if (parent)
        {

            if (!archiveid || (!isdirectory(archivetarget, archiveid) && fs_remove(archivetarget, parent, archiveid)))
            {

                archiveid = fs_create(archivetarget, parent, RECORD_TYPE_NORMAL, base, cstring_length(base));

                if (archiveid)
                {

                    unsigned int i;

                    for (i = 0; i < npaths; i++)
                    {

                        if (!addpath(i))
                            break;

                    }

                    if (i < npaths || !writeheader(0, 0, buffer_write(name, PATHSIZE, TRAILER, cstring_length(TRAILER), 0)))
                    {

                        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Archive could not be written: %s\n", path);
                        fs_remove(archivetarget, parent, archiveid);

                    }

                }

                else
                {

                    channel_notify(source, MESSAGE_NOTIFY_ERROR, "File could not be created: %s\n", path);

                }

            }

            else
            {

                channel_notify(source, MESSAGE_NOTIFY_ERROR, "File could not be replaced: %s\n", path);

            }

        }

        else
        {

            channel_notify(source, MESSAGE_NOTIFY_ERROR, "Path not found: %s\n", path);

        }

    }

    else
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Path too long: %s\n", config_getstring("output"));

    }

}

static unsigned int copyfile(unsigned int starget, unsigned int sid, unsigned int offset, unsigned int size, unsigned int target, unsigned int id)
{

    unsigned int total = 0;

    while (total < size)
    {

        unsigned int count = fs_read_full(starget, sid, copybuffer, (size - total < COPYSIZE) ? size - total : COPYSIZE, offset + total);

        if (!count || fs_write(target, id, copybuffer, count, total) != count)
            return 0;

        total += count;

    }

    return 1;

}

static unsigned int makedirectories(unsigned int target, unsigned int directory, unsigned int length)
{

    unsigned int parent = directory;
    unsigned int start = 0;
    unsigned int i;

    for (i = 0; i <= length; i++)
    {

        if (i < length && name[i] != '/')
            continue;

        if (i > start)
        {

            char component[RECORD_NAMESIZE];
            unsigned int count = buffer_write(component, RECORD_NAMESIZE - 1, name + start, i - start, 0);
            unsigned int id;

            component[count] = '\0';
            id = fs_walk(target, parent, component);

            if (!id)
                id = fs_create(target, parent, RECORD_TYPE_DIRECTORY, component, count);

            if (!id || !isdirectory(target, id))
                return 0;

            parent = id;

        }

        start = i + 1;

    }

    return parent;

}

static void writefile(unsigned int starget, unsigned int sid, unsigned int offset, unsigned int size, unsigned int target, unsigned int directory)
{

    unsigned int length = fs_dirlength(name);
    char *base = name + length;
    unsigned int parent = directory;

    if (safename(name) && base[0])
    {

        unsigned int id;

        if (length)
        {

            parent = makedirectories(target, directory, length - 1);

            if (!parent)
            {

                channel_notify(source, MESSAGE_NOTIFY_ERROR, "Directory could not be created: %w\n", name, &length);

                return;

            }

        }

        id = fs_walk(target, parent, base);

        if (!id || (!isdirectory(target, id) && fs_remove(target, parent, id)))
        {

            id = fs_create(target, parent, RECORD_TYPE_NORMAL, base, cstring_length(base));

            if (id)
            {

                if (copyfile(starget, sid, offset, size, target, id))
                {

                    channel_send_fmt(source, MESSAGE_TYPE_DATA, "%s\n", name);

                }

                else
                {

                    channel_notify(source, MESSAGE_NOTIFY_ERROR, "File could not be written: %s\n", name);

                }

            }

            else
            {

                channel_notify(source, MESSAGE_NOTIFY_ERROR, "File could not be created: %s\n", name);

            }

        }

        else
        {

            channel_notify(source, MESSAGE_NOTIFY_ERROR, "File could not be replaced: %s\n", name);

        }

    }

    else
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Unsafe name skipped: %s\n", name);

    }

}

static void walk(char *archive, unsigned int starget, unsigned int sid, unsigned int size, unsigned int target, unsigned int directory)
{

    unsigned int offset = 0;

    while (offset < size)
    {

        struct cpio_header header;
        unsigned int namesize;
        unsigned int filesize;
        unsigned int mode;

        if (size - offset < sizeof (struct cpio_header) || fs_read_full(starget, sid, &header, sizeof (struct cpio_header), offset) != sizeof (struct cpio_header) || !cpio_validate(&header))
            break;

        namesize = cpio_namesize(&header);
        filesize = cpio_filesize(&header);
        mode = cpio_mode(&header);

        if (!namesize || namesize > PATHSIZE || offset + cpio_filedata(&header) > size || filesize > size - offset - cpio_filedata(&header) || fs_read_full(starget, sid, name, namesize, offset + sizeof (struct cpio_header)) != namesize)
            break;

        name[namesize - 1] = '\0';

        if (cstring_match(name, TRAILER))
            return;

        if (!directory)
        {

            if ((mode & MODE_TYPE) == MODE_DIRECTORY)
                channel_send_fmt(source, MESSAGE_TYPE_DATA, "%s/\n", name);
            else
                channel_send_fmt(source, MESSAGE_TYPE_DATA, "%s\n", name);

        }

        else if ((mode & MODE_TYPE) == MODE_REGULAR)
        {

            writefile(starget, sid, offset + cpio_filedata(&header), filesize, target, directory);

        }

        else if ((mode & MODE_TYPE) == MODE_DIRECTORY)
        {

            if (!safename(name))
                channel_notify(source, MESSAGE_NOTIFY_ERROR, "Unsafe name skipped: %s\n", name);
            else if (!makedirectories(target, directory, namesize - 1))
                channel_notify(source, MESSAGE_NOTIFY_ERROR, "Directory could not be created: %s\n", name);

        }

        else
        {

            channel_notify(source, MESSAGE_NOTIFY_ERROR, "Unsupported entry skipped: %s\n", name);

        }

        offset += cpio_next(&header);

    }

    channel_notify(source, MESSAGE_NOTIFY_ERROR, "Archive is damaged: %s\n", archive);

}

static void readarchive(void)
{

    char *archive = paths[0].path;
    char *destination = (npaths == 2) ? paths[1].path : 0;
    unsigned int starget = paths[0].target;
    unsigned int sid = paths[0].id;
    unsigned int target = (destination) ? paths[1].target : 0;
    unsigned int directory = (destination) ? paths[1].id : 0;
    struct record record;

    if (sid && fs_stat(starget, sid, &record) && record.type != RECORD_TYPE_DIRECTORY)
    {

        if (!destination || (directory && isdirectory(target, directory)))
        {

            walk(archive, starget, sid, record.size, target, directory);

        }

        else
        {

            channel_notify(source, MESSAGE_NOTIFY_ERROR, "Directory not found: %s\n", destination);

        }

    }

    else
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "File not found: %s\n", archive);

    }

}

static void onpath(struct message *message)
{

    struct message_path *path = message_validate(MESSAGE_TYPE_PATH, message->data, message->length);

    if (path)
    {

        if (npaths < PATHS)
            buffer_copy(&paths[npaths++], path, sizeof (struct message_path));
        else
            npaths = PATHS + 1;

    }

}

static void onterm(struct message *message)
{

    unsigned int creating = cstring_length(config_getstring("output"));

    source = message->source;

    if (npaths >= 1 && npaths <= PATHS && (creating || npaths <= 2))
    {

        if (creating)
            createarchive();
        else
            readarchive();

    }

    else
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Usage: cpio <archive> [<directory>] or cpio -output <archive> <path>...\n");

    }

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_PATH, onpath);
    channel_bind(MESSAGE_TYPE_TERM, onterm);

}

