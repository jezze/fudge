#include <fudge.h>
#include <abi.h>

#define RULES_SIZE                      0x4000
#define RULES_NODES                     1024
#define PATHSIZE                        256

static char rules[RULES_SIZE];
static struct mq_node nodes[RULES_NODES];
static struct mq_document document;
static struct regexp regexp;

static unsigned int load(char *path)
{

    unsigned int target = fs_auth(path);
    unsigned int id = (target) ? fs_walk(target, 0, path) : 0;

    document.data = rules;
    document.count = 0;
    document.nodes = nodes;
    document.maxnodes = RULES_NODES;
    document.nnodes = 0;

    if (id)
    {

        document.count = fs_read_full(target, id, rules, RULES_SIZE, 0);

        if (document.count != RULES_SIZE && mq_parse(&document))
        {

            mq_terminate(&document);

        }

        else
        {

            return 0;

        }

    }

    else
    {

        return 0;

    }

    return 1;

}

static char *getfield(unsigned int rule, char *key)
{

    unsigned int id = mq_findchild(&document, rule, mq_maketext(key));

    return (mq_istyped(&document, id, MQ_NODE_SCALAR)) ? document.data + document.nodes[id].start + 1 : "";

}

static unsigned int expand(char *out, unsigned int size, char *command, char *data, unsigned int quote)
{

    unsigned int count = 0;
    unsigned int i;

    for (i = 0; command[i]; i++)
    {

        if (command[i] == '$' && command[i + 1] >= '0' && command[i + 1] <= '9')
        {

            struct regexp_capture *capture = &regexp.captures[command[i + 1] - '0'];
            unsigned int length = (capture->start >= 0 && capture->end > capture->start) ? capture->end - capture->start : 0;
            char *start = (length) ? data + capture->start : data;

            if (buffer_findbyte(start, length, '"') < length)
                return 0;

            count += cstring_write_fmt(out, size, count, (quote) ? "\"%w\"" : "%w", start, &length);
            i++;

        }

        else
        {

            count += buffer_write(out, size, command + i, 1, count);

        }

    }

    return (count < size) ? count : 0;

}

static unsigned int isfile(char *isfile, char *data)
{

    char name[PATHSIZE];
    char path[PATHSIZE];
    unsigned int count = expand(name, PATHSIZE - 1, isfile, data, 0);
    unsigned int target;

    if (count)
    {

        name[count] = '\0';

        if (fs_absolute(path, PATHSIZE, fs_getpwd(), name))
        {

            target = fs_auth(path);

        }

        else
        {

            return 0;

        }

    }

    else
    {

        return 0;

    }

    return target && fs_walk(target, 0, path);

}

static unsigned int matchrule(unsigned int source, unsigned int rule, char *data)
{

    char *match = getfield(rule, "match");

    if (regexp_compile(&regexp, match, 0))
    {

        if (regexp_search(&regexp, data, cstring_length(data), 0) < 0)
            return 0;

    }

    else
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Invalid regexp: %s\n", match);

        return 0;

    }

    return !cstring_length(getfield(rule, "isfile")) || isfile(getfield(rule, "isfile"), data);

}

static void run(unsigned int source, unsigned int rule, char *data)
{

    char command[MESSAGE_SIZE];
    unsigned int count = expand(command, MESSAGE_SIZE - 2, getfield(rule, "command"), data, 1);

    if (count)
        system_run(0, "%w &", command, &count);
    else
        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Could not expand command: %s\n", getfield(rule, "command"));

}

static void onmain(struct message *message)
{

    char *data = config_getstring("data");
    unsigned int list = cstring_match(config_getstring("mode"), "list");
    unsigned int index = config_getdecimal("index");
    unsigned int from = config_getdecimal("pwd-from");
    char pwd[MESSAGE_PATHSIZE];

    if (from && fs_requestpwd(from, pwd, MESSAGE_PATHSIZE))
        fs_setpwd(pwd);

    if (load(config_getstring("config")))
    {

        unsigned int plumb;

        plumb = mq_find(&document, "plumb");

        if (mq_istyped(&document, plumb, MQ_NODE_ARRAY))
        {

            unsigned int matches = 0;
            unsigned int rule;

            for (rule = plumb + 1; rule < document.nodes[plumb].next; rule = document.nodes[rule].next)
            {

                if (matchrule(message->source, rule, data))
                {

                    if (list)
                    {

                        channel_send_fmt(message->source, MESSAGE_TYPE_DATA, "%s\n", getfield(rule, "label"));

                    }

                    else if (matches == index)
                    {

                        run(message->source, rule, data);

                        return;

                    }

                    matches++;

                }

            }

            if (!list)
                channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "No rule matches: %s\n", data);

        }

        else
        {

            channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "No plumb rules in: %s\n", config_getstring("config"));

        }

    }

    else
    {

        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Could not load rules: %s\n", config_getstring("config"));

    }

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

