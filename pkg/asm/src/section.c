#include <fudge.h>
#include "num.h"
#include "line.h"
#include "symbol.h"
#include "expr.h"
#include "core.h"
#include "section.h"

static struct section sections[SECTION_MAX];
static unsigned int nsections;
static unsigned int current;
static unsigned char alignsection[SECTION_ALIGNS];
static unsigned char alignpower[SECTION_ALIGNS];
static unsigned int naligns;

void section_init(void)
{

    buffer_clear(sections, sizeof (struct section) * SECTION_MAX);

    nsections = 1;
    current = 0;

}

void section_startpass(void)
{

    unsigned int i;

    naligns = 0;

    for (i = 1; i < nsections; i++)
    {

        struct section *section = &sections[i];

        section->size = 0;
        section->subsize = 0;
        section->stretch = 0;
        section->nrelocs = 0;
        section->normal = 0;
        section->used = 0;
        section->data.count = 0;
        section->rel.count = 0;

    }

}

void section_endpass(void)
{

    unsigned int i;

    for (i = 1; i < nsections; i++)
    {

        struct section *section = &sections[i];

        section->base = section->size;
        section->size += section->subsize;

    }

}

unsigned int section_allocate(unsigned int index, unsigned int count, unsigned int alignment)
{

    struct section *section = &sections[index];
    unsigned int address = section->base + section->subsize;
    unsigned int value;

    if (alignment > section->align)
        section->align = alignment;

    if (alignment > 1)
        address = (address + alignment - 1) / alignment * alignment;

    value = address;
    section->subsize = address + count - section->base;

    return value;

}

unsigned int section_changed(void)
{

    unsigned int changed = 0;
    unsigned int i;

    for (i = 1; i < nsections; i++)
    {

        struct section *section = &sections[i];

        if (section->size != section->lastsize || section->nrelocs != section->lastnrelocs)
            changed = 1;

        section->lastsize = section->size;
        section->lastnrelocs = section->nrelocs;

    }

    return changed;

}

unsigned int section_find(char *name, unsigned int length)
{

    unsigned int i;

    for (i = 1; i < nsections; i++)
    {

        struct section *section = &sections[i];

        if (section->length == length && buffer_match(section->name, name, length))
            return i;

    }

    return 0;

}

unsigned int section_create(char *name, unsigned int length)
{

    unsigned int index = section_find(name, length);

    if (!index)
    {

        if (nsections < SECTION_MAX)
        {

            if (length < SECTION_NAMESIZE)
            {

                struct section *section;

                index = nsections++;
                section = &sections[index];

                buffer_copy(section->name, name, length);

                section->name[length] = '\0';
                section->length = length;
                section->type = SECTION_TYPE_PROGBITS;
                section->align = 1;

            }

            else
            {

                core_error("Section name too long");

                return 0;

            }

        }

        else
        {

            core_error("Too many sections");

            return 0;

        }

    }

    return index;

}

struct section *section_get(unsigned int index)
{

    return &sections[index];

}

unsigned int section_count(void)
{

    return nsections;

}

void section_select(unsigned int index)
{

    current = index;

}

unsigned int section_current(void)
{

    return current;

}

unsigned int section_offset(void)
{

    return sections[current].size;

}

void section_setdot(void)
{

    struct symbol *dot = symbol_get(SYMBOL_DOT);

    dot->section = current;
    dot->value = num_make(sections[current].size);

}

void section_setnormal(unsigned int normal)
{

    sections[current].normal = normal;

}

void cache_flush(struct cache *cache)
{

    if (cache->count)
    {

        if (io_write(cache->data, cache->count, cache->offset) != cache->count)
            core_error("Could not write output");

        cache->count = 0;

    }

}

void cache_put(struct cache *cache, unsigned int offset, unsigned int value)
{

    if (cache->count && (offset != cache->offset + cache->count || cache->count == SECTION_CACHESIZE))
        cache_flush(cache);

    if (!cache->count)
        cache->offset = offset;

    cache->data[cache->count++] = value;

}

void cache_putnum(struct cache *cache, unsigned int offset, struct num value, unsigned int size)
{

    unsigned int bigendian = core_arch()->bigendian;
    unsigned int i;

    for (i = 0; i < size; i++)
        cache_put(cache, offset + i, num_byte(value, (bigendian) ? size - 1 - i : i));

}

void section_emitbyte(unsigned int value)
{

    struct section *section = &sections[current];

    if (current)
    {

        if (core_isfinal())
        {

            if (section->type == SECTION_TYPE_NOBITS)
            {

                if (value & 0xFF)
                    core_errorlate("Non-zero value in nobits section");

            }

            else
            {

                cache_put(&section->data, section->fileoffset + section->size, value);

            }

        }

        section->size++;

    }

    else
    {

        core_error("No section selected");

    }

}

