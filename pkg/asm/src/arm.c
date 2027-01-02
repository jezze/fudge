#include <fudge.h>
#include "num.h"
#include "line.h"
#include "symbol.h"
#include "expr.h"
#include "core.h"
#include "section.h"
#include "literal.h"
#include "directive.h"
#include "template.h"
#include "arm.h"

#define TEMPLATES                       133
#define REGISTERS                       23
#define CONDITIONS                      17
#define CONDITION_AL                    14
#define SHIFTS                          4
#define FLIPS                           10
#define NAMESIZE                        16
#define F_SMALL                         0x01
#define F_STACK                         0x02
#define F_EXCHANGE                      0x04
#define F_ALWAYS                        0x08
#define REG_NONE                        16
#define REG_PC                          15
#define SHIFT_RM                        0
#define SHIFT_RS                        8
#define SHIFT_RD                        12
#define SHIFT_RN                        16
#define SHIFT_OPCODE                    21
#define BIT_IMMEDIATE                   0x02000000
#define BIT_PRE                         0x01000000
#define BIT_UP                          0x00800000
#define BIT_SMALL                       0x00400000
#define BIT_WRITEBACK                   0x00200000
#define BIT_LOAD                        0x00100000
#define BIT_REGISTERSHIFT               0x00000010
#define INSN_NOP                        0xE1A00000
#define INSN_MOV                        0x01A00000
#define INSN_PUSHONE                    0x052D0004
#define INSN_POPONE                     0x049D0004
#define INSN_BLX                        0xFA000000
#define PIPELINE                        8
#define FIXUP_NONE                      0
#define FIXUP_BRANCH                    1
#define FIXUP_LOAD                      2
#define FIXUP_ADDRESS                   3
#define RELOC_ABS32                     2
#define RELOC_REL32                     3
#define RELOC_ABS16                     5
#define RELOC_ABS8                      8
#define RELOC_CALL                      28
#define RELOC_JUMP24                    29
#define EABI5                           0x05000000

struct named
{

    char *name;
    unsigned int value;

};

struct flip
{

    unsigned int from;
    unsigned int to;
    unsigned int negate;

};

struct instruction
{

    unsigned int insn;
    unsigned int condition;
    unsigned int flags;
    unsigned int fixup;
    struct expr expr;

};

