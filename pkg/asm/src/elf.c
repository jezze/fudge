#include <fudge.h>
#include "num.h"
#include "line.h"
#include "symbol.h"
#include "expr.h"
#include "core.h"
#include "section.h"
#include "elf.h"

#define SHT_SYMTAB                      2
#define SHT_STRTAB                      3
#define SHT_RELA                        4
#define SHT_REL                         9
#define SHF_INFOLINK                    0x40
#define STT_SECTION                     3
#define STT_FILE                        4
#define STB_GLOBAL                      1
#define STB_WEAK                        2
#define SHN_ABS                         0xFFF1
#define SHN_COMMON                      0xFFF2

struct layout
{

    unsigned int nsections;
    unsigned int symtabindex;
    unsigned int strtabindex;
    unsigned int shstrtabindex;
    unsigned int nsymbols;
    unsigned int firstglobal;
    unsigned int symtaboffset;
    unsigned int strtaboffset;
    unsigned int strtabsize;
    unsigned int shstrtaboffset;
    unsigned int shstrtabsize;
    unsigned int symtabname;
    unsigned int strtabname;
    unsigned int shstrtabname;
    unsigned int shoff;
    unsigned int filesize;

};

static struct layout layout;
static struct cache out;
static char filename[ELF_FILENAMESIZE];
static unsigned int filenamelength;
static unsigned char zeroes[SECTION_CACHESIZE];

void elf_init(void)
{

    filenamelength = 0;

}

void elf_setfile(char *name, unsigned int length)
{

    if (length >= ELF_FILENAMESIZE)
        length = ELF_FILENAMESIZE - 1;

    buffer_copy(filename, name, length);

    filenamelength = length;

}

static unsigned int align(unsigned int value, unsigned int alignment)
{

    return (alignment > 1) ? (value + alignment - 1) / alignment * alignment : value;

}

static unsigned int haslocal(unsigned int index)
{

    struct symbol *symbol = symbol_get(index);

    if (!symbol_isexternal(index))
    {

        if (symbol_istemporary(index) && !(symbol->flags & SYMBOL_FLAG_RELOC))
            return 0;

    }

    else
    {

        return 0;

    }

    return (symbol->flags & SYMBOL_FLAG_DEFINED) && symbol->section != SYMBOL_SECTION_COMMON;

}

static unsigned int hasglobal(unsigned int index)
{

    struct symbol *symbol = symbol_get(index);

    if (!symbol_istemporary(index))
    {

        if (symbol_isexternal(index))
            return 1;

    }

    else
    {

        return 0;

    }

    return (symbol->flags & SYMBOL_FLAG_USED) && !(symbol->flags & SYMBOL_FLAG_DEFINED);

}

static unsigned int relentsize(void)
{

    struct arch *arch = core_arch();

    if (arch->is64)
        return (arch->rela) ? 24 : 16;

    return (arch->rela) ? 12 : 8;

}

unsigned int elf_layout(void)
{

    struct arch *arch = core_arch();
    unsigned int wordsize = (arch->is64) ? 8 : 4;
    unsigned int offset = (arch->is64) ? 64 : 52;
    unsigned int nameoffset = 1;
    unsigned int strtaboffset = 1;
    unsigned int index = 1;
    unsigned int prefix = (arch->rela) ? 5 : 4;
    unsigned int nsymbols = symbol_count();
    unsigned int i;

    buffer_clear(&layout, sizeof (struct layout));

    for (i = 1; i < section_count(); i++)
    {

        struct section *section = section_get(i);

        section->index = index++;
        section->nameoffset = nameoffset;
        nameoffset += section->length + 1;

        if (section->type != SECTION_TYPE_NOBITS)
        {

            offset = align(offset, section->align);
            section->fileoffset = offset;
            offset += section->size;

        }

        else
        {

            section->fileoffset = offset;

        }

        if (section->nrelocs)
        {

            section->relindex = index++;
            section->relnameoffset = nameoffset;
            nameoffset += prefix + section->length + 1;
            offset = align(offset, wordsize);
            section->relfileoffset = offset;
            offset += section->nrelocs * relentsize();

        }

    }

    layout.symtabindex = index++;
    layout.strtabindex = index++;
    layout.shstrtabindex = index++;
    layout.nsections = index;
    layout.symtabname = nameoffset;
    nameoffset += 8;
    layout.strtabname = nameoffset;
    nameoffset += 8;
    layout.shstrtabname = nameoffset;
    nameoffset += 10;
    layout.shstrtabsize = nameoffset;
    layout.nsymbols = 1;

    if (filenamelength)
    {

        layout.nsymbols++;
        strtaboffset += filenamelength + 1;

    }

    for (i = 1; i < section_count(); i++)
    {

        struct section *section = section_get(i);

        if (section->used)
            section->symbolindex = layout.nsymbols++;

    }

    for (i = 1; i < nsymbols; i++)
    {

        if (haslocal(i))
        {

            symbol_get(i)->index = layout.nsymbols++;
            strtaboffset += symbol_get(i)->length + 1;

        }

    }

    layout.firstglobal = layout.nsymbols;

    for (i = 1; i < nsymbols; i++)
    {

        if (hasglobal(i))
        {

            symbol_get(i)->index = layout.nsymbols++;
            strtaboffset += symbol_get(i)->length + 1;

        }

    }

    layout.strtabsize = strtaboffset;
    offset = align(offset, wordsize);
    layout.symtaboffset = offset;
    offset += layout.nsymbols * ((arch->is64) ? 24 : 16);
    layout.strtaboffset = offset;
    offset += layout.strtabsize;
    layout.shstrtaboffset = offset;
    offset += layout.shstrtabsize;
    offset = align(offset, wordsize);
    layout.shoff = offset;
    offset += layout.nsections * ((arch->is64) ? 64 : 40);
    layout.filesize = offset;

    for (i = 0; i < layout.filesize; i += SECTION_CACHESIZE)
    {

        unsigned int count = (layout.filesize - i < SECTION_CACHESIZE) ? layout.filesize - i : SECTION_CACHESIZE;

        if (io_write(zeroes, count, i) != count)
        {

            core_error("Could not write output");

            return 0;

        }

    }

    return 1;

}