void section_emitnum(struct num value, unsigned int size)
{

    unsigned int bigendian = core_arch()->bigendian;
    unsigned int i;

    for (i = 0; i < size; i++)
        section_emitbyte(num_byte(value, (bigendian) ? size - 1 - i : i));

}

static void addreloc(unsigned int place, unsigned int symbolindex, unsigned int type, struct num addend)
{

    struct section *section = &sections[current];
    struct arch *arch = core_arch();

    if (core_isfinal())
    {

        struct num info;

        if (arch->is64)
        {

            unsigned int offset = section->relfileoffset + section->nrelocs * ((arch->rela) ? 24 : 16);

            info.low = type;
            info.high = symbolindex;

            cache_putnum(&section->rel, offset, num_make(place), 8);
            cache_putnum(&section->rel, offset + 8, info, 8);

            if (arch->rela)
                cache_putnum(&section->rel, offset + 16, addend, 8);

        }

        else
        {

            unsigned int offset = section->relfileoffset + section->nrelocs * ((arch->rela) ? 12 : 8);

            cache_putnum(&section->rel, offset, num_make(place), 4);
            cache_putnum(&section->rel, offset + 4, num_make((symbolindex << 8) | (type & 0xFF)), 4);

            if (arch->rela)
                cache_putnum(&section->rel, offset + 8, addend, 4);

        }

    }

    section->nrelocs++;

}

static unsigned int isexternal(unsigned int index)
{

    struct symbol *symbol = symbol_get(index);

    if (!(symbol->flags & SYMBOL_FLAG_DEFINED) && symbol_istemporary(index))
        core_errorlatesymbol("Undefined local symbol: ", index);

    return symbol_isexternal(index) || !(symbol->flags & SYMBOL_FLAG_DEFINED) || symbol->section == SYMBOL_SECTION_COMMON;

}

static void relocate(unsigned int place, struct expr *expr, unsigned int type, unsigned int external, unsigned int whole)
{

    struct symbol *symbol = symbol_get(expr->add);
    unsigned int symbolindex = symbol->index;

    if (!external)
    {

        struct section *target = &sections[symbol->section];

        if (!whole)
        {

            target->used = 1;
            symbolindex = target->symbolindex;
            expr->value = num_add(expr->value, symbol->value);

        }

        else
        {

            symbol->flags |= SYMBOL_FLAG_RELOC;

        }

    }

    if (!type)
        core_errorlate("Unsupported relocation");

    addreloc(place, symbolindex, type, expr->value);

}

static unsigned int ismerged(unsigned int index)
{

    struct symbol *symbol = symbol_get(index);

    return symbol->section < SECTION_MAX && (sections[symbol->section].flags & SECTION_FLAG_MERGE);

}

static void relocatedifference(unsigned int place, struct expr *expr, unsigned int size)
{

    struct arch *arch = core_arch();
    struct expr sub;
    unsigned int external;

    buffer_copy(&sub, expr, sizeof (struct expr));

    sub.add = expr->sub;
    sub.value = num_make(0);
    external = isexternal(expr->add);

    relocate(place, expr, arch->reloctype(CORE_RELOC_ADD, size, expr->modifier, external), external, 0);

    external = isexternal(sub.add);

    relocate(place, &sub, arch->reloctype(CORE_RELOC_SUB, size, sub.modifier, external), external, 1);

}

void section_emitreloc(struct expr *expr, unsigned int type, unsigned int whole)
{

    unsigned int place = sections[current].size;

    expr_reduce(expr);

    if (expr->sub)
        core_errorlate("Invalid symbol difference");

    if (expr->add)
        relocate(place, expr, type, isexternal(expr->add), whole || (ismerged(expr->add) && !num_iszero(expr->value)));
    else
        addreloc(place, 0, type, expr->value);

}

unsigned int section_islocal(struct expr *target)
{

    struct symbol *symbol;

    if (target->add && !target->sub && target->modifier == EXPR_MODIFIER_NONE)
    {

        symbol = symbol_get(target->add);

        if (symbol->flags & SYMBOL_FLAG_WEAK)
            return 0;

    }

    else
    {

        return 0;

    }

    return (symbol->flags & SYMBOL_FLAG_DEFINED) && symbol->section == current;

}

static unsigned int alignsbetween(unsigned int from, unsigned int to)
{

    if (to <= SECTION_ALIGNS)
    {

        unsigned int i;

        for (i = from; i < to; i++)
        {

            if (alignsection[i] == current)
                return 1;

        }

    }

    else
    {

        return 1;

    }

    return 0;

}

unsigned int section_isnear(struct expr *target, unsigned int address, int lowest, int highest)
{

    struct symbol *symbol = symbol_get(target->add);
    struct num value = num_add(symbol->value, target->value);
    int stretch = sections[current].stretch;
    struct num aim;

    if (symbol->pass != core_pass() && stretch)
    {

        if (stretch < 0 || !alignsbetween(naligns, symbol->alignseq))
            value = num_add(value, num_makesigned(stretch));
        else if (num_lessu(value, num_make(address)))
            return 1;

    }

    aim = num_sub(value, num_make(address));

    return !num_less(aim, num_makesigned(lowest)) && !num_less(num_makesigned(highest), aim);

}

