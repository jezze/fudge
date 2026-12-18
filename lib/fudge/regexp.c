#include "buffer.h"
#include "cstring.h"
#include "utf8.h"
#include "regexp.h"

#define STEPLIMIT                       2000000
#define REPEATMAX                       0x7FFF
#define DEPTH                           2048
#define RE_CHAR                         1
#define RE_ANY                          2
#define RE_CLASS                        3
#define RE_START                        4
#define RE_END                          5
#define RE_BOUNDARY                     6
#define RE_NOTBOUNDARY                  7
#define RE_GROUP                        8
#define RE_ALTERNATIVE                  9
#define RE_DIGIT                        10
#define RE_WORD                         11
#define RE_SPACE                        12
#define RE_LOOK                         13
#define RE_AT                           14
#define RE_BACKREF                      15
#define RE_PROPERTY                     16
#define PROP_LETTER                     1
#define PROP_UPPER                      2
#define PROP_LOWER                      3
#define PROP_NUMBER                     4
#define PROP_PUNCTUATION                5
#define PROP_SYMBOL                     6
#define PROP_OPEN                       7
#define PROP_CLOSE                      8
#define PROP_QUOTE                      9
#define PROP_SPACE                      10
#define PROP_OTHER                      11
#define LOOK_BEHIND                     1

struct classitem
{

    unsigned int codepoint;
    unsigned int next;
    unsigned int escaped;
    char shorthand;

};


struct frame
{

    unsigned int node;
    unsigned int count;
    int start;
    struct frame *parent;

};


static int hexdigit(char c)
{

    return (c >= '0' && c <= '9') ? c - '0' : (c >= 'a' && c <= 'f') ? c - 'a' + 10 : (c >= 'A' && c <= 'F') ? c - 'A' + 10 : -1;

}


static unsigned int isspace(char c)
{

    return c == ' ' || c == '\n' || c == '\t' || c == '\r' || c == '\f' || c == '\v';

}


static unsigned int propertyname(char *name, unsigned int length)
{

    if ((length == 1 && name[0] == 'L') || (length == 6 && buffer_match(name, "Letter", 6)) || (length == 10 && buffer_match(name, "Alphabetic", 10)) || (length > 7 && buffer_match(name, "Script=", 7)) || (length > 3 && buffer_match(name, "sc=", 3)))
        return PROP_LETTER;

    if ((length == 2 && buffer_match(name, "Lu", 2)) || (length == 9 && buffer_match(name, "Uppercase", 9)) || (length == 16 && buffer_match(name, "Uppercase_Letter", 16)))
        return PROP_UPPER;

    if ((length == 2 && buffer_match(name, "Ll", 2)) || (length == 9 && buffer_match(name, "Lowercase", 9)) || (length == 16 && buffer_match(name, "Lowercase_Letter", 16)))
        return PROP_LOWER;

    if ((length == 1 && name[0] == 'N') || (length == 2 && buffer_match(name, "Nd", 2)) || (length == 6 && buffer_match(name, "Number", 6)) || (length == 14 && buffer_match(name, "Decimal_Number", 14)))
        return PROP_NUMBER;

    if ((length == 1 && name[0] == 'P') || (length == 11 && buffer_match(name, "Punctuation", 11)))
        return PROP_PUNCTUATION;

    if ((length == 1 && name[0] == 'S') || (length == 6 && buffer_match(name, "Symbol", 6)))
        return PROP_SYMBOL;

    if (length == 2 && buffer_match(name, "Ps", 2))
        return PROP_OPEN;

    if (length == 2 && buffer_match(name, "Pe", 2))
        return PROP_CLOSE;

    if (length == 2 && (buffer_match(name, "Pi", 2) || buffer_match(name, "Pf", 2)))
        return PROP_QUOTE;

    if ((length == 1 && name[0] == 'Z') || (length == 2 && buffer_match(name, "Zs", 2)) || (length == 11 && buffer_match(name, "White_Space", 11)))
        return PROP_SPACE;

    return PROP_OTHER;

}