static struct template templates[TEMPLATES] = {
    {"eor", "d,n,o", 0x00200000, 0},
    {"eor", "e,o", 0x00200000, 0},
    {"eors", "d,n,o", 0x00300000, 0},
    {"eors", "e,o", 0x00300000, 0},
    {"rsb", "d,n,o", 0x00600000, 0},
    {"rsb", "e,o", 0x00600000, 0},
    {"rsbs", "d,n,o", 0x00700000, 0},
    {"rsbs", "e,o", 0x00700000, 0},
    {"rsc", "d,n,o", 0x00E00000, 0},
    {"rsc", "e,o", 0x00E00000, 0},
    {"rscs", "d,n,o", 0x00F00000, 0},
    {"rscs", "e,o", 0x00F00000, 0},
    {"orr", "d,n,o", 0x01800000, 0},
    {"orr", "e,o", 0x01800000, 0},
    {"orrs", "d,n,o", 0x01900000, 0},
    {"orrs", "e,o", 0x01900000, 0},
    {"sub", "d,n,o", 0x00400000, 0},
    {"sub", "e,o", 0x00400000, 0},
    {"subs", "d,n,o", 0x00500000, 0},
    {"subs", "e,o", 0x00500000, 0},
    {"add", "d,n,o", 0x00800000, 0},
    {"add", "e,o", 0x00800000, 0},
    {"adds", "d,n,o", 0x00900000, 0},
    {"adds", "e,o", 0x00900000, 0},
    {"adc", "d,n,o", 0x00A00000, 0},
    {"adc", "e,o", 0x00A00000, 0},
    {"adcs", "d,n,o", 0x00B00000, 0},
    {"adcs", "e,o", 0x00B00000, 0},
    {"sbc", "d,n,o", 0x00C00000, 0},
    {"sbc", "e,o", 0x00C00000, 0},
    {"sbcs", "d,n,o", 0x00D00000, 0},
    {"sbcs", "e,o", 0x00D00000, 0},
    {"bic", "d,n,o", 0x01C00000, 0},
    {"bic", "e,o", 0x01C00000, 0},
    {"bics", "d,n,o", 0x01D00000, 0},
    {"bics", "e,o", 0x01D00000, 0},
    {"and", "d,n,o", 0x00000000, 0},
    {"and", "e,o", 0x00000000, 0},
    {"ands", "d,n,o", 0x00100000, 0},
    {"ands", "e,o", 0x00100000, 0},
    {"mov", "d,o", 0x01A00000, 0},
    {"movs", "d,o", 0x01B00000, 0},
    {"mvn", "d,o", 0x01E00000, 0},
    {"mvns", "d,o", 0x01F00000, 0},
    {"tst", "n,o", 0x01100000, 0},
    {"teq", "n,o", 0x01300000, 0},
    {"cmp", "n,o", 0x01500000, 0},
    {"cmn", "n,o", 0x01700000, 0},
    {"neg", "d,n", 0x02600000, 0},
    {"negs", "d,n", 0x02700000, 0},
    {"lsl", "d,m,x", 0x01A00000, 0},
    {"lsl", "E,x", 0x01A00000, 0},
    {"lsls", "d,m,x", 0x01B00000, 0},
    {"lsls", "E,x", 0x01B00000, 0},
    {"lsr", "d,m,x", 0x01A00020, 0},
    {"lsr", "E,x", 0x01A00020, 0},
    {"lsrs", "d,m,x", 0x01B00020, 0},
    {"lsrs", "E,x", 0x01B00020, 0},
    {"asr", "d,m,x", 0x01A00040, 0},
    {"asr", "E,x", 0x01A00040, 0},
    {"asrs", "d,m,x", 0x01B00040, 0},
    {"asrs", "E,x", 0x01B00040, 0},
    {"ror", "d,m,x", 0x01A00060, 0},
    {"ror", "E,x", 0x01A00060, 0},
    {"rors", "d,m,x", 0x01B00060, 0},
    {"rors", "E,x", 0x01B00060, 0},
    {"rrx", "d,m", 0x01A00060, 0},
    {"rrxs", "d,m", 0x01B00060, 0},
    {"mul", "D,m,s", 0x00000090, 0},
    {"mul", "M,m", 0x00000090, 0},
    {"mla", "D,m,s,d", 0x00200090, 0},
    {"umull", "d,D,m,s", 0x00800090, 0},
    {"umlal", "d,D,m,s", 0x00A00090, 0},
    {"smull", "d,D,m,s", 0x00C00090, 0},
    {"smlal", "d,D,m,s", 0x00E00090, 0},
    {"muls", "D,m,s", 0x00100090, 0},
    {"muls", "M,m", 0x00100090, 0},
    {"mlas", "D,m,s,d", 0x00300090, 0},
    {"umulls", "d,D,m,s", 0x00900090, 0},
    {"umlals", "d,D,m,s", 0x00B00090, 0},
    {"smulls", "d,D,m,s", 0x00D00090, 0},
    {"smlals", "d,D,m,s", 0x00F00090, 0},
    {"ldr", "d,&", 0x04100000, 0},
    {"str", "d,@", 0x04000000, 0},
    {"ldrb", "d,@", 0x04500000, 0},
    {"strb", "d,@", 0x04400000, 0},
    {"ldrh", "d,@", 0x001000B0, F_SMALL},
    {"strh", "d,@", 0x000000B0, F_SMALL},
    {"ldrsb", "d,@", 0x001000D0, F_SMALL},
    {"ldrsh", "d,@", 0x001000F0, F_SMALL},
    {"ldm", "w,L", 0x08900000, 0},
    {"stm", "w,L", 0x08800000, 0},
    {"ldmia", "w,L", 0x08900000, 0},
    {"stmia", "w,L", 0x08800000, 0},
    {"ldmib", "w,L", 0x09900000, 0},
    {"stmib", "w,L", 0x09800000, 0},
    {"ldmda", "w,L", 0x08100000, 0},
    {"stmda", "w,L", 0x08000000, 0},
    {"ldmdb", "w,L", 0x09100000, 0},
    {"stmdb", "w,L", 0x09000000, 0},
    {"ldmfd", "w,L", 0x08900000, 0},
    {"ldmed", "w,L", 0x09900000, 0},
    {"ldmfa", "w,L", 0x08100000, 0},
    {"ldmea", "w,L", 0x09100000, 0},
    {"stmea", "w,L", 0x08800000, 0},
    {"stmfa", "w,L", 0x09800000, 0},
    {"stmed", "w,L", 0x08000000, 0},
    {"stmfd", "w,L", 0x09000000, 0},
    {"push", "L", 0x092D0000, F_STACK},
    {"pop", "L", 0x08BD0000, F_STACK},
    {"b", "b", 0x0A000000, 0},
    {"bl", "b", 0x0B000000, 0},
    {"blx", "m", 0x012FFF30, 0},
    {"blx", "b", 0x0A000000, F_EXCHANGE},
    {"bx", "m", 0x012FFF10, 0},
    {"swi", "i", 0x0F000000, 0},
    {"svc", "i", 0x0F000000, 0},
    {"bkpt", "k", 0x01200070, 0},
    {"mrs", "d,p", 0x010F0000, 0},
    {"msr", "P,o", 0x0120F000, 0},
    {"mcr", "c,1,d,N,C,2", 0x0E000010, 0},
    {"mcr", "c,1,d,N,C", 0x0E000010, 0},
    {"mcr2", "c,1,d,N,C,2", 0xFE000010, F_ALWAYS},
    {"mrc", "c,1,d,N,C,2", 0x0E100010, 0},
    {"mrc", "c,1,d,N,C", 0x0E100010, 0},
    {"mrc2", "c,1,d,N,C,2", 0xFE100010, F_ALWAYS},
    {"swp", "d,m,[n]", 0x01000090, 0},
    {"swpb", "d,m,[n]", 0x01400090, 0},
    {"clz", "d,m", 0x016F0F10, 0},
    {"nop", "", 0x01A00000, 0},
    {"adr", "d,A", 0x028F0000, 0},
    {"qadd", "d,m,n", 0x01000050, 0},
    {"qsub", "d,m,n", 0x01200050, 0}
};

