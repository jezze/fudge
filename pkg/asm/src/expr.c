#include <fudge.h>
#include "num.h"
#include "line.h"
#include "symbol.h"
#include "core.h"
#include "expr.h"

#define TERMS                           2

static struct expr parse(struct line *line, unsigned int level);

struct expr expr_make(struct num value)
{

    struct expr expr;

    expr.value = value;
    expr.add = 0;
    expr.sub = 0;
    expr.flags = 0;
    expr.modifier = EXPR_MODIFIER_NONE;

    return expr;

}

static unsigned int isdefinedin(unsigned int index, unsigned int section)
{

    struct symbol *symbol = symbol_get(index);

    return (symbol->flags & SYMBOL_FLAG_DEFINED) && symbol->section == section;

}

static unsigned int canpair(unsigned int plus, unsigned int minus)
{

    struct symbol *p = symbol_get(plus);
    struct symbol *m = symbol_get(minus);

    if ((p->flags & SYMBOL_FLAG_DEFINED) && (m->flags & SYMBOL_FLAG_DEFINED))
    {

        if (p->section != m->section)
            return 0;

    }

    else
    {

        return 0;

    }

    return p->section != SYMBOL_SECTION_UNDEFINED && p->section != SYMBOL_SECTION_COMMON;

}

struct expr expr_reduce(struct expr expr)
{

    if (expr.add && isdefinedin(expr.add, SYMBOL_SECTION_ABSOLUTE))
    {

        expr.value = num_add(expr.value, symbol_get(expr.add)->value);
        expr.add = 0;

    }

    if (expr.sub && isdefinedin(expr.sub, SYMBOL_SECTION_ABSOLUTE))
    {

        expr.value = num_sub(expr.value, symbol_get(expr.sub)->value);
        expr.sub = 0;

    }

    if (expr.add && expr.sub && canpair(expr.add, expr.sub))
    {

        expr.value = num_add(expr.value, num_sub(symbol_get(expr.add)->value, symbol_get(expr.sub)->value));
        expr.add = 0;
        expr.sub = 0;

    }

    return expr;

}

unsigned int expr_isconstant(struct expr expr)
{

    return !expr.add && !expr.sub;

}

unsigned int expr_isplain(struct expr expr)
{

    return expr_isconstant(expr) && !(expr.flags & EXPR_FLAG_SYMBOLIC);

}

static struct expr combine(struct expr a, struct expr b, unsigned int subtract)
{

    unsigned int plus[TERMS];
    unsigned int minus[TERMS];
    struct expr expr;
    unsigned int i;
    unsigned int j;

    expr.value = (subtract) ? num_sub(a.value, b.value) : num_add(a.value, b.value);
    expr.flags = a.flags | b.flags;
    expr.modifier = a.modifier | b.modifier;
    expr.add = 0;
    expr.sub = 0;
    plus[0] = a.add;
    plus[1] = (subtract) ? b.sub : b.add;
    minus[0] = a.sub;
    minus[1] = (subtract) ? b.add : b.sub;

    for (i = 0; i < TERMS; i++)
    {

        for (j = 0; j < TERMS; j++)
        {

            if (plus[i] && plus[i] == minus[j])
            {

                plus[i] = 0;
                minus[j] = 0;

            }

        }

    }

    if ((plus[0] && plus[1]) || (minus[0] && minus[1]))
    {

        for (i = 0; i < TERMS; i++)
        {

            for (j = 0; j < TERMS; j++)
            {

                if (plus[i] && minus[j] && canpair(plus[i], minus[j]))
                {

                    expr.value = num_add(expr.value, num_sub(symbol_get(plus[i])->value, symbol_get(minus[j])->value));
                    plus[i] = 0;
                    minus[j] = 0;

                }

            }

        }

    }

    for (i = 0; i < TERMS; i++)
    {

        if (plus[i])
        {

            if (expr.add)
                core_errorlate("Expression too complex");
            else
                expr.add = plus[i];

        }

        if (minus[i])
        {

            if (expr.sub)
                core_errorlate("Expression too complex");
            else
                expr.sub = minus[i];

        }

    }

    return expr;

}

static struct expr absolute(struct expr expr)
{

    expr = expr_reduce(expr);

    if (!expr_isconstant(expr))
    {

        core_errorlate("Expression is not constant");

        expr.add = 0;
        expr.sub = 0;

    }

    return expr;

}

static struct expr symbolref(unsigned int index)
{

    struct symbol *symbol = symbol_get(index);
    struct expr expr = expr_make(num_make(0));

