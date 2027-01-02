#include <fudge.h>
#include "num.h"
#include "line.h"
#include "core.h"
#include "input.h"

#define FRAME_FILE                      0
#define FRAME_MACRO                     1
#define FRAME_REPEAT                    2
#define INPUT_EOF                       0x100
#define INPUT_END                       0xFFFFFFFF
#define COUNTERSIZE                     16

struct macro
{

    char name[INPUT_NAMESIZE];
    unsigned int length;
    char params[INPUT_PARAMSIZE];
    unsigned int paramstart[INPUT_PARAMS];
    unsigned int paramlength[INPUT_PARAMS];
    unsigned int defaultstart[INPUT_PARAMS];
    unsigned int defaultlength[INPUT_PARAMS];
    unsigned int nparams;
    unsigned int start;
    unsigned int end;

};

struct frame
{

    unsigned int type;
    unsigned int start;
    unsigned int offset;
    unsigned int end;
    unsigned int repeat;
    unsigned int macro;
    unsigned int argsframe;
    unsigned int counter;
    char args[INPUT_ARGSIZE];
    unsigned int argstart[INPUT_PARAMS];
    unsigned int arglength[INPUT_PARAMS];

};

static struct macro macros[INPUT_MACROS];
static unsigned int nmacros;
static struct frame frames[INPUT_FRAMES];
static unsigned int nframes;
static unsigned int linenumber;
static unsigned int counter;
static unsigned int incomment;
static char chunk[INPUT_CHUNKSIZE];
static unsigned int chunkoffset;
static unsigned int chunkcount;
static struct line raw;
static struct line substituted;

void input_start(void)
{

    struct frame *frame = &frames[0];

    nmacros = 0;
    nframes = 1;
    linenumber = 0;
    counter = 0;
    incomment = 0;
    chunkoffset = 0;
    chunkcount = 0;
    frame->type = FRAME_FILE;
    frame->start = 0;
    frame->offset = 0;
    frame->end = INPUT_END;
    frame->argsframe = INPUT_FRAMES;

}

unsigned int input_linenumber(void)
{

    return linenumber;

}

static unsigned int readchar(unsigned int offset)
{

    if (offset < chunkoffset || offset >= chunkoffset + chunkcount)
    {

        chunkoffset = offset;
        chunkcount = io_read(chunk, INPUT_CHUNKSIZE, offset);

        if (!chunkcount)
            return INPUT_EOF;

    }

    return (unsigned char)chunk[offset - chunkoffset];

}

static unsigned int readraw(struct frame *frame)
{

    raw.count = 0;

    if (frame->offset < frame->end)
    {

        unsigned int overflow = 0;

        while (frame->offset < frame->end)
        {

            unsigned int c = readchar(frame->offset);
            unsigned int index;
            unsigned int limit;

            if (c == INPUT_EOF)
            {

                frame->end = frame->offset;

                if (!raw.count)
                    return 0;

                break;

            }

            index = frame->offset - chunkoffset;
            limit = chunkcount;

            if (frame->end - chunkoffset < limit)
                limit = frame->end - chunkoffset;

            while (index < limit && chunk[index] != '\n')
            {

                if (raw.count < LINE_SIZE - 1)
                    raw.data[raw.count++] = chunk[index];
                else
                    overflow = 1;

                index++;

            }

            frame->offset = chunkoffset + index;

            if (index < limit)
            {

                frame->offset++;

                break;

            }

        }

        if (frame->type == FRAME_FILE)
            linenumber++;

        if (overflow)
            core_error("Line too long");

    }

    else
    {

        return 0;

    }

    return 1;

}

static void append(struct line *line, unsigned int c)
{

    if (line->count < LINE_SIZE - 1)
        line->data[line->count++] = c;
    else
        core_error("Line too long after macro expansion");

}

static unsigned int findparam(struct macro *macro, char *name, unsigned int length)
{

    unsigned int i;

    for (i = 0; i < macro->nparams; i++)
    {

        if (macro->paramlength[i] == length && buffer_match(&macro->params[macro->paramstart[i]], name, length))
            return i;

    }

    return INPUT_PARAMS;

}

