#include <fudge.h>
#include <abi.h>
#include <compression.h>

#define NUM_NAMES                       8
#define PATHSIZE                        1024
#define HEADERSIZE                      (46 + PATHSIZE)
#define CRCTABLE                        256
#define EOCDSIZE                        22
#define EOCDMAX                         (EOCDSIZE + 0xFFFF)
#define MEMSIZE                         0x02000000
#define CHUNKSIZE                       0x8000
#define GZIPHEADERSIZE                  10
#define PACKEDSIZE                      DEFLATE_BOUND(CHUNKSIZE)
#define TRAILERSIZE                     8

static unsigned int crctable[CRCTABLE];
static struct message_path archive;
static struct message_path destination;
static unsigned int paths;
static unsigned int memtarget;
static unsigned int memparent;
static unsigned int memid;
static unsigned char *data;
static unsigned int archivetarget;
static unsigned int archiveid;
static unsigned int archiveoffset;
static unsigned char chunk[CHUNKSIZE];
static unsigned char packed[PACKEDSIZE];
static struct deflate_compressor compressor;

static unsigned int read16(unsigned char *data)
{

    return data[0] | (data[1] << 8);

}

static unsigned int read32(unsigned char *data)
{

    return data[0] | (data[1] << 8) | (data[2] << 16) | ((unsigned int)data[3] << 24);

}

static void write16(unsigned char *out, unsigned int value)
{

    out[0] = value & 0xFF;
    out[1] = (value >> 8) & 0xFF;

}

static void write32(unsigned char *out, unsigned int value)
{

    write16(out, value & 0xFFFF);
    write16(out + 2, value >> 16);

}

static unsigned int crcupdate(unsigned int crc, unsigned char *data, unsigned int count)
{

    unsigned int i;

    for (i = 0; i < count; i++)
        crc = crctable[(crc ^ data[i]) & 0xFF] ^ (crc >> 8);

    return crc;

}

static unsigned int crc32(unsigned char *data, unsigned int count)
{

    return ~crcupdate(0xFFFFFFFF, data, count);

}

static unsigned int createmem(void)
{

    char name[32];
    unsigned int i;

    memtarget = fs_auth("mem:");
    memparent = (memtarget) ? fs_walk(memtarget, 0, "mem:") : 0;

    for (i = 0; i < NUM_NAMES && memparent && !memid; i++)
    {

        cstring_write_fmt(name, 32, 0, "zip%u\\0", &i);

        memid = fs_create(memtarget, memparent, RECORD_TYPE_NORMAL, name, cstring_length(name));

    }

    if (memid)
        data = fs_mmap(memtarget, memid, MEMSIZE);

    return data != 0;

}

static unsigned int fit(unsigned int count, unsigned int extra)
{

    if (count + extra >= count)
    {

        unsigned char zero = 0;

        return !(count + extra) || fs_write(memtarget, memid, &zero, 1, count + extra - 1) == 1;

    }

    return 0;

}

static char *fiterror(unsigned int count, unsigned int extra)
{

    return (count + extra < count || count + extra > MEMSIZE) ? "too big" : "out of memory";

}

static unsigned int inflate(unsigned char *in, unsigned int icount, unsigned char *out, unsigned int ocount, unsigned int *consumed)
{

    struct deflate d;

    deflate_init(&d, out, ocount, in, icount);

    if (deflate_decompress(&d) == DEFLATE_OK)
    {

        *consumed = d.ioffset;

    }

    else
    {

        return 0;

    }

    return d.ooffset == ocount;

}

static unsigned int isdirectory(unsigned int target, unsigned int id)
{

    struct record record;

    return fs_stat(target, id, &record) && record.type == RECORD_TYPE_DIRECTORY;

}

static unsigned int safename(char *name)
{

    if (name[0] && name[0] != '/' && !cstring_match(name, ".."))
    {

        unsigned int i;

        for (i = 0; name[i]; i++)
        {

            if (name[i] == ':' || name[i] == '\\')
                return 0;

            if (name[i] == '.' && name[i + 1] == '.' && (!i || name[i - 1] == '/') && (!name[i + 2] || name[i + 2] == '/'))
                return 0;

        }

        return 1;

    }

    return 0;

}

