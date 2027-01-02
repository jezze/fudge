#include <fudge.h>
#include <hash.h>
#include "num.h"
#include "line.h"
#include "symbol.h"
#include "expr.h"
#include "core.h"
#include "section.h"
#include "input.h"
#include "elf.h"
#include "directive.h"

#define IF_ACTIVE                       1
#define IF_DONE                         2
#define IF_PARENT                       4
#define DIRECTIVEHASH                   256
#define DIRECTIVES                      72
#define ALIGN_BYTES                     0
#define ALIGN_POWER                     1
#define ALIGN_ARCH                      2
#define ALIGN_WORDS                     3

struct directive
{

    char *name;
    void (*handle)(struct line *line, unsigned int arg);
    unsigned int arg;
    unsigned int conditional;

};

static struct directive directives[DIRECTIVES];
static unsigned int hashtable[DIRECTIVEHASH];
static unsigned int ifstate[DIRECTIVE_IFS];
static unsigned int nifs;
static unsigned int sectionstack[DIRECTIVE_SECTIONSTACK];
static unsigned int nsectionstack;
static unsigned int previous;
static unsigned int identdone;

void directive_checkend(struct line *line)
{

    if (!line_atend(line))
        core_errortoken("Junk at end of line: ", line, line_rest(line));

}

static unsigned int startswith(struct section *section, char *prefix)
{

    unsigned int length = cstring_length(prefix);

    if (section->length < length || !buffer_match(section->name, prefix, length))
        return 0;

    return section->length == length || section->name[length] == '.';

}

static void defaults(unsigned int index)
{

    struct section *section = section_get(index);

    section->type = SECTION_TYPE_PROGBITS;
    section->flags = 0;
    section->entsize = 0;

    if (startswith(section, ".text") || startswith(section, ".init") || startswith(section, ".fini"))
    {

        section->flags = SECTION_FLAG_ALLOC | SECTION_FLAG_EXEC;

    }

    else if (startswith(section, ".data") || startswith(section, ".data1") || startswith(section, ".ctors") || startswith(section, ".dtors"))
    {

        section->flags = SECTION_FLAG_ALLOC | SECTION_FLAG_WRITE;

    }

    else if (startswith(section, ".bss"))
    {

        section->type = SECTION_TYPE_NOBITS;
        section->flags = SECTION_FLAG_ALLOC | SECTION_FLAG_WRITE;

    }

    else if (startswith(section, ".rodata") || startswith(section, ".rodata1"))
    {

        section->flags = SECTION_FLAG_ALLOC;

    }

    else if (startswith(section, ".tdata"))
    {

        section->flags = SECTION_FLAG_ALLOC | SECTION_FLAG_WRITE | SECTION_FLAG_TLS;

    }

    else if (startswith(section, ".tbss"))
    {

        section->type = SECTION_TYPE_NOBITS;
        section->flags = SECTION_FLAG_ALLOC | SECTION_FLAG_WRITE | SECTION_FLAG_TLS;

    }

    else if (startswith(section, ".init_array") || startswith(section, ".fini_array") || startswith(section, ".preinit_array"))
    {

        section->type = (section->name[1] == 'i') ? SECTION_TYPE_INITARRAY : ((section->name[1] == 'f') ? SECTION_TYPE_FINIARRAY : SECTION_TYPE_PREINITARRAY);
        section->flags = SECTION_FLAG_ALLOC | SECTION_FLAG_WRITE;
        section->entsize = (core_arch()->is64) ? 8 : 4;

    }

    else if (startswith(section, ".note"))
    {

        section->type = SECTION_TYPE_NOTE;

    }

    else if (startswith(section, ".comment"))
    {

        section->flags = SECTION_FLAG_MERGE | SECTION_FLAG_STRINGS;
        section->entsize = 1;

    }

}

static unsigned int getsection(char *name, unsigned int length)
{

    unsigned int index = section_find(name, length);

    if (!index)
    {

        index = section_create(name, length);

        if (index)
            defaults(index);

    }

    return index;

}

