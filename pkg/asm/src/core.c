#include <fudge.h>
#include "num.h"
#include "line.h"
#include "symbol.h"
#include "expr.h"
#include "core.h"
#include "section.h"
#include "input.h"
#include "elf.h"
#include "directive.h"

#define PASSES                          32
#define ERRORS                          64
#define RELAX_MAX                       0x20000
#define RELAX_SIZE                      (RELAX_MAX / 8)

static struct arch *arch;
static struct line line;
static unsigned int pass;
static unsigned int final;
static unsigned int errors;
static unsigned int changed;
static unsigned char relax[RELAX_SIZE];
static unsigned int nrelax;

void core_error(char *message)
{

    if (errors < ERRORS)
        io_error(input_linenumber(), message, 0, 0);

    errors++;

}

void core_errortoken(char *message, struct line *line, struct token token)
{

    if (errors < ERRORS)
        io_error(input_linenumber(), message, line_text(line, token), token.length);

    errors++;

}

void core_errorlate(char *message)
{

    if (final)
        core_error(message);

}

static void errorsymbol(char *message, unsigned int index)
{

    if (errors < ERRORS)
        io_error(input_linenumber(), message, symbol_name(index), symbol_printable(index));

    errors++;

}

void core_errorlatesymbol(char *message, unsigned int index)
{

    if (final)
        errorsymbol(message, index);

}

unsigned int core_pass(void)
{

    return pass;

}

unsigned int core_isfinal(void)
{

    return final;

}

struct arch *core_arch(void)
{

    return arch;

}

unsigned int core_relaxnext(void)
{

    if (nrelax >= RELAX_MAX)
    {

        core_error("Too many relaxable instructions");

        return 0;

    }

    return nrelax++;

}

unsigned int core_relaxislong(unsigned int index)
{

    return (relax[index / 8] >> (index % 8)) & 1;

}

void core_relaxsetlong(unsigned int index)
{

    relax[index / 8] |= 1 << (index % 8);
    changed = 1;

}

void core_define(unsigned int index, unsigned int section, struct num value, unsigned int equate)
{

    struct symbol *symbol = symbol_get(index);

    if (equate || !(symbol->flags & SYMBOL_FLAG_DEFINED) || symbol->pass != pass)
    {

        if (!(symbol->flags & SYMBOL_FLAG_COMMON))
        {

            if (!(symbol->flags & SYMBOL_FLAG_EQUATE) && (!(symbol->flags & SYMBOL_FLAG_DEFINED) || symbol->section != section || !num_equal(symbol->value, value)))
                changed = 1;

            if (!equate && section == section_current())
            {

                if ((symbol->flags & SYMBOL_FLAG_DEFINED) && symbol->section == section)
                    section_setstretch((int)(value.low - symbol->value.low));

                symbol->alignseq = section_alignseq();

            }

            symbol->section = section;
            symbol->value = value;
            symbol->pass = pass;
            symbol->flags |= SYMBOL_FLAG_DEFINED;

            if (equate)
                symbol->flags |= SYMBOL_FLAG_EQUATE;

        }

        else
        {

            core_error("Symbol already defined as common");

        }

    }

    else
    {

        errorsymbol("Symbol already defined: ", index);

    }

}

static unsigned int alldigits(struct line *line, struct token token)
{

    unsigned int i;

    for (i = 0; i < token.length; i++)
    {

        if (!line_isdigit((unsigned char)line->data[token.start + i]))
            return 0;

    }

    return token.length > 0;

}

static void labels(struct line *line, unsigned int skipping)
{

    while (1)
    {

        unsigned int start;
        struct token token;

        line_skipspace(line);

        start = line->offset;
        token = (line_isdigit(line_peek(line))) ? line_word(line) : line_ident(line);

        if (!token.length || line_peek(line) != ':')
        {

            line->offset = start;

            return;

        }

        line->offset++;

        if (skipping)
            continue;

        arch->label();

        if (alldigits(line, token))
        {

            unsigned int index = symbol_numericdefine(line_text(line, token), token.length, pass);

            if (index)
                core_define(index, section_current(), num_make(section_offset()), 0);
            else
                core_error("Too many symbols");

        }

        else if (line_isidentstart(line_text(line, token)[0]))
        {

            unsigned int index = symbol_create(line_text(line, token), token.length);

            if (index)
                core_define(index, section_current(), num_make(section_offset()), 0);
            else
                core_error("Too many symbols");

        }

        else
        {

            core_errortoken("Invalid label: ", line, token);

        }

    }

}

static void statement(struct line *line)
{

    unsigned int skipping = directive_skipping();

    section_setdot();
    labels(line, skipping);

    if (!line_atend(line))
    {

        struct token name;

        name = line_ident(line);

        if (name.length)
        {

            if (!skipping)
            {

                if (line_text(line, name)[0] != '.' || name.length <= 1)
                {

                    line_skipspace(line);

                    if (line_peek(line) != '=' || line_peekat(line, 1) == '=')
                    {

                        unsigned int macro;

                        macro = input_findmacro(line_text(line, name), name.length);

                        if (macro >= INPUT_MACROS)
                        {

                            arch->instruction(line, name);

                        }

                        else
                        {

                            input_expand(macro, line);

                        }

                    }

                    else
                    {

                        line->offset++;

                        directive_equate(line, name);

                    }

                }

                else
                {

                    if (!arch->directive(line, name) && !directive_handle(line, name))
                        core_errortoken("Unknown directive: ", line, name);

                }

            }

            else
            {

                if (directive_isconditional(line, name))
                    directive_handle(line, name);

            }

        }

        else
        {

            if (!skipping)
                core_errortoken("Invalid statement: ", line, line_rest(line));

        }

    }

}

static void runpass(void)
{

    section_startpass();
    directive_startpass();
    input_start();
    arch->start();

    nrelax = 0;

    while (input_next(&line))
    {

        while (line_nextstatement(&line, arch->separator))
            statement(&line);

    }

    arch->finish();
    directive_endpass();
    section_endpass();

}

void core_nothing(void)
{

}

unsigned int core_run(struct arch *current)
{

    arch = current;
    errors = 0;
    final = 0;

    buffer_clear(relax, RELAX_SIZE);
    symbol_init();
    section_init();
    elf_init();
    directive_init();

    for (pass = 1; pass <= PASSES; pass++)
    {

        changed = 0;

        runpass();

        if (errors)
            return errors;

        if (section_changed())
            changed = 1;

        if (pass >= 3 && !changed)
            break;

    }

    if (pass <= PASSES)
    {

        if (elf_layout())
        {

            final = 1;
            pass++;

            runpass();

            if (!errors && section_changed())
                core_error("Internal error: final pass changed layout");

            if (!errors)
                elf_finish();

        }

        else
        {

            return errors + 1;

        }

    }

    else
    {

        core_error("Code size did not converge");

    }

    return errors;

}