static unsigned int makedirectories(unsigned int target, unsigned int directory, char *path, unsigned int length)
{

    unsigned int parent = directory;
    unsigned int start = 0;

    while (start < length)
    {

        unsigned int end = buffer_eachbyte(path + start, length - start, '/', 0);
        unsigned int count = (end) ? end - 1 : length - start;

        if (count)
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

static unsigned int writefile(unsigned int source, unsigned int target, unsigned int directory, char *name, unsigned char *output, unsigned int count)
{

    unsigned int length = fs_dirlength(name);
    char *base = name + length;
    unsigned int parent = directory;

    if (length)
    {

        parent = makedirectories(target, directory, name, length);

        if (!parent)
        {

            channel_notify(source, MESSAGE_NOTIFY_ERROR, "Directory could not be created: %s\n", name);

            return 0;

        }

    }

    if (base[0])
    {

        unsigned int id;

        id = fs_walk(target, parent, base);

        if (id)
        {

            if (isdirectory(target, id) || !fs_remove(target, parent, id))
            {

                channel_notify(source, MESSAGE_NOTIFY_ERROR, "File could not be replaced: %s\n", name);

                return 0;

            }

        }

        id = fs_create(target, parent, RECORD_TYPE_NORMAL, base, cstring_length(base));

        if (id)
        {

            if (fs_write(target, id, output, count, 0) == count)
            {

                channel_send_fmt(source, MESSAGE_TYPE_DATA, "%s\n", name);

            }

            else
            {

                channel_notify(source, MESSAGE_NOTIFY_ERROR, "File could not be written: %s\n", name);

                return 0;

            }

        }

        else
        {

            channel_notify(source, MESSAGE_NOTIFY_ERROR, "File could not be created: %s\n", name);

            return 0;

        }

    }

    return 1;

}

static void gunzip(unsigned int source, unsigned int starget, unsigned int sid, unsigned int size, unsigned int dtarget, unsigned int did)
{

    char *base = archive.path + fs_dirlength(archive.path);
    unsigned int length = cstring_length(base);

    if (fit(size, 0))
    {

        char name[PATHSIZE];

        if (length > 3 && cstring_match(base + length - 3, ".gz"))
        {

            buffer_write(name, PATHSIZE, base, length - 3, 0);

            name[length - 3] = '\0';

        }

        else if (length > 4 && (cstring_match(base + length - 4, ".tgz") || cstring_match(base + length - 4, ".pkg")))
        {

            buffer_write(name, PATHSIZE, base, length - 4, 0);
            buffer_write(name, PATHSIZE, ".tar", 5, length - 4);

        }

        else
        {

            channel_notify(source, MESSAGE_NOTIFY_ERROR, "Name does not end with .gz, .tgz or .pkg: %s\n", archive.path);

            return;

        }

        if (fs_read_full(starget, sid, data, size, 0) == size && data[2] == 8 && size >= 18)
        {

            unsigned int offset = 10;
            unsigned int flags;
            unsigned int usize;

            flags = data[3];

            if (flags & 0x04)
                offset += 2 + read16(data + offset);

            if (flags & 0x08)
                for (; offset < size && data[offset]; offset++);

            if (flags & 0x08)
                offset++;

            if (flags & 0x10)
                for (; offset < size && data[offset]; offset++);

            if (flags & 0x10)
                offset++;

            if (flags & 0x02)
                offset += 2;

            usize = read32(data + size - 4);

            if (offset + 8 <= size)
            {

                if (fit(size, usize))
                {

                    unsigned int consumed;

                    if (inflate(data + offset, size - offset - 8, data + size, usize, &consumed) && crc32(data + size, usize) == read32(data + offset + consumed))
                    {

                        writefile(source, dtarget, did, name, data + size, usize);

                    }

                    else
                    {

                        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Archive is damaged: %s\n", archive.path);

                    }

                }

                else
                {

                    channel_notify(source, MESSAGE_NOTIFY_ERROR, "File %s: %s\n", fiterror(size, usize), archive.path);

                }

            }

            else
            {

                channel_notify(source, MESSAGE_NOTIFY_ERROR, "Archive is damaged: %s\n", archive.path);

            }

        }

        else
        {

            channel_notify(source, MESSAGE_NOTIFY_ERROR, "Archive could not be read: %s\n", archive.path);

        }

    }

    else
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Archive %s: %s\n", fiterror(size, 0), archive.path);

    }

}

static void extract(unsigned int source, unsigned int starget, unsigned int sid, unsigned char *header, unsigned int dtarget, unsigned int did)
{

    char name[PATHSIZE];
    unsigned int method = read16(header + 10);
    unsigned int crc = read32(header + 16);
    unsigned int csize = read32(header + 20);
    unsigned int usize = read32(header + 24);
    unsigned int length = read16(header + 28);
    unsigned int offset = read32(header + 42);

    buffer_write(name, PATHSIZE, header + 46, length, 0);

    name[length] = '\0';

    if (safename(name))
    {

        if (!(read16(header + 8) & 0x01) && (method == 0 || method == 8))
        {

            if (fit(csize, (method) ? usize : 0))
            {

                unsigned char local[30];

                if (fs_read_full(starget, sid, local, 30, offset) == 30 && read32(local) == 0x04034B50)
                {

                    unsigned char *output;

                    offset += 30 + read16(local + 26) + read16(local + 28);

                    output = (method) ? data + csize : data;

                    if (fs_read_full(starget, sid, data, csize, offset) == csize)
                    {

                        unsigned int consumed;

                        if ((!method || inflate(data, csize, output, usize, &consumed)) && (method || csize == usize) && crc32(output, usize) == crc)
                        {

                            writefile(source, dtarget, did, name, output, usize);

                        }

                        else
                        {

                            channel_notify(source, MESSAGE_NOTIFY_ERROR, "File is damaged: %s\n", name);

                        }

                    }

                    else
                    {

                        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Archive is damaged: %s\n", name);

                    }

                }

                else
                {

                    channel_notify(source, MESSAGE_NOTIFY_ERROR, "Archive is damaged: %s\n", name);

                }

            }

            else
            {

                channel_notify(source, MESSAGE_NOTIFY_ERROR, "File %s: %s\n", fiterror(csize, (method) ? usize : 0), name);

            }

        }

        else
        {

            channel_notify(source, MESSAGE_NOTIFY_ERROR, "Unsupported method or encryption: %s\n", name);

        }

    }

    else
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Unsafe name skipped: %s\n", name);

    }

}