static void selectsection(unsigned int index)
{

    if (index)
    {

        previous = section_current();

        section_select(index);

    }

}

void directive_init(void)
{

    unsigned int i;

    buffer_clear(hashtable, sizeof (unsigned int) * DIRECTIVEHASH);

    for (i = 0; i < DIRECTIVES; i++)
    {

        char *name = directives[i].name;
        unsigned int bucket;

        for (bucket = djb_hash(cstring_length(name), name) % DIRECTIVEHASH; hashtable[bucket]; bucket = (bucket + 1) % DIRECTIVEHASH);

        hashtable[bucket] = i + 1;

    }

    getsection(".text", 5);
    getsection(".data", 5);
    getsection(".bss", 4);

}

void directive_startpass(void)
{

    nifs = 0;
    nsectionstack = 0;
    identdone = 0;
    previous = 0;

    section_select(section_find(".text", 5));

}

void directive_endpass(void)
{

    if (nifs)
        core_error("Missing .endif");

}

unsigned int directive_skipping(void)
{

    return nifs && !(ifstate[nifs - 1] & IF_ACTIVE);

}

static unsigned int escape(struct line *line)
{

    unsigned int c = line_peek(line);
    unsigned int value = 0;
    unsigned int i;

    line->offset++;

    switch (c)
    {

    case 'n':
        return '\n';

    case 't':
        return '\t';

    case 'r':
        return '\r';

    case 'b':
        return '\b';

    case 'f':
        return '\f';

    case 'v':
        return 0x0B;

    case 'a':
        return 0x07;

    case 'x':
    case 'X':
        while (1)
        {

            unsigned int n = line_peek(line);

            if (n >= '0' && n <= '9')
                value = value * 16 + n - '0';
            else if (n >= 'a' && n <= 'f')
                value = value * 16 + n - 'a' + 10;
            else if (n >= 'A' && n <= 'F')
                value = value * 16 + n - 'A' + 10;
            else
                break;

            line->offset++;

        }

        return value & 0xFF;

    }

    if (c >= '0' && c <= '7')
    {

        value = c - '0';

        for (i = 0; i < 2 && line_peek(line) >= '0' && line_peek(line) <= '7'; i++)
        {

            value = value * 8 + line_peek(line) - '0';
            line->offset++;

        }

        return value & 0xFF;

    }

    return c;

}

static void data(struct line *line, unsigned int size)
{

    section_setnormal(0);

    do
    {

        struct expr expr;

        section_setdot();

        expr = expr_parse(line);

        section_emitexpr(&expr, size, CORE_RELOC_ABSOLUTE);

    } while (line_accept(line, ','));

    directive_checkend(line);

}

static void strings(struct line *line, unsigned int terminate)
{

    section_setnormal(0);

    do
    {

        if (!line_accept(line, '"'))
        {

            core_error("Expected string");

            return;

        }

        while (line->offset < line->end && line_peek(line) != '"')
        {

            unsigned int c = line_peek(line);

            line->offset++;

            section_emitbyte((c == '\\') ? escape(line) : c);

        }

        if (!line_accept(line, '"'))
        {

            core_error("Unterminated string");

            return;

        }

        if (terminate)
            section_emitbyte(0);

    } while (line_accept(line, ','));

    directive_checkend(line);

}

static unsigned int base64value(unsigned int c)
{

    if (c < 'A' || c > 'Z')
    {

        if (c < 'a' || c > 'z')
        {

            if (c < '0' || c > '9')
            {

                if (c != '+')
                {

                    if (c == '/')
                        return 63;

                }

                else
                {

                    return 62;

                }

            }

            else
            {

                return c - '0' + 52;

            }

        }

        else
        {

            return c - 'a' + 26;

        }

    }

    else
    {

        return c - 'A';

    }

    return 64;

}