    if (index != SYMBOL_DOT)
        symbol->flags |= SYMBOL_FLAG_USED;

    if (!(symbol->flags & SYMBOL_FLAG_DEFINED) || symbol->section != SYMBOL_SECTION_ABSOLUTE)
    {

        expr.add = index;
        expr.flags = EXPR_FLAG_SYMBOLIC;

    }

    else
    {

        expr.value = symbol->value;

    }

    return expr;

}

static unsigned int digitvalue(unsigned int c)
{

    if (c < '0' || c > '9')
    {

        if (c < 'a' || c > 'z')
        {

            if (c >= 'A' && c <= 'Z')
                return c - 'A' + 10;

        }

        else
        {

            return c - 'a' + 10;

        }

    }

    else
    {

        return c - '0';

    }

    return 0xFF;

}

static struct expr number(struct line *line)
{

    struct token token = line_word(line);
    unsigned int base = 10;
    unsigned int start = 0;
    unsigned int first = (unsigned char)line->data[token.start];
    unsigned int second = (token.length > 1) ? (unsigned char)line->data[token.start + 1] : 0;
    unsigned int last = (unsigned char)line->data[token.start + token.length - 1];
    struct num value = num_make(0);
    unsigned int i;

    for (i = 0; i < token.length - 1 && line_isdigit((unsigned char)line->data[token.start + i]); i++);

    if (i == token.length - 1 && (last == 'b' || last == 'f'))
    {

        unsigned int index = symbol_numeric(line_text(line, token), token.length - 1, last == 'f', core_pass());

        if (!index)
        {

            core_error("Too many symbols");

            return expr_make(num_make(0));

        }

        return symbolref(index);

    }

    if (token.length > 2 && first == '0' && (second == 'x' || second == 'X'))
    {

        base = 16;
        start = 2;

    }

    else if (token.length > 2 && first == '0' && (second == 'b' || second == 'B'))
    {

        base = 2;
        start = 2;

    }

    else if (token.length > 1 && first == '0')
    {

        base = 8;
        start = 1;

    }

    for (i = start; i < token.length; i++)
    {

        unsigned int digit = digitvalue((unsigned char)line->data[token.start + i]);

        if (digit >= base)
        {

            core_errortoken("Invalid number: ", line, token);

            return expr_make(num_make(0));

        }

        value = num_add(num_mul(value, num_make(base)), num_make(digit));

    }

    return expr_make(value);

}

static unsigned int escape(struct line *line)
{

    unsigned int c = line_peek(line);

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

    case '0':
        return 0;

    }

    return c;

}

static struct expr character(struct line *line)
{

    unsigned int c;

    line->offset++;

    c = line_peek(line);
    line->offset++;

    if (c == '\\')
        c = escape(line);

    if (line_peek(line) == '\'')
        line->offset++;

    return expr_make(num_make(c));

}

static struct expr modifier(struct line *line, struct expr expr)
{

    if (line_peek(line) == '@')
    {

        struct token token;

        line->offset++;

        token = line_word(line);

        if (line_match(line, token, "PLT"))
            expr.modifier = EXPR_MODIFIER_PLT;
        else
            core_errortoken("Unsupported relocation modifier: ", line, token);

    }

    return expr;

}

static struct expr primary(struct line *line)
{

    unsigned int c;

    line_skipspace(line);

    c = line_peek(line);

    if (c != '(')
    {

        if (c != '-')
        {

            if (c != '+')
            {

                if (c != '~')
                {

                    if (c != '!')
                    {

                        if (c != '\'')
                        {

                            if (!line_isdigit(c))
                            {

                                if (line_isidentstart(c))
                                {

                                    struct token token = line_ident(line);
                                    unsigned int index = symbol_create(line_text(line, token), token.length);

                                    if (!index)
                                    {

                                        core_error("Too many symbols");

                                        return expr_make(num_make(0));

                                    }

                                    return modifier(line, symbolref(index));

                                }

                                core_error("Invalid expression");

                            }

                            else
                            {

                                return modifier(line, number(line));

                            }

                        }

                        else
                        {

                            return character(line);

                        }

                    }

                    else
                    {

                        struct expr expr;

                        line->offset++;

                        expr = absolute(primary(line));
                        expr.value = num_make(num_iszero(expr.value));

                        return expr;

                    }

                }

                else
                {

                    struct expr expr;

                    line->offset++;

                    expr = absolute(primary(line));
                    expr.value = num_not(expr.value);

                    return expr;

                }

            }

            else
            {

                line->offset++;

                return primary(line);

            }

        }

        else
        {

            line->offset++;

            return combine(expr_make(num_make(0)), primary(line), 1);

        }

    }