static void unzip(unsigned int source, unsigned int starget, unsigned int sid, unsigned int size, unsigned int dtarget, unsigned int did)
{

    unsigned int tail = (size < EOCDMAX) ? size : EOCDMAX;

    if (tail >= EOCDSIZE && fit(tail, 0) && fs_read_full(starget, sid, data, tail, size - tail) == tail)
    {

        unsigned int i;

        for (i = tail - EOCDSIZE + 1; i > 0 && read32(data + i - 1) != 0x06054B50; i--);

        if (i)
        {

            unsigned int entries;
            unsigned int offset;

            entries = read16(data + i - 1 + 10);
            offset = read32(data + i - 1 + 16);

            if (entries != 0xFFFF && offset != 0xFFFFFFFF)
            {

                unsigned char header[HEADERSIZE];

                for (i = 0; i < entries; i++)
                {

                    unsigned int count = fs_read_full(starget, sid, header, HEADERSIZE, offset);

                    if (count < 46 || read32(header) != 0x02014B50 || 46 + read16(header + 28) > count || read16(header + 28) >= PATHSIZE)
                    {

                        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Archive is damaged: %s\n", archive.path);

                        return;

                    }

                    extract(source, starget, sid, header, dtarget, did);

                    offset += 46 + read16(header + 28) + read16(header + 30) + read16(header + 32);

                }

            }

            else
            {

                channel_notify(source, MESSAGE_NOTIFY_ERROR, "Zip64 is not supported: %s\n", archive.path);

            }

        }

        else
        {

            channel_notify(source, MESSAGE_NOTIFY_ERROR, "Archive is damaged: %s\n", archive.path);

        }

    }

    else
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Archive could not be read: %s\n", archive.path);

    }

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