void section_emitexpr(struct expr *source, unsigned int size, unsigned int kind)
{

    struct section *section = &sections[current];
    struct arch *arch = core_arch();
    unsigned int place = section->size;
    unsigned int pcrel = (kind == CORE_RELOC_PCREL || kind == CORE_RELOC_BRANCH || kind == CORE_RELOC_CALL);
    struct num offset = (pcrel && !arch->rela) ? num_add(source->value, num_make(size)) : source->value;
    struct symbol *symbol;
    struct expr expr;

    buffer_copy(&expr, source, sizeof (struct expr));
    expr_reduce(&expr);

    if (expr.sub)
    {

        struct symbol *sub = symbol_get(expr.sub);

        if (!pcrel && expr.add && arch->reloctype(CORE_RELOC_ADD, size, expr.modifier, 0))
        {

            relocatedifference(place, &expr, size);
            section_emitnum(num_make(0), size);

            return;

        }

        if (!pcrel && expr.add && (sub->flags & SYMBOL_FLAG_DEFINED) && sub->section == current)
        {

            expr.value = num_add(expr.value, num_sub(num_make(place), sub->value));
            expr.sub = 0;
            kind = CORE_RELOC_PCREL;
            pcrel = 1;

        }

        else
        {

            core_errorlate("Invalid symbol difference");
            section_emitnum(expr.value, size);

            return;

        }

    }

    if (expr.add)
    {

        unsigned int external = isexternal(expr.add);

        symbol = symbol_get(expr.add);

        if (!pcrel || external || symbol->section != current || expr.modifier != EXPR_MODIFIER_NONE)
        {

            if (!pcrel || kind != CORE_RELOC_BRANCH || !(symbol->flags & SYMBOL_FLAG_DEFINED) || symbol->section != current || (symbol->flags & SYMBOL_FLAG_WEAK) || expr.modifier != EXPR_MODIFIER_NONE)
            {

                relocate(place, &expr, arch->reloctype(kind, size, expr.modifier, external), external, ismerged(expr.add) && !num_iszero(offset));
                section_emitnum((arch->rela) ? num_make(0) : expr.value, size);

            }

            else
            {

                section_emitnum(num_sub(num_add(symbol->value, expr.value), num_make(place)), size);

            }

        }

        else
        {

            section_emitnum(num_sub(num_add(symbol->value, expr.value), num_make(place)), size);

        }

    }

    else
    {

        if (pcrel)
            core_errorlate("Relative reference to an absolute address");

        section_emitnum(expr.value, size);

    }

}

void section_fill(unsigned int count, unsigned int value)
{

    struct section *section = &sections[current];

    if (current)
    {

        if (core_isfinal() && (section->type != SECTION_TYPE_NOBITS || (value & 0xFF)))
        {

            while (count--)
                section_emitbyte(value);

        }

        else
        {

            section->size += count;

        }

    }

    else
    {

        core_error("No section selected");

    }

}

void section_recordalign(unsigned int alignment)
{

    if (current && alignment > sections[current].align)
        sections[current].align = alignment;

}

static unsigned int padding(unsigned int offset, unsigned int alignment, unsigned int max)
{

    unsigned int pad = (alignment - (offset % alignment)) % alignment;

    return (max && pad > max) ? 0 : pad;

}

static unsigned int powerof(unsigned int alignment)
{

    unsigned int power = 0;

    while ((1u << power) < alignment && power < 31)
        power++;

    return power;

}

unsigned int section_alignseq(void)
{

    return naligns;

}

int section_stretch(void)
{

    return sections[current].stretch;

}

void section_setstretch(int stretch)
{

    sections[current].stretch = stretch;

}

static void fillwith(unsigned int count, unsigned int value, unsigned int size)
{

    if (size == 2)
    {

        section_fill(count % 2, 0);

        for (count = count / 2; count; count--)
            section_emitnum(num_make(value), 2);

    }

    else
    {

        section_fill(count, value);

    }

}

void section_align(unsigned int alignment, unsigned int fill, unsigned int fillsize, unsigned int max)
{

    struct section *section = &sections[current];

    if (current)
    {

        if (naligns < SECTION_ALIGNS)
        {

            alignsection[naligns] = current;
            alignpower[naligns] = powerof(alignment);

        }

        naligns++;

        if (alignment >= 2)
        {

            unsigned int pad;

            section_recordalign(alignment);

            pad = padding(section->size, alignment, max);
            section->stretch += (int)pad - (int)padding(section->size - section->stretch, alignment, max);

            if (pad)
            {

                if (fillsize || !(section->flags & SECTION_FLAG_EXEC))
                    fillwith(pad, fill, fillsize);
                else
                    core_arch()->padding(pad, section->normal);

            }

        }

    }

}

