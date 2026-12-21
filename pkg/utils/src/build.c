#include <fudge.h>
#include <abi.h>

#define PATHSIZE                        1024
#define LINESIZE                        0x10000
#define WORDS                           2048
#define CHUNKSIZE                       0x1000

static struct message_path buildpath;
static unsigned int paths;
static unsigned int source;
static char line[LINESIZE];
static unsigned int linecount;
static unsigned int linenumber;
static unsigned int words[WORDS];
static unsigned int nwords;
static char chunk[CHUNKSIZE];

static unsigned int iswhite(char c)
{

    return c == ' ' || c == '\t' || c == '\r';

}

static unsigned int splitline(void)
{

    unsigned int i = 0;

    nwords = 0;

    while (i < linecount)
    {

        while (i < linecount && iswhite(line[i]))
            line[i++] = '\0';

        if (i == linecount)
            break;

        if (nwords == WORDS)
            return 0;

        words[nwords++] = i;

        while (i < linecount && !iswhite(line[i]))
            i++;

    }

    line[linecount] = '\0';

    return 1;

}

static unsigned int isoption(unsigned int index)
{

    return line[words[index]] == '-' && line[words[index] + 1] != '\0';

}

static unsigned int writeconfig(char *config)
{

    unsigned int count = cstring_write_fmt(config, MESSAGE_SIZE, 0, "{\n");
    unsigned int i;

    for (i = 1; i < nwords; i++)
    {

        if (!isoption(i))
            continue;

        if (i + 1 == nwords || buffer_findbyte(&line[words[i + 1]], cstring_length(&line[words[i + 1]]), '"') < cstring_length(&line[words[i + 1]]))
            return 0;

        count += cstring_write_fmt(config, MESSAGE_SIZE, count, "    %s \"%s\"\n", &line[words[i] + 1], &line[words[i + 1]]);
        i++;

    }

    count += cstring_write_fmt(config, MESSAGE_SIZE, count, "}\n");

    return (count < MESSAGE_SIZE - 1) ? count : 0;

}

static unsigned int waitfor(unsigned int target)
{

    struct message *message;

    while ((message = channel_poll(target, 0)))
    {

        struct message_status *status;

        switch (message->type)
        {

        case MESSAGE_TYPE_NOTIFY:
            channel_forward(source, message->type, message);

            break;

        case MESSAGE_TYPE_STATUS:
            status = message_validate(MESSAGE_TYPE_STATUS, message->data, message->length);

            return status && status->code == MESSAGE_STATUS_OK;

        }

    }

    return 0;

}

static unsigned int runline(void)
{

    if (splitline())
    {

        if (nwords && line[words[0]] != '#')
        {

            char config[MESSAGE_SIZE];
            char *program;
            unsigned int count;

            program = &line[words[0]];
            count = writeconfig(config);

            if (count)
            {

                unsigned int target;

                target = fs_spawn_command(program);

                if (target)
                {

                    unsigned int last = 0;
                    unsigned int i;

                    channel_send(target, MESSAGE_TYPE_CONFIG, count, config);
                    channel_send(target, MESSAGE_TYPE_MAIN, 0, 0);

                    for (i = 1; i < nwords; i++)
                    {

                        char absolute[PATHSIZE];

                        if (isoption(i))
                        {

                            i++;

                            continue;

                        }

                        fs_absolute(absolute, PATHSIZE, fs_getpwd(), &line[words[i]]);
                        channel_sendpath(target, absolute);

                        last = i;

                    }

                    channel_send(target, MESSAGE_TYPE_TERM, 0, 0);
                    channel_send_fmt(source, MESSAGE_TYPE_DATA, "%s %s\n", program, (last) ? &line[words[last]] : "");

                    if (!waitfor(target))
                    {

                        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Line %u: %s failed\n", &linenumber, program);

                        return 0;

                    }

                }

                else
                {

                    channel_notify(source, MESSAGE_NOTIFY_ERROR, "Line %u: command not found: %s\n", &linenumber, program);

                    return 0;

                }

            }

            else
            {

                channel_notify(source, MESSAGE_NOTIFY_ERROR, "Line %u: invalid options for %s\n", &linenumber, program);

                return 0;

            }

        }

    }

    else
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Line %u: too many words\n", &linenumber);

        return 0;

    }

    return 1;

}

static void build(void)
{

    unsigned int target = buildpath.target;
    unsigned int id = buildpath.id;

    if (id)
    {

        unsigned int offset = 0;
        unsigned int count;

        linecount = 0;
        linenumber = 1;

        while ((count = fs_read(target, id, chunk, CHUNKSIZE, offset)))
        {

            unsigned int i;

            for (i = 0; i < count; i++)
            {

                if (chunk[i] == '\n')
                {

                    if (!runline())
                        return;

                    linecount = 0;
                    linenumber++;

                }

                else if (linecount + 1 < LINESIZE)
                {

                    line[linecount++] = chunk[i];

                }

                else
                {

                    channel_notify(source, MESSAGE_NOTIFY_ERROR, "Line %u: too long\n", &linenumber);

                    return;

                }

            }

            offset += count;

        }

        if (linecount)
            runline();

    }

    else
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "File not found: %s\n", buildpath.path);

    }

}

static void onpath(struct message *message)
{

    struct message_path *path = message_validate(MESSAGE_TYPE_PATH, message->data, message->length);

    if (path)
    {

        if (!paths)
            buffer_copy(&buildpath, path, sizeof (struct message_path));

        paths++;

    }

}

static void onterm(struct message *message)
{

    source = message->source;

    if (paths == 1)
    {

        build();

    }

    else
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Usage: build <file>\n");

    }

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_PATH, onpath);
    channel_bind(MESSAGE_TYPE_TERM, onterm);

}