static void base64(struct line *line, unsigned int arg)
{

    section_setnormal(0);

    do
    {

        unsigned int bits = 0;
        unsigned int nbits = 0;
        unsigned int count = 0;
        unsigned int padding = 0;

        if (!line_accept(line, '"'))
        {

            core_error("Expected string");

            return;

        }

        while (line->offset < line->end && line_peek(line) != '"')
        {

            unsigned int c = line_peek(line);
            unsigned int value = base64value(c);

            line->offset++;
            count++;

            if (c == '=')
            {

                padding++;

                continue;

            }

            if (value == 64 || padding)
            {

                core_error("Invalid base64 string");

                return;

            }

            bits = ((bits << 6) | value) & 0x3FFF;
            nbits += 6;

            if (nbits >= 8)
            {

                nbits -= 8;

                section_emitbyte((bits >> nbits) & 0xFF);

            }

        }

        if (count % 4 || padding > 2)
        {

            core_error("Invalid base64 string");

            return;

        }

        if (!line_accept(line, '"'))
        {

            core_error("Unterminated string");

            return;

        }

    } while (line_accept(line, ','));

    directive_checkend(line);

}

static unsigned int constant(struct line *line)
{

    return expr_parseconstant(line).value.low;

}

static void skip(struct line *line, unsigned int arg)
{

    unsigned int count = constant(line);
    unsigned int fill = (line_accept(line, ',')) ? constant(line) : 0;

    section_setnormal(0);
    section_fill(count, fill);
    directive_checkend(line);

}

static void fill(struct line *line, unsigned int arg)
{

    unsigned int repeat = constant(line);
    unsigned int size = 1;
    struct num value = num_make(0);
    unsigned int i;

    if (line_accept(line, ','))
    {

        line_skipspace(line);

        if (line_peek(line) != ',')
            size = constant(line);

        if (line_accept(line, ','))
            value = expr_parseconstant(line).value;

    }

    if (size > 8)
        size = 8;

    section_setnormal(0);

    for (i = 0; i < repeat; i++)
        section_emitnum(value, size);

    directive_checkend(line);

}

static void align(struct line *line, unsigned int mode)
{

    unsigned int alignment = constant(line);
    unsigned int power = (mode == ALIGN_ARCH) ? core_arch()->alignpower : mode == ALIGN_POWER;
    unsigned int value = 0;
    unsigned int hasfill = 0;
    unsigned int max = 0;

    if (line_accept(line, ','))
    {

        line_skipspace(line);

        if (line_peek(line) != ',' && !line_atend(line))
        {

            value = constant(line);
            hasfill = 1;

        }

        if (line_accept(line, ','))
            max = constant(line);

    }

    if (power)
    {

        if (alignment > 31)
        {

            core_error("Alignment too large");

            return;

        }

        alignment = 1 << alignment;

    }

    if (!(alignment & (alignment - 1)))
    {

        section_align(alignment, value, (hasfill) ? ((mode == ALIGN_WORDS) ? 2 : 1) : 0, max);
        directive_checkend(line);

    }

    else
    {

        core_error("Alignment is not a power of 2");

    }

}

static void handledata(struct line *line, unsigned int size)
{

    data(line, (size) ? size : core_arch()->wordsize);

}

static void handlestring(struct line *line, unsigned int terminate)
{

    strings(line, terminate);

}

static unsigned int symbolarg(struct line *line)
{

    struct token token = line_ident(line);
    unsigned int index;

    if (token.length)
    {

        index = symbol_create(line_text(line, token), token.length);

        if (!index)
            core_error("Too many symbols");

    }

    else
    {

        core_error("Expected symbol name");

        return 0;

    }

    return index;

}

static void binding(struct line *line, unsigned int flag)
{

    do
    {

        unsigned int index = symbolarg(line);

        if (!index)
            return;

        if (flag >= 0x100)
            symbol_get(index)->visibility = flag >> 8;
        else
            symbol_get(index)->flags |= flag;

    } while (line_accept(line, ','));

    directive_checkend(line);

}