static unsigned int isproperty(unsigned int property, char c)
{

    unsigned int byte = (unsigned char)c;

    switch (property)
    {

    case PROP_LETTER:
        return cstring_isalpha(c) || byte >= 0x80;

    case PROP_UPPER:
        return (c >= 'A' && c <= 'Z') || byte >= 0x80;

    case PROP_LOWER:
        return (c >= 'a' && c <= 'z') || byte >= 0x80;

    case PROP_NUMBER:
        return cstring_isdigit(c);

    case PROP_PUNCTUATION:
        return c == '!' || c == '"' || c == '#' || c == '%' || c == '&' || c == '\'' || c == '(' || c == ')' || c == '*' || c == ',' || c == '-' || c == '.' || c == '/' || c == ':' || c == ';' || c == '?' || c == '@' || c == '[' || c == '\\' || c == ']' || c == '_' || c == '{' || c == '}';

    case PROP_SYMBOL:
        return c == '$' || c == '+' || c == '<' || c == '=' || c == '>' || c == '^' || c == '`' || c == '|' || c == '~';

    case PROP_OPEN:
        return c == '(' || c == '[' || c == '{';

    case PROP_CLOSE:
        return c == ')' || c == ']' || c == '}';

    case PROP_SPACE:
        return isspace(c);

    case PROP_OTHER:
        return byte >= 0x80;

    }

    return 0;

}

static unsigned int readnumber(char *text)
{

    unsigned int result = 0;
    unsigned int i;

    for (i = 0; cstring_isdigit(text[i]); i++)
        result = result * 10 + text[i] - '0';

    return result;

}

static unsigned int renew(struct regexp *re, unsigned int type)
{

    struct regexp_node *node;

    if (re->nodecount >= REGEXP_NODES)
    {

        re->failed = 1;

        return 0;

    }

    node = &re->nodes[re->nodecount];

    buffer_clear(node, sizeof (struct regexp_node));

    node->type = type;
    node->min = 1;
    node->max = 1;

    return re->nodecount++;

}

static unsigned int recompilegroup(struct regexp *re, unsigned int capture);
static unsigned int recompilelook(struct regexp *re);

static void requantifier(struct regexp *re, unsigned int index)
{

    struct regexp_node *node = &re->nodes[index];
    char c = re->pattern[re->offset];

    if (c == '*' || c == '+' || c == '?')
    {

        node->min = (c == '+') ? 1 : 0;
        node->max = (c == '?') ? 1 : REPEATMAX;
        re->offset++;

    }

    else if (c == '{' && cstring_isdigit(re->pattern[re->offset + 1]))
    {

        re->offset++;
        node->min = readnumber(re->pattern + re->offset);
        node->max = node->min;

        while (cstring_isdigit(re->pattern[re->offset]))
            re->offset++;

        if (re->pattern[re->offset] == ',')
        {

            re->offset++;
            node->max = (cstring_isdigit(re->pattern[re->offset])) ? readnumber(re->pattern + re->offset) : REPEATMAX;

            while (cstring_isdigit(re->pattern[re->offset]))
                re->offset++;

        }

        if (re->pattern[re->offset] == '}')
            re->offset++;
        else
            re->failed = 1;

    }

    else
    {

        return;

    }

    if (re->pattern[re->offset] == '?')
    {

        node->lazy = 1;
        re->offset++;

    }

}

static unsigned int reescape(struct regexp *re, unsigned int index, char c)
{

    struct regexp_node *node = &re->nodes[index];

    switch (c)
    {

    case 'd':
    case 'D':
        node->type = RE_DIGIT;

        break;

    case 'w':
    case 'W':
        node->type = RE_WORD;

        break;

    case 's':
    case 'S':
        node->type = RE_SPACE;

        break;

    case 'b':
        node->type = RE_BOUNDARY;

        break;

    case 'B':
        node->type = RE_NOTBOUNDARY;

        break;

    default:
        node->type = RE_CHAR;
        node->value = (c == 'n') ? '\n' : (c == 't') ? '\t' : (c == 'r') ? '\r' : (unsigned char)c;

        return index;

    }

    node->negated = (c >= 'A' && c <= 'Z');

    return index;

}