static struct named registers[REGISTERS] = {
    {"r0", 0},
    {"r1", 1},
    {"r2", 2},
    {"r3", 3},
    {"r4", 4},
    {"r5", 5},
    {"r6", 6},
    {"r7", 7},
    {"r8", 8},
    {"r9", 9},
    {"r10", 10},
    {"r11", 11},
    {"r12", 12},
    {"r13", 13},
    {"r14", 14},
    {"r15", REG_PC},
    {"ip", 12},
    {"sp", 13},
    {"lr", 14},
    {"pc", REG_PC},
    {"fp", 11},
    {"sl", 10},
    {"sb", 9}
};

static struct named conditions[CONDITIONS] = {
    {"eq", 0},
    {"ne", 1},
    {"cs", 2},
    {"hs", 2},
    {"cc", 3},
    {"lo", 3},
    {"mi", 4},
    {"pl", 5},
    {"vs", 6},
    {"vc", 7},
    {"hi", 8},
    {"ls", 9},
    {"ge", 10},
    {"lt", 11},
    {"gt", 12},
    {"le", 13},
    {"al", CONDITION_AL}
};

static struct flip flips[FLIPS] = {
    {13, 15, 0},
    {15, 13, 0},
    {10, 11, 1},
    {11, 10, 1},
    {4, 2, 1},
    {2, 4, 1},
    {0, 14, 0},
    {14, 0, 0},
    {5, 6, 0},
    {6, 5, 0}
};

static char *shifts[SHIFTS] = {"lsl", "lsr", "asr", "ror"};
static struct instruction instruction;

static unsigned int findnamed(char *text, unsigned int length, struct named *named, unsigned int count)
{

    unsigned int i;

    for (i = 0; i < count && !(cstring_length(named[i].name) == length && buffer_match(named[i].name, text, length)); i++);

    return i;

}

static unsigned int parseregister(struct line *line)
{

    struct token token = line_ident(line);
    unsigned int i = findnamed(line_text(line, token), token.length, registers, REGISTERS);

    return (i < REGISTERS) ? registers[i].value : REG_NONE;

}

