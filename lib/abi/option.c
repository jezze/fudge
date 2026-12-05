#include <fudge.h>
#include <hash.h>
#include "channel.h"
#include "option.h"

static struct option options[OPTION_MAX];

static struct option *find(unsigned int length, char *key)
{

    unsigned int keyhash = djb_hash(length, key);
    unsigned int i;

    for (i = 0; i < OPTION_MAX; i++)
    {

        struct option *option = &options[i];

        if (option->keyhash == keyhash)
            return option;

    }

    return 0;

}

static struct option *findfree(void)
{

    unsigned int i;

    for (i = 0; i < OPTION_MAX; i++)
    {

        struct option *option = &options[i];

        if (!option->keyhash)
            return option;

    }

    return 0;

}

static unsigned int setvalue(struct option *option, unsigned int length, char *value)
{

    if (length >= OPTION_VALUESIZE)
        return 0;

    buffer_copy(option->value, value, length);

    option->value[length] = '\0';

    return 1;

}

int option_getdecimal(char *key)
{

    struct option *option = find(cstring_length(key), key);

    return (option) ? cstring_read_value(option->value, cstring_length(option->value), 10) : 0;

}

char *option_getstring(char *key)
{

    struct option *option = find(cstring_length(key), key);

    return (option) ? option->value : 0;

}

unsigned int option_setstring(char *key, char *value)
{

    struct option *option = find(cstring_length(key), key);

    return (option) ? setvalue(option, cstring_length(value), value) : 0;

}

void option_add(char *key, char *value)
{

    struct option *option = findfree();

    if (option)
    {

        option->keyhash = djb_hash(cstring_length(key), key);

        setvalue(option, cstring_length(value), value);

    }

}

unsigned int option_config(struct message *message)
{

    char *line = message->data;
    unsigned int length = buffer_findbyte(line, message->length, '\n');
    char *key = line + 7;
    unsigned int keylength;
    struct option *option;

    /* one line, option key "value"; any other config is left to the caller */
    if (!line_iskind(line, length, "option"))
        return 0;

    keylength = (length > 7) ? buffer_findbyte(key, length - 7, ' ') : 0;

    if (!keylength || length < 7 + keylength + 3 || key[keylength + 1] != '"' || line[length - 1] != '"')
    {

        channel_send_fmt(message->source, MESSAGE_TYPE_ERROR, "Malformed option\n");

        return 1;

    }

    option = find(keylength, key);

    if (!option)
        channel_send_fmt(message->source, MESSAGE_TYPE_ERROR, "Unrecognized option: %w\n", key, &keylength);
    else if (!setvalue(option, length - 7 - keylength - 3, key + keylength + 2))
        channel_send_fmt(message->source, MESSAGE_TYPE_ERROR, "Option too long: %w\n", key, &keylength);

    return 1;

}