unsigned int regexp_findname(struct regexp *re, char *name, unsigned int length)
{

    unsigned int i;

    for (i = 0; i < re->namecount; i++)
    {

        if (re->names[i].length == length && buffer_match(re->pattern + re->names[i].start, name, length))
            return re->names[i].group;

    }

    return 0;

}

static unsigned int rehex(struct regexp *re, unsigned int digits)
{

    unsigned int codepoint = 0;
    unsigned int i;

    for (i = 0; i < digits; i++)
    {

        int digit = hexdigit(re->pattern[re->offset]);

        if (digit < 0)
            break;

        codepoint = codepoint * 16 + digit;
        re->offset++;

    }

    return codepoint;

}

static unsigned int recompileescape(struct regexp *re, unsigned int index)
{

    char c = re->pattern[re->offset++];
    unsigned int codepoint;
    char bytes[4];
    unsigned int count;
    unsigned int last;
    unsigned int i;

    if (c >= '1' && c <= '9')
    {

        re->nodes[index].type = RE_BACKREF;
        re->nodes[index].value = c - '0';

        return index;

    }

    if (c == 'k' && re->pattern[re->offset] == '<')
    {

        unsigned int start = re->offset + 1;
        unsigned int end = start;

        while (re->pattern[end] && re->pattern[end] != '>')
            end++;

        re->nodes[index].type = RE_BACKREF;
        re->nodes[index].value = regexp_findname(re, re->pattern + start, end - start);
        re->offset = (re->pattern[end]) ? end + 1 : end;

        return index;

    }

    if ((c == 'p' || c == 'P') && re->pattern[re->offset] == '{')
    {

        unsigned int start = re->offset + 1;
        unsigned int end = start;

        while (re->pattern[end] && re->pattern[end] != '}')
            end++;

        re->nodes[index].type = RE_PROPERTY;
        re->nodes[index].value = propertyname(re->pattern + start, end - start);
        re->nodes[index].negated = c == 'P';
        re->offset = (re->pattern[end]) ? end + 1 : end;

        return index;

    }

    if (c != 'x' && c != 'u')
    {

        re->nodes[index].type = RE_CHAR;

        if (c == 'c' && ((re->pattern[re->offset] >= 'a' && re->pattern[re->offset] <= 'z') || (re->pattern[re->offset] >= 'A' && re->pattern[re->offset] <= 'Z')))
        {

            re->nodes[index].value = re->pattern[re->offset++] % 32;

            return index;

        }

        if (c == 'f' || c == 'v' || c == '0')
        {

            re->nodes[index].value = (c == 'f') ? '\f' : (c == 'v') ? '\v' : '\0';

            return index;

        }

        return reescape(re, index, c);

    }

    if (c == 'u' && re->pattern[re->offset] == '{')
    {

        re->offset++;
        codepoint = rehex(re, 6);

        if (re->pattern[re->offset] == '}')
            re->offset++;

    }

    else
    {

        codepoint = rehex(re, (c == 'x') ? 2 : 4);

    }

    count = utf8_write(bytes, 4, codepoint);
    re->nodes[index].type = RE_CHAR;
    re->nodes[index].value = (count) ? (unsigned char)bytes[0] : 0;

    for (i = 1, last = index; i < count; i++)
    {

        unsigned int byte = renew(re, RE_CHAR);

        if (!byte)
            break;

        re->nodes[byte].value = (unsigned char)bytes[i];
        re->nodes[last].next = byte;
        last = byte;

    }

    return index;

}

static unsigned int recompilelook(struct regexp *re)
{

    unsigned int look = renew(re, RE_LOOK);
    unsigned int alternative;

    if (!look)
        return 0;

    re->offset++;

    if (re->pattern[re->offset] == '<')
    {

        re->nodes[look].value = LOOK_BEHIND;
        re->offset++;

    }

    re->nodes[look].negated = re->pattern[re->offset++] == '!';
    re->nodes[look].child = recompilegroup(re, 0);

    for (alternative = (re->nodes[look].value == LOOK_BEHIND && re->nodes[look].child) ? re->nodes[re->nodes[look].child].child : 0; alternative; alternative = re->nodes[alternative].alternative)
    {

        unsigned int at = renew(re, RE_AT);
        unsigned int last = re->nodes[alternative].child;

        if (!at)
            break;

        if (!last)
        {

            re->nodes[alternative].child = at;

            continue;

        }

        while (re->nodes[last].next)
            last = re->nodes[last].next;

        re->nodes[last].next = at;

    }

    return look;

}