static unsigned int placeregister(struct line *line, unsigned int shift)
{

    unsigned int number = parseregister(line);

    if (number < REG_NONE)
        instruction.insn |= number << shift;

    return number < REG_NONE;

}

static unsigned int placetwice(struct line *line, unsigned int first, unsigned int second)
{

    unsigned int found = placeregister(line, first);

    instruction.insn |= ((instruction.insn >> first) & 0xF) << second;

    return found;

}

static unsigned int isregister(struct line *line)
{

    unsigned int saved = line->offset;
    unsigned int found = parseregister(line) < REG_NONE;

    line->offset = saved;

    return found;

}

static unsigned int parseconstant(struct line *line)
{

    line_accept(line, '#');

    if (!line_atend(line) && !isregister(line))
    {

        instruction.expr = expr_parseconstant(line);

        return 1;

    }

    return 0;

}

static unsigned int placeconstant(struct line *line, unsigned int limit, unsigned int shift)
{

    if (parseconstant(line))
    {

        if (!num_lessu(instruction.expr.value, num_make(limit)))
            core_errorlate("Immediate out of range");

        instruction.insn |= (instruction.expr.value.low & (limit - 1)) << shift;

        return 1;

    }

    return 0;

}

static unsigned int placerotated(unsigned int value)
{

    unsigned int rotate;

    for (rotate = 0; rotate < 16; rotate++)
    {

        unsigned int rotated = (rotate) ? (value << (rotate * 2)) | (value >> (32 - rotate * 2)) : value;

        if (rotated < 0x100)
        {

            instruction.insn |= BIT_IMMEDIATE | (rotate << 8) | rotated;

            return 1;

        }

    }

    return 0;

}

static unsigned int placeflipped(unsigned int value)
{

    unsigned int opcode = (instruction.insn >> SHIFT_OPCODE) & 0xF;
    unsigned int i;

    for (i = 0; i < FLIPS; i++)
    {

        if (flips[i].from == opcode && placerotated((flips[i].negate) ? -value : ~value))
        {

            instruction.insn ^= (opcode ^ flips[i].to) << SHIFT_OPCODE;

            return 1;

        }

    }

    return 0;

}

static unsigned int placeamount(struct line *line, unsigned int type)
{

    if (parseconstant(line))
    {

        unsigned int amount = instruction.expr.value.low;

        if (amount > 32 || (amount == 32 && (type == 0 || type == 3)))
            core_errorlate("Shift out of range");

        if (amount)
            instruction.insn |= (type << 5) | ((amount & 31) << 7);
        else
            instruction.insn &= ~0x60;

        return 1;

    }

    return 0;

}

static unsigned int parseshift(struct line *line, unsigned int registers)
{

    struct token token = line_ident(line);
    unsigned int type;

    if (line_match(line, token, "rrx"))
    {

        instruction.insn |= 0x60;

        return 1;

    }

    for (type = 0; type < SHIFTS && !line_match(line, token, shifts[type]); type++);

    if (line_match(line, token, "asl"))
        type = 0;

    if (type < SHIFTS)
    {

        if (registers && isregister(line))
        {

            instruction.insn |= (type << 5) | BIT_REGISTERSHIFT;

            return placeregister(line, SHIFT_RS);

        }

        return placeamount(line, type);

    }

    return 0;

}

static unsigned int parseamount(struct line *line)
{

    if (isregister(line))
    {

        instruction.insn |= BIT_REGISTERSHIFT;

        return placeregister(line, SHIFT_RS);

    }

    return placeamount(line, (instruction.insn >> 5) & 3);

}

static unsigned int parseoperand2(struct line *line)
{

    if (isregister(line))
        return placeregister(line, SHIFT_RM) && (!line_accept(line, ',') || parseshift(line, 1));

    if (line_accept(line, '#') && parseconstant(line))
    {

        unsigned int value = instruction.expr.value.low;

        if (!placerotated(value) && !placeflipped(value))
            core_errorlate("Immediate cannot be encoded");

        return 1;

    }

    return 0;

}

