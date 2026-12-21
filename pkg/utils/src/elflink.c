#include <fudge.h>
#include <abi.h>
#include <hash.h>
#include <binary.h>

#define NONE                            0xFFFFFFFF
#define ORPHAN                          0xFFFFFFFE
#define PATHS                           256
#define OBJECTS                         512
#define SECTIONS                        4096
#define SYMBOLS                         8192
#define HASHES                          16384
#define COMMANDS                        256
#define OUTPUTS                         64
#define SEGMENTS                        16
#define HIS                             4096
#define RELTYPES                        42
#define PATHSIZE                        1024
#define POOLSIZE                        0x20000
#define SCRIPTSIZE                      0x4000
#define HEADERSIZE                      0x4000
#define NAMESIZE                        0x4000
#define TABLESIZE                       0x40000
#define STRINGSIZE                      0x10000
#define DATASIZE                        0x100000
#define CHUNKSIZE                       0x1800
#define INDEXSIZE                       0x10000
#define LONGNAMESIZE                    0x4000
#define SHSTRINGSIZE                    0x1000
#define ZEROSIZE                        0x1000
#define PAGESIZE                        0x1000
#define ARHEADERSIZE                    60
#define ARMAGICSIZE                     8
#define ELFHEADERSIZE                   64
#define LEVELS                          4
#define SYMBOL_UNDEFINED                0
#define SYMBOL_DEFINED                  1
#define SYMBOL_ABSOLUTE                 2
#define SYMBOL_COMMON                   3
#define SYMBOL_SCRIPT                   4
#define COMMAND_ASSIGN                  0
#define COMMAND_INPUT                   1
#define COMMAND_OUTPUT                  2
#define CHECK_NONE                      0
#define CHECK_SIGNED                    1
#define CHECK_UNSIGNED                  2
#define RELOCATE_OK                     0
#define RELOCATE_UNSUPPORTED            1
#define RELOCATE_RANGE                  2
#define RELOCATE_INVALID                3
#define BIND_LOCAL                      0
#define BIND_WEAK                       2
#define SEGMENT_X                       1
#define SEGMENT_W                       2
#define SEGMENT_R                       4
#define ELF_SECTION_FLAG_INFOLINK       0x40
#define BIND_GLOBAL                     1
#define TYPE_SECTION                    3
#define ELF_RELOC_RISCV_RVCBRANCH       44
#define ELF_RELOC_RISCV_RVCJUMP         45
#define DEFAULTSCRIPT                   "ENTRY(_start) SECTIONS { . = 0x08048000; .text : { *(.text .text.*) } .rodata : ALIGN(4096) { *(.rodata .rodata.*) } .data : ALIGN(4096) { *(.data .data.*) } .bss : { *(.bss .bss.* COMMON) } }"

struct file
{

    unsigned int target;
    unsigned int parent;
    unsigned int id;

};

struct object
{

    unsigned int file;
    unsigned int base;
    unsigned int name;
    unsigned int shcount;
    unsigned int firstsection;
    unsigned int symtab;
    unsigned int firstlocal;
    unsigned int nlocals;

};

struct section
{

    unsigned int object;
    unsigned int name;
    unsigned int type;
    unsigned int flags;
    unsigned int offset;
    unsigned long size;
    unsigned long align;
    unsigned int link;
    unsigned int info;
    unsigned int esize;
    unsigned int output;
    unsigned int statement;
    unsigned long address;

};

struct symbol
{

    unsigned int name;
    unsigned int kind;
    unsigned int weak;
    unsigned int object;
    unsigned int section;
    unsigned int align;
    unsigned long value;

};

struct elfsymbol
{

    unsigned int name;
    unsigned int bind;
    unsigned int type;
    unsigned int shindex;
    unsigned long value;
    unsigned long size;

};

struct relocation
{

    unsigned long offset;
    unsigned int type;
    unsigned int symbol;
    unsigned long addend;
    unsigned int hasaddend;

};

struct reltype
{

    unsigned short machine;
    unsigned short type;
    unsigned char bytes;
    unsigned char pcrel;
    unsigned char check;

};

struct command
{

    unsigned int type;
    unsigned int name;
    unsigned int start;
    unsigned int end;
    unsigned int extrastart;
    unsigned int extraend;
    unsigned int children;
    unsigned int output;

};

struct output
{

    unsigned int name;
    unsigned int discard;
    unsigned int placed;
    unsigned int type;
    unsigned long flags;
    unsigned long address;
    unsigned long size;
    unsigned long align;
    unsigned int offset;
    unsigned int segment;
    unsigned int shname;
    unsigned int shindex;
    unsigned int relocations;
    unsigned int reloffset;
    unsigned int relname;

};

struct segment
{

    unsigned long address;
    unsigned long filesize;
    unsigned long memsize;
    unsigned int offset;
    unsigned int flags;

};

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

static struct reltype reltypes[RELTYPES] = {
    {ELF_MACHINE_386, 0, 0, 0, CHECK_NONE},
    {ELF_MACHINE_386, 1, 4, 0, CHECK_NONE},
    {ELF_MACHINE_386, 2, 4, 1, CHECK_NONE},
    {ELF_MACHINE_386, 4, 4, 1, CHECK_NONE},
    {ELF_MACHINE_386, 20, 2, 0, CHECK_NONE},
    {ELF_MACHINE_386, 21, 2, 1, CHECK_SIGNED},
    {ELF_MACHINE_386, 22, 1, 0, CHECK_NONE},
    {ELF_MACHINE_386, 23, 1, 1, CHECK_SIGNED},
    {ELF_MACHINE_X86_64, 0, 0, 0, CHECK_NONE},
    {ELF_MACHINE_X86_64, 1, 8, 0, CHECK_NONE},
    {ELF_MACHINE_X86_64, 2, 4, 1, CHECK_SIGNED},
    {ELF_MACHINE_X86_64, 4, 4, 1, CHECK_SIGNED},
    {ELF_MACHINE_X86_64, 10, 4, 0, CHECK_UNSIGNED},
    {ELF_MACHINE_X86_64, 11, 4, 0, CHECK_SIGNED},
    {ELF_MACHINE_X86_64, 12, 2, 0, CHECK_NONE},
    {ELF_MACHINE_X86_64, 13, 2, 1, CHECK_SIGNED},
    {ELF_MACHINE_X86_64, 14, 1, 0, CHECK_NONE},
    {ELF_MACHINE_X86_64, 15, 1, 1, CHECK_SIGNED},
    {ELF_MACHINE_X86_64, 24, 8, 1, CHECK_NONE},
    {ELF_MACHINE_ARM, 0, 0, 0, CHECK_NONE},
    {ELF_MACHINE_ARM, 2, 4, 0, CHECK_NONE},
    {ELF_MACHINE_ARM, 3, 4, 1, CHECK_NONE},
    {ELF_MACHINE_ARM, 40, 0, 0, CHECK_NONE},
    {ELF_MACHINE_68K, 0, 0, 0, CHECK_NONE},
    {ELF_MACHINE_68K, 1, 4, 0, CHECK_NONE},
    {ELF_MACHINE_68K, 2, 2, 0, CHECK_NONE},
    {ELF_MACHINE_68K, 3, 1, 0, CHECK_NONE},
    {ELF_MACHINE_68K, 4, 4, 1, CHECK_NONE},
    {ELF_MACHINE_68K, 5, 2, 1, CHECK_SIGNED},
    {ELF_MACHINE_68K, 6, 1, 1, CHECK_SIGNED},
    {ELF_MACHINE_AARCH64, 0, 0, 0, CHECK_NONE},
    {ELF_MACHINE_AARCH64, 257, 8, 0, CHECK_NONE},
    {ELF_MACHINE_AARCH64, 258, 4, 0, CHECK_NONE},
    {ELF_MACHINE_AARCH64, 259, 2, 0, CHECK_NONE},
    {ELF_MACHINE_AARCH64, 260, 8, 1, CHECK_NONE},
    {ELF_MACHINE_AARCH64, 261, 4, 1, CHECK_SIGNED},
    {ELF_MACHINE_AARCH64, 262, 2, 1, CHECK_SIGNED},
    {ELF_MACHINE_RISCV, 0, 0, 0, CHECK_NONE},
    {ELF_MACHINE_RISCV, 1, 4, 0, CHECK_NONE},
    {ELF_MACHINE_RISCV, 2, 8, 0, CHECK_NONE},
    {ELF_MACHINE_RISCV, 51, 0, 0, CHECK_NONE},
    {ELF_MACHINE_RISCV, 57, 4, 1, CHECK_NONE}
};

static char *operators[LEVELS] = {"|", "&", "+-", "*/"};
static unsigned int source;
static unsigned int paths[PATHS];
static unsigned int pathtargets[PATHS];
static unsigned int pathids[PATHS];
static unsigned int npaths;
static char outpath[PATHSIZE];
static struct file files[PATHS];
static struct object objects[OBJECTS];
static unsigned int nobjects;
static struct section sections[SECTIONS];
static unsigned int nsections;
static struct symbol symbols[SYMBOLS];
static unsigned int nsymbols;
static unsigned int hashes[HASHES];
static struct command commands[COMMANDS];
static unsigned int ncommands;
static struct output outputs[OUTPUTS];
static unsigned int noutputs;
static struct segment segments[SEGMENTS];
static unsigned int nsegments;
static unsigned int order[SECTIONS];
static unsigned int norder;
static char pool[POOLSIZE];
static unsigned int poolcount;
static unsigned int poolfull;
static char script[SCRIPTSIZE];
static unsigned int scriptcount;
static unsigned int cursor;
static unsigned int word;
static unsigned int wordlength;
static unsigned int evalcursor;
static unsigned int evalend;
static unsigned int evalok;
static unsigned long dot;
static unsigned int entry;
static unsigned int elfclass;
static unsigned int elfdata;
static unsigned int machine;
static unsigned int elfflags;
static unsigned char headers[HEADERSIZE];
static char names[NAMESIZE];
static unsigned char table[TABLESIZE];
static unsigned int tableobject;
static unsigned int tableesize;
static unsigned int tablecount;
static char strings[STRINGSIZE];
static unsigned int nstrings;
static unsigned char data[DATASIZE];
static unsigned char chunk[CHUNKSIZE];
static unsigned char zeros[ZEROSIZE];
static unsigned long hiplaces[HIS];
static unsigned long hioffsets[HIS];
static unsigned int nhis;
static char arindex[INDEXSIZE];
static char longnames[LONGNAMESIZE];
static char shstrings[SHSTRINGSIZE];
static unsigned int nshstrings;
static unsigned int shcount;
static unsigned int shoffset;
static unsigned int shstroffset;
static unsigned int shstrname;
static struct file output;
static unsigned int symtabname;
static unsigned int strtabname;
static struct file mapfile;
static unsigned int relocatable;
static unsigned int nlocals;
static unsigned int symtaboffset;
static unsigned int strtaboffset;
static unsigned int nstrtab;
static unsigned char outbuffer[CHUNKSIZE];
static unsigned int outcount;
static unsigned int outposition;
static unsigned int outfailed;
static struct file *outfile;
static unsigned int sorted[SYMBOLS];
static unsigned int writecursor;

static unsigned int fail(char *message, char *text)
{

    channel_notify(source, MESSAGE_NOTIFY_ERROR, "%s%s\n", message, text);

    return 0;

}

static unsigned int failslice(char *message, unsigned int start, unsigned int length)
{

    channel_notify(source, MESSAGE_NOTIFY_ERROR, "%s%w\n", message, &script[start], &length);

    return 0;

}

static unsigned long alignup(unsigned long value, unsigned long align)
{

    return (align > 1) ? (value + align - 1) & ~(align - 1) : value;

}

static unsigned int fitssigned(unsigned long value, unsigned int bits)
{

    if (bits >= sizeof (unsigned long) * 8)
        return 1;

    return ((value + (1UL << (bits - 1))) >> bits) == 0;

}

static unsigned int fitsunsigned(unsigned long value, unsigned int bits)
{

    if (bits >= sizeof (unsigned long) * 8)
        return 1;

    return (value >> bits) == 0;

}