static unsigned int recompilesequence(struct regexp *re)
{

    unsigned int first = 0;
    unsigned int last = 0;

    while (!re->failed && re->pattern[re->offset] && re->pattern[re->offset] != '|' && re->pattern[re->offset] != ')')
    {

        char c = re->pattern[re->offset++];
        unsigned int index;

        if (c == '(')
        {

            unsigned int capture = 0;

            if (re->pattern[re->offset] == '?' && (re->pattern[re->offset + 1] == '=' || re->pattern[re->offset + 1] == '!' || (re->pattern[re->offset + 1] == '<' && (re->pattern[re->offset + 2] == '=' || re->pattern[re->offset + 2] == '!'))))
            {

                index = recompilelook(re);

            }

            else
            {

                if (re->pattern[re->offset] == '?' && re->pattern[re->offset + 1] == ':')
                {

                    re->offset += 2;

                }

                else if (re->pattern[re->offset] == '?' && re->pattern[re->offset + 1] == '<')
                {

                    unsigned int start = re->offset + 2;
                    unsigned int end = start;

                    while (re->pattern[end] && re->pattern[end] != '>')
                        end++;

                    if (re->pattern[end] != '>' || re->groups >= REGEXP_CAPTURES || re->namecount >= REGEXP_CAPTURES)
                    {

                        re->failed = 1;

                        break;

                    }

                    re->names[re->namecount].start = start;
                    re->names[re->namecount].length = end - start;
                    re->names[re->namecount].group = re->groups;
                    re->namecount++;
                    re->offset = end + 1;
                    capture = re->groups++;

                }

                else if (re->pattern[re->offset] == '?')
                {

                    re->failed = 1;

                    break;

                }

                else if (re->groups < REGEXP_CAPTURES)
                {

                    capture = re->groups++;

                }

                index = recompilegroup(re, capture);

            }

            if (re->pattern[re->offset] == ')')
                re->offset++;
            else
                re->failed = 1;

        }

        else
        {

            index = renew(re, RE_CHAR);

            if (!index)
                break;

            if (c == '.')
            {

                re->nodes[index].type = RE_ANY;

            }

            else if (c == '^' || c == '$')
            {

                re->nodes[index].type = (c == '^') ? RE_START : RE_END;

            }

            else if (c == '\\' && re->pattern[re->offset])
            {

                index = recompileescape(re, index);

            }

            else if (c == '[')
            {

                re->nodes[index].type = RE_CLASS;
                re->nodes[index].value = re->offset;

                if (re->pattern[re->offset] == '^')
                {

                    re->nodes[index].negated = 1;
                    re->offset++;

                }

                re->nodes[index].child = re->offset;

                while (re->pattern[re->offset] && re->pattern[re->offset] != ']')
                    re->offset += (re->pattern[re->offset] == '\\' && re->pattern[re->offset + 1]) ? 2 : 1;

                if (re->pattern[re->offset] == ']')
                    re->offset++;
                else
                    re->failed = 1;

            }

            else
            {

                re->nodes[index].value = (unsigned char)c;

            }

        }

        if (!index)
            break;

        requantifier(re, index);

        if (last)
            re->nodes[last].next = index;
        else
            first = index;

        for (last = index; re->nodes[last].type == RE_CHAR && re->nodes[last].next; last = re->nodes[last].next);

    }

    return first;

}

static unsigned int recompilegroup(struct regexp *re, unsigned int capture)
{

    unsigned int group = renew(re, RE_GROUP);
    unsigned int last = 0;

    if (!group)
        return 0;

    re->nodes[group].value = capture;

    while (!re->failed)
    {

        unsigned int alternative = renew(re, RE_ALTERNATIVE);

        if (!alternative)
            return 0;

        re->nodes[alternative].child = recompilesequence(re);

        if (last)
            re->nodes[last].alternative = alternative;
        else
            re->nodes[group].child = alternative;

        last = alternative;

        if (re->pattern[re->offset] != '|')
            break;

        re->offset++;

    }

    return group;

}