static void placeoffset(unsigned int value)
{

    unsigned int issmall = instruction.flags & F_SMALL;

    if (value & 0x80000000)
        value = -value;
    else
        instruction.insn |= BIT_UP;

    if (value >= (unsigned int)((issmall) ? 0x100 : 0x1000))
        core_errorlate("Offset out of range");

    instruction.insn |= (issmall) ? BIT_SMALL | ((value & 0xF0) << 4) | (value & 0xF) : value & 0xFFF;

}

static unsigned int parseoffset(struct line *line)
{

    unsigned int saved = line->offset;
    unsigned int negative = line_accept(line, '-');

    if (!negative)
        line_accept(line, '+');

    if (isregister(line))
    {

        if (!negative)
            instruction.insn |= BIT_UP;

        if (!(instruction.flags & F_SMALL))
            instruction.insn |= BIT_IMMEDIATE;

        if (!placeregister(line, SHIFT_RM))
            return 0;

        if (line_accept(line, ','))
            return !(instruction.flags & F_SMALL) && parseshift(line, 0);

        return 1;

    }

    line->offset = saved;

    if (parseconstant(line))
    {

        placeoffset(instruction.expr.value.low);

        return 1;

    }

    return 0;

}

static unsigned int parseaddress(struct line *line)
{

    if (line_accept(line, '[') && placeregister(line, SHIFT_RN))
    {

        if (!line_accept(line, ']'))
        {

            instruction.insn |= BIT_PRE;

            if (!line_accept(line, ',') || !parseoffset(line) || !line_accept(line, ']'))
                return 0;

            if (line_accept(line, '!'))
                instruction.insn |= BIT_WRITEBACK;

        }

        else
        {

            if (line_accept(line, ','))
                return parseoffset(line);

            instruction.insn |= BIT_PRE;

            placeoffset(0);

        }

        return 1;

    }

    return 0;

}

static unsigned int parsetarget(struct line *line, unsigned int fixup)
{

    instruction.fixup = fixup;

    if (!line_atend(line))
    {

        instruction.expr = expr_parse(line);

        return 1;

    }

    return 0;

}

static unsigned int parseliteral(struct line *line)
{

    line_skipspace(line);

    if (line_peek(line) != '[')
    {

        if (line_accept(line, '='))
        {

            if (!parsetarget(line, FIXUP_LOAD))
                return 0;

            expr_reduce(&instruction.expr);

            if (expr_isplain(&instruction.expr))
            {

                unsigned int insn = instruction.insn;

                instruction.insn = INSN_MOV | (insn & (0xF << SHIFT_RD));
                instruction.fixup = FIXUP_NONE;

                if (placerotated(instruction.expr.value.low) || placeflipped(instruction.expr.value.low))
                    return 1;

                instruction.insn = insn;
                instruction.fixup = FIXUP_LOAD;

            }

            instruction.expr.add = literal_add(&instruction.expr, 4);
            instruction.expr.sub = 0;
            instruction.expr.value = num_make(0);

            return 1;

        }

        return parsetarget(line, FIXUP_LOAD);

    }

    return parseaddress(line);

}

static unsigned int parselist(struct line *line)
{

    unsigned int mask = 0;

    if (!line_accept(line, '{'))
        return 0;

    do
    {

        unsigned int first = parseregister(line);
        unsigned int last = (line_accept(line, '-')) ? parseregister(line) : first;

        if (first == REG_NONE || last == REG_NONE || last < first)
            return 0;

        for (; first <= last; first++)
            mask |= 1 << first;

    } while (line_accept(line, ','));

    instruction.insn |= mask;

    if (!line_accept(line, '}'))
        return 0;

    if (line_accept(line, '^'))
        instruction.insn |= BIT_SMALL;

    if ((instruction.flags & F_STACK) && !(mask & (mask - 1)))
    {

        unsigned int rt;

        for (rt = 0; rt < 15 && !(mask & (1 << rt)); rt++);

        instruction.insn = ((instruction.insn & BIT_LOAD) ? INSN_POPONE : INSN_PUSHONE) | (rt << SHIFT_RD);

    }

    return 1;

}