static void type(struct line *line, unsigned int arg)
{

    unsigned int index = symbolarg(line);

    if (index)
    {

        struct token token;

        line_accept(line, ',');
        line_skipspace(line);

        if (line_peek(line) == '@' || line_peek(line) == '%' || line_peek(line) == '"')
            line->offset++;

        token = line_word(line);

        line_accept(line, '"');

        if (line_match(line, token, "function") || line_match(line, token, "STT_FUNC"))
            symbol_get(index)->type = SYMBOL_TYPE_FUNCTION;
        else if (line_match(line, token, "object") || line_match(line, token, "STT_OBJECT"))
            symbol_get(index)->type = SYMBOL_TYPE_OBJECT;
        else if (line_match(line, token, "notype") || line_match(line, token, "STT_NOTYPE"))
            symbol_get(index)->type = SYMBOL_TYPE_NONE;
        else
            core_errortoken("Unsupported symbol type: ", line, token);

        directive_checkend(line);

    }

}

static void size(struct line *line, unsigned int arg)
{

    unsigned int index = symbolarg(line);

    if (index)
    {

        if (line_accept(line, ','))
        {

            symbol_get(index)->size = constant(line);

            directive_checkend(line);

        }

        else
        {

            core_error("Expected ','");

        }

    }

}

static void allocate(unsigned int index, unsigned int count, unsigned int alignment)
{

    unsigned int bss = getsection(".bss", 4);
    struct symbol *symbol = symbol_get(index);

    if (bss)
        core_define(index, bss, num_make(section_allocate(bss, count, alignment)), 0);

    symbol->type = SYMBOL_TYPE_OBJECT;
    symbol->size = count;

}

static unsigned int defaultalign(unsigned int count)
{

    unsigned int alignment = 1;

    while (alignment < count && alignment < 16)
        alignment <<= 1;

    return alignment;

}

static void common(struct line *line, unsigned int local)
{

    unsigned int index = symbolarg(line);

    if (index)
    {

        if (line_accept(line, ','))
        {

            unsigned int count;
            unsigned int alignment;

            count = constant(line);
            alignment = (line_accept(line, ',')) ? constant(line) : defaultalign(count);

            if (!(alignment & (alignment - 1)))
            {

                struct symbol *symbol;

                directive_checkend(line);

                symbol = symbol_get(index);

                if (!local && !(symbol->flags & SYMBOL_FLAG_LOCAL))
                {

                    if (!(symbol->flags & SYMBOL_FLAG_DEFINED) || (symbol->flags & SYMBOL_FLAG_COMMON))
                    {

                        symbol->flags |= SYMBOL_FLAG_DEFINED | SYMBOL_FLAG_COMMON | SYMBOL_FLAG_GLOBAL;
                        symbol->section = SYMBOL_SECTION_COMMON;
                        symbol->value = num_make(alignment);
                        symbol->size = count;
                        symbol->type = SYMBOL_TYPE_OBJECT;

                    }

                    else
                    {

                        core_error("Common symbol already defined");

                    }

                }

                else
                {

                    allocate(index, count, alignment);

                }

            }

            else
            {

                core_error("Alignment is not a power of 2");

            }

        }

        else
        {

            core_error("Expected ','");

        }

    }

}

static void defineequate(unsigned int index, struct line *line)
{

    struct expr expr = expr_parse(line);

    expr_reduce(&expr);

    if (expr_isconstant(&expr))
    {

        core_define(index, SYMBOL_SECTION_ABSOLUTE, expr.value, 1);

    }

    else if (!expr.sub && (symbol_get(expr.add)->flags & SYMBOL_FLAG_DEFINED))
    {

        struct symbol *target = symbol_get(expr.add);

        core_define(index, target->section, num_add(target->value, expr.value), 1);

    }

    else
    {

        core_errorlate("Equate is not constant or relative to a defined symbol");

    }

}

void directive_equate(struct line *line, struct token name)
{

    unsigned int index = symbol_create(line_text(line, name), name.length);

    if (index)
    {

        defineequate(index, line);
        directive_checkend(line);

    }

    else
    {

        core_error("Too many symbols");

    }

}

static void set(struct line *line, unsigned int arg)
{

    unsigned int index = symbolarg(line);

    if (index)
    {

        if (line_accept(line, ','))
        {

            if (!arg || !(symbol_get(index)->flags & SYMBOL_FLAG_DEFINED) || symbol_get(index)->pass != core_pass())
            {

                defineequate(index, line);
                directive_checkend(line);

            }

            else
            {

                core_error("Symbol already defined");

            }

        }

        else
        {

            core_error("Expected ','");

        }

    }

}