static void substitute(struct frame *argsframe)
{

    struct macro *macro = &macros[argsframe->macro];
    unsigned int i = 0;

    substituted.count = 0;

    while (i < raw.count)
    {

        unsigned int c = (unsigned char)raw.data[i];

        if (c == '\\' && i + 1 < raw.count)
        {

            unsigned int n = (unsigned char)raw.data[i + 1];

            if (n == '@')
            {

                char value[COUNTERSIZE];
                unsigned int count = cstring_write_value(value, COUNTERSIZE, argsframe->counter, 10, 0, 0);
                unsigned int j;

                for (j = 0; j < count; j++)
                    append(&substituted, value[j]);

                i += 2;

                continue;

            }

            if (n == '(' && i + 2 < raw.count && raw.data[i + 2] == ')')
            {

                i += 3;

                continue;

            }

            if (line_isidentstart(n) || line_isdigit(n))
            {

                unsigned int start = i + 1;
                unsigned int end = start;
                unsigned int param;

                while (end < raw.count && line_isident((unsigned char)raw.data[end]))
                    end++;

                param = findparam(macro, &raw.data[start], end - start);

                if (param < INPUT_PARAMS)
                {

                    unsigned int j;

                    for (j = 0; j < argsframe->arglength[param]; j++)
                        append(&substituted, (unsigned char)argsframe->args[argsframe->argstart[param] + j]);

                    i = end;

                    continue;

                }

            }

        }

        append(&substituted, c);

        i++;

    }

}

static void clean(struct line *source, struct line *line)
{

    unsigned int comment = core_arch()->comment;
    unsigned int quoted = 0;
    unsigned int blank = 1;
    unsigned int i;

    line->count = 0;

    for (i = 0; i < source->count; i++)
    {

        unsigned int c = (unsigned char)source->data[i];
        unsigned int n = (i + 1 < source->count) ? (unsigned char)source->data[i + 1] : 0;

        if (incomment)
        {

            if (c == '*' && n == '/')
            {

                incomment = 0;
                i++;

            }

            continue;

        }

        if (quoted)
        {

            line->data[line->count++] = c;

            if (c == '\\' && n)
            {

                line->data[line->count++] = n;
                i++;

            }

            else if (c == '"')
            {

                quoted = 0;

            }

            continue;

        }

        if (c == '/' && n == '*')
        {

            incomment = 1;
            i++;

            continue;

        }

        if (c == comment || ((c == '/' || c == '#') && blank) || (c == '/' && n == '/'))
            break;

        if (c == '"')
            quoted = 1;

        if (c != ' ' && c != '\t')
            blank = 0;

        line->data[line->count++] = c;

    }

    line->offset = 0;
    line->end = 0;
    line->next = 0;

}

unsigned int input_next(struct line *line)
{

    while (nframes)
    {

        struct frame *frame = &frames[nframes - 1];

        if (readraw(frame))
        {

            if (frame->argsframe < INPUT_FRAMES)
            {

                substitute(&frames[frame->argsframe]);
                clean(&substituted, line);

            }

            else
            {

                clean(&raw, line);

            }

            return 1;

        }

        if (frame->type == FRAME_REPEAT && frame->repeat > 1)
        {

            frame->repeat--;
            frame->offset = frame->start;

            continue;

        }

        nframes--;

    }

    return 0;

}

static unsigned int firstword(char *word)
{

    unsigned int length = cstring_length(word);
    unsigned int i = 0;

    while (i < raw.count && (raw.data[i] == ' ' || raw.data[i] == '\t'))
        i++;

    if (raw.count - i < length || !buffer_match(&raw.data[i], word, length))
        return 0;

    return i + length == raw.count || !line_isident((unsigned char)raw.data[i + length]);

}

static unsigned int findend(char *open, char *close)
{

    struct frame *frame = &frames[nframes - 1];
    unsigned int depth = 1;

    while (1)
    {

        unsigned int start = frame->offset;

        if (!readraw(frame))
        {

            core_error("Missing end of block");

            return frame->offset;

        }

        if (firstword(open))
            depth++;

        if (firstword(close) && !--depth)
            return start;

    }

}

