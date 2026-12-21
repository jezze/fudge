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

    if (!match && hasregexp)
        match = regexp_search(&regexp, line, (linecount && (line[linecount - 1] == '\n' || line[linecount - 1] == '\0')) ? linecount - 1 : linecount, 0) >= 0;

    if (match)
        channel_send(source, MESSAGE_TYPE_DATA, linecount, line);

    linecount = 0;

}

static void check(unsigned int source, unsigned char *b, unsigned int count)
{

    unsigned int i;

    for (i = 0; i < count; i++)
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

    hasregexp = cstring_length(value) > 0;

    if (hasregexp && (cstring_length(value) >= PATTERNSIZE || !cstring_write_fmt(pattern, PATTERNSIZE, 0, "%s\\0", value) || !regexp_compile(&regexp, pattern, 0)))
    {

        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Invalid regexp: %s\n", value);
        channel_close();

    }

}

static void ondata(struct message *message)
{

    check(message->source, message->data, message->length);

}

static void onpath(struct message *message)
{

    struct message_path *path = message_validate(MESSAGE_TYPE_PATH, message->data, message->length);

    if (path)
    {

        if (path->id)
        {

            unsigned char data[MESSAGE_SIZE];
            unsigned int offset;
            unsigned int count;

            for (offset = 0; (count = fs_read(path->target, path->id, data, MESSAGE_SIZE, offset)); offset += count)
                check(message->source, data, count);

            flush(message->source);

        }

        else
        {

            channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Path not found: %s\n", path->path);

        }

    }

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