static unsigned int parsestatus(struct line *line, unsigned int fields)
{

    struct token token = line_ident(line);
    char *text = line_text(line, token);
    unsigned int mask = 0;
    unsigned int i;

    if (token.length >= 4 && (buffer_match(text, "cpsr", 4) || buffer_match(text, "spsr", 4)))
    {

        if (text[0] == 's')
            instruction.insn |= BIT_SMALL;

        if (!fields || token.length == 4)
        {

            if (fields)
                instruction.insn |= 9 << SHIFT_RN;

            return token.length == 4;

        }

        for (i = 5; i < token.length; i++)
        {

            if (text[i] == 'c')
                mask |= 1;
            else if (text[i] == 'x')
                mask |= 2;
            else if (text[i] == 's')
                mask |= 4;
            else if (text[i] == 'f')
                mask |= 8;
            else
                return 0;

        }

        instruction.insn |= mask << SHIFT_RN;

    }

    return mask;

}

static unsigned int parsecoprocessor(struct line *line, unsigned int prefix, unsigned int shift)
{

    struct token token = line_ident(line);
    char *text = line_text(line, token);
    unsigned int number = 0;
    unsigned int i;

    for (i = 1; i < token.length && line_isdigit(text[i]); i++)
        number = number * 10 + text[i] - '0';

    instruction.insn |= (number & 0xF) << shift;

    return token.length > 1 && i == token.length && (unsigned char)text[0] == prefix && number < 16;

}

static unsigned int parseoperand(struct line *line, unsigned int type)
{

    switch (type)
    {

    case 'd':
        return placeregister(line, SHIFT_RD);

    case 'n':
    case 'D':
        return placeregister(line, SHIFT_RN);

    case 'm':
        return placeregister(line, SHIFT_RM);

    case 's':
        return placeregister(line, SHIFT_RS);

    case 'e':
        return placetwice(line, SHIFT_RD, SHIFT_RN);

    case 'E':
        return placetwice(line, SHIFT_RD, SHIFT_RM);

    case 'M':
        return placetwice(line, SHIFT_RN, SHIFT_RS);

    case 'w':
        if (!placeregister(line, SHIFT_RN))
            return 0;

        if (line_accept(line, '!'))
            instruction.insn |= BIT_WRITEBACK;

        return 1;

    case 'o':
        return parseoperand2(line);

    case 'x':
        return parseamount(line);

    case '@':
        return parseaddress(line);

    case '&':
        return parseliteral(line);

    case 'L':
        return parselist(line);

    case 'b':
        return parsetarget(line, FIXUP_BRANCH);

    case 'A':
        return parsetarget(line, FIXUP_ADDRESS);

    case 'i':
        return placeconstant(line, 0x1000000, 0);

    case 'k':
        if (!parseconstant(line))
            return 0;

        instruction.insn |= ((instruction.expr.value.low & 0xFFF0) << 4) | (instruction.expr.value.low & 0xF);

        return 1;

    case 'p':
        return parsestatus(line, 0);

    case 'P':
        return parsestatus(line, 1);

    case 'c':
        return parsecoprocessor(line, 'p', 8);

    case 'N':
        return parsecoprocessor(line, 'c', 16);

    case 'C':
        return parsecoprocessor(line, 'c', 0);

    case '1':
        return placeconstant(line, 8, 21);

    case '2':
        return placeconstant(line, 8, 5);

    }

    return line_accept(line, type);

}

static unsigned int parse(struct line *line, struct template *template)
{

    unsigned int i;

    instruction.insn = template->match;
    instruction.flags = template->flags;
    instruction.fixup = FIXUP_NONE;

    for (i = 0; template->args[i]; i++)
    {

        if (!parseoperand(line, template->args[i]))
            return 0;

    }

    return line_atend(line);

}

static void emit(unsigned int insn)
{

    section_recordalign(4);
    section_emitnum(num_make(insn), 4);

}

static unsigned int distance(void)
{

    struct expr *expr = &instruction.expr;

    if (!section_islocal(expr))
        core_errorlate("Address is not in this section");

    return num_sub(num_add(symbol_get(expr->add)->value, expr->value), num_make(section_offset() + PIPELINE)).low;

}

static unsigned int encodebranch(unsigned int insn)
{

    unsigned int iscall = (insn >> 24) == ((CONDITION_AL << 4) | 0xB) || (instruction.flags & F_EXCHANGE);
    unsigned int offset;

    if (!section_islocal(&instruction.expr))
    {

        section_emitreloc(&instruction.expr, (iscall) ? RELOC_CALL : RELOC_JUMP24, 0);

        offset = instruction.expr.value.low - PIPELINE;

    }

    else
    {

        offset = distance();

    }

    if ((offset & 3) || offset + 0x2000000 >= 0x4000000)
        core_errorlate("Branch out of range");

    return insn | ((offset >> 2) & 0xFFFFFF);

}