static void sectionname(struct line *line, unsigned int arg)
{

    struct token name;
    struct section *section;

    line_skipspace(line);

    if (line_peek(line) == '"')
    {

        line->offset++;
        name.start = line->offset;

        while (line->offset < line->end && line_peek(line) != '"')
            line->offset++;

        name.length = line->offset - name.start;

        line_accept(line, '"');

    }

    else
    {

        name.start = line->offset;

        while (line->offset < line->end && line_peek(line) != ',' && line_peek(line) != ' ' && line_peek(line) != '\t')
            line->offset++;

        name.length = line->offset - name.start;

    }

    if (name.length)
    {

        unsigned int index;

        index = getsection(line_text(line, name), name.length);

        if (index)
        {

            section = section_get(index);

            if (line_accept(line, ','))
            {

                unsigned int flags = 0;

                if (line_accept(line, '"'))
                {

                    while (line->offset < line->end && line_peek(line) != '"')
                    {

                        switch (line_peek(line))
                        {

                        case 'a':
                            flags |= SECTION_FLAG_ALLOC;

                            break;

                        case 'w':
                            flags |= SECTION_FLAG_WRITE;

                            break;

                        case 'x':
                            flags |= SECTION_FLAG_EXEC;

                            break;

                        case 'M':
                            flags |= SECTION_FLAG_MERGE;

                            break;

                        case 'S':
                            flags |= SECTION_FLAG_STRINGS;

                            break;

                        case 'T':
                            flags |= SECTION_FLAG_TLS;

                            break;

                        }

                        line->offset++;

                    }

                    line_accept(line, '"');

                }

                section->flags = flags;

                if (line_accept(line, ','))
                {

                    struct token typename;

                    line_skipspace(line);

                    if (line_peek(line) == '@' || line_peek(line) == '%')
                        line->offset++;

                    typename = line_word(line);

                    if (line_match(line, typename, "progbits"))
                        section->type = SECTION_TYPE_PROGBITS;
                    else if (line_match(line, typename, "nobits"))
                        section->type = SECTION_TYPE_NOBITS;
                    else if (line_match(line, typename, "note"))
                        section->type = SECTION_TYPE_NOTE;
                    else if (line_match(line, typename, "init_array"))
                        section->type = SECTION_TYPE_INITARRAY;
                    else if (line_match(line, typename, "fini_array"))
                        section->type = SECTION_TYPE_FINIARRAY;
                    else if (line_match(line, typename, "preinit_array"))
                        section->type = SECTION_TYPE_PREINITARRAY;
                    else
                        core_errortoken("Unsupported section type: ", line, typename);

                    if (line_accept(line, ','))
                        section->entsize = constant(line);

                    if (line_accept(line, ','))
                        line_rest(line);

                    line->offset = line->end;

                }

            }

            if (arg)
            {

                if (nsectionstack >= DIRECTIVE_SECTIONSTACK)
                {

                    core_error("Section stack overflow");

                    return;

                }

                sectionstack[nsectionstack++] = section_current();

            }

            selectsection(index);
            directive_checkend(line);

        }

    }

    else
    {

        core_error("Expected section name");

    }

}

static void namedsection(struct line *line, unsigned int arg)
{

    if (!line_atend(line))
        constant(line);

    switch (arg)
    {

    case 0:
        selectsection(getsection(".text", 5));

        break;

    case 1:
        selectsection(getsection(".data", 5));

        break;

    case 2:
        selectsection(getsection(".bss", 4));

        break;

    }

    directive_checkend(line);

}

static void previoussection(struct line *line, unsigned int arg)
{

    if (arg)
    {

        if (!nsectionstack)
        {

            core_error("Section stack is empty");

            return;

        }

        section_select(sectionstack[--nsectionstack]);

    }

    else
    {

        selectsection(previous);

    }

    directive_checkend(line);

}