    else
    {

        struct expr expr;

        line->offset++;

        expr = parse(line, 4);

        if (!line_accept(line, ')'))
            core_error("Missing ')' in expression");

        return expr;

    }

    return expr_make(num_make(0));

}

static unsigned int operator(struct line *line, unsigned int level)
{

    unsigned int c;
    unsigned int n;

    line_skipspace(line);

    c = line_peek(line);
    n = line_peekat(line, 1);

    switch (level)
    {

    case 1:
        if (c == '*' || c == '/' || c == '%')
            return c;

        if (c == '<' && n == '<')
            return 'l';

        if (c == '>' && n == '>')
            return 'r';

        break;

    case 2:
        if (c == '|' && n != '|')
            return c;

        if (c == '&' && n != '&')
            return c;

        if (c == '^')
            return c;

        if (c == '!' && n != '=')
            return c;

        break;

    case 3:
        if (c == '+' || c == '-')
            return c;

        if (c == '=' && n == '=')
            return 'e';

        if (c == '!' && n == '=')
            return 'n';

        if (c == '<' && n == '>')
            return 'n';

        if (c == '<' && n == '=')
            return 'L';

        if (c == '>' && n == '=')
            return 'G';

        if (c == '<' && n != '<')
            return '<';

        if (c == '>' && n != '>')
            return '>';

        break;

    case 4:
        if (c == '&' && n == '&')
            return 'a';

        if (c == '|' && n == '|')
            return 'o';

        break;

    }

    return 0;

}

static unsigned int operatorlength(unsigned int op)
{

    switch (op)
    {

    case 'l':
    case 'r':
    case 'e':
    case 'n':
    case 'L':
    case 'G':
    case 'a':
    case 'o':
        return 2;

    }

    return 1;

}

static struct num truth(unsigned int value)
{

    return (value) ? num_not(num_make(0)) : num_make(0);

}

static struct expr apply(unsigned int op, struct expr a, struct expr b)
{

    struct num zero = num_make(0);

    if (op != '+')
    {

        if (op != '-')
        {

            a = absolute(a);
            b = absolute(b);
            a.flags |= b.flags;

            switch (op)
            {

            case '*':
                a.value = num_mul(a.value, b.value);

                break;

            case '/':
                if (num_iszero(b.value))
                    core_error("Division by zero");
                else
                    a.value = num_div(a.value, b.value);

                break;

            case '%':
                if (num_iszero(b.value))
                    core_error("Division by zero");
                else
                    a.value = num_mod(a.value, b.value);

                break;

            case 'l':
                a.value = num_shl(a.value, b.value.low);

                break;

            case 'r':
                a.value = num_shr(a.value, b.value.low);

                break;

            case '|':
                a.value = num_or(a.value, b.value);

                break;

            case '&':
                a.value = num_and(a.value, b.value);

                break;

            case '^':
                a.value = num_xor(a.value, b.value);

                break;

            case '!':
                a.value = num_or(a.value, num_not(b.value));

                break;

            case 'e':
                a.value = truth(num_equal(a.value, b.value));

                break;

            case 'n':
                a.value = truth(!num_equal(a.value, b.value));

                break;

            case '<':
                a.value = truth(num_less(a.value, b.value));

                break;

            case '>':
                a.value = truth(num_less(b.value, a.value));

                break;

            case 'L':
                a.value = truth(!num_less(b.value, a.value));

                break;

            case 'G':
                a.value = truth(!num_less(a.value, b.value));

                break;

            case 'a':
                a.value = num_make(!num_iszero(a.value) && !num_iszero(b.value));

                break;

            case 'o':
                a.value = num_make(!num_iszero(a.value) || !num_iszero(b.value));

                break;

            default:
                a.value = zero;

                break;

            }

        }

        else
        {

            return combine(a, b, 1);

        }

    }

    else
    {

        return combine(a, b, 0);

    }

    return a;

}

static struct expr parse(struct line *line, unsigned int level)
{

    struct expr expr = (level > 1) ? parse(line, level - 1) : primary(line);
    unsigned int op;

    while ((op = operator(line, level)))
    {

        line->offset += operatorlength(op);

        expr = apply(op, expr, (level > 1) ? parse(line, level - 1) : primary(line));

    }

    return expr;

}

struct expr expr_parse(struct line *line)
{

    return parse(line, 4);

}

struct expr expr_parseconstant(struct line *line)
{

    return absolute(parse(line, 4));

}

