#include <fudge.h>
#include <abi.h>
#include <binary.h>

#define PATHS                           1024
#define PATHDATASIZE                    0x20000
#define SYMBOLS                         8192
#define SYMBOLDATASIZE                  0x40000
#define LONGNAMESIZE                    0x8000
#define NAMESIZE                        256
#define COPYSIZE                        0x1000
#define CHUNKSIZE                       0x1800
#define HEADERSIZE                      60
#define ELFHEADERSIZE                   64
#define SHORTNAME                       15
#define MAGIC                           "!<arch>\n"
#define MAGICSIZE                       8
#define BIND_GLOBAL                     1
#define BIND_WEAK                       2
#define BIND_UNIQUE                     10

struct arheader
{

    char name[16];
    char date[12];
    char uid[6];
    char gid[6];
    char mode[8];
    char size[10];
    char magic[2];

};

static char pathdata[PATHDATASIZE];
static unsigned int pathoffsets[PATHS];
static unsigned int pathtargets[PATHS];
static unsigned int pathparents[PATHS];
static unsigned int pathids[PATHS];
static unsigned int npaths;
static unsigned int pathcount;
static unsigned int membersizes[PATHS];
static unsigned int memberoffsets[PATHS];
static unsigned int membernames[PATHS];
static char symboldata[SYMBOLDATASIZE];
static unsigned int symbolcount;
static unsigned int symbolmembers[SYMBOLS];
static unsigned int nsymbols;
static char longnames[LONGNAMESIZE];
static unsigned int nlongnames;
static unsigned int source;
static unsigned int archivetarget;
static unsigned int archiveid;
static unsigned int archiveoffset;
static unsigned char copybuffer[COPYSIZE];
static unsigned char chunk[CHUNKSIZE];

static char *getpath(unsigned int index)
{

    return pathdata + pathoffsets[index];

}