static unsigned int read32(unsigned char *at)
{

    unsigned int value;

    buffer_copy(&value, at, 4);

    return value;

}

static void write32(unsigned char *at, unsigned int value)
{

    buffer_copy(at, &value, 4);

}

static unsigned long readvalue(unsigned char *at, unsigned int bytes)
{

    unsigned char value8;
    unsigned short value16;
    unsigned long value64;

    switch (bytes)
    {

    case 1:
        buffer_copy(&value8, at, 1);

        return value8;

    case 2:
        buffer_copy(&value16, at, 2);

        return value16;

    case 4:
        return read32(at);

    case 8:
        if (sizeof (unsigned long) != 8)
            return 0;

        buffer_copy(&value64, at, 8);

        return value64;

    }

    return 0;

}

static void writevalue(unsigned char *at, unsigned int bytes, unsigned long value)
{

    unsigned char value8 = value;
    unsigned short value16 = value;

    switch (bytes)
    {

    case 1:
        buffer_copy(at, &value8, 1);

        break;

    case 2:
        buffer_copy(at, &value16, 2);

        break;

    case 4:
        write32(at, value);

        break;

    case 8:
        if (sizeof (unsigned long) == 8)
            buffer_copy(at, &value, 8);

        break;

    }

}

static unsigned int hostdata(void)
{

    unsigned short value = 1;
    unsigned char bytes[2];

    buffer_copy(bytes, &value, 2);

    return (bytes[0]) ? ELF_IDENTITY_DATA_2LSB : ELF_IDENTITY_DATA_2MSB;

}

static unsigned int addname(char *name, unsigned int length)
{

    unsigned int offset = poolcount;

    if (poolcount + length + 1 <= POOLSIZE)
    {

        buffer_write(pool, POOLSIZE, name, length, poolcount);

        pool[poolcount + length] = '\0';
        poolcount += length + 1;

    }

    else
    {

        poolfull = 1;

        return 0;

    }

    return offset;

}

static unsigned int findsymbol(char *name, unsigned int length)
{

    unsigned int slot = djb_hash(length, name) & (HASHES - 1);

    while (hashes[slot])
    {

        struct symbol *symbol = &symbols[hashes[slot] - 1];

        if (cstring_length(&pool[symbol->name]) == length && buffer_match(&pool[symbol->name], name, length))
            return hashes[slot] - 1;

        slot = (slot + 1) & (HASHES - 1);

    }

    return NONE;

}

static unsigned int addsymbol(char *name, unsigned int length)
{

    unsigned int index = findsymbol(name, length);
    unsigned int slot = djb_hash(length, name) & (HASHES - 1);

    if (index == NONE)
    {

        if (nsymbols != SYMBOLS)
        {

            while (hashes[slot])
                slot = (slot + 1) & (HASHES - 1);

            index = nsymbols++;

            buffer_clear(&symbols[index], sizeof (struct symbol));

            symbols[index].name = addname(name, length);
            hashes[slot] = index + 1;

        }

        else
        {

            return NONE;

        }

    }

    return index;

}

static unsigned int issectionkept(unsigned int index)
{

    return sections[index].output != NONE && !outputs[sections[index].output].discard;

}

static unsigned long symbolvalue(struct symbol *symbol)
{

    switch (symbol->kind)
    {

    case SYMBOL_DEFINED:
        return sections[symbol->section].address + symbol->value;

    case SYMBOL_ABSOLUTE:
    case SYMBOL_SCRIPT:
        return symbol->value;

    }

    return 0;

}

static unsigned int readfile(unsigned int file, void *buffer, unsigned int count, unsigned int offset)
{

    return fs_read_full(files[file].target, files[file].id, buffer, count, offset) == count;

}

static void readsectionheader(unsigned int index, unsigned int size, struct section *section)
{

    if (elfclass == ELF_IDENTITY_CLASS_64)
    {

        struct elf64_sectionheader header;

        buffer_copy(&header, &headers[index * size], sizeof (struct elf64_sectionheader));

        section->name = header.name;
        section->type = header.type;
        section->flags = header.flags;
        section->offset = header.offset;
        section->size = header.size;
        section->align = header.align;
        section->link = header.link;
        section->info = header.info;
        section->esize = header.esize;

    }

    else
    {

        struct elf_sectionheader header;

        buffer_copy(&header, &headers[index * size], sizeof (struct elf_sectionheader));

        section->name = header.name;
        section->type = header.type;
        section->flags = header.flags;
        section->offset = header.offset;
        section->size = header.size;
        section->align = header.align;
        section->link = header.link;
        section->info = header.info;
        section->esize = header.esize;

    }

}

static void readsymbol(unsigned int index, struct elfsymbol *symbol)
{

    if (elfclass == ELF_IDENTITY_CLASS_64)
    {

        struct elf64_symbol entry;

        buffer_copy(&entry, &table[index * tableesize], sizeof (struct elf64_symbol));

        symbol->name = entry.name;
        symbol->bind = entry.info >> 4;
        symbol->type = entry.info & 0xF;
        symbol->shindex = entry.shindex;
        symbol->value = entry.value;
        symbol->size = entry.size;

    }

    else
    {

        struct elf_symbol entry;

        buffer_copy(&entry, &table[index * tableesize], sizeof (struct elf_symbol));

        symbol->name = entry.name;
        symbol->bind = entry.info >> 4;
        symbol->type = entry.info & 0xF;
        symbol->shindex = entry.shindex;
        symbol->value = entry.value;
        symbol->size = entry.size;

    }

    if (symbol->name >= nstrings)
        symbol->name = nstrings;

}

static void readrelocation(unsigned char *at, unsigned int hasaddend, struct relocation *relocation)
{

    if (elfclass == ELF_IDENTITY_CLASS_64)
    {

        struct elf64_relocation entry;

        buffer_clear(&entry, sizeof (struct elf64_relocation));
        buffer_copy(&entry, at, (hasaddend) ? sizeof (struct elf64_relocation) : 16);

        relocation->offset = entry.offset;
        relocation->type = entry.type;
        relocation->symbol = entry.symbol;
        relocation->addend = entry.addend;

    }

    else
    {

        struct elf_relocationa entry;

        buffer_clear(&entry, sizeof (struct elf_relocationa));
        buffer_copy(&entry, at, (hasaddend) ? sizeof (struct elf_relocationa) : sizeof (struct elf_relocation));

        relocation->offset = entry.offset;
        relocation->type = entry.info & 0xFF;
        relocation->symbol = entry.info >> 8;
        relocation->addend = entry.addend;

    }

    relocation->hasaddend = hasaddend;

}

static unsigned int loadtable(unsigned int index)
{

    struct object *object = &objects[index];

    if (tableobject != index)
    {

        struct section *symtab;

        tableobject = NONE;
        tablecount = 0;
        nstrings = 0;
        strings[0] = '\0';

        if (object->symtab != NONE)
        {

            symtab = &sections[object->firstsection + object->symtab];

            if (symtab->link < object->shcount && symtab->esize)
            {

                struct section *strtab;

                strtab = &sections[object->firstsection + symtab->link];

                if (symtab->size <= TABLESIZE && strtab->size < STRINGSIZE)
                {

                    if (readfile(object->file, table, symtab->size, symtab->offset) && readfile(object->file, strings, strtab->size, strtab->offset))
                    {

                        nstrings = strtab->size;
                        strings[nstrings] = '\0';
                        tableesize = symtab->esize;
                        tablecount = symtab->size / symtab->esize;
                        tableobject = index;

                    }

                    else
                    {

                        return fail("Could not read: ", &pool[object->name]);

                    }

                }

                else
                {

                    return fail("Symbol table too large: ", &pool[object->name]);

                }

            }

            else
            {

                return fail("Invalid symbol table: ", &pool[object->name]);

            }

        }

        else
        {

            tableobject = index;

        }

    }

    return 1;

}

static unsigned int definesymbol(unsigned int object, struct elfsymbol *symbol)
{

    char *name = &strings[symbol->name];
    unsigned int length = cstring_length(name);
    unsigned int count = nsymbols;
    unsigned int index = addsymbol(name, length);
    unsigned int weak = symbol->bind == BIND_WEAK;

    if (index != NONE)
    {

        struct symbol *global;

        global = &symbols[index];

        if (symbol->shindex != ELF_SECTION_INDEX_UNDEFINED)
        {

            if (global->kind != SYMBOL_SCRIPT)
            {

                if (symbol->shindex != ELF_SECTION_INDEX_COMMON)
                {

                    if (global->kind == SYMBOL_DEFINED || global->kind == SYMBOL_ABSOLUTE)
                    {

                        if (weak)
                            return 1;

                        if (!global->weak)
                            return fail("Multiple definition: ", name);

                    }

                    if (symbol->shindex == ELF_SECTION_INDEX_ABS || symbol->shindex < objects[object].shcount)
                    {

                        global->kind = (symbol->shindex == ELF_SECTION_INDEX_ABS) ? SYMBOL_ABSOLUTE : SYMBOL_DEFINED;
                        global->weak = weak;
                        global->object = object;
                        global->section = objects[object].firstsection + symbol->shindex;
                        global->value = symbol->value;

                    }

                    else
                    {

                        return fail("Unsupported symbol section index: ", name);

                    }

                }

                else
                {

                    if (global->kind == SYMBOL_UNDEFINED)
                    {

                        global->kind = SYMBOL_COMMON;
                        global->object = object;
                        global->value = symbol->size;
                        global->align = symbol->value;

                    }

                    else if (global->kind == SYMBOL_COMMON)
                    {

                        if (symbol->size > global->value)
                            global->value = symbol->size;

                        if (symbol->value > global->align)
                            global->align = symbol->value;

                    }

                }

            }

        }

        else
        {

            if (nsymbols > count)
                global->weak = weak;
            else if (global->kind == SYMBOL_UNDEFINED && !weak)
                global->weak = 0;

        }

    }

    else
    {

        return fail("Too many symbols: ", name);

    }

    return 1;

}