static char relower(char c)
{

    return (c >= 'A' && c <= 'Z') ? c + 32 : c;

}

static unsigned int iswordchar(char c)
{

    return cstring_isalpha(c) || cstring_isdigit(c) || c == '_';

}

static struct classitem reclassitem(char *pattern, unsigned int i)
{

    struct classitem item;
    char e;

    item.codepoint = (unsigned char)pattern[i];
    item.next = i + 1;
    item.escaped = 0;
    item.shorthand = 0;

    if (pattern[i] != '\\' || !pattern[i + 1])
        return item;

    e = pattern[i + 1];
    item.next = i + 2;
    item.escaped = 1;

    switch (e)
    {

    case 'd':
    case 'w':
    case 's':
    case 'D':
    case 'W':
    case 'S':
        item.shorthand = e;
        item.codepoint = 0;

        break;

    case 'p':
    case 'P':
        if (pattern[item.next] == '{')
        {

            unsigned int end = item.next + 1;

            while (pattern[end] && pattern[end] != '}')
                end++;

            item.shorthand = e;
            item.codepoint = propertyname(pattern + item.next + 1, end - item.next - 1);
            item.next = (pattern[end]) ? end + 1 : end;

        }

        else
        {

            item.codepoint = (unsigned char)e;
            item.escaped = 0;

        }

        break;

    case 'n':
        item.codepoint = '\n';

        break;

    case 't':
        item.codepoint = '\t';

        break;

    case 'r':
        item.codepoint = '\r';

        break;

    case 'f':
        item.codepoint = '\f';

        break;

    case 'v':
        item.codepoint = '\v';

        break;

    case 'b':
        item.codepoint = '\b';

        break;

    case '0':
        item.codepoint = 0;

        break;

    case 'x':
    case 'u':
        {

            unsigned int braced = e == 'u' && pattern[item.next] == '{';
            unsigned int digits = (braced) ? 6 : (e == 'x') ? 2 : 4;
            unsigned int start = item.next + braced;
            unsigned int k;

            for (k = 0, item.codepoint = 0; k < digits && hexdigit(pattern[start + k]) >= 0; k++)
                item.codepoint = item.codepoint * 16 + hexdigit(pattern[start + k]);

            if (!k || (!braced && k < digits))
            {

                item.codepoint = (unsigned char)e;

                break;

            }

            item.next = start + k + (braced && pattern[start + k] == '}');

        }

        break;

    default:
        item.codepoint = (unsigned char)e;
        item.escaped = 0;

        break;

    }

    return item;

}

static unsigned int reclass(struct regexp *re, struct regexp_node *node, char c)
{

    char *pattern = re->pattern;
    unsigned int byte = (unsigned char)c;
    unsigned int i = node->child;

    while (pattern[i] && pattern[i] != ']')
    {

        struct classitem low = reclassitem(pattern, i);
        struct classitem high;

        i = low.next;

        if (low.shorthand)
        {

            char e = low.shorthand;

            if ((e == 'd' && cstring_isdigit(c)) || (e == 'w' && iswordchar(c)) || (e == 's' && isspace(c)) || (e == 'D' && !cstring_isdigit(c)) || (e == 'W' && !iswordchar(c)) || (e == 'S' && !isspace(c)))
                return 1;

            if ((e == 'p' && isproperty(low.codepoint, c)) || (e == 'P' && !isproperty(low.codepoint, c)))
                return 1;

            continue;

        }

        high = low;

        if (pattern[i] == '-' && pattern[i + 1] && pattern[i + 1] != ']')
        {

            high = reclassitem(pattern, i + 1);

            if (high.shorthand)
                high = low;
            else
                i = high.next;

        }

        if ((low.escaped || high.escaped) && high.codepoint >= 0x80)
        {

            if (byte >= 0x80 && !(low.codepoint >= 0xD800 && high.codepoint <= 0xDFFF))
                return 1;

            if (low.codepoint >= 0x80)
                continue;

            high.codepoint = 0x7F;

        }

        if (byte >= low.codepoint && byte <= high.codepoint)
            return 1;

        if (re->ignorecase && high.codepoint < 0x80 && (unsigned char)relower(c) >= (unsigned char)relower(low.codepoint) && (unsigned char)relower(c) <= (unsigned char)relower(high.codepoint))
            return 1;

    }

    return 0;

}

