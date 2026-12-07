#include <fudge.h>
#include <abi.h>

#define PATTERNSIZE                     1024

static char line[MESSAGE_SIZE];
static unsigned int linecount;
static struct regexp regexp;
static char pattern[PATTERNSIZE];
static unsigned int hasregexp;

static void checkline(unsigned int source)
{

    char *prefix = config_getstring("prefix");
    char *substr = config_getstring("substr");
    unsigned int prefixcount = cstring_length(prefix);
    unsigned int substrcount = cstring_length(substr);
    unsigned int match = prefixcount && prefixcount <= linecount && buffer_match(line, prefix, prefixcount);
    unsigned int i;

    for (i = 0; !match && substrcount && i + substrcount <= linecount; i++)
        match = buffer_match(line + i, substr, substrcount);

    /* the line ends before its newline so $ matches at the end of it */
    if (!match && hasregexp)
        match = regexp_search(&regexp, line, (linecount && (line[linecount - 1] == '\n' || line[linecount - 1] == '\0')) ? linecount - 1 : linecount, 0) >= 0;

    if (match)
        channel_send(source, MESSAGE_TYPE_DATA, linecount, line);

    linecount = 0;

}

static void check(unsigned int source, struct message *message)
{

    unsigned char *b = message->data;
    unsigned int i;

    for (i = 0; i < message->length; i++)
    {

        line[linecount++] = b[i];

        if (b[i] == '\n' || b[i] == '\0' || linecount == MESSAGE_SIZE - 1)
            checkline(source);

    }

}

static void flush(unsigned int source)
{

    if (linecount)
    {

        line[linecount++] = '\n';

        checkline(source);

    }

}

static void onmain(struct message *message)
{

    char *value = config_getstring("regexp");

    /* the regexp points into its pattern while matching, so the pattern is kept apart from the config */
    hasregexp = cstring_length(value) > 0;

    if (hasregexp && (cstring_length(value) >= PATTERNSIZE || !cstring_write_fmt(pattern, PATTERNSIZE, 0, "%s\\0", value) || !regexp_compile(&regexp, pattern, 0)))
    {

        channel_send_fmt(message->source, MESSAGE_TYPE_ERROR, "Invalid regexp: %s\n", value);
        channel_close();

    }

}

static void ondata(struct message *message)
{

    check(message->source, message);

}

static void onpath(struct message *message)
{

    if (fs_read_each(message->source, message->data, check))
        flush(message->source);

}

static void onterm(struct message *message)
{

    flush(message->source);

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_DATA, ondata);
    channel_bind(MESSAGE_TYPE_PATH, onpath);
    channel_bind(MESSAGE_TYPE_TERM, onterm);

}