static char *getbase(unsigned int index)
{

    return getpath(index) + fs_dirlength(getpath(index));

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

static unsigned int padding(unsigned int count)
{

    return count & 1;

}

static void writefield(char *field, unsigned int size, char *text)
{

    buffer_write(field, size, "                ", size, 0);
    buffer_write(field, size, text, cstring_length(text), 0);

}

static unsigned int putheader(char *name, char *mode, unsigned int size, unsigned int full)
{

    struct arheader header;
    char text[16];

    cstring_write_fmt(text, 16, 0, "%u\\0", &size);
    writefield(header.name, 16, name);
    writefield(header.date, 12, (full) ? "0" : "");
    writefield(header.uid, 6, (full) ? "0" : "");
    writefield(header.gid, 6, (full) ? "0" : "");
    writefield(header.mode, 8, mode);
    writefield(header.size, 10, text);
    buffer_copy(header.magic, "`\n", 2);

    return put(&header, HEADERSIZE);

}

static unsigned int ishostelf(unsigned char *raw)
{

    if (buffer_match(raw, "\177ELF", 4))
    {

        unsigned int class = (sizeof (unsigned long) == 8) ? ELF_IDENTITY_CLASS_64 : ELF_IDENTITY_CLASS_32;
        unsigned short value = 1;
        unsigned char bytes[2];

        buffer_copy(bytes, &value, 2);

        return raw[ELF_IDENTITY_CLASS] == class && raw[ELF_IDENTITY_CLASS + 1] == ((bytes[0]) ? ELF_IDENTITY_DATA_2LSB : ELF_IDENTITY_DATA_2MSB);

    }

    return 0;

}

static unsigned int addsymbol(unsigned int member, unsigned int target, unsigned int id, unsigned int name)
{

    char text[NAMESIZE];
    unsigned int count = fs_read_full(target, id, text, NAMESIZE, name);
    unsigned int length = buffer_findbyte(text, count, '\0');

    if (length != count)
    {

        if (nsymbols != SYMBOLS && symbolcount + length + 1 <= SYMBOLDATASIZE)
        {

            symbolcount += buffer_write(symboldata, SYMBOLDATASIZE, text, length + 1, symbolcount);
            symbolmembers[nsymbols++] = member;

        }

        else
        {

            channel_notify(source, MESSAGE_NOTIFY_ERROR, "Too many symbols: %s\n", getpath(member));

            return 0;

        }

    }

    return 1;

}

static unsigned int readsection(unsigned int target, unsigned int id, unsigned int offset, unsigned int index, unsigned int size, struct elf64_sectionheader *section)
{

    if (sizeof (unsigned long) == 8)
        return fs_read_full(target, id, section, sizeof (struct elf64_sectionheader), offset + index * size) == sizeof (struct elf64_sectionheader);

    else
    {

        struct elf_sectionheader header;

        if (fs_read_full(target, id, &header, sizeof (struct elf_sectionheader), offset + index * size) == sizeof (struct elf_sectionheader))
        {

            section->type = header.type;
            section->offset = header.offset;
            section->size = header.size;
            section->link = header.link;
            section->esize = header.esize;

            return 1;

        }

        else
        {

            return 0;

        }

    }

}

static unsigned int addsymbols(unsigned int member, unsigned int target, unsigned int id)
{

    unsigned char raw[ELFHEADERSIZE];

    if (fs_read_full(target, id, raw, ELFHEADERSIZE, 0) == ELFHEADERSIZE && ishostelf(raw))
    {

        struct elf64_sectionheader symtab;
        unsigned int shoffset;
        unsigned int shsize;
        unsigned int shcount;
        unsigned int i;

        if (sizeof (unsigned long) == 8)
        {

            struct elf64_header header;

            buffer_copy(&header, raw, sizeof (struct elf64_header));

            shoffset = header.shoffset;
            shsize = header.shsize;
            shcount = header.shcount;

        }

        else
        {

            struct elf_header header;

            buffer_copy(&header, raw, sizeof (struct elf_header));

            shoffset = header.shoffset;
            shsize = header.shsize;
            shcount = header.shcount;

        }

        for (i = 0; i < shcount; i++)
        {

            if (!readsection(target, id, shoffset, i, shsize, &symtab))
                return 1;

            if (symtab.type == ELF_SECTION_TYPE_SYMTAB)
                break;

        }

        if (i != shcount && symtab.esize && symtab.esize <= CHUNKSIZE)
        {

            struct elf64_sectionheader strtab;

            if (readsection(target, id, shoffset, symtab.link, shsize, &strtab))
            {

                unsigned int total;

                total = symtab.size / symtab.esize;

                for (i = 1; i < total; i++)
                {

                    unsigned int perchunk = CHUNKSIZE / symtab.esize;
                    unsigned int at = (i % perchunk) * symtab.esize;
                    unsigned int bind;
                    unsigned int shindex;
                    unsigned int name;

                    if (i == 1 || !(i % perchunk))
                    {

                        unsigned int first = (i == 1) ? 0 : i;
                        unsigned int count = (total - first < perchunk) ? total - first : perchunk;

                        if (fs_read_full(target, id, chunk, count * symtab.esize, symtab.offset + first * symtab.esize) != count * symtab.esize)
                            return 1;

                    }

                    if (sizeof (unsigned long) == 8)
                    {

                        struct elf64_symbol symbol;

                        buffer_copy(&symbol, &chunk[at], sizeof (struct elf64_symbol));

                        bind = symbol.info >> 4;
                        shindex = symbol.shindex;
                        name = symbol.name;

                    }

                    else
                    {

                        struct elf_symbol symbol;

                        buffer_copy(&symbol, &chunk[at], sizeof (struct elf_symbol));

                        bind = symbol.info >> 4;
                        shindex = symbol.shindex;
                        name = symbol.name;

                    }

                    if ((bind == BIND_GLOBAL || bind == BIND_WEAK || bind == BIND_UNIQUE) && shindex != ELF_SECTION_INDEX_UNDEFINED)
                    {

                        if (name < strtab.size && !addsymbol(member, target, id, strtab.offset + name))
                            return 0;

                    }

                }

            }

        }

    }

    return 1;

}

static unsigned int readmembers(unsigned int count)
{

    unsigned int i;

    for (i = 0; i < count; i++)
    {

        char *path = getpath(i);
        char *base = getbase(i);
        unsigned int length = cstring_length(base);
        unsigned int target = pathtargets[i];
        unsigned int id = pathids[i];
        struct record record;

        if (!id || !fs_stat(target, id, &record) || record.type == RECORD_TYPE_DIRECTORY)
        {

            channel_notify(source, MESSAGE_NOTIFY_ERROR, "File not found: %s\n", path);

            return 0;

        }

        membersizes[i] = record.size;
        membernames[i] = nlongnames;

        if (length > SHORTNAME)
        {

            if (nlongnames + length + 2 > LONGNAMESIZE)
            {

                channel_notify(source, MESSAGE_NOTIFY_ERROR, "Too many long names: %s\n", path);

                return 0;

            }

            nlongnames += cstring_write_fmt(longnames, LONGNAMESIZE, nlongnames, "%s/\n", base);

        }

        if (!addsymbols(i, target, id))
            return 0;

    }

    return 1;

}

static unsigned int putindex(unsigned int count)
{

    unsigned int size = 4 + nsymbols * 4 + symbolcount + padding(symbolcount);
    unsigned int position = MAGICSIZE + HEADERSIZE + size;
    unsigned int i;

    if (nlongnames)
        position += HEADERSIZE + nlongnames + padding(nlongnames);

    for (i = 0; i < count; i++)
    {

        memberoffsets[i] = position;
        position += HEADERSIZE + membersizes[i] + padding(membersizes[i]);

    }

    if (putheader("/", "0", size, 1))
    {

        unsigned char value[4];

        value[0] = nsymbols >> 24;
        value[1] = nsymbols >> 16;
        value[2] = nsymbols >> 8;
        value[3] = nsymbols;

        if (put(value, 4))
        {

            for (i = 0; i < nsymbols; i++)
            {

                unsigned int offset = memberoffsets[symbolmembers[i]];

                value[0] = offset >> 24;
                value[1] = offset >> 16;
                value[2] = offset >> 8;
                value[3] = offset;

                if (!put(value, 4))
                    return 0;

            }

        }

        else
        {

            return 0;

        }

    }

    else
    {

        return 0;

    }

    return put(symboldata, symbolcount) && put("", padding(symbolcount));

}

static unsigned int putmember(unsigned int index)
{

    char *base = getbase(index);
    unsigned int length = cstring_length(base);
    unsigned int target = pathtargets[index];
    unsigned int id = pathids[index];
    unsigned int size = membersizes[index];
    char name[NAMESIZE];

    if (length > SHORTNAME)
        cstring_write_fmt(name, NAMESIZE, 0, "/%u\\0", &membernames[index]);
    else
        cstring_write_fmt(name, NAMESIZE, 0, "%s/\\0", base);

    if (putheader(name, "644", size, 1))
    {

        unsigned int total = 0;

        while (total < size)
        {

            unsigned int count = fs_read_full(target, id, copybuffer, (size - total < COPYSIZE) ? size - total : COPYSIZE, total);

            if (!count || !put(copybuffer, count))
                return 0;

            total += count;

        }

    }

    else
    {

        return 0;

    }

    return put("\n", padding(size));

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
    unsigned int count = npaths;

    if (resolveoutput(&output))
    {

        if (readmembers(count))
        {

            char *base;
            unsigned int parent;

            base = path + fs_dirlength(path);
            archivetarget = output.target;
            parent = output.parent;
            archiveid = output.id;

            if (parent)
            {

                if (archiveid)
                {

                    struct record record;

                    if ((fs_stat(archivetarget, archiveid, &record) && record.type == RECORD_TYPE_DIRECTORY) || !fs_remove(archivetarget, parent, archiveid))
                    {

                        channel_notify(source, MESSAGE_NOTIFY_ERROR, "File could not be replaced: %s\n", path);

                        return;

                    }

                }

                archiveid = fs_create(archivetarget, parent, RECORD_TYPE_NORMAL, base, cstring_length(base));

                if (archiveid)
                {

                    if (put(MAGIC, MAGICSIZE) && putindex(count))
                    {

                        unsigned int valid = 1;
                        unsigned int i;

                        if (nlongnames)
                            valid = putheader("//", "", nlongnames + padding(nlongnames), 0) && put(longnames, nlongnames) && put("\n", padding(nlongnames));

                        for (i = 0; valid && i < count; i++)
                            valid = putmember(i);

                        if (valid)
                            return;

                    }

                    channel_notify(source, MESSAGE_NOTIFY_ERROR, "Archive could not be written: %s\n", path);
                    fs_remove(archivetarget, parent, archiveid);

                }

                else
                {

                    channel_notify(source, MESSAGE_NOTIFY_ERROR, "File could not be created: %s\n", path);

                }

            }

            else
            {

                channel_notify(source, MESSAGE_NOTIFY_ERROR, "Path not found: %s\n", path);

            }

        }

    }

    else
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Path too long: %s\n", config_getstring("output"));

    }

}