static void encode(void)
{

    unsigned int condition = instruction.condition << 28;

    if (instruction.fixup)
        expr_reduce(&instruction.expr);

    switch (instruction.fixup)
    {

    case FIXUP_BRANCH:
        instruction.insn = encodebranch((instruction.flags & F_EXCHANGE) ? INSN_BLX : instruction.insn | condition);

        break;

    case FIXUP_LOAD:
        instruction.insn |= BIT_PRE | (REG_PC << SHIFT_RN);

        placeoffset(distance());

        break;

    case FIXUP_ADDRESS:
        instruction.insn &= ~BIT_IMMEDIATE;

        if (!placerotated(distance()) && !placeflipped(distance()))
            core_errorlate("Address out of range");

        break;

    }

    emit((instruction.flags & (F_EXCHANGE | F_ALWAYS)) ? instruction.insn : instruction.insn | condition);

}

static struct template *findconditional(char *name, unsigned int length, unsigned int start)
{

    unsigned int i = findnamed(&name[start], 2, conditions, CONDITIONS);

    if (i < CONDITIONS && length <= NAMESIZE)
    {

        char base[NAMESIZE];

        buffer_copy(base, name, start);
        buffer_copy(&base[start], &name[start + 2], length - start - 2);

        instruction.condition = conditions[i].value;

        return template_find(base, length - 2);

    }

    return 0;

}

static struct template *find(char *name, unsigned int length)
{

    struct template *template = template_find(name, length);

    instruction.condition = CONDITION_AL;

    if (!template && length > 2)
        template = findconditional(name, length, length - 2);

    if (!template && length > 5)
        template = findconditional(name, length, 3);

    return template;

}

static void assemble(struct line *line, struct token name)
{

    struct template *template = find(line_text(line, name), name.length);
    unsigned int start = line->offset;

    while (template && !parse(line, template))
    {

        line->offset = start;
        template = template_next(template);

    }

    if (template)
    {

        encode();
        section_setnormal(1);

    }

    else
    {

        core_errortoken("Invalid instruction: ", line, name);

    }

}

static void start(void)
{

    template_setup(templates, TEMPLATES);
    literal_start();

}

static void finish(void)
{

    literal_finish();

}

static void words(struct line *line)
{

    do
    {

        emit(expr_parseconstant(line).value.low);

    } while (line_accept(line, ','));

    directive_checkend(line);

}

static unsigned int isignored(struct line *line, struct token name)
{

    return line_match(line, name, ".arm") || line_match(line, name, ".syntax") || line_match(line, name, ".arch") || line_match(line, name, ".cpu") || line_match(line, name, ".fpu") || line_match(line, name, ".eabi_attribute");

}

static unsigned int directive(struct line *line, struct token name)
{

    if (isignored(line, name))
        line->offset = line->end;
    else if (line_match(line, name, ".ltorg") || line_match(line, name, ".pool"))
        literal_flush();
    else if (line_match(line, name, ".inst"))
        words(line);
    else
        return 0;

    return 1;

}

static void padding(unsigned int count, unsigned int normal)
{

    section_fill(count % 4, 0);

    for (count = count / 4; count; count--)
        emit(INSN_NOP);

}

static unsigned int reloctype(unsigned int kind, unsigned int size, unsigned int modifier, unsigned int external)
{

    switch (kind)
    {

    case CORE_RELOC_ABSOLUTE:
        return (size == 4) ? RELOC_ABS32 : ((size == 2) ? RELOC_ABS16 : ((size == 1) ? RELOC_ABS8 : 0));

    case CORE_RELOC_PCREL:
        return (size == 4) ? RELOC_REL32 : 0;

    }

    return 0;

}

static struct arch arch = {"arm", 40, EABI5, 0, 0, 0, 1, 4, '@', ';', start, finish, core_nothing, directive, assemble, padding, reloctype};

struct arch *arm_arch(void)
{

    return &arch;

}

