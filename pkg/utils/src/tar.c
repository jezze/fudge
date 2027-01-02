#include <fudge.h>
#include <abi.h>
#include <disk.h>

#define PATHS                           16
#define PATHSIZE                        1024
#define COPYSIZE                        0x1000
#define NAMESIZE                        100
#define PREFIXSIZE                      155
#define CHECKSUMOFFSET                  148
#define CHECKSUMSIZE                    8
#define PROGRESSSTEPS                   32

static struct message_path paths[PATHS];
static unsigned int npaths;
static unsigned int source;
static unsigned int archivetarget;
static unsigned int archiveid;
static unsigned int archiveoffset;
static char name[PATHSIZE];
static char copybuffer[COPYSIZE];
static unsigned int progress;
static unsigned int progressnext;

static unsigned int fieldlength(char *field, unsigned int size)
{

    unsigned int length;

    for (length = 0; length < size && field[length]; length++);

    return length;

}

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

    unsigned int count = (TAR_BLOCK_SIZE - archiveoffset % TAR_BLOCK_SIZE) % TAR_BLOCK_SIZE;

    buffer_clear(copybuffer, count);

    return put(copybuffer, count);

}

static void writeoctal(char *field, unsigned int size, unsigned int value)
{

    unsigned int i;

    for (i = size - 1; i > 0; i--)
    {

        field[i - 1] = '0' + (value & 7);
        value >>= 3;

    }

    field[size - 1] = '\0';

}

static unsigned int splitname(unsigned int length)
{

    unsigned int i;

    for (i = (length - 1 < PREFIXSIZE) ? length - 1 : PREFIXSIZE; i > 0; i--)
    {

        if (name[i] == '/' && length - i - 1 > NAMESIZE)
            return 0;

        if (name[i] == '/' && length - i - 1 > 0)
            return i;

    }

    return 0;

}

static unsigned int writeheader(char type, unsigned int mode, unsigned int size, unsigned int length)
{

    struct tar_header header;
    unsigned char *address = (unsigned char *)&header;
    unsigned int split = (length > NAMESIZE) ? splitname(length) : 0;

    if (length <= NAMESIZE || split)
    {

        unsigned int checksum = 0;
        unsigned int i;

        buffer_clear(&header, TAR_BLOCK_SIZE);

        if (split)
        {

            buffer_write(header.prefix, PREFIXSIZE, name, split, 0);
            buffer_write(header.name, NAMESIZE, name + split + 1, length - split - 1, 0);

        }

        else
        {

            buffer_write(header.name, NAMESIZE, name, length, 0);

        }

        writeoctal(header.mode, 8, mode);
        writeoctal(header.uid, 8, 0);
        writeoctal(header.gid, 8, 0);
        writeoctal(header.size, 12, size);
        writeoctal(header.mtime, 12, 0);
        buffer_write(header.typeflag, 1, &type, 1, 0);
        buffer_write(header.magic, 6, "ustar", 6, 0);
        buffer_write(header.version, 2, "00", 2, 0);
        buffer_write(header.checksum, CHECKSUMSIZE, "        ", CHECKSUMSIZE, 0);

        for (i = 0; i < TAR_BLOCK_SIZE; i++)
            checksum += address[i];

        writeoctal(header.checksum, CHECKSUMSIZE - 1, checksum);
        buffer_write(header.checksum, CHECKSUMSIZE, " ", 1, CHECKSUMSIZE - 1);

    }

    else
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Name too long: %w\n", name, &length);

        return 0;

    }

    return put(&header, TAR_BLOCK_SIZE);

}