static unsigned int compress(unsigned int source, unsigned int target, unsigned int id, unsigned int size)
{

    unsigned char header[GZIPHEADERSIZE];
    unsigned char trailer[TRAILERSIZE];

    buffer_clear(header, GZIPHEADERSIZE);

    header[0] = 0x1F;
    header[1] = 0x8B;
    header[2] = 8;
    header[9] = 255;

    if (put(header, GZIPHEADERSIZE))
    {

        unsigned int crc = 0xFFFFFFFF;
        unsigned int total = 0;

        deflate_initcompressor(&compressor);

        do
        {

            unsigned int count = (size - total < CHUNKSIZE) ? size - total : CHUNKSIZE;

            if (count && fs_read_full(target, id, chunk, count, total) != count)
            {

                channel_notify(source, MESSAGE_NOTIFY_ERROR, "File could not be read: %s\n", archive.path);

                return 0;

            }

            crc = crcupdate(crc, chunk, count);
            total += count;

            if (!put(packed, deflate_compress(&compressor, chunk, count, total == size, packed)))
                return 0;

        } while (total < size);

        write32(trailer, ~crc);
        write32(trailer + 4, size);

    }

    else
    {

        return 0;

    }

    return put(trailer, TRAILERSIZE);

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

static void createarchive(unsigned int source)
{

    unsigned int starget = archive.target;
    unsigned int sid = archive.id;

    if (resolveoutput(&destination))
    {

        unsigned int length;
        char *base;

        base = destination.path + fs_dirlength(destination.path);
        length = cstring_length(base);

        if ((length >= 4 && cstring_match(base + length - 3, ".gz")) || (length >= 5 && cstring_match(base + length - 4, ".pkg")))
        {

            struct record record;

            if (sid && fs_stat(starget, sid, &record) && record.type != RECORD_TYPE_DIRECTORY)
            {

                unsigned int parent;

                archivetarget = destination.target;
                parent = destination.parent;
                archiveid = destination.id;

                if (parent)
                {

                    if (!archiveid || (!isdirectory(archivetarget, archiveid) && fs_remove(archivetarget, parent, archiveid)))
                    {

                        archiveid = fs_create(archivetarget, parent, RECORD_TYPE_NORMAL, base, length);

                        if (archiveid)
                        {

                            if (!compress(source, starget, sid, record.size))
                            {

                                channel_notify(source, MESSAGE_NOTIFY_ERROR, "Archive could not be written: %s\n", destination.path);
                                fs_remove(archivetarget, parent, archiveid);

                            }

                        }

                        else
                        {

                            channel_notify(source, MESSAGE_NOTIFY_ERROR, "File could not be created: %s\n", destination.path);

                        }

                    }

                    else
                    {

                        channel_notify(source, MESSAGE_NOTIFY_ERROR, "File could not be replaced: %s\n", destination.path);

                    }

                }

                else
                {

                    channel_notify(source, MESSAGE_NOTIFY_ERROR, "Path not found: %s\n", destination.path);

                }

            }

            else
            {

                channel_notify(source, MESSAGE_NOTIFY_ERROR, "File not found: %s\n", archive.path);

            }

        }

        else
        {

            channel_notify(source, MESSAGE_NOTIFY_ERROR, "Name does not end with .gz or .pkg: %s\n", destination.path);

        }

    }

    else
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Path too long: %s\n", config_getstring("output"));

    }

}

static void onpath(struct message *message)
{

    struct message_path *path = message_validate(MESSAGE_TYPE_PATH, message->data, message->length);

    if (path)
    {

        if (paths < 2)
        {

            buffer_copy((paths) ? &destination : &archive, path, sizeof (struct message_path));

        }

        paths++;

    }

}

static void onterm(struct message *message)
{

    unsigned int creating = cstring_length(config_getstring("output"));
    unsigned int starget = archive.target;
    unsigned int sid = archive.id;
    unsigned int dtarget = (paths == 2) ? destination.target : starget;

    if ((!creating || paths == 1) && (creating || (paths >= 1 && paths <= 2)))
    {

        if (!creating)
        {

            struct record record;

            if (sid && fs_stat(starget, sid, &record) && record.type != RECORD_TYPE_DIRECTORY)
            {

                unsigned int did = 0;

                if (dtarget)
                    did = (paths == 2) ? destination.id : archive.parent;

                if (did && isdirectory(dtarget, did))
                {

                    unsigned char magic[4];

                    if (fs_read_full(starget, sid, magic, 4, 0) != 4)
                        magic[0] = 0;

                    if ((magic[0] == 0x1F && magic[1] == 0x8B) || (magic[0] == 'P' && magic[1] == 'K'))
                    {

                        if (createmem())
                        {

                            if (magic[0] == 0x1F)
                                gunzip(message->source, starget, sid, record.size, dtarget, did);
                            else
                                unzip(message->source, starget, sid, record.size, dtarget, did);

                            fs_munmap(memtarget, memid);

                        }

                        else
                        {

                            channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "No mem: file could be mapped\n");

                        }

                        if (memid)
                            fs_remove(memtarget, memparent, memid);

                    }

                    else
                    {

                        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Not a zip or gzip file: %s\n", archive.path);

                    }

                }

                else
                {

                    channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Directory not found: %s\n", (paths == 2) ? destination.path : archive.path);

                }

            }

            else
            {

                channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "File not found: %s\n", archive.path);

            }

        }

        else
        {

            createarchive(message->source);

        }

    }

    else
    {

        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Usage: zip <archive> [<directory>] or zip -output <archive>.gz|.pkg <file>\n");

    }

}

void init(void)
{

    unsigned int i;

    for (i = 0; i < CRCTABLE; i++)
    {

        unsigned int crc = i;
        unsigned int j;

        for (j = 0; j < 8; j++)
            crc = (crc & 1) ? 0xEDB88320 ^ (crc >> 1) : crc >> 1;

        crctable[i] = crc;

    }

    channel_bind(MESSAGE_TYPE_PATH, onpath);
    channel_bind(MESSAGE_TYPE_TERM, onterm);

}