static unsigned int loadobject(unsigned int file, unsigned int base, unsigned int name)
{

    if (nobjects != OBJECTS)
    {

        unsigned char raw[ELFHEADERSIZE];

        if (readfile(file, raw, ELFHEADERSIZE, base) && buffer_match(raw, "\177ELF", 4))
        {

            if (raw[ELF_IDENTITY_CLASS] == ((sizeof (unsigned long) == 8) ? ELF_IDENTITY_CLASS_64 : ELF_IDENTITY_CLASS_32) && raw[ELF_IDENTITY_CLASS + 1] == hostdata())
            {

                struct object *object;
                unsigned int type;
                unsigned int mach;
                unsigned int flags;
                unsigned int offset;
                unsigned int size;
                unsigned int count;
                unsigned int strindex;

                elfclass = raw[ELF_IDENTITY_CLASS];
                elfdata = raw[ELF_IDENTITY_CLASS + 1];

                if (elfclass == ELF_IDENTITY_CLASS_64)
                {

                    struct elf64_header header;

                    buffer_copy(&header, raw, sizeof (struct elf64_header));

                    type = header.type;
                    mach = header.machine;
                    flags = header.flags;
                    offset = header.shoffset;
                    size = header.shsize;
                    count = header.shcount;
                    strindex = header.shstringindex;

                }

                else
                {

                    struct elf_header header;

                    buffer_copy(&header, raw, sizeof (struct elf_header));

                    type = header.type;
                    mach = header.machine;
                    flags = header.flags;
                    offset = header.shoffset;
                    size = header.shsize;
                    count = header.shcount;
                    strindex = header.shstringindex;

                }

                if (type == ELF_TYPE_RELOCATABLE)
                {

                    switch (mach)
                    {

                    case ELF_MACHINE_386:
                    case ELF_MACHINE_X86_64:
                    case ELF_MACHINE_ARM:
                    case ELF_MACHINE_68K:
                    case ELF_MACHINE_AARCH64:
                    case ELF_MACHINE_RISCV:
                        break;

                    default:
                        return fail("Unsupported machine: ", &pool[name]);

                    }

                    if (!machine)
                    {

                        machine = mach;
                        elfflags = flags;

                    }

                    if (mach == machine)
                    {

                        if (size >= ((elfclass == ELF_IDENTITY_CLASS_64) ? sizeof (struct elf64_sectionheader) : sizeof (struct elf_sectionheader)))
                        {

                            if (count * size <= HEADERSIZE && strindex < count)
                            {

                                if (nsections + count <= SECTIONS)
                                {

                                    if (readfile(file, headers, count * size, base + offset))
                                    {

                                        struct section shstrtab;

                                        readsectionheader(strindex, size, &shstrtab);

                                        if (shstrtab.size < NAMESIZE && readfile(file, names, shstrtab.size, base + shstrtab.offset))
                                        {

                                            unsigned int i;

                                            names[shstrtab.size] = '\0';
                                            object = &objects[nobjects];
                                            object->file = file;
                                            object->base = base;
                                            object->name = name;
                                            object->shcount = count;
                                            object->firstsection = nsections;
                                            object->symtab = NONE;

                                            for (i = 0; i < count; i++)
                                            {

                                                struct section *section = &sections[nsections + i];

                                                readsectionheader(i, size, section);

                                                section->object = nobjects;
                                                section->offset += base;
                                                section->output = NONE;
                                                section->statement = NONE;
                                                section->address = 0;
                                                section->name = ((section->flags & ELF_SECTION_FLAG_ALLOC) && section->name < shstrtab.size) ? addname(&names[section->name], cstring_length(&names[section->name])) : 0;

                                                if (section->type == ELF_SECTION_TYPE_SYMTAB)
                                                    object->symtab = i;

                                            }

                                            nsections += count;
                                            nobjects++;

                                            if (loadtable(nobjects - 1))
                                            {

                                                object->nlocals = (object->symtab != NONE && sections[nsections - count + object->symtab].info) ? sections[nsections - count + object->symtab].info - 1 : 0;

                                                if (object->nlocals >= tablecount && tablecount)
                                                    object->nlocals = tablecount - 1;

                                                for (i = 1; i < tablecount; i++)
                                                {

                                                    struct elfsymbol symbol;

                                                    readsymbol(i, &symbol);

                                                    if (symbol.bind != BIND_LOCAL && !definesymbol(nobjects - 1, &symbol))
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

                                            return fail("Invalid section names: ", &pool[name]);

                                        }

                                    }

                                    else
                                    {

                                        return fail("Could not read: ", &pool[name]);

                                    }

                                }

                                else
                                {

                                    return fail("Too many sections: ", &pool[name]);

                                }

                            }

                            else
                            {

                                return fail("Invalid section headers: ", &pool[name]);

                            }

                        }

                        else
                        {

                            return fail("Invalid section headers: ", &pool[name]);

                        }

                    }

                    else
                    {

                        return fail("Machine does not match the first object: ", &pool[name]);

                    }

                }

                else
                {

                    return fail("Not a relocatable object: ", &pool[name]);

                }

            }

            else
            {

                return fail("Unsupported ELF class or byte order: ", &pool[name]);

            }

        }

        else
        {

            return fail("Not an ELF file: ", &pool[name]);

        }

    }

    else
    {

        return fail("Too many objects: ", &pool[name]);

    }

    return 1;

}

static unsigned int isloaded(unsigned int file, unsigned int base)
{

    unsigned int i;

    for (i = 0; i < nobjects; i++)
    {

        if (objects[i].file == file && objects[i].base == base)
            return 1;

    }

    return 0;

}

static unsigned int readmember(unsigned int file, unsigned int offset, struct arheader *header)
{

    return readfile(file, header, ARHEADERSIZE, offset) && buffer_match(header->magic, "`\n", 2);

}

static unsigned int membersize(struct arheader *header)
{

    return cstring_read_value(header->size, buffer_findbyte(header->size, 10, ' '), 10);

}

static unsigned int membername(struct arheader *header, unsigned int nlongnames)
{

    if (header->name[0] == '/' && cstring_isdigit(header->name[1]))
    {

        unsigned int offset = cstring_read_value(header->name + 1, buffer_findbyte(header->name + 1, 15, ' '), 10);

        return (offset < nlongnames) ? addname(&longnames[offset], buffer_findbyte(&longnames[offset], nlongnames - offset, '/')) : 0;

    }

    return addname(header->name, buffer_findbyte(header->name, 16, '/'));

}

static unsigned int readbig32(unsigned int offset)
{

    unsigned char bytes[4];

    buffer_copy(bytes, &arindex[offset], 4);

    return ((unsigned int)bytes[0] << 24) | ((unsigned int)bytes[1] << 16) | ((unsigned int)bytes[2] << 8) | bytes[3];

}

static unsigned int loadarchive(unsigned int file)
{

    char *path = &pool[paths[file]];
    struct arheader header;
    unsigned int offset = 8;
    unsigned int nindex = 0;
    unsigned int nlongnames = 0;

    while (readmember(file, offset, &header) && header.name[0] == '/' && !cstring_isdigit(header.name[1]))
    {

        unsigned int size = membersize(&header);

        if (header.name[1] == ' ')
        {

            if (size > INDEXSIZE || !readfile(file, arindex, size, offset + ARHEADERSIZE))
                return fail("Invalid archive index: ", path);

            nindex = size;

        }

        if (header.name[1] == '/')
        {

            if (size > LONGNAMESIZE || !readfile(file, longnames, size, offset + ARHEADERSIZE))
                return fail("Invalid archive names: ", path);

            nlongnames = size;

        }

        offset += ARHEADERSIZE + size + (size & 1);

    }

    if (nindex >= 4)
    {

        unsigned int count;
        unsigned int first;

        count = readbig32(0);
        first = 4 + count * 4;

        if (first <= nindex)
        {

            unsigned int changed;

            do
            {

                unsigned int name = first;
                unsigned int i;

                changed = 0;

                for (i = 0; i < count && name < nindex; i++)
                {

                    unsigned int length = buffer_findbyte(&arindex[name], nindex - name, '\0');
                    unsigned int index = findsymbol(&arindex[name], length);

                    if (index != NONE && symbols[index].kind == SYMBOL_UNDEFINED && !symbols[index].weak)
                    {

                        unsigned int member = readbig32(4 + i * 4);

                        if (!isloaded(file, member + ARHEADERSIZE))
                        {

                            if (!readmember(file, member, &header))
                                return fail("Invalid archive member: ", path);

                            if (!loadobject(file, member + ARHEADERSIZE, membername(&header, nlongnames)))
                                return 0;

                            changed = 1;

                        }

                    }

                    name += length + 1;

                }

            } while (changed);

        }

        else
        {

            return fail("Invalid archive index: ", path);

        }

    }

    else
    {

        return fail("Archive has no symbol index: ", path);

    }

    return 1;

}

static unsigned int loadinputs(void)
{

    unsigned int i;

    for (i = 0; i < npaths; i++)
    {

        char *path = &pool[paths[i]];
        char magic[ARMAGICSIZE];

        files[i].target = pathtargets[i];
        files[i].id = pathids[i];

        if (!files[i].id)
            return fail("File not found: ", path);

        if (!readfile(i, magic, ARMAGICSIZE, 0))
            return fail("Not an object file or archive: ", path);

        if (buffer_match(magic, "!<arch>\n", ARMAGICSIZE))
        {

            if (!loadarchive(i))
                return 0;

        }

        else
        {

            if (!loadobject(i, 0, paths[i]))
                return 0;

        }

    }

    return 1;

}

static unsigned int iswhite(char c)
{

    return c == ' ' || c == '\t' || c == '\n' || c == '\r';

}

static unsigned int isslice(unsigned int start, unsigned int length, char *text)
{

    return cstring_length(text) == length && buffer_match(&script[start], text, length);

}

static char peek(void)
{

    while (cursor < scriptcount && iswhite(script[cursor]))
        cursor++;

    return (cursor < scriptcount) ? script[cursor] : '\0';

}

static unsigned int syntaxerror(void)
{

    return failslice("Syntax error in linker script near: ", cursor, (scriptcount - cursor < 32) ? scriptcount - cursor : 32);

}

static unsigned int expect(char c)
{

    if (peek() == c)
    {

        cursor++;

    }

    else
    {

        return syntaxerror();

    }

    return 1;

}

static unsigned int readword(void)
{

    peek();

    word = cursor;

    while (cursor < scriptcount && !iswhite(script[cursor]) && buffer_findbyte("(){};,=:\"", 9, script[cursor]) == 9)
        cursor++;

    wordlength = cursor - word;

    return (wordlength) ? 1 : syntaxerror();

}

static unsigned int scanto(char terminator)
{

    unsigned int depth = 0;

    while (cursor < scriptcount)
    {

        char c = script[cursor];

        if (!depth)
        {

            if (c == terminator || c == ')' || c == ';' || c == '{' || c == '}')
                break;

        }

        if (c == '(')
            depth++;

        if (c == ')')
            depth--;

        cursor++;

    }

    return cursor;

}

static unsigned int isassign(void)
{

    return peek() == '=';

}

static unsigned int addcommand(unsigned int type)
{

    if (ncommands != COMMANDS)
    {

        buffer_clear(&commands[ncommands], sizeof (struct command));

        commands[ncommands].type = type;

    }

    else
    {

        return NONE;

    }

    return ncommands++;

}

static unsigned int parseassign(void)
{

    unsigned int index = addcommand(COMMAND_ASSIGN);

    if (index != NONE)
    {

        commands[index].name = addname(&script[word], wordlength);

        if (expect('='))
        {

            peek();

            commands[index].start = cursor;
            commands[index].end = scanto(';');

            if (!isslice(word, wordlength, "."))
            {

                unsigned int symbol;

                symbol = addsymbol(&script[word], wordlength);

                if (symbol != NONE)
                {

                    symbols[symbol].kind = SYMBOL_SCRIPT;

                }

                else
                {

                    return fail("Too many symbols", "");

                }

            }

        }

        else
        {

            return 0;

        }

    }

    else
    {

        return fail("Linker script too large", "");

    }

    return 1;

}

static unsigned int parseinput(void)
{

    unsigned int index = addcommand(COMMAND_INPUT);

    if (index != NONE)
    {

        commands[index].extrastart = word;
        commands[index].extraend = word + wordlength;

        if (expect('('))
        {

            commands[index].start = cursor;
            commands[index].end = scanto(')');

        }

        else
        {

            return 0;

        }

    }

    else
    {

        return fail("Linker script too large", "");

    }

    return expect(')');

}

static unsigned int parsestatement(unsigned int insection)
{

    if (!insection || !isslice(word, wordlength, "KEEP"))
    {

        if (!insection || peek() != '(')
        {

            if (isassign())
                return parseassign();

        }

        else
        {

            return parseinput();

        }

    }

    else
    {

        return expect('(') && readword() && parseinput() && expect(')');

    }

    return failslice("Unsupported linker script statement: ", word, wordlength);

}

static unsigned int parseoutput(void)
{

    unsigned int index = addcommand(COMMAND_OUTPUT);

    if (index != NONE && noutputs != OUTPUTS)
    {

        struct command *command;
        struct output *output;

        command = &commands[index];
        command->output = noutputs;
        output = &outputs[noutputs++];

        buffer_clear(output, sizeof (struct output));

        output->name = addname(&script[word], wordlength);
        output->discard = isslice(word, wordlength, "/DISCARD/");

        peek();

        command->start = cursor;
        command->end = scanto(':');

        if (expect(':'))
        {

            while (peek() != '{')
            {

                if (!readword())
                    return 0;

                if (!isslice(word, wordlength, "ALIGN"))
                    return failslice("Unsupported output section attribute: ", word, wordlength);

                if (!expect('('))
                    return 0;

                command->extrastart = cursor;
                command->extraend = scanto(')');

                if (!expect(')'))
                    return 0;

            }

            cursor++;

            while (peek() != '}')
            {

                if (peek() == ';')
                {

                    cursor++;

                    continue;

                }

                if (!readword() || !parsestatement(1))
                    return 0;

            }

            cursor++;
            commands[index].children = ncommands - index - 1;

        }

        else
        {

            return 0;

        }

    }

    else
    {

        return fail("Linker script too large", "");

    }

    return 1;

}

static unsigned int parsesections(void)
{

    if (expect('{'))
    {

        while (peek() != '}')
        {

            if (peek() == ';')
            {

                cursor++;

                continue;

            }

            if (!readword())
                return 0;

            if (isassign())
            {

                if (!parsestatement(0))
                    return 0;

            }

            else
            {

                if (!parseoutput())
                    return 0;

            }

        }

        cursor++;

    }

    else
    {

        return 0;

    }

    return 1;

}

static unsigned int parsescript(void)
{

    while (peek())
    {

        if (peek() == ';')
        {

            cursor++;

            continue;

        }

        if (!readword())
            return 0;

        if (isslice(word, wordlength, "ENTRY"))
        {

            if (!expect('(') || !readword() || !expect(')'))
                return 0;

            entry = addname(&script[word], wordlength);

        }

        else if (isslice(word, wordlength, "SECTIONS"))
        {

            if (!parsesections())
                return 0;

        }

        else if (isslice(word, wordlength, "OUTPUT_FORMAT") || isslice(word, wordlength, "OUTPUT_ARCH"))
        {

            if (!expect('('))
                return 0;

            scanto(')');

            if (!expect(')'))
                return 0;

        }

        else if (!parsestatement(0))
        {

            return 0;

        }

    }

    return 1;

}

static void stripcomments(void)
{

    unsigned int incomment = 0;
    unsigned int i;

    for (i = 0; i + 1 < scriptcount; i++)
    {

        if (!incomment && script[i] == '/' && script[i + 1] == '*')
            incomment = 1;

        if (incomment)
        {

            if (script[i] == '*' && script[i + 1] == '/')
            {

                script[i + 1] = ' ';
                incomment = 0;

            }

            script[i] = ' ';

        }

    }

}

static unsigned int loadscript(void)
{

    char *option = config_getstring("script");

    if (cstring_length(option))
    {

        char path[PATHSIZE];

        fs_absolute(path, PATHSIZE, fs_getpwd(), option);

        scriptcount = fs_read_path(path, script, SCRIPTSIZE);

        if (!scriptcount)
            return fail("Linker script not found: ", path);

        if (scriptcount == SCRIPTSIZE)
            return fail("Linker script too large: ", path);

    }

    else
    {

        scriptcount = buffer_write(script, SCRIPTSIZE, DEFAULTSCRIPT, cstring_length(DEFAULTSCRIPT), 0);

    }

    stripcomments();

    entry = addname("_start", 6);

    return parsescript();

}

static unsigned long evalexpression(unsigned int level);

static void evalspace(void)
{

    while (evalcursor < evalend && iswhite(script[evalcursor]))
        evalcursor++;

}

static unsigned int evalchar(char c)
{

    evalspace();

    if (evalcursor < evalend && script[evalcursor] == c)
    {

        evalcursor++;

        return 1;

    }

    return 0;

}

static unsigned int isname(char c)
{

    return cstring_isalpha(c) || cstring_isdigit(c) || c == '_' || c == '.' || c == '$';

}

static unsigned long evalnumber(void)
{

    unsigned long value = 0;
    unsigned int base = 10;

    if (evalcursor + 1 < evalend && script[evalcursor] == '0')
    {

        if (script[evalcursor + 1] == 'x' || script[evalcursor + 1] == 'X')
        {

            base = 16;
            evalcursor += 2;

        }

    }

    while (evalcursor < evalend)
    {

        char c = script[evalcursor];

        if (!cstring_isdigit(c))
        {

            if (base != 16 || !((c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F')))
                break;

        }

        value = value * base + cstring_toint(c);
        evalcursor++;

    }

    return value;

}

static unsigned long evalsymbol(unsigned int start, unsigned int length)
{

    unsigned int index = findsymbol(&script[start], length);
    struct symbol *symbol;

    if (index != NONE)
    {

        symbol = &symbols[index];

        switch (symbol->kind)
        {

        case SYMBOL_UNDEFINED:
        case SYMBOL_COMMON:
            evalok = 0;

            break;

        case SYMBOL_DEFINED:
            if (!issectionkept(symbol->section) || !outputs[sections[symbol->section].output].placed)
                evalok = 0;

            break;

        }

    }

    else
    {

        evalok = 0;

        return 0;

    }

    return symbolvalue(symbol);

}

static unsigned long evalalign(void)
{

    unsigned long value = evalexpression(0);

    value = (evalchar(',')) ? alignup(value, evalexpression(0)) : alignup(dot, value);

    if (!evalchar(')'))
        evalok = 0;

    return value;

}

static unsigned long evalprimary(void)
{

    unsigned long value;
    unsigned int start;
    unsigned int length;

    evalspace();

    if (!evalchar('('))
    {

        if (evalcursor >= evalend || !cstring_isdigit(script[evalcursor]))
        {

            start = evalcursor;

            while (evalcursor < evalend && isname(script[evalcursor]))
                evalcursor++;

            length = evalcursor - start;

            if (length)
            {

                if (!evalchar('('))
                {

                    if (length == 1 && script[start] == '.')
                        return dot;

                }

                else
                {

                    if (!isslice(start, length, "ALIGN"))
                        evalok = 0;

                    return evalalign();

                }

            }

            else
            {

                evalok = 0;

                return 0;

            }

        }

        else
        {

            return evalnumber();

        }

    }

    else
    {

        value = evalexpression(0);

        if (!evalchar(')'))
            evalok = 0;

        return value;

    }

    return evalsymbol(start, length);

}

static char evaloperator(unsigned int level)
{

    char c;

    evalspace();

    if (evalcursor < evalend)
    {

        c = script[evalcursor];

        if (buffer_findbyte(operators[level], cstring_length(operators[level]), c) != cstring_length(operators[level]))
        {

            evalcursor++;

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

    return c;

}

static unsigned long evalexpression(unsigned int level)
{

    unsigned long value;

    if (level != LEVELS)
    {

        char op;

        value = evalexpression(level + 1);

        while (evalok && (op = evaloperator(level)))
        {

            unsigned long right = evalexpression(level + 1);

            switch (op)
            {

            case '|':
                value |= right;

                break;

            case '&':
                value &= right;

                break;

            case '+':
                value += right;

                break;

            case '-':
                value -= right;

                break;

            case '*':
                value *= right;

                break;

            case '/':
                if (right)
                    value /= right;
                else
                    evalok = 0;

                break;

            }

        }

    }

    else
    {

        return evalprimary();

    }

    return value;

}

static unsigned long evaluate(unsigned int start, unsigned int end)
{

    unsigned long value;

    evalcursor = start;
    evalend = end;
    evalok = 1;
    value = evalexpression(0);

    evalspace();

    if (evalcursor != evalend)
        evalok = 0;

    if (!evalok)
        failslice("Invalid expression in linker script: ", start, end - start);

    return value;

}

static unsigned int assign(struct command *command)
{

    unsigned long value = evaluate(command->start, command->end);

    if (evalok)
    {

        if (cstring_match(&pool[command->name], "."))
            dot = value;
        else
            symbols[findsymbol(&pool[command->name], cstring_length(&pool[command->name]))].value = value;

    }

    else
    {

        return 0;

    }

    return 1;

}

static unsigned int checkundefined(void)
{

    unsigned int undefined = 0;
    unsigned int i;

    for (i = 0; i < nsymbols; i++)
    {

        if (symbols[i].kind == SYMBOL_UNDEFINED && !symbols[i].weak)
        {

            fail("Undefined symbol: ", &pool[symbols[i].name]);

            undefined++;

        }

    }

    return !undefined;

}

static unsigned int createcommons(void)
{

    unsigned int name = addname("COMMON", 6);
    unsigned int i;

    for (i = 0; i < nsymbols; i++)
    {

        struct symbol *symbol = &symbols[i];
        struct section *section;

        if (symbol->kind != SYMBOL_COMMON)
            continue;

        if (nsections == SECTIONS)
            return fail("Too many sections", "");

        section = &sections[nsections];

        buffer_clear(section, sizeof (struct section));

        section->object = symbol->object;
        section->name = name;
        section->type = ELF_SECTION_TYPE_NOBITS;
        section->flags = ELF_SECTION_FLAG_ALLOC | ELF_SECTION_FLAG_WRITE;
        section->size = symbol->value;
        section->align = symbol->align;
        section->output = NONE;
        section->statement = NONE;
        symbol->kind = SYMBOL_DEFINED;
        symbol->section = nsections++;
        symbol->value = 0;

    }

    return 1;

}

static unsigned int glob(unsigned int pattern, unsigned int length, unsigned int name)
{

    unsigned int star = NONE;
    unsigned int mark = 0;
    unsigned int p = 0;
    unsigned int n = 0;

    while (pool[name + n])
    {

        if (p < length && (script[pattern + p] == '?' || script[pattern + p] == pool[name + n]))
        {

            p++;
            n++;

        }

        else if (p < length && script[pattern + p] == '*')
        {

            star = p++;
            mark = n;

        }

        else if (star != NONE)
        {

            p = star + 1;
            n = ++mark;

        }

        else
        {

            return 0;

        }

    }

    while (p < length && script[pattern + p] == '*')
        p++;

    return p == length;

}

static unsigned int matchsections(struct command *command, unsigned int name)
{

    unsigned int i = command->start;

    while (i < command->end)
    {

        unsigned int start;

        while (i < command->end && (iswhite(script[i]) || script[i] == '(' || script[i] == ')'))
            i++;

        start = i;

        while (i < command->end && !iswhite(script[i]) && script[i] != '(' && script[i] != ')')
            i++;

        if (i > start && glob(start, i - start, name))
            return 1;

    }

    return 0;

}

static unsigned int isallocated(struct section *section)
{

    return (section->flags & ELF_SECTION_FLAG_ALLOC) && section->type != ELF_SECTION_TYPE_NULL;

}

static void placesections(void)
{

    unsigned int current = NONE;
    unsigned int i;

    for (i = 0; i < ncommands; i++)
    {

        struct command *command = &commands[i];
        unsigned int j;

        if (command->type == COMMAND_OUTPUT)
            current = command->output;

        if (command->type != COMMAND_INPUT)
            continue;

        for (j = 0; j < nsections; j++)
        {

            struct section *section = &sections[j];

            if (section->output != NONE || !isallocated(section))
                continue;

            if (glob(command->extrastart, command->extraend - command->extrastart, objects[section->object].name) && matchsections(command, section->name))
            {

                section->output = current;
                section->statement = i;
                outputs[current].flags |= section->flags;

                if (section->type != ELF_SECTION_TYPE_NOBITS)
                    outputs[current].type = ELF_SECTION_TYPE_PROGBITS;
                else if (!outputs[current].type)
                    outputs[current].type = ELF_SECTION_TYPE_NOBITS;

            }

        }

    }

}

static unsigned int findorphan(struct section *section)
{

    unsigned int mask = ELF_SECTION_FLAG_EXEC | ELF_SECTION_FLAG_WRITE;
    unsigned int nobits = section->type == ELF_SECTION_TYPE_NOBITS;
    unsigned int best = NONE;
    unsigned int bestscore = 0;
    unsigned int i;

    for (i = 0; i < noutputs; i++)
    {

        struct output *output = &outputs[i];
        unsigned int length = cstring_length(&pool[output->name]);
        unsigned int score;

        if (output->discard)
            continue;

        if (section->name + length < poolcount && buffer_match(&pool[output->name], &pool[section->name], length))
        {

            if (pool[section->name + length] == '\0' || pool[section->name + length] == '.')
                return i;

        }

        score = (output->flags & ELF_SECTION_FLAG_EXEC) == (section->flags & ELF_SECTION_FLAG_EXEC);

        if ((output->flags & mask) == (section->flags & mask))
            score += 1 + ((output->type == ELF_SECTION_TYPE_NOBITS) == nobits);

        if (score >= bestscore)
        {

            best = i;
            bestscore = score;

        }

    }

    return best;

}

static unsigned int placeorphans(void)
{

    unsigned int i;

    for (i = 0; i < nsections; i++)
    {

        struct section *section = &sections[i];

        if (section->output != NONE || !isallocated(section))
            continue;

        section->output = findorphan(section);
        section->statement = ORPHAN;

        if (section->output == NONE)
            return fail("No output section for: ", &pool[section->name]);

        outputs[section->output].flags |= section->flags;

    }

    return 1;

}

static void placeinput(struct output *output, unsigned int index, unsigned int statement)
{

    unsigned int i;

    for (i = 0; i < nsections; i++)
    {

        struct section *section = &sections[i];

        if (section->output != index || section->statement != statement)
            continue;

        dot = alignup(dot, section->align);
        section->address = dot;
        dot += section->size;
        order[norder++] = i;

        if (section->type != ELF_SECTION_TYPE_NOBITS)
            output->type = ELF_SECTION_TYPE_PROGBITS;

    }

}

static unsigned int layoutoutput(unsigned int index)
{

    struct command *command = &commands[index];
    struct output *output = &outputs[command->output];

    if (!output->discard)
    {

        unsigned int used = 0;
        unsigned int i;

        for (i = index + 1; i <= index + command->children; i++)
            used += commands[i].type == COMMAND_ASSIGN;

        for (i = 0; i < nsections; i++)
            used += sections[i].output == command->output && sections[i].size;

        if (used)
        {

            output->align = 1;

            if (command->end > command->start)
            {

                dot = evaluate(command->start, command->end);

                if (!evalok)
                    return 0;

            }

            if (command->extraend > command->extrastart)
            {

                output->align = evaluate(command->extrastart, command->extraend);

                if (!evalok)
                    return 0;

            }

            for (i = 0; i < nsections; i++)
            {

                if (sections[i].output == command->output && sections[i].align > output->align)
                    output->align = sections[i].align;

            }

            dot = alignup(dot, output->align);
            output->address = dot;
            output->type = ELF_SECTION_TYPE_NOBITS;
            output->placed = 1;

            for (i = index + 1; i <= index + command->children; i++)
            {

                if (commands[i].type == COMMAND_ASSIGN && !assign(&commands[i]))
                    return 0;

                if (commands[i].type == COMMAND_INPUT)
                    placeinput(output, command->output, i);

            }

            placeinput(output, command->output, ORPHAN);

            output->size = dot - output->address;

        }

    }

    return 1;

}

static unsigned int layout(void)
{

    unsigned int i;

    for (i = 0; i < ncommands; i++)
    {

        struct command *command = &commands[i];

        if (command->type == COMMAND_ASSIGN && !assign(command))
            return 0;

        if (command->type == COMMAND_OUTPUT)
        {

            if (!layoutoutput(i))
                return 0;

            i += command->children;

        }

    }

    return 1;

}

static unsigned int isemitted(struct output *output)
{

    return !output->discard && output->size;

}

static unsigned int buildsegments(void)
{

    unsigned long end = 0;
    unsigned int i;

    for (i = 0; i < noutputs; i++)
    {

        struct output *output = &outputs[i];
        struct segment *segment;

        if (!isemitted(output))
            continue;

        if (nsegments && output->address < end)
            return fail("Output section overlaps the previous one: ", &pool[output->name]);

        if (!nsegments || (output->address & ~(PAGESIZE - 1)) > ((end - 1) & ~(PAGESIZE - 1)))
        {

            if (nsegments == SEGMENTS)
                return fail("Too many segments", "");

            segment = &segments[nsegments++];
            segment->address = output->address;
            segment->filesize = 0;
            segment->flags = SEGMENT_R;

        }

        else
        {

            segment = &segments[nsegments - 1];

        }

        output->segment = nsegments - 1;
        segment->memsize = output->address + output->size - segment->address;

        if (output->type != ELF_SECTION_TYPE_NOBITS)
            segment->filesize = segment->memsize;

        if (output->flags & ELF_SECTION_FLAG_EXEC)
            segment->flags |= SEGMENT_X;

        if (output->flags & ELF_SECTION_FLAG_WRITE)
            segment->flags |= SEGMENT_W;

        end = output->address + output->size;

    }

    if (!nsegments)
        return fail("Nothing to link", "");

    return 1;

}

static unsigned int addshstring(char *prefix, char *name)
{

    unsigned int offset = nshstrings;

    nshstrings += cstring_write_fmt(shstrings, SHSTRINGSIZE, nshstrings, "%s%s\\0", prefix, name);

    return offset;

}

static void assignoffsets(void)
{

    unsigned int position = (elfclass == ELF_IDENTITY_CLASS_64) ? sizeof (struct elf64_header) + nsegments * sizeof (struct elf64_programheader) : sizeof (struct elf_header) + nsegments * sizeof (struct elf_programheader);
    unsigned int i;

    for (i = 0; i < nsegments; i++)
    {

        struct segment *segment = &segments[i];

        segment->offset = (position & ~(PAGESIZE - 1)) + (segment->address & (PAGESIZE - 1));

        if (segment->offset < position)
            segment->offset += PAGESIZE;

        position = segment->offset + segment->filesize;

    }

    nshstrings = 1;
    shcount = 1;
    shstrings[0] = '\0';

    for (i = 0; i < noutputs; i++)
    {

        struct output *output = &outputs[i];

        if (!isemitted(output))
            continue;

        output->offset = segments[output->segment].offset + (output->address - segments[output->segment].address);
        output->shname = addshstring("", &pool[output->name]);
        output->shindex = shcount++;

    }

    shstrname = addshstring("", ".shstrtab");
    shcount++;
    shstroffset = position;
    shoffset = alignup(position + nshstrings, 8);

}

static unsigned int createfile(char *path, struct file *file)
{

    char *name = path + fs_dirlength(path);

    file->target = fs_auth(path);
    file->parent = (file->target) ? fs_walkparent(file->target, path) : 0;
    file->id = (file->parent) ? fs_walk(file->target, file->parent, name) : 0;

    if (file->id)
    {

        unsigned char magic[ELFHEADERSIZE];
        unsigned int count = fs_read_full(file->target, file->id, magic, ELFHEADERSIZE, 0);
        unsigned int isarchive = count >= ARMAGICSIZE && buffer_match(magic, "!<arch>\n", ARMAGICSIZE);
        unsigned int isobject = count >= 18 && buffer_match(magic, "\177ELF", 4) && (magic[16] | magic[17]) == ELF_TYPE_RELOCATABLE;
        struct record record;

        if (isarchive || (isobject && !relocatable))
            return fail("Refusing to overwrite an object file or archive: ", path);

        if ((fs_stat(file->target, file->id, &record) && record.type == RECORD_TYPE_DIRECTORY) || !fs_remove(file->target, file->parent, file->id))
            return fail("File could not be replaced: ", path);

    }

    file->id = (file->parent) ? fs_create(file->target, file->parent, RECORD_TYPE_NORMAL, name, cstring_length(name)) : 0;

    if (!file->id)
        return fail("File could not be created: ", path);

    return 1;

}

static unsigned int writeout(void *buffer, unsigned int count, unsigned int offset)
{

    return fs_write(output.target, output.id, buffer, count, offset) == count;

}

static void flush(void)
{

    if (outcount && fs_write(outfile->target, outfile->id, outbuffer, outcount, outposition) != outcount)
        outfailed = 1;

    outposition += outcount;
    outcount = 0;

}

static void begin(struct file *file, unsigned int position)
{

    outfile = file;
    outposition = position;
    outcount = 0;

}

static void put(void *buffer, unsigned int count)
{

    unsigned char *bytes = buffer;
    unsigned int done = 0;

    while (done < count)
    {

        unsigned int chunk = (count - done < CHUNKSIZE - outcount) ? count - done : CHUNKSIZE - outcount;

        buffer_copy(&outbuffer[outcount], bytes + done, chunk);

        outcount += chunk;
        done += chunk;

        if (outcount == CHUNKSIZE)
            flush();

    }

}

static unsigned int writezeros(unsigned int offset)
{

    while (writecursor < offset)
    {

        unsigned int count = (offset - writecursor < ZEROSIZE) ? offset - writecursor : ZEROSIZE;

        if (!writeout(zeros, count, writecursor))
            return 0;

        writecursor += count;

    }

    return 1;

}

static unsigned int relocatearm(unsigned char *at, unsigned int type, unsigned long value, unsigned long place)
{

    unsigned int insn = read32(at);
    unsigned long offset;

    switch (type)
    {

    case 1:
    case 28:
    case 29:
        offset = (insn & 0x00FFFFFF) << 2;

        if (offset & 0x02000000)
            offset |= ~0x03FFFFFFUL;

        offset += value - place;

        if (!fitssigned(offset, 26))
            return RELOCATE_RANGE;

        write32(at, (insn & 0xFF000000) | ((offset >> 2) & 0x00FFFFFF));

        return RELOCATE_OK;

    case 42:
        offset = insn & 0x7FFFFFFF;

        if (offset & 0x40000000)
            offset |= ~0x7FFFFFFFUL;

        offset += value - place;

        write32(at, (insn & 0x80000000) | (offset & 0x7FFFFFFF));

        return RELOCATE_OK;

    }

    return RELOCATE_UNSUPPORTED;

}

static unsigned int encodeadr(unsigned int insn, unsigned long value)
{

    return (insn & 0x9F00001F) | ((value & 3) << 29) | (((value >> 2) & 0x7FFFF) << 5);

}

static unsigned int encodelo12(unsigned int insn, unsigned long value, unsigned int shift)
{

    return (insn & 0xFFC003FF) | (((value & 0xFFF) >> shift) << 10);

}

static unsigned int relocateaarch64(unsigned char *at, unsigned int type, unsigned long value, unsigned long place)
{

    unsigned long offset = value - place;
    unsigned long page = (value & ~0xFFFUL) - (place & ~0xFFFUL);
    unsigned int insn = read32(at);

    switch (type)
    {

    case ELF_RELOC_A64_CALL26:
    case ELF_RELOC_A64_JUMP26:
        if (!fitssigned(offset, 28))
            return RELOCATE_RANGE;

        insn = (insn & 0xFC000000) | ((offset >> 2) & 0x03FFFFFF);

        break;

    case ELF_RELOC_A64_CONDBR19:
        if (!fitssigned(offset, 21))
            return RELOCATE_RANGE;

        insn = (insn & 0xFF00001F) | (((offset >> 2) & 0x7FFFF) << 5);

        break;

    case ELF_RELOC_A64_TSTBR14:
        if (!fitssigned(offset, 16))
            return RELOCATE_RANGE;

        insn = (insn & 0xFFF8001F) | (((offset >> 2) & 0x3FFF) << 5);

        break;

    case ELF_RELOC_A64_ADRLO21:
        if (!fitssigned(offset, 21))
            return RELOCATE_RANGE;

        insn = encodeadr(insn, offset);

        break;

    case ELF_RELOC_A64_ADRHI21:
        if (!fitssigned(page, 33))
            return RELOCATE_RANGE;

        insn = encodeadr(insn, page >> 12);

        break;

    case ELF_RELOC_A64_ADRHI21NC:
        insn = encodeadr(insn, page >> 12);

        break;

    case ELF_RELOC_A64_ADDLO12:
    case ELF_RELOC_A64_LDST8:
        insn = encodelo12(insn, value, 0);

        break;

    case ELF_RELOC_A64_LDST16:
        insn = encodelo12(insn, value, 1);

        break;

    case ELF_RELOC_A64_LDST32:
        insn = encodelo12(insn, value, 2);

        break;

    case ELF_RELOC_A64_LDST64:
        insn = encodelo12(insn, value, 3);

        break;

    case ELF_RELOC_A64_LDST128:
        insn = encodelo12(insn, value, 4);

        break;

    default:
        return RELOCATE_UNSUPPORTED;

    }

    write32(at, insn);

    return RELOCATE_OK;

}

static unsigned int encodei(unsigned int insn, unsigned long value)
{

    return (insn & 0x000FFFFF) | ((value & 0xFFF) << 20);

}

static unsigned int encodes(unsigned int insn, unsigned long value)
{

    return (insn & 0x01FFF07F) | ((value & 0xFE0) << 20) | ((value & 0x1F) << 7);

}

static unsigned int encodehi(unsigned int insn, unsigned long value)
{

    return (insn & 0xFFF) | ((value + 0x800) & 0xFFFFF000);

}

static unsigned int relocatervc(unsigned char *at, unsigned int type, unsigned long offset)
{

    unsigned long insn = readvalue(at, 2);

    if (type == ELF_RELOC_RISCV_RVCBRANCH)
    {

        if (!fitssigned(offset, 9))
            return RELOCATE_RANGE;

        insn = (insn & 0xE383) | (((offset >> 8) & 1) << 12) | (((offset >> 3) & 3) << 10) | (((offset >> 6) & 3) << 5) | (((offset >> 1) & 3) << 3) | (((offset >> 5) & 1) << 2);

    }

    else
    {

        if (!fitssigned(offset, 12))
            return RELOCATE_RANGE;

        insn = (insn & 0xE003) | (((offset >> 11) & 1) << 12) | (((offset >> 4) & 1) << 11) | (((offset >> 8) & 3) << 9) | (((offset >> 10) & 1) << 8) | (((offset >> 6) & 1) << 7) | (((offset >> 7) & 1) << 6) | (((offset >> 1) & 7) << 3) | (((offset >> 5) & 1) << 2);

    }

    writevalue(at, 2, insn);

    return RELOCATE_OK;

}

static unsigned int relocateriscv(unsigned char *at, unsigned long room, unsigned int type, unsigned long value, unsigned long place, unsigned int pass)
{

    unsigned long offset = value - place;

    if (type != ELF_RELOC_RISCV_RVCBRANCH && type != ELF_RELOC_RISCV_RVCJUMP)
    {

        if (room >= 4)
        {

            unsigned int insn;
            unsigned int i;

            insn = read32(at);

            if (!pass)
            {

                if (type != ELF_RELOC_RISCV_PCRELHI20)
                    return RELOCATE_OK;

                if (nhis == HIS)
                    return RELOCATE_INVALID;

                hiplaces[nhis] = place;
                hioffsets[nhis] = offset;
                nhis++;

                return RELOCATE_OK;

            }

            switch (type)
            {

            case ELF_RELOC_RISCV_BRANCH:
                if (!fitssigned(offset, 13))
                    return RELOCATE_RANGE;

                insn = (insn & 0x01FFF07F) | (((offset >> 12) & 1) << 31) | (((offset >> 5) & 0x3F) << 25) | (((offset >> 1) & 0xF) << 8) | (((offset >> 11) & 1) << 7);

                break;

            case ELF_RELOC_RISCV_JAL:
                if (!fitssigned(offset, 21))
                    return RELOCATE_RANGE;

                insn = (insn & 0xFFF) | (((offset >> 20) & 1) << 31) | (((offset >> 1) & 0x3FF) << 21) | (((offset >> 11) & 1) << 20) | (((offset >> 12) & 0xFF) << 12);

                break;

            case ELF_RELOC_RISCV_CALL:
            case ELF_RELOC_RISCV_CALLPLT:
                if (room < 8)
                    return RELOCATE_INVALID;

                if (!fitssigned(offset + 0x800, 32))
                    return RELOCATE_RANGE;

                write32(at + 4, encodei(read32(at + 4), offset));

                insn = encodehi(insn, offset);

                break;

            case ELF_RELOC_RISCV_PCRELHI20:
                if (!fitssigned(offset + 0x800, 32))
                    return RELOCATE_RANGE;

                insn = encodehi(insn, offset);

                break;

            case ELF_RELOC_RISCV_PCRELLO12I:
            case ELF_RELOC_RISCV_PCRELLO12S:
                for (i = 0; i < nhis && hiplaces[i] != value; i++);

                if (i == nhis)
                    return RELOCATE_INVALID;

                insn = (type == ELF_RELOC_RISCV_PCRELLO12I) ? encodei(insn, hioffsets[i]) : encodes(insn, hioffsets[i]);

                break;

            case 26:
                insn = encodehi(insn, value);

                break;

            case 27:
                insn = encodei(insn, value);

                break;

            case 28:
                insn = encodes(insn, value);

                break;

            case ELF_RELOC_RISCV_ADD32:
                insn += value;

                break;

            case ELF_RELOC_RISCV_SUB32:
                insn -= value;

                break;

            case ELF_RELOC_RISCV_ADD64:
            case ELF_RELOC_RISCV_SUB64:
                if (room < 8)
                    return RELOCATE_INVALID;

                writevalue(at, 8, (type == ELF_RELOC_RISCV_ADD64) ? readvalue(at, 8) + value : readvalue(at, 8) - value);

                return RELOCATE_OK;

            default:
                return RELOCATE_UNSUPPORTED;

            }

            write32(at, insn);

        }

        else
        {

            return RELOCATE_INVALID;

        }

    }

    else
    {

        return (pass) ? relocatervc(at, type, offset) : RELOCATE_OK;

    }

    return RELOCATE_OK;

}

static unsigned int relocatesimple(struct reltype *reltype, unsigned char *at, unsigned long room, struct relocation *relocation, unsigned long value, unsigned long place)
{

    if (reltype->bytes <= room)
    {

        value += (relocation->hasaddend) ? relocation->addend : readvalue(at, reltype->bytes);

        if (reltype->pcrel)
            value -= place;

        if (reltype->check != CHECK_SIGNED || fitssigned(value, reltype->bytes * 8))
        {

            if (reltype->check != CHECK_UNSIGNED || fitsunsigned(value, reltype->bytes * 8))
            {

                writevalue(at, reltype->bytes, value);

            }

            else
            {

                return RELOCATE_RANGE;

            }

        }

        else
        {

            return RELOCATE_RANGE;

        }

    }

    else
    {

        return RELOCATE_INVALID;

    }

    return RELOCATE_OK;

}

static unsigned int relocateone(struct section *section, struct relocation *relocation, unsigned long value, unsigned int pass)
{

    unsigned char *at = &data[relocation->offset];
    unsigned long room = section->size - relocation->offset;
    unsigned long place = section->address + relocation->offset;
    unsigned int i;

    for (i = 0; i < RELTYPES; i++)
    {

        if (reltypes[i].machine == machine && reltypes[i].type == relocation->type)
            return (pass) ? relocatesimple(&reltypes[i], at, room, relocation, value, place) : RELOCATE_OK;

    }

    if (room >= 4 || machine == ELF_MACHINE_RISCV)
    {

        value += relocation->addend;

        switch (machine)
        {

        case ELF_MACHINE_ARM:
            return (pass) ? relocatearm(at, relocation->type, value, place) : RELOCATE_OK;

        case ELF_MACHINE_AARCH64:
            return (pass) ? relocateaarch64(at, relocation->type, value, place) : RELOCATE_OK;

        case ELF_MACHINE_RISCV:
            return relocateriscv(at, room, relocation->type, value, place, pass);

        }

    }

    else
    {

        return RELOCATE_INVALID;

    }

    return RELOCATE_UNSUPPORTED;

}

static unsigned int resolve(struct section *section, struct relocation *relocation, unsigned int pass)
{

    struct object *object = &objects[section->object];
    struct elfsymbol symbol;
    char *name;

    if (relocation->symbol < tablecount || !relocation->symbol)
    {

        if (relocation->offset < section->size)
        {

            unsigned long value = 0;
            unsigned int status;

            if (relocation->symbol)
                readsymbol(relocation->symbol, &symbol);
            else
                buffer_clear(&symbol, sizeof (struct elfsymbol));

            name = &strings[symbol.name];

            if (symbol.bind == BIND_LOCAL)
            {

                if (symbol.shindex == ELF_SECTION_INDEX_ABS)
                {

                    value = symbol.value;

                }

                else if (symbol.shindex && symbol.shindex < object->shcount)
                {

                    if (!issectionkept(object->firstsection + symbol.shindex))
                        return fail("Reference to discarded section from: ", &pool[object->name]);

                    value = sections[object->firstsection + symbol.shindex].address + symbol.value;

                }

            }

            else
            {

                unsigned int index = findsymbol(name, cstring_length(name));

                if (index == NONE || (symbols[index].kind == SYMBOL_UNDEFINED && !symbols[index].weak))
                    return fail("Undefined symbol: ", name);

                if (symbols[index].kind == SYMBOL_DEFINED && !issectionkept(symbols[index].section))
                    return fail("Reference to discarded symbol: ", name);

                value = symbolvalue(&symbols[index]);

            }

            status = relocateone(section, relocation, value, pass);

            switch (status)
            {

            case RELOCATE_UNSUPPORTED:
                channel_notify(source, MESSAGE_NOTIFY_ERROR, "Unsupported relocation type %u in %s\n", &relocation->type, &pool[object->name]);

                return 0;

            case RELOCATE_RANGE:
                channel_notify(source, MESSAGE_NOTIFY_ERROR, "Relocation out of range for %s in %s\n", name, &pool[object->name]);

                return 0;

            case RELOCATE_INVALID:
                channel_notify(source, MESSAGE_NOTIFY_ERROR, "Invalid relocation type %u in %s\n", &relocation->type, &pool[object->name]);

                return 0;

            }

        }

        else
        {

            return fail("Invalid relocation offset in: ", &pool[object->name]);

        }

    }

    else
    {

        return fail("Invalid symbol index in: ", &pool[object->name]);

    }

    return 1;

}

static unsigned int relocatewith(struct section *section, struct section *relocations, unsigned int pass)
{

    unsigned int hasaddend = relocations->type == ELF_SECTION_TYPE_RELA;
    unsigned int esize = relocations->esize;

    if (esize && esize <= CHUNKSIZE)
    {

        unsigned int perchunk;
        unsigned int total;
        unsigned int i;

        perchunk = CHUNKSIZE / esize;
        total = relocations->size / esize;

        for (i = 0; i < total; i++)
        {

            struct relocation relocation;

            if (!(i % perchunk))
            {

                unsigned int count = (total - i < perchunk) ? total - i : perchunk;

                if (!readfile(objects[section->object].file, chunk, count * esize, relocations->offset + i * esize))
                    return fail("Could not read: ", &pool[objects[section->object].name]);

            }

            readrelocation(&chunk[(i % perchunk) * esize], hasaddend, &relocation);

            if (!resolve(section, &relocation, pass))
                return 0;

        }

    }

    else
    {

        return fail("Invalid relocation section in: ", &pool[objects[section->object].name]);

    }

    return 1;

}

static unsigned int relocatesection(unsigned int index)
{

    struct section *section = &sections[index];
    struct object *object = &objects[section->object];
    unsigned int local = index - object->firstsection;

    if (loadtable(section->object))
    {

        unsigned int pass;

        nhis = 0;

        for (pass = (machine == ELF_MACHINE_RISCV) ? 0 : 1; pass < 2; pass++)
        {

            unsigned int i;

            for (i = 0; i < object->shcount; i++)
            {

                struct section *relocations = &sections[object->firstsection + i];

                if ((relocations->type == ELF_SECTION_TYPE_REL || relocations->type == ELF_SECTION_TYPE_RELA) && relocations->info == local)
                {

                    if (!relocatewith(section, relocations, pass))
                        return 0;

                }

            }

        }

    }

    else
    {

        return 0;

    }

    return 1;

}

static unsigned int writesections(void)
{

    unsigned int i;

    for (i = 0; i < norder; i++)
    {

        struct section *section = &sections[order[i]];
        struct object *object = &objects[section->object];
        struct output *output = &outputs[section->output];
        unsigned int offset = output->offset + (section->address - output->address);

        if (section->type == ELF_SECTION_TYPE_NOBITS || !section->size)
            continue;

        if (section->size > DATASIZE)
            return fail("Section too large in: ", &pool[object->name]);

        if (!readfile(object->file, data, section->size, section->offset))
            return fail("Could not read: ", &pool[object->name]);

        if (!relocatable && !relocatesection(order[i]))
            return 0;

        if (!writezeros(offset) || !writeout(data, section->size, offset))
            return fail("Could not write: ", outpath);

        writecursor = offset + section->size;

    }

    return 1;

}

static unsigned int writeheader32(unsigned long start)
{

    struct elf_header header;

    buffer_clear(&header, sizeof (struct elf_header));
    buffer_copy(header.identify, "\177ELF", 4);

    header.identify[ELF_IDENTITY_CLASS] = elfclass;
    header.identify[ELF_IDENTITY_CLASS + 1] = elfdata;
    header.identify[ELF_IDENTITY_CLASS + 2] = 1;
    header.type = (relocatable) ? ELF_TYPE_RELOCATABLE : ELF_TYPE_EXECUTABLE;
    header.machine = machine;
    header.version = 1;
    header.entry = start;
    header.phoffset = (nsegments) ? sizeof (struct elf_header) : 0;
    header.shoffset = shoffset;
    header.flags = elfflags;
    header.size = sizeof (struct elf_header);
    header.phsize = sizeof (struct elf_programheader);
    header.phcount = nsegments;
    header.shsize = sizeof (struct elf_sectionheader);
    header.shcount = shcount;
    header.shstringindex = shcount - 1;

    if (writeout(&header, sizeof (struct elf_header), 0))
    {

        unsigned int i;

        writecursor = sizeof (struct elf_header);

        for (i = 0; i < nsegments; i++)
        {

            struct elf_programheader programheader;

            programheader.type = ELF_PROGRAM_TYPE_LOAD;
            programheader.offset = segments[i].offset;
            programheader.vaddress = segments[i].address;
            programheader.paddress = segments[i].address;
            programheader.fsize = segments[i].filesize;
            programheader.msize = segments[i].memsize;
            programheader.flags = segments[i].flags;
            programheader.align = PAGESIZE;

            if (!writeout(&programheader, sizeof (struct elf_programheader), header.phoffset + i * sizeof (struct elf_programheader)))
                return 0;

        }

        writecursor += nsegments * sizeof (struct elf_programheader);

    }

    else
    {

        return 0;

    }

    return 1;

}

static unsigned int writeheader64(unsigned long start)
{

    struct elf64_header header;

    buffer_clear(&header, sizeof (struct elf64_header));
    buffer_copy(header.identify, "\177ELF", 4);

    header.identify[ELF_IDENTITY_CLASS] = elfclass;
    header.identify[ELF_IDENTITY_CLASS + 1] = elfdata;
    header.identify[ELF_IDENTITY_CLASS + 2] = 1;
    header.type = (relocatable) ? ELF_TYPE_RELOCATABLE : ELF_TYPE_EXECUTABLE;
    header.machine = machine;
    header.version = 1;
    header.entry = start;
    header.phoffset = (nsegments) ? sizeof (struct elf64_header) : 0;
    header.shoffset = shoffset;
    header.flags = elfflags;
    header.size = sizeof (struct elf64_header);
    header.phsize = sizeof (struct elf64_programheader);
    header.phcount = nsegments;
    header.shsize = sizeof (struct elf64_sectionheader);
    header.shcount = shcount;
    header.shstringindex = shcount - 1;

    if (writeout(&header, sizeof (struct elf64_header), 0))
    {

        unsigned int i;

        writecursor = sizeof (struct elf64_header);

        for (i = 0; i < nsegments; i++)
        {

            struct elf64_programheader programheader;

            programheader.type = ELF_PROGRAM_TYPE_LOAD;
            programheader.flags = segments[i].flags;
            programheader.offset = segments[i].offset;
            programheader.vaddress = segments[i].address;
            programheader.paddress = segments[i].address;
            programheader.fsize = segments[i].filesize;
            programheader.msize = segments[i].memsize;
            programheader.align = PAGESIZE;

            if (!writeout(&programheader, sizeof (struct elf64_programheader), header.phoffset + i * sizeof (struct elf64_programheader)))
                return 0;

        }

        writecursor += nsegments * sizeof (struct elf64_programheader);

    }

    else
    {

        return 0;

    }

    return 1;

}

static unsigned int writesectionheader(unsigned int index, struct section *header)
{

    if (elfclass == ELF_IDENTITY_CLASS_64)
    {

        struct elf64_sectionheader entry;

        buffer_clear(&entry, sizeof (struct elf64_sectionheader));

        entry.name = header->name;
        entry.type = header->type;
        entry.flags = header->flags;
        entry.address = header->address;
        entry.offset = header->offset;
        entry.size = header->size;
        entry.link = header->link;
        entry.info = header->info;
        entry.align = header->align;
        entry.esize = header->esize;

        return writeout(&entry, sizeof (struct elf64_sectionheader), shoffset + index * sizeof (struct elf64_sectionheader));

    }

    else
    {

        struct elf_sectionheader entry;

        buffer_clear(&entry, sizeof (struct elf_sectionheader));

        entry.name = header->name;
        entry.type = header->type;
        entry.flags = header->flags;
        entry.address = header->address;
        entry.offset = header->offset;
        entry.size = header->size;
        entry.link = header->link;
        entry.info = header->info;
        entry.align = header->align;
        entry.esize = header->esize;

        return writeout(&entry, sizeof (struct elf_sectionheader), shoffset + index * sizeof (struct elf_sectionheader));

    }

}

static unsigned int reltype(void)
{

    return (machine == ELF_MACHINE_386 || machine == ELF_MACHINE_ARM) ? ELF_SECTION_TYPE_REL : ELF_SECTION_TYPE_RELA;

}

static unsigned int relsize(void)
{

    if (elfclass == ELF_IDENTITY_CLASS_64)
        return sizeof (struct elf64_relocation);

    return (reltype() == ELF_SECTION_TYPE_RELA) ? sizeof (struct elf_relocationa) : sizeof (struct elf_relocation);

}

static unsigned int symsize(void)
{

    return (elfclass == ELF_IDENTITY_CLASS_64) ? sizeof (struct elf64_symbol) : sizeof (struct elf_symbol);

}

static unsigned int wordsize(void)
{

    return (elfclass == ELF_IDENTITY_CLASS_64) ? 8 : 4;

}

static unsigned int writesectionheaders(void)
{

    struct section header;
    unsigned int index = 1;

    buffer_clear(&header, sizeof (struct section));

    if (writeout(shstrings, nshstrings, shstroffset) && writesectionheader(0, &header))
    {

        unsigned int i;

        for (i = 0; i < noutputs; i++)
        {

            struct output *output = &outputs[i];

            if (!isemitted(output))
                continue;

            header.name = output->shname;
            header.type = output->type;
            header.flags = output->flags & (ELF_SECTION_FLAG_ALLOC | ELF_SECTION_FLAG_WRITE | ELF_SECTION_FLAG_EXEC);
            header.address = output->address;
            header.offset = output->offset;
            header.size = output->size;
            header.align = output->align;

            if (!writesectionheader(index++, &header))
                return 0;

        }

        buffer_clear(&header, sizeof (struct section));

        for (i = 0; relocatable && i < noutputs; i++)
        {

            struct output *output = &outputs[i];

            if (!isemitted(output) || !output->relocations)
                continue;

            header.name = output->relname;
            header.type = reltype();
            header.flags = ELF_SECTION_FLAG_INFOLINK;
            header.offset = output->reloffset;
            header.size = output->relocations * relsize();
            header.link = shcount - 3;
            header.info = output->shindex;
            header.align = wordsize();
            header.esize = relsize();

            if (!writesectionheader(index++, &header))
                return 0;

        }

        if (relocatable)
        {

            header.name = symtabname;
            header.type = ELF_SECTION_TYPE_SYMTAB;
            header.flags = 0;
            header.offset = symtaboffset;
            header.size = (1 + nlocals + nsymbols) * symsize();
            header.link = shcount - 2;
            header.info = 1 + nlocals;
            header.align = wordsize();
            header.esize = symsize();

            if (!writesectionheader(index++, &header))
                return 0;

            buffer_clear(&header, sizeof (struct section));

            header.name = strtabname;
            header.type = ELF_SECTION_TYPE_STRTAB;
            header.offset = strtaboffset;
            header.size = nstrtab;
            header.align = 1;

            if (!writesectionheader(index++, &header))
                return 0;

        }

        buffer_clear(&header, sizeof (struct section));

        header.name = shstrname;
        header.type = ELF_SECTION_TYPE_STRTAB;
        header.offset = shstroffset;
        header.size = nshstrings;
        header.align = 1;

    }

    else
    {

        return 0;

    }

    return writesectionheader(index, &header);

}

static unsigned int isrelocation(struct section *relocations, unsigned int local)
{

    return (relocations->type == ELF_SECTION_TYPE_REL || relocations->type == ELF_SECTION_TYPE_RELA) && relocations->info == local && relocations->esize;

}

static void countrelocations(void)
{

    unsigned int i;

    for (i = 0; i < nobjects; i++)
    {

        objects[i].firstlocal = nlocals;
        nlocals += objects[i].nlocals;

    }

    for (i = 0; i < norder; i++)
    {

        struct section *section = &sections[order[i]];
        struct object *object = &objects[section->object];
        unsigned int j;

        for (j = 0; j < object->shcount; j++)
        {

            struct section *relocations = &sections[object->firstsection + j];

            if (isrelocation(relocations, order[i] - object->firstsection))
                outputs[section->output].relocations += relocations->size / relocations->esize;

        }

    }

}

static unsigned int assignrelocatable(void)
{

    unsigned int position = PAGESIZE;
    unsigned long first = 0;
    unsigned long end = 0;
    unsigned int i;

    nshstrings = 1;
    shcount = 1;
    shstrings[0] = '\0';

    for (i = 0; i < noutputs; i++)
    {

        struct output *output = &outputs[i];

        if (!isemitted(output))
            continue;

        if (shcount == 1)
            first = output->address;
        else if (output->address < end)
            return fail("Output section overlaps the previous one: ", &pool[output->name]);

        output->offset = PAGESIZE + (output->address - first);
        output->shname = addshstring("", &pool[output->name]);
        output->shindex = shcount++;
        end = output->address + output->size;

        if (output->type != ELF_SECTION_TYPE_NOBITS && output->offset + output->size > position)
            position = output->offset + output->size;

    }

    if (shcount != 1)
    {

        for (i = 0; i < noutputs; i++)
        {

            struct output *output = &outputs[i];

            if (!isemitted(output) || !output->relocations)
                continue;

            position = alignup(position, wordsize());
            output->reloffset = position;
            output->relname = addshstring((reltype() == ELF_SECTION_TYPE_REL) ? ".rel" : ".rela", &pool[output->name]);
            position += output->relocations * relsize();
            shcount++;

        }

        symtaboffset = alignup(position, wordsize());
        strtaboffset = symtaboffset + (1 + nlocals + nsymbols) * symsize();
        nstrtab = 1;

        for (i = 0; i < nsymbols; i++)
            nstrtab += cstring_length(&pool[symbols[i].name]) + 1;

        symtabname = addshstring("", ".symtab");
        strtabname = addshstring("", ".strtab");
        shstrname = addshstring("", ".shstrtab");
        shcount += 3;
        shstroffset = strtaboffset + nstrtab;
        shoffset = alignup(shstroffset + nshstrings, 8);

    }

    else
    {

        return fail("Nothing to link", "");

    }

    return 1;

}

static unsigned int outputsymbol(unsigned int index, unsigned int symbol)
{

    struct object *object = &objects[index];
    unsigned int global;

    if (symbol && symbol < tablecount)
    {

        struct elfsymbol entry;

        readsymbol(symbol, &entry);

        if (entry.bind != BIND_LOCAL)
        {

            char *name;

            name = &strings[entry.name];
            global = findsymbol(name, cstring_length(name));

        }

        else
        {

            return (symbol - 1 < object->nlocals) ? 1 + object->firstlocal + symbol - 1 : 0;

        }

    }

    else
    {

        return 0;

    }

    return (global == NONE) ? 0 : 1 + nlocals + global;

}

static void putrelocation(unsigned long offset, unsigned int type, unsigned int symbol, unsigned long addend)
{

    if (elfclass == ELF_IDENTITY_CLASS_64)
    {

        struct elf64_relocation entry;

        entry.offset = offset;
        entry.type = type;
        entry.symbol = symbol;
        entry.addend = addend;

        put(&entry, sizeof (struct elf64_relocation));

    }

    else
    {

        struct elf_relocationa entry;

        entry.offset = offset;
        entry.info = (symbol << 8) | type;
        entry.addend = addend;

        put(&entry, relsize());

    }

}

static unsigned int writerelocations(unsigned int index)
{

    struct output *target = &outputs[index];
    unsigned int i;

    begin(&output, target->reloffset);

    for (i = 0; i < norder; i++)
    {

        struct section *section = &sections[order[i]];
        struct object *object = &objects[section->object];
        unsigned int j;

        if (section->output != index)
            continue;

        if (!loadtable(section->object))
            return 0;

        for (j = 0; j < object->shcount; j++)
        {

            struct section *relocations = &sections[object->firstsection + j];
            unsigned int perchunk;
            unsigned int total;
            unsigned int k;

            if (!isrelocation(relocations, order[i] - object->firstsection) || relocations->esize > CHUNKSIZE)
                continue;

            perchunk = CHUNKSIZE / relocations->esize;
            total = relocations->size / relocations->esize;

            for (k = 0; k < total; k++)
            {

                struct relocation relocation;

                if (!(k % perchunk) && !readfile(object->file, chunk, ((total - k < perchunk) ? total - k : perchunk) * relocations->esize, relocations->offset + k * relocations->esize))
                    return fail("Could not read: ", &pool[object->name]);

                readrelocation(&chunk[(k % perchunk) * relocations->esize], relocations->type == ELF_SECTION_TYPE_RELA, &relocation);
                putrelocation(section->address - target->address + relocation.offset, relocation.type, outputsymbol(section->object, relocation.symbol), relocation.addend);

            }

        }

    }

    flush();

    return !outfailed;

}

static void putsymbol(unsigned int name, unsigned int info, unsigned int shindex, unsigned long value, unsigned long size)
{

    if (elfclass == ELF_IDENTITY_CLASS_64)
    {

        struct elf64_symbol entry;

        buffer_clear(&entry, sizeof (struct elf64_symbol));

        entry.name = name;
        entry.info = info;
        entry.shindex = shindex;
        entry.value = value;
        entry.size = size;

        put(&entry, sizeof (struct elf64_symbol));

    }

    else
    {

        struct elf_symbol entry;

        buffer_clear(&entry, sizeof (struct elf_symbol));

        entry.name = name;
        entry.info = info;
        entry.shindex = shindex;
        entry.value = value;
        entry.size = size;

        put(&entry, sizeof (struct elf_symbol));

    }

}

static unsigned int writesymbols(void)
{

    unsigned int name = 1;
    unsigned int i;

    begin(&output, symtaboffset);
    putsymbol(0, 0, 0, 0, 0);

    for (i = 0; i < nobjects; i++)
    {

        struct object *object = &objects[i];
        unsigned int j;

        if (!loadtable(i))
            return 0;

        for (j = 1; j <= object->nlocals; j++)
        {

            struct elfsymbol symbol;
            unsigned int section;

            readsymbol(j, &symbol);

            section = object->firstsection + symbol.shindex;

            if (symbol.shindex && symbol.shindex < object->shcount && issectionkept(section))
                putsymbol(0, (BIND_LOCAL << 4) | ((symbol.type == TYPE_SECTION) ? 0 : symbol.type), outputs[sections[section].output].shindex, sections[section].address - outputs[sections[section].output].address + symbol.value, symbol.size);
            else
                putsymbol(0, (BIND_LOCAL << 4) | symbol.type, ELF_SECTION_INDEX_ABS, (symbol.shindex == ELF_SECTION_INDEX_ABS) ? symbol.value : 0, 0);

        }

    }

    for (i = 0; i < nsymbols; i++)
    {

        struct symbol *symbol = &symbols[i];
        unsigned int info = ((symbol->weak) ? BIND_WEAK : BIND_GLOBAL) << 4;

        if (symbol->kind == SYMBOL_DEFINED && issectionkept(symbol->section))
            putsymbol(name, info, outputs[sections[symbol->section].output].shindex, sections[symbol->section].address - outputs[sections[symbol->section].output].address + symbol->value, 0);
        else if (symbol->kind == SYMBOL_ABSOLUTE || symbol->kind == SYMBOL_SCRIPT)
            putsymbol(name, info, ELF_SECTION_INDEX_ABS, symbol->value, 0);
        else
            putsymbol(name, info, ELF_SECTION_INDEX_UNDEFINED, 0, 0);

        name += cstring_length(&pool[symbol->name]) + 1;

    }

    flush();
    begin(&output, strtaboffset);
    put("", 1);

    for (i = 0; i < nsymbols; i++)
        put(&pool[symbols[i].name], cstring_length(&pool[symbols[i].name]) + 1);

    flush();

    return !outfailed;

}

static char maptype(struct symbol *symbol)
{

    struct section *section = &sections[symbol->section];
    char type;

    switch (symbol->kind)
    {

    case SYMBOL_UNDEFINED:
        return (symbol->weak) ? 'w' : 'U';

    case SYMBOL_DEFINED:
        if (!issectionkept(symbol->section))
            return 'U';

        if (outputs[section->output].flags & ELF_SECTION_FLAG_EXEC)
            type = 'T';
        else if (outputs[section->output].type == ELF_SECTION_TYPE_NOBITS)
            type = 'B';
        else if (outputs[section->output].flags & ELF_SECTION_FLAG_WRITE)
            type = 'D';
        else
            type = 'R';

        return (symbol->weak) ? 'W' : type;

    }

    return 'A';

}

static unsigned int isundefined(struct symbol *symbol)
{

    char type = maptype(symbol);

    return type == 'U' || type == 'w';

}

static unsigned int maplater(unsigned int index1, unsigned int index2)
{

    struct symbol *symbol1 = &symbols[index1];
    struct symbol *symbol2 = &symbols[index2];
    unsigned int name1 = symbol1->name;
    unsigned int name2 = symbol2->name;

    if (isundefined(symbol1) == isundefined(symbol2))
    {

        if (isundefined(symbol1) || symbolvalue(symbol1) == symbolvalue(symbol2))
        {

            if (maptype(symbol1) == maptype(symbol2))
            {

                while (pool[name1] && pool[name1] == pool[name2])
                {

                    name1++;
                    name2++;

                }

            }

            else
            {

                return maptype(symbol1) > maptype(symbol2);

            }

        }

        else
        {

            return symbolvalue(symbol1) > symbolvalue(symbol2);

        }

    }

    else
    {

        return isundefined(symbol2);

    }

    return (unsigned char)pool[name1] > (unsigned char)pool[name2];

}

static void putmapline(struct symbol *symbol)
{

    unsigned int width = wordsize() * 2;
    unsigned long value = symbolvalue(symbol);
    char line[24];
    unsigned int i;

    for (i = 0; i < width; i++)
        line[i] = (isundefined(symbol)) ? ' ' : "0123456789abcdef"[(value >> ((width - 1 - i) * 4)) & 0xF];

    line[width] = ' ';
    line[width + 1] = maptype(symbol);
    line[width + 2] = ' ';

    put(line, width + 3);
    put(&pool[symbol->name], cstring_length(&pool[symbol->name]));
    put("\n", 1);

}

static unsigned int writemap(char *path)
{

    if (createfile(path, &mapfile))
    {

        unsigned int count = 0;
        unsigned int gap;
        unsigned int i;

        for (i = 0; i < nsymbols; i++)
        {

            if (relocatable || maptype(&symbols[i]) != 'U')
                sorted[count++] = i;

        }

        for (gap = count / 2; gap; gap /= 2)
        {

            for (i = gap; i < count; i++)
            {

                unsigned int current = sorted[i];
                unsigned int j;

                for (j = i; j >= gap && maplater(sorted[j - gap], current); j -= gap)
                    sorted[j] = sorted[j - gap];

                sorted[j] = current;

            }

        }

        begin(&mapfile, 0);

        for (i = 0; i < count; i++)
            putmapline(&symbols[sorted[i]]);

        flush();

    }

    else
    {

        return 0;

    }

    return !outfailed || fail("Could not write: ", path);

}

static unsigned int writeoutput(unsigned long start)
{

    if (((elfclass == ELF_IDENTITY_CLASS_64) ? writeheader64(start) : writeheader32(start)) && writesections())
    {

        unsigned int i;

        for (i = 0; i < noutputs; i++)
        {

            if (isemitted(&outputs[i]) && outputs[i].type != ELF_SECTION_TYPE_NOBITS)
            {

                if (!writezeros(outputs[i].offset + outputs[i].size))
                    return 0;

            }

        }

        for (i = 0; relocatable && i < noutputs; i++)
        {

            if (isemitted(&outputs[i]) && outputs[i].relocations && !writerelocations(i))
                return 0;

        }

        if (relocatable && !writesymbols())
            return 0;

    }

    else
    {

        return 0;

    }

    return writesectionheaders();

}

static unsigned int link(void)
{

    char *mappath = config_getstring("map");
    unsigned int index = NONE;

    relocatable = cstring_match(config_getstring("relocatable"), "on");
    fs_absolute(outpath, PATHSIZE, fs_getpwd(), config_getstring("output"));

    if (loadscript())
    {

        if (!relocatable)
        {

            index = addsymbol(&pool[entry], cstring_length(&pool[entry]));

            if (index == NONE)
                return fail("Too many symbols", "");

        }

        if (loadinputs())
        {

            if ((relocatable || checkundefined()) && createcommons())
            {

                placesections();

                if (placeorphans() && layout())
                {

                    if (!poolfull)
                    {

                        unsigned long start = 0;

                        if (relocatable)
                        {

                            countrelocations();

                            if (!assignrelocatable())
                                return 0;

                        }

                        else
                        {

                            if (symbols[index].kind == SYMBOL_UNDEFINED)
                                return fail("Entry symbol not found: ", &pool[entry]);

                            start = symbolvalue(&symbols[index]);

                            if (!buildsegments())
                                return 0;

                            assignoffsets();

                        }

                        if (createfile(outpath, &output))
                        {

                            if (writeoutput(start))
                            {

                                if (cstring_length(mappath))
                                {

                                    char path[PATHSIZE];

                                    fs_absolute(path, PATHSIZE, fs_getpwd(), mappath);

                                    return writemap(path);

                                }

                            }

                            else
                            {

                                fs_remove(output.target, output.parent, output.id);

                                return fail("Could not write: ", outpath);

                            }

                        }

                        else
                        {

                            return 0;

                        }

                    }

                    else
                    {

                        return fail("Out of memory", "");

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

    return 1;

}

static void onpath(struct message *message)
{

    struct message_path *path = message_validate(MESSAGE_TYPE_PATH, message->data, message->length);

    if (path)
    {

        if (npaths < PATHS)
        {

            paths[npaths] = addname(path->path, cstring_length_zero(path->path) - 1);
            pathtargets[npaths] = path->target;
            pathids[npaths] = path->id;

        }

        npaths++;

    }

}

static void onterm(struct message *message)
{

    source = message->source;

    if (npaths >= 1 && npaths <= PATHS && cstring_length(config_getstring("output")))
    {

        link();

    }

    else
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Usage: elflink [-script <file>] [-map <file>] [-relocatable on] -output <file> <input>...\n");

    }

}

void init(void)
{

    poolcount = 1;
    tableobject = NONE;

    channel_bind(MESSAGE_TYPE_PATH, onpath);
    channel_bind(MESSAGE_TYPE_TERM, onterm);

}