static unsigned int addfile(unsigned int target, unsigned int id, unsigned int size, unsigned int length)
{

    if (writeheader(TAR_TYPEFLAG_REGULAR, 0644, size, length))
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

    if (length)
    {

        if (length + 1 >= PATHSIZE)
        {

            channel_notify(source, MESSAGE_NOTIFY_ERROR, "Name too long: %w\n", name, &length);

            return 0;

        }

        buffer_write(name, PATHSIZE, "/", 1, length);

        if (!writeheader(TAR_TYPEFLAG_DIRECTORY, 0755, 0, length + 1))
            return 0;

    }

    while ((count = fs_read(target, id, data, MESSAGE_SIZE, offset)))
    {

        unsigned int i;

        for (i = 0; i < count; i += sizeof (struct record))
        {

            struct record record;
            unsigned int childlength = length;

            buffer_copy(&record, data + i, sizeof (struct record));

            offset = record.offset;

            if ((record.length == 1 && record.name[0] == '.') || (record.length == 2 && record.name[0] == '.' && record.name[1] == '.'))
                continue;

            if (target == archivetarget && record.id == archiveid)
                continue;

            if (length + 1 + record.length >= PATHSIZE)
            {

                channel_notify(source, MESSAGE_NOTIFY_ERROR, "Name too long: %w\n", name, &length);

                return 0;

            }

            if (length)
                childlength += buffer_write(name, PATHSIZE, "/", 1, childlength);

            childlength += buffer_write(name, PATHSIZE, record.name, record.length, childlength);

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

    return 1;

}

static unsigned int addpath(unsigned int index)
{

    char *path = paths[index].path;
    unsigned int target = paths[index].target;
    unsigned int id = paths[index].id;
    unsigned int service = buffer_eachbyte(path, cstring_length(path), ':', 0);
    unsigned int end = cstring_length(path);
    unsigned int length;
    struct record record;

    if (id && fs_stat(target, id, &record))
    {

        unsigned int start;

        while (end > service && path[end - 1] == '/')
            end--;

        for (start = end; start > service && path[start - 1] != '/'; start--);

        length = buffer_write(name, PATHSIZE, path + start, end - start, 0);

        if (length == 1 && name[0] == '.')
            length = 0;

        if (record.type != RECORD_TYPE_DIRECTORY)
        {

            if (!length || !safename(name))
            {

                channel_notify(source, MESSAGE_NOTIFY_ERROR, "Path not supported: %s\n", path);

                return 0;

            }

        }

        else
        {

            return adddirectory(target, id, length);

        }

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

                    buffer_clear(copybuffer, TAR_BLOCK_SIZE * 2);

                    if (i < npaths || !put(copybuffer, TAR_BLOCK_SIZE * 2))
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

static void readname(struct tar_header *header, char *out)
{

    unsigned int plength = (buffer_match(header->magic, "ustar", 5)) ? fieldlength(header->prefix, sizeof (header->prefix)) : 0;
    unsigned int nlength = fieldlength(header->name, sizeof (header->name));
    unsigned int offset = 0;

    if (plength)
    {

        offset += buffer_write(out, PATHSIZE, header->prefix, plength, offset);
        offset += buffer_write(out, PATHSIZE, "/", 1, offset);

    }

    offset += buffer_write(out, PATHSIZE, header->name, nlength, offset);

    out[offset] = '\0';

}

static void showprogress(unsigned int count, unsigned int total)
{

    if (progress && count >= progressnext)
    {

        channel_send_fmt(source, MESSAGE_TYPE_DATA, "written count \"%u\" total \"%u\"\n", &count, &total);

        progressnext = count + total / PROGRESSSTEPS;

    }

}

static unsigned int copyfile(unsigned int starget, unsigned int sid, unsigned int offset, unsigned int size, unsigned int target, unsigned int id, unsigned int asize)
{

    unsigned int total = 0;

    while (total < size)
    {

        unsigned int count = fs_read_full(starget, sid, copybuffer, (size - total < COPYSIZE) ? size - total : COPYSIZE, offset + total);

        if (!count || fs_write(target, id, copybuffer, count, total) != count)
            return 0;

        total += count;

        showprogress(offset + total, asize);

    }

    return 1;

}

static unsigned int makedirectories(unsigned int target, unsigned int directory, char *path, unsigned int length)
{

    unsigned int parent = directory;
    unsigned int start = 0;

    while (start < length)
    {

        unsigned int end = buffer_eachbyte(path + start, length - start, '/', 0);
        unsigned int count = (end) ? end - 1 : length - start;

        if (count && (count != 1 || path[start] != '.'))
        {

            char component[RECORD_NAMESIZE];
            unsigned int id;

            if (count >= RECORD_NAMESIZE)
                return 0;

            buffer_write(component, RECORD_NAMESIZE, path + start, count, 0);

            component[count] = '\0';
            id = fs_walk(target, parent, component);

            if (!id)
                id = fs_create(target, parent, RECORD_TYPE_DIRECTORY, component, count);

            if (!id || !isdirectory(target, id))
                return 0;

            parent = id;

        }

        start += count + 1;

    }

    return parent;

}

static void writefile(unsigned int starget, unsigned int sid, unsigned int offset, unsigned int size, unsigned int target, unsigned int directory, char *path, unsigned int asize)
{

    unsigned int length = fs_dirlength(path);
    char *base = path + length;
    unsigned int parent = directory;

    if (safename(path) && base[0])
    {

        unsigned int id;

        if (length)
        {

            parent = makedirectories(target, directory, path, length);

            if (!parent)
            {

                channel_notify(source, MESSAGE_NOTIFY_ERROR, "Directory could not be created: %s\n", path);

                return;

            }

        }

        id = fs_walk(target, parent, base);

        if (id)
        {

            if (isdirectory(target, id) || !fs_remove(target, parent, id))
            {

                channel_notify(source, MESSAGE_NOTIFY_ERROR, "File could not be replaced: %s\n", path);

                return;

            }

        }

        id = fs_create(target, parent, RECORD_TYPE_NORMAL, base, cstring_length(base));

        if (id)
        {

            if (copyfile(starget, sid, offset, size, target, id, asize))
            {

                if (!progress)
                    channel_send_fmt(source, MESSAGE_TYPE_DATA, "%s\n", path);

            }

            else
            {

                channel_notify(source, MESSAGE_NOTIFY_ERROR, "File could not be written: %s\n", path);

            }

        }

        else
        {

            channel_notify(source, MESSAGE_NOTIFY_ERROR, "File could not be created: %s\n", path);

        }

    }

    else
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Unsafe name skipped: %s\n", path);

    }

}

static void extract(char *archive, unsigned int starget, unsigned int sid, unsigned int size, unsigned int dtarget, unsigned int did)
{

    struct tar_header header;
    unsigned int skipnext = 0;
    unsigned int offset = 0;

    while (offset < size)
    {

        char path[PATHSIZE];
        unsigned int fsize;

        if (size - offset < TAR_BLOCK_SIZE || fs_read_full(starget, sid, &header, TAR_BLOCK_SIZE, offset) != TAR_BLOCK_SIZE)
        {

            channel_notify(source, MESSAGE_NOTIFY_ERROR, "Archive is damaged: %s\n", archive);

            return;

        }

        if (!header.name[0])
        {

            progressnext = 0;

            showprogress(size, size);

            return;

        }

        fsize = tar_readvalue(header.size, sizeof (header.size));

        if (!tar_validate(&header) || fsize > size - offset - TAR_BLOCK_SIZE)
        {

            channel_notify(source, MESSAGE_NOTIFY_ERROR, "Archive is damaged: %s\n", archive);

            return;

        }

        readname(&header, path);

        if (skipnext)
        {

            channel_notify(source, MESSAGE_NOTIFY_ERROR, "Long name not supported, skipped: %s\n", path);

            skipnext = 0;

        }

        else
        {

            switch (header.typeflag[0])
            {

            case 'L':
            case 'K':
                skipnext = 1;

                break;

            case 'x':
            case 'g':
                break;

            case TAR_TYPEFLAG_DIRECTORY:
                if (!safename(path))
                    channel_notify(source, MESSAGE_NOTIFY_ERROR, "Unsafe name skipped: %s\n", path);
                else if (!makedirectories(dtarget, did, path, cstring_length(path)))
                    channel_notify(source, MESSAGE_NOTIFY_ERROR, "Directory could not be created: %s\n", path);

                break;

            case TAR_TYPEFLAG_REGULAR:
            case '\0':
                writefile(starget, sid, offset + TAR_BLOCK_SIZE, fsize, dtarget, did, path, size);

                break;

            default:
                channel_notify(source, MESSAGE_NOTIFY_ERROR, "Unsupported entry skipped: %s\n", path);

                break;

            }

        }

        offset = tar_next(&header, offset);

    }

}

static void readarchive(void)
{

    char *archive = paths[0].path;
    char *destination = (npaths == 2) ? paths[1].path : 0;
    unsigned int starget = paths[0].target;
    unsigned int sid = paths[0].id;
    unsigned int dtarget = (destination) ? paths[1].target : starget;
    struct record record;

    if (sid && fs_stat(starget, sid, &record) && record.type != RECORD_TYPE_DIRECTORY)
    {

        unsigned int did = 0;

        if (dtarget)
            did = (destination) ? paths[1].id : paths[0].parent;

        if (did && isdirectory(dtarget, did))
        {

            extract(archive, starget, sid, record.size, dtarget, did);

        }

        else
        {

            channel_notify(source, MESSAGE_NOTIFY_ERROR, "Directory not found: %s\n", (destination) ? destination : archive);

        }

    }

    else
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "File not found: %s\n", archive);

    }

}

static void onpath(struct message *message)
{

    struct message_path *path = message_validate(message);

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
    progress = cstring_length(config_getstring("progress"));

    if (npaths >= 1 && npaths <= PATHS && (creating || npaths <= 2))
    {

        if (creating)
            createarchive();
        else
            readarchive();

    }

    else
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Usage: tar <archive> [<directory>] or tar -output <archive> <path>...\n");

    }

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_PATH, onpath);
    channel_bind(MESSAGE_TYPE_TERM, onterm);

}

