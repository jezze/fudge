#include <fudge.h>
#include "line.h"

unsigned int line_isidentstart(unsigned int c)
{

    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || c == '.';

}

unsigned int line_isident(unsigned int c)
{

    return line_isidentstart(c) || line_isdigit(c) || c == '$';

}

unsigned int line_isdigit(unsigned int c)
{

    return c >= '0' && c <= '9';

}

unsigned int line_peek(struct line *line)
{

    return (line->offset < line->end) ? (unsigned char)line->data[line->offset] : 0;

}

unsigned int line_peekat(struct line *line, unsigned int index)
{

    return (line->offset + index < line->end) ? (unsigned char)line->data[line->offset + index] : 0;

}

void line_skipspace(struct line *line)
{

    while (line->offset < line->end && (line->data[line->offset] == ' ' || line->data[line->offset] == '\t' || line->data[line->offset] == '\r'))
        line->offset++;

}

unsigned int line_accept(struct line *line, unsigned int c)
{

    line_skipspace(line);

    if (line_peek(line) == c)
    {

        line->offset++;

    }

    else
    {

        return 0;

    }

    return 1;

}

unsigned int line_atend(struct line *line)
{

    line_skipspace(line);

    return line->offset >= line->end;

}

struct token line_ident(struct line *line)
{

    struct token token;

    line_skipspace(line);

    token.start = line->offset;
    token.length = 0;

    if (line_isidentstart(line_peek(line)))
    {

        while (line_isident(line_peek(line)))
            line->offset++;

        token.length = line->offset - token.start;

    }

    return token;

}

struct token line_word(struct line *line)
{

    struct token token;

    line_skipspace(line);

    token.start = line->offset;

    while (line_isident(line_peek(line)))
        line->offset++;

    token.length = line->offset - token.start;

    return token;

}

unsigned int line_match(struct line *line, struct token token, char *text)
{

    return token.length == cstring_length(text) && buffer_match(&line->data[token.start], text, token.length);

}

char *line_text(struct line *line, struct token token)
{

    return &line->data[token.start];

}

unsigned int line_nextstatement(struct line *line, unsigned int separator)
{

    if (line->next <= line->count)
    {

        unsigned int quoted = 0;
        unsigned int i;

        line->offset = line->next;

        for (i = line->offset; i < line->count; i++)
        {

            char c = line->data[i];

            if (quoted)
            {

                if (c == '\\' && i + 1 < line->count)
                    i++;
                else if (c == '"')
                    quoted = 0;

            }

            else if (c == '"')
            {

                quoted = 1;

            }

            else if (c == (char)separator)
            {

                break;

            }

        }

        line->end = i;
        line->next = i + 1;

    }

    else
    {

        return 0;

    }

    return 1;

}

struct token line_rest(struct line *line)
{

    struct token token;

    line_skipspace(line);

    token.start = line->offset;
    token.length = line->end - line->offset;

    while (token.length && (line->data[token.start + token.length - 1] == ' ' || line->data[token.start + token.length - 1] == '\t'))
        token.length--;

    return token;

}