static void file(struct line *line, unsigned int arg)
{

    line_skipspace(line);

    if (!line_isdigit(line_peek(line)))
    {

        if (line_accept(line, '"'))
        {

            unsigned int start = line->offset;

            while (line->offset < line->end && line_peek(line) != '"')
                line->offset++;

            elf_setfile(&line->data[start], line->offset - start);
            line_accept(line, '"');

        }

        directive_checkend(line);

    }

    else
    {

        line->offset = line->end;

    }

}

static void ident(struct line *line, unsigned int arg)
{

    unsigned int saved = section_current();

    section_select(getsection(".comment", 8));

    if (!identdone)
        section_emitbyte(0);

    identdone = 1;

    strings(line, 1);
    section_select(saved);

}

static void ignore(struct line *line, unsigned int arg)
{

    line->offset = line->end;

}

static void macro(struct line *line, unsigned int arg)
{

    input_definemacro(line);

}

static void exitmacro(struct line *line, unsigned int arg)
{

    input_exitmacro();

}

static void repeat(struct line *line, unsigned int arg)
{

    unsigned int count = constant(line);

    directive_checkend(line);
    input_repeat(count);

}

static void stray(struct line *line, unsigned int arg)
{

    core_error("Unexpected end of block");

}

static void end(struct line *line, unsigned int arg)
{

    input_stop();

}

static void error(struct line *line, unsigned int arg)
{

    core_errortoken("Error: ", line, line_rest(line));

    line->offset = line->end;

}

static void syntax(struct line *line, unsigned int arg)
{

    if (arg)
        core_error("Intel syntax is not supported");

    line->offset = line->end;

}

static void pushif(unsigned int state)
{

    if (nifs < DIRECTIVE_IFS)
    {

        ifstate[nifs++] = state;

    }

    else
    {

        core_error("Conditionals nested too deep");

    }

}

static unsigned int truth(struct line *line, unsigned int arg)
{

    switch (arg)
    {

    case 0:
        return !num_iszero(expr_parseconstant(line).value);

    case 1:
        return num_iszero(expr_parseconstant(line).value);

    case 2:
    case 3:
        {

            struct token token = line_ident(line);
            unsigned int index = symbol_find(line_text(line, token), token.length);
            unsigned int defined = index && (symbol_get(index)->flags & SYMBOL_FLAG_DEFINED) && (symbol_get(index)->pass == core_pass() || (symbol_get(index)->flags & SYMBOL_FLAG_COMMON));

            return (arg == 2) ? defined : !defined;

        }

    }

    return 0;

}

static void conditional(struct line *line, unsigned int arg)
{

    if (!directive_skipping())
    {

        pushif((truth(line, arg)) ? IF_ACTIVE | IF_DONE : 0);
        directive_checkend(line);

    }

    else
    {

        pushif(IF_PARENT);

        line->offset = line->end;

    }

}

static void elseif(struct line *line, unsigned int arg)
{

    if (nifs)
    {

        if (!(ifstate[nifs - 1] & IF_PARENT))
        {

            if (!(ifstate[nifs - 1] & IF_DONE))
            {

                if (!arg || truth(line, 0))
                    ifstate[nifs - 1] |= IF_ACTIVE | IF_DONE;

                directive_checkend(line);

            }

            else
            {

                ifstate[nifs - 1] &= ~IF_ACTIVE;
                line->offset = line->end;

            }

        }

        else
        {

            line->offset = line->end;

        }

    }

    else
    {

        core_error("Unexpected .else");

    }

}

static void endif(struct line *line, unsigned int arg)
{

    if (nifs)
    {

        nifs--;

        directive_checkend(line);

    }

    else
    {

        core_error("Unexpected .endif");

    }

}