static unsigned int put(unsigned int offset, unsigned int value, unsigned int size)
{

    cache_putnum(&out, offset, num_make(value), size);

    return offset + size;

}

static unsigned int putword(unsigned int offset, struct num value)
{

    unsigned int size = (core_arch()->is64) ? 8 : 4;

    cache_putnum(&out, offset, value, size);

    return offset + size;

}

static unsigned int putstring(unsigned int offset, char *text, unsigned int length, unsigned int terminate)
{

    unsigned int i;

    for (i = 0; i < length; i++)
        cache_put(&out, offset + i, (unsigned char)text[i]);

    if (terminate)
        cache_put(&out, offset + length, 0);

    return offset + length + terminate;

}

static unsigned int putsymbol(unsigned int offset, unsigned int name, struct num value, unsigned int size, unsigned int info, unsigned int other, unsigned int shndx)
{

    if (core_arch()->is64)
    {

        offset = put(offset, name, 4);
        offset = put(offset, info, 1);
        offset = put(offset, other, 1);
        offset = put(offset, shndx, 2);
        offset = putword(offset, value);
        offset = putword(offset, num_make(size));

    }

    else
    {

        offset = put(offset, name, 4);
        offset = putword(offset, value);
        offset = put(offset, size, 4);
        offset = put(offset, info, 1);
        offset = put(offset, other, 1);
        offset = put(offset, shndx, 2);

    }

    return offset;

}

static unsigned int symbolshndx(struct symbol *symbol)
{

    if (symbol->flags & SYMBOL_FLAG_DEFINED)
    {

        if (symbol->section != SYMBOL_SECTION_ABSOLUTE)
        {

            if (symbol->section == SYMBOL_SECTION_COMMON)
                return SHN_COMMON;

        }

        else
        {

            return SHN_ABS;

        }

    }

    else
    {

        return 0;

    }

    return section_get(symbol->section)->index;

}

static unsigned int symbolinfo(unsigned int index)
{

    struct symbol *symbol = symbol_get(index);
    unsigned int bind = 0;

    if (symbol->flags & SYMBOL_FLAG_WEAK)
        bind = STB_WEAK;
    else if (symbol_isexternal(index) || !(symbol->flags & SYMBOL_FLAG_DEFINED))
        bind = STB_GLOBAL;

    return (bind << 4) | symbol->type;

}

static void writesymbols(void)
{

    unsigned int offset = layout.symtaboffset;
    unsigned int stroffset = layout.strtaboffset;
    unsigned int name = 1;
    unsigned int nsymbols = symbol_count();
    unsigned int pass;
    unsigned int i;

    offset = putsymbol(offset, 0, num_make(0), 0, 0, 0, 0);
    stroffset = put(stroffset, 0, 1);

    if (filenamelength)
    {

        offset = putsymbol(offset, name, num_make(0), 0, STT_FILE, 0, SHN_ABS);
        stroffset = putstring(stroffset, filename, filenamelength, 1);
        name += filenamelength + 1;

    }

    for (i = 1; i < section_count(); i++)
    {

        struct section *section = section_get(i);

        if (section->used)
            offset = putsymbol(offset, 0, num_make(0), 0, STT_SECTION, 0, section->index);

    }

    for (pass = 0; pass < 2; pass++)
    {

        for (i = 1; i < nsymbols; i++)
        {

            struct symbol *symbol = symbol_get(i);

            if ((pass == 0) ? haslocal(i) : hasglobal(i))
            {

                struct num value = (symbol->flags & SYMBOL_FLAG_DEFINED) ? symbol->value : num_make(0);

                offset = putsymbol(offset, name, value, symbol->size, symbolinfo(i), symbol->visibility, symbolshndx(symbol));
                stroffset = putstring(stroffset, symbol_name(i), symbol->length, 1);
                name += symbol->length + 1;

            }

        }

    }

}