static void listarchive(void)
{

    char *path = getpath(0);
    unsigned int target = pathtargets[0];
    unsigned int id = pathids[0];
    unsigned int offset = MAGICSIZE;
    struct record record;

    if (id && fs_stat(target, id, &record))
    {

        char magic[MAGICSIZE];

        if (fs_read_full(target, id, magic, MAGICSIZE, 0) == MAGICSIZE && buffer_match(magic, MAGIC, MAGICSIZE))
        {

            while (offset + HEADERSIZE <= record.size)
            {

                struct arheader header;
                unsigned int size;

                if (fs_read_full(target, id, &header, HEADERSIZE, offset) != HEADERSIZE || !buffer_match(header.magic, "`\n", 2))
                {

                    channel_notify(source, MESSAGE_NOTIFY_ERROR, "Archive is damaged: %s\n", path);

                    return;

                }

                size = cstring_read_value(header.size, buffer_findbyte(header.size, 10, ' '), 10);

                if (header.name[0] == '/' && cstring_isdigit(header.name[1]))
                {

                    unsigned int name = cstring_read_value(header.name + 1, buffer_findbyte(header.name + 1, 15, ' '), 10);

                    if (name < nlongnames)
                    {

                        unsigned int length = buffer_findbyte(longnames + name, nlongnames - name, '/');

                        channel_send_fmt(source, MESSAGE_TYPE_DATA, "%w\n", longnames + name, &length);

                    }

                }

                else if (header.name[0] == '/' && header.name[1] == '/')
                {

                    nlongnames = fs_read_full(target, id, longnames, (size < LONGNAMESIZE) ? size : LONGNAMESIZE, offset + HEADERSIZE);

                }

                else if (header.name[0] != '/')
                {

                    unsigned int length = buffer_findbyte(header.name, 16, '/');

                    channel_send_fmt(source, MESSAGE_TYPE_DATA, "%w\n", header.name, &length);

                }

                offset += HEADERSIZE + size + padding(size);

            }

        }

        else
        {

            channel_notify(source, MESSAGE_NOTIFY_ERROR, "Not an archive: %s\n", path);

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

        unsigned int length;

        length = cstring_length_zero(path->path);

        if (npaths < PATHS && pathcount + length <= PATHDATASIZE)
        {

            pathoffsets[npaths] = pathcount;
            pathtargets[npaths] = path->target;
            pathparents[npaths] = path->parent;
            pathids[npaths] = path->id;
            pathcount += buffer_write(pathdata, PATHDATASIZE, path->path, length, pathcount);
            npaths++;

        }

        else
        {

            npaths = PATHS + 1;

        }

    }

}

static void onterm(struct message *message)
{

    unsigned int creating = cstring_length(config_getstring("output"));
    unsigned int valid = (creating) ? npaths >= 1 && npaths <= PATHS : npaths == 1;

    source = message->source;

    if (valid)
    {

        if (creating)
            createarchive();
        else
            listarchive();

    }

    else
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Usage: ar <archive> or ar -output <archive> <file>...\n");

    }

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_PATH, onpath);
    channel_bind(MESSAGE_TYPE_TERM, onterm);

}