static struct directive directives[DIRECTIVES] = {
    {".byte", handledata, 1, 0},
    {".short", handledata, 2, 0},
    {".value", handledata, 2, 0},
    {".word", handledata, 0, 0},
    {".hword", handledata, 2, 0},
    {".half", handledata, 2, 0},
    {".2byte", handledata, 2, 0},
    {".long", handledata, 4, 0},
    {".int", handledata, 4, 0},
    {".4byte", handledata, 4, 0},
    {".quad", handledata, 8, 0},
    {".8byte", handledata, 8, 0},
    {".dword", handledata, 8, 0},
    {".xword", handledata, 8, 0},
    {".ascii", handlestring, 0, 0},
    {".asciz", handlestring, 1, 0},
    {".string", handlestring, 1, 0},
    {".base64", base64, 0, 0},
    {".zero", skip, 0, 0},
    {".skip", skip, 0, 0},
    {".space", skip, 0, 0},
    {".fill", fill, 0, 0},
    {".p2align", align, ALIGN_POWER, 0},
    {".balign", align, ALIGN_BYTES, 0},
    {".balignw", align, ALIGN_WORDS, 0},
    {".align", align, ALIGN_ARCH, 0},
    {".globl", binding, SYMBOL_FLAG_GLOBAL, 0},
    {".global", binding, SYMBOL_FLAG_GLOBAL, 0},
    {".weak", binding, SYMBOL_FLAG_WEAK, 0},
    {".local", binding, SYMBOL_FLAG_LOCAL, 0},
    {".hidden", binding, SYMBOL_VISIBILITY_HIDDEN << 8, 0},
    {".protected", binding, SYMBOL_VISIBILITY_PROTECTED << 8, 0},
    {".internal", binding, SYMBOL_VISIBILITY_INTERNAL << 8, 0},
    {".type", type, 0, 0},
    {".size", size, 0, 0},
    {".comm", common, 0, 0},
    {".lcomm", common, 1, 0},
    {".set", set, 0, 0},
    {".equ", set, 0, 0},
    {".equiv", set, 1, 0},
    {".section", sectionname, 0, 0},
    {".pushsection", sectionname, 1, 0},
    {".popsection", previoussection, 1, 0},
    {".previous", previoussection, 0, 0},
    {".text", namedsection, 0, 0},
    {".data", namedsection, 1, 0},
    {".bss", namedsection, 2, 0},
    {".file", file, 0, 0},
    {".ident", ident, 0, 0},
    {".loc", ignore, 0, 0},
    {".loc_mark_labels", ignore, 0, 0},
    {".addrsig", ignore, 0, 0},
    {".addrsig_sym", ignore, 0, 0},
    {".nolist", ignore, 0, 0},
    {".list", ignore, 0, 0},
    {".att_syntax", syntax, 0, 0},
    {".intel_syntax", syntax, 1, 0},
    {".macro", macro, 0, 0},
    {".endm", stray, 0, 0},
    {".exitm", exitmacro, 0, 0},
    {".rept", repeat, 0, 0},
    {".endr", stray, 0, 0},
    {".end", end, 0, 0},
    {".err", error, 0, 0},
    {".error", error, 0, 0},
    {".if", conditional, 0, 1},
    {".ifeq", conditional, 1, 1},
    {".ifdef", conditional, 2, 1},
    {".ifndef", conditional, 3, 1},
    {".else", elseif, 0, 1},
    {".elseif", elseif, 1, 1},
    {".endif", endif, 0, 1}
};

static struct directive *find(struct line *line, struct token name)
{

    unsigned int bucket;

    for (bucket = djb_hash(name.length, line_text(line, name)) % DIRECTIVEHASH; hashtable[bucket]; bucket = (bucket + 1) % DIRECTIVEHASH)
    {

        struct directive *directive = &directives[hashtable[bucket] - 1];

        if (line_match(line, name, directive->name))
            return directive;

    }

    return 0;

}

unsigned int directive_isconditional(struct line *line, struct token name)
{

    struct directive *directive = find(line, name);

    return directive && directive->conditional;

}

unsigned int directive_handle(struct line *line, struct token name)
{

    if (name.length <= 5 || !buffer_match(line_text(line, name), ".cfi_", 5))
    {

        struct directive *directive;

        directive = find(line, name);

        if (directive)
        {

            directive->handle(line, directive->arg);

        }

        else
        {

            return 0;

        }

    }

    else
    {

        line->offset = line->end;

    }

    return 1;

}