static unsigned int putheader(unsigned int offset, unsigned int name, unsigned int type, unsigned int flags, unsigned int fileoffset, unsigned int size, unsigned int link, unsigned int info, unsigned int alignment, unsigned int entsize)
{

    offset = put(offset, name, 4);
    offset = put(offset, type, 4);
    offset = putword(offset, num_make(flags));
    offset = putword(offset, num_make(0));
    offset = putword(offset, num_make(fileoffset));
    offset = putword(offset, num_make(size));
    offset = put(offset, link, 4);
    offset = put(offset, info, 4);
    offset = putword(offset, num_make(alignment));
    offset = putword(offset, num_make(entsize));

    return offset;

}

static void writesections(void)
{

    struct arch *arch = core_arch();
    unsigned int wordsize = (arch->is64) ? 8 : 4;
    unsigned int offset = layout.shoff;
    unsigned int stroffset = layout.shstrtaboffset;
    unsigned int i;

    stroffset = put(stroffset, 0, 1);
    offset = putheader(offset, 0, 0, 0, 0, 0, 0, 0, 0, 0);

    for (i = 1; i < section_count(); i++)
    {

        struct section *section = section_get(i);

        offset = putheader(offset, section->nameoffset, section->type, section->flags, section->fileoffset, section->size, 0, 0, section->align, section->entsize);
        stroffset = putstring(stroffset, section->name, section->length, 1);

        if (section->nrelocs)
        {

            offset = putheader(offset, section->relnameoffset, (arch->rela) ? SHT_RELA : SHT_REL, SHF_INFOLINK, section->relfileoffset, section->nrelocs * relentsize(), layout.symtabindex, section->index, wordsize, relentsize());
            stroffset = putstring(stroffset, (arch->rela) ? ".rela" : ".rel", (arch->rela) ? 5 : 4, 0);
            stroffset = putstring(stroffset, section->name, section->length, 1);

        }

    }

    offset = putheader(offset, layout.symtabname, SHT_SYMTAB, 0, layout.symtaboffset, layout.nsymbols * ((arch->is64) ? 24 : 16), layout.strtabindex, layout.firstglobal, wordsize, (arch->is64) ? 24 : 16);
    offset = putheader(offset, layout.strtabname, SHT_STRTAB, 0, layout.strtaboffset, layout.strtabsize, 0, 0, 1, 0);
    putheader(offset, layout.shstrtabname, SHT_STRTAB, 0, layout.shstrtaboffset, layout.shstrtabsize, 0, 0, 1, 0);
    stroffset = putstring(stroffset, ".symtab", 7, 1);
    stroffset = putstring(stroffset, ".strtab", 7, 1);
    putstring(stroffset, ".shstrtab", 9, 1);

}

static void writeheader(void)
{

    struct arch *arch = core_arch();
    unsigned int offset = 0;

    offset = put(offset, 0x7F, 1);
    offset = put(offset, 'E', 1);
    offset = put(offset, 'L', 1);
    offset = put(offset, 'F', 1);
    offset = put(offset, (arch->is64) ? 2 : 1, 1);
    offset = put(offset, (arch->bigendian) ? 2 : 1, 1);
    put(offset, 1, 1);

    offset = 16;
    offset = put(offset, 1, 2);
    offset = put(offset, arch->machine, 2);
    offset = put(offset, 1, 4);
    offset = putword(offset, num_make(0));
    offset = putword(offset, num_make(0));
    offset = putword(offset, num_make(layout.shoff));
    offset = put(offset, arch->flags, 4);
    offset = put(offset, (arch->is64) ? 64 : 52, 2);
    offset = put(offset, 0, 2);
    offset = put(offset, 0, 2);
    offset = put(offset, (arch->is64) ? 64 : 40, 2);
    offset = put(offset, layout.nsections, 2);
    put(offset, layout.shstrtabindex, 2);

}

void elf_finish(void)
{

    unsigned int i;

    for (i = 1; i < section_count(); i++)
    {

        struct section *section = section_get(i);

        cache_flush(&section->data);
        cache_flush(&section->rel);

    }

    out.count = 0;

    writesymbols();
    writesections();
    writeheader();
    cache_flush(&out);

}

