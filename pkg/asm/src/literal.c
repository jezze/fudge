#include <fudge.h>
#include "num.h"
#include "line.h"
#include "symbol.h"
#include "expr.h"
#include "core.h"
#include "section.h"
#include "literal.h"

#define LITERALS                        1024
#define NAMESIZE                        7
#define SMALLEST                        4
#define LARGEST                         8

struct literal
{

    unsigned int section;
    unsigned int symbol;
    unsigned int size;
    struct expr expr;

};

static struct literal literals[LITERALS];
static unsigned int nliterals;

void literal_start(void)
{

    nliterals = 0;

}

static unsigned int issame(struct literal *literal, struct expr *expr, unsigned int size)
{

    return literal->section == section_current() && literal->size == size && literal->expr.add == expr->add && literal->expr.sub == expr->sub && num_equal(literal->expr.value, expr->value);

}

unsigned int literal_add(struct expr *expr, unsigned int size)
{

    struct literal *literal;
    unsigned int i;

    for (i = 0; i < nliterals; i++)
    {

        if (issame(&literals[i], expr, size))
            return literals[i].symbol;

    }

    if (nliterals == LITERALS)
    {

        core_error("Too many literals");

        return 0;

    }

    literal = &literals[nliterals++];
    literal->section = section_current();
    literal->symbol = symbol_numericdefine("literal", NAMESIZE, core_pass());
    literal->size = size;

    buffer_copy(&literal->expr, expr, sizeof (struct expr));

    if (!literal->symbol)
        core_error("Too many symbols");

    return literal->symbol;

}

static void emit(unsigned int size)
{

    unsigned int aligned = 0;
    unsigned int i;

    for (i = 0; i < nliterals; i++)
    {

        struct literal *literal = &literals[i];

        if (literal->section == section_current() && literal->size == size)
        {

            if (!aligned)
                section_align(size, 0, 1, 0);

            aligned = 1;

            core_define(literal->symbol, section_current(), num_make(section_offset()), 0);
            section_emitexpr(&literal->expr, size, CORE_RELOC_ABSOLUTE);

            literal->section = 0;

        }

    }

}

void literal_flush(void)
{

    unsigned int size;

    for (size = SMALLEST; size <= LARGEST; size *= 2)
        emit(size);

}

void literal_finish(void)
{

    unsigned int saved = section_current();
    unsigned int i;

    for (i = 0; i < nliterals; i++)
    {

        if (literals[i].section)
        {

            section_select(literals[i].section);
            literal_flush();

        }

    }

    section_select(saved);

}