static unsigned int rechar(struct regexp *re, struct regexp_node *node, char c)
{

    switch (node->type)
    {

    case RE_CHAR:
        return (re->ignorecase) ? relower(c) == relower((char)node->value) : c == (char)node->value;

    case RE_ANY:
        return c != '\n' || re->dotall;

    case RE_CLASS:
        return reclass(re, node, (re->ignorecase) ? relower(c) : c) != node->negated;

    case RE_DIGIT:
        return cstring_isdigit(c) != node->negated;

    case RE_WORD:
        return iswordchar(c) != node->negated;

    case RE_SPACE:
        return isspace(c) != node->negated;

    case RE_PROPERTY:
        return isproperty(node->value, c) != node->negated;

    }

    return 0;

}

static int rematch(struct regexp *re, unsigned int index, int position, struct frame *frame);

static int rerepeat(struct regexp *re, unsigned int index, int position, unsigned int count, struct frame *frame);

static int reone(struct regexp *re, unsigned int index, int position, unsigned int count, struct frame *frame)
{

    struct regexp_node *node = &re->nodes[index];
    unsigned int alternative;

    for (alternative = node->child; alternative; alternative = re->nodes[alternative].alternative)
    {

        struct regexp_capture saved[REGEXP_CAPTURES];
        struct frame inner;
        int result;

        buffer_copy(saved, re->captures, sizeof (struct regexp_capture) * REGEXP_CAPTURES);

        inner.node = index;
        inner.count = count;
        inner.start = position;
        inner.parent = frame;
        result = rematch(re, re->nodes[alternative].child, position, &inner);

        if (result >= 0)
            return result;

        buffer_copy(re->captures, saved, sizeof (struct regexp_capture) * REGEXP_CAPTURES);

    }

    return -1;

}

static int rerepeat(struct regexp *re, unsigned int index, int position, unsigned int count, struct frame *frame)
{

    struct regexp_node *node = &re->nodes[index];
    int result = -1;

    if (++re->steps > STEPLIMIT || re->depth >= DEPTH)
        return -1;

    re->depth++;

    if (node->type != RE_GROUP)
    {

        unsigned int most = count;

        while (most < node->max && position + (int)(most - count) < re->length && rechar(re, node, re->text[position + most - count]))
            most++;

        if (node->lazy)
        {

            for (; count <= most && result < 0; count++)
            {

                if (count >= node->min)
                    result = rematch(re, node->next, position, frame);

                position++;

            }

        }

        else
        {

            for (; most + 1 > count && result < 0; most--)
            {

                if (most >= node->min)
                    result = rematch(re, node->next, position + (int)(most - count), frame);

            }

        }

        re->depth--;

        return result;

    }

    if (!node->lazy && count < node->max)
        result = reone(re, index, position, count, frame);

    if (result < 0 && count >= node->min)
        result = rematch(re, node->next, position, frame);

    if (result < 0 && node->lazy && count < node->max)
        result = reone(re, index, position, count, frame);

    re->depth--;

    return result;

}

static int rebackref(struct regexp *re, struct regexp_node *node, int position)
{

    struct regexp_capture *capture = &re->captures[(node->value < REGEXP_CAPTURES) ? node->value : 0];
    int length = (capture->start >= 0 && node->value) ? capture->end - capture->start : 0;
    int i;

    if (position + length > re->length)
        return -1;

    for (i = 0; i < length; i++)
    {

        char a = re->text[capture->start + i];
        char b = re->text[position + i];

        if ((re->ignorecase) ? relower(a) != relower(b) : a != b)
            return -1;

    }

    return length;

}