void input_definemacro(struct line *line)
{

    struct token name = line_ident(line);
    struct macro *macro;

    if (name.length)
    {

        if (name.length < INPUT_NAMESIZE)
        {

            unsigned int index;
            unsigned int used = 0;

            index = input_findmacro(line_text(line, name), name.length);

            if (index == INPUT_MACROS)
            {

                if (nmacros >= INPUT_MACROS)
                {

                    core_error("Too many macros");

                    return;

                }

                index = nmacros++;

            }

            macro = &macros[index];
            macro->nparams = 0;
            macro->length = name.length;

            buffer_copy(macro->name, line_text(line, name), name.length);

            while (!line_atend(line))
            {

                struct token param;

                line_accept(line, ',');

                param = line_ident(line);

                if (!param.length)
                {

                    core_error("Invalid macro parameter");

                    break;

                }

                if (macro->nparams >= INPUT_PARAMS || used + param.length > INPUT_PARAMSIZE)
                {

                    core_error("Too many macro parameters");

                    break;

                }

                buffer_copy(&macro->params[used], line_text(line, param), param.length);

                macro->paramstart[macro->nparams] = used;
                macro->paramlength[macro->nparams] = param.length;
                macro->defaultstart[macro->nparams] = 0;
                macro->defaultlength[macro->nparams] = 0;
                used += param.length;

                if (line_accept(line, ':'))
                    line_ident(line);

                if (line_accept(line, '='))
                {

                    unsigned int start;

                    line_skipspace(line);

                    start = line->offset;

                    while (line_peek(line) && line_peek(line) != ',' && line_peek(line) != ' ' && line_peek(line) != '\t')
                        line->offset++;

                    if (used + line->offset - start > INPUT_PARAMSIZE)
                    {

                        core_error("Macro default too long");

                        break;

                    }

                    buffer_copy(&macro->params[used], &line->data[start], line->offset - start);

                    macro->defaultstart[macro->nparams] = used;
                    macro->defaultlength[macro->nparams] = line->offset - start;
                    used += line->offset - start;

                }

                macro->nparams++;

            }

            macro->start = frames[nframes - 1].offset;
            macro->end = findend(".macro", ".endm");

        }

        else
        {

            core_error("Macro name too long");

        }

    }

    else
    {

        core_error("Missing macro name");

    }

}

unsigned int input_findmacro(char *name, unsigned int length)
{

    unsigned int i;

    for (i = 0; i < nmacros; i++)
    {

        if (macros[i].length == length && buffer_match(macros[i].name, name, length))
            return i;

    }

    return INPUT_MACROS;

}

static struct frame *push(unsigned int type, unsigned int start, unsigned int end)
{

    struct frame *frame;

    if (nframes < INPUT_FRAMES)
    {

        frame = &frames[nframes];
        frame->type = type;
        frame->start = start;
        frame->offset = start;
        frame->end = end;
        frame->repeat = 0;
        frame->argsframe = frames[nframes - 1].argsframe;
        nframes++;

    }

    else
    {

        core_error("Macro nesting too deep");

        return 0;

    }

    return frame;

}

void input_expand(unsigned int index, struct line *line)
{

    struct macro *macro = &macros[index];
    struct frame *frame = push(FRAME_MACRO, macro->start, macro->end);

    if (frame)
    {

        unsigned int used = 0;
        unsigned int i;

        frame->macro = index;
        frame->argsframe = nframes - 1;
        frame->counter = counter++;

        for (i = 0; i < macro->nparams; i++)
        {

            unsigned int depth = 0;
            unsigned int quoted = 0;
            unsigned int start;
            unsigned int end;

            line_skipspace(line);

            start = line->offset;

            while (line->offset < line->end)
            {

                unsigned int c = line_peek(line);

                if (quoted)
                {

                    if (c == '"')
                        quoted = 0;

                }

                else if (c == '"')
                {

                    quoted = 1;

                }

                else if (c == '(')
                {

                    depth++;

                }

                else if (c == ')' && depth)
                {

                    depth--;

                }

                else if (!depth && (c == ',' || ((c == ' ' || c == '\t') && macro->nparams > 1)))
                {

                    break;

                }

                line->offset++;

            }

            end = line->offset;

            while (end > start && (line->data[end - 1] == ' ' || line->data[end - 1] == '\t'))
                end--;

            line_skipspace(line);

            if (line_peek(line) == ',')
                line->offset++;

            if (end == start && macro->defaultlength[i])
            {

                start = 0;
                end = macro->defaultlength[i];

                if (used + end > INPUT_ARGSIZE)
                    break;

                buffer_copy(&frame->args[used], &macro->params[macro->defaultstart[i]], end);

            }

            else
            {

                if (used + end - start > INPUT_ARGSIZE)
                    break;

                buffer_copy(&frame->args[used], &line->data[start], end - start);

            }

            frame->argstart[i] = used;
            frame->arglength[i] = end - start;
            used += end - start;

        }

        if (i < macro->nparams)
            core_error("Macro arguments too long");

    }

}

void input_exitmacro(void)
{

    while (nframes > 1)
    {

        unsigned int type = frames[nframes - 1].type;

        nframes--;

        if (type == FRAME_MACRO)
            return;

    }

    core_error("Unexpected .exitm outside of macro");

}

void input_repeat(unsigned int count)
{

    unsigned int start = frames[nframes - 1].offset;
    unsigned int end = findend(".rept", ".endr");

    if (count)
    {

        struct frame *frame;

        frame = push(FRAME_REPEAT, start, end);

        if (frame)
            frame->repeat = count;

    }

}

void input_stop(void)
{

    nframes = 0;

}