static int rematch(struct regexp *re, unsigned int index, int position, struct frame *frame)
{

    struct regexp_node *node;

    if (!index)
    {

        struct regexp_node *group;

        if (!frame)
            return position;

        group = &re->nodes[frame->node];

        if (group->value || frame->node == 1)
        {

            re->captures[group->value].start = frame->start;
            re->captures[group->value].end = position;

        }

        if (position == frame->start)
            return (frame->count + 1 >= group->min) ? rematch(re, group->next, position, frame->parent) : -1;

        return rerepeat(re, frame->node, position, frame->count + 1, frame->parent);

    }

    node = &re->nodes[index];

    switch (node->type)
    {

    case RE_START:
        return (position == 0 || (re->multiline && re->text[position - 1] == '\n')) ? rematch(re, node->next, position, frame) : -1;

    case RE_END:
        return (position == re->length || (re->multiline && re->text[position] == '\n')) ? rematch(re, node->next, position, frame) : -1;

    case RE_AT:
        return (position == re->target) ? rematch(re, node->next, position, frame) : -1;

    case RE_BACKREF:
        {

            int length = rebackref(re, node, position);
            unsigned int most = 0;
            int result = -1;

            if (length < 0)
                return (node->min) ? -1 : rematch(re, node->next, position, frame);

            if (node->min == 1 && node->max == 1)
                return rematch(re, node->next, position + length, frame);

            if (!length)
                return rematch(re, node->next, position, frame);

            while (most < node->max && rebackref(re, node, position + (int)most * length) == length)
                most++;

            if (node->lazy)
            {

                unsigned int count;

                for (count = node->min; count <= most && result < 0; count++)
                    result = rematch(re, node->next, position + (int)count * length, frame);

            }

            else
            {

                for (; most + 1 > node->min && result < 0; most--)
                {

                    result = rematch(re, node->next, position + (int)most * length, frame);

                    if (!most)
                        break;

                }

            }

            return result;

        }

    case RE_LOOK:
        {

            int saved = re->target;
            int found = -1;
            int start;

            if (node->value == LOOK_BEHIND)
            {

                re->target = position;

                for (start = position; start >= 0 && found < 0 && re->steps <= STEPLIMIT; start--)
                    found = rematch(re, node->child, start, 0);

            }

            else
            {

                found = rematch(re, node->child, position, 0);

            }

            re->target = saved;

            return ((found >= 0) != node->negated) ? rematch(re, node->next, position, frame) : -1;

        }

    case RE_BOUNDARY:
    case RE_NOTBOUNDARY:
        {

            unsigned int before = position > 0 && iswordchar(re->text[position - 1]);
            unsigned int after = position < re->length && iswordchar(re->text[position]);

            return ((before != after) == (node->type == RE_BOUNDARY)) ? rematch(re, node->next, position, frame) : -1;

        }

    }

    return rerepeat(re, index, position, 0, frame);

}

unsigned int regexp_compile(struct regexp *re, char *pattern, unsigned int flags)
{

    re->pattern = pattern;
    re->offset = 0;
    re->failed = 0;
    re->groups = 1;
    re->nodecount = 1;
    re->ignorecase = (flags & REGEXP_IGNORECASE) != 0;
    re->multiline = (flags & REGEXP_MULTILINE) != 0;
    re->dotall = (flags & REGEXP_DOTALL) != 0;
    re->namecount = 0;
    re->target = -1;

    recompilegroup(re, 0);

    if (re->pattern[re->offset])
        re->failed = 1;

    return !re->failed;

}

int regexp_search(struct regexp *re, char *text, unsigned int length, int start)
{

    int position;

    re->text = text;
    re->length = length;
    re->steps = 0;
    re->depth = 0;

    for (position = start; position <= re->length; position++)
    {

        unsigned int i;

        for (i = 0; i < REGEXP_CAPTURES; i++)
        {

            re->captures[i].start = -1;
            re->captures[i].end = -1;

        }

        if (rematch(re, 1, position, 0) >= 0)
            return position;

        if (re->steps > STEPLIMIT)
            break;

    }

    return -1;

}

