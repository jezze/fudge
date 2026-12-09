#include <fudge.h>
#include "call.h"
#include "channel.h"
#include "fs.h"
#include "config.h"
#include "system.h"

#define ADDRESSNODES                    128

static char addressdata[MESSAGE_SIZE];
static struct mq_node addressnodes[ADDRESSNODES];

static unsigned int start(char *command, unsigned int length, unsigned int input)
{

    unsigned int sh = config_spawn("initrd:bin/sh");

    if (sh)
    {

        unsigned int offset;

        channel_send_fmt(sh, MESSAGE_TYPE_CONFIG, "{ pwd \"%s\" input \"%u\" }", config_getstring("pwd"), &input);
        channel_send(sh, MESSAGE_TYPE_MAIN, 0, 0);

        for (offset = 0; offset < length; offset += MESSAGE_SIZE)
            channel_send(sh, MESSAGE_TYPE_DATA, (length - offset < MESSAGE_SIZE) ? length - offset : MESSAGE_SIZE, command + offset);

        channel_send(sh, MESSAGE_TYPE_DATA, 1, "\n");
        channel_send(sh, MESSAGE_TYPE_TERM, 0, 0);

    }

    return sh;

}

unsigned int system_runv(unsigned int target, char *fmt, void **args)
{

    char command[MESSAGE_SIZE];
    unsigned int sh;

    if (!target)
        target = channel_lookup("log");

    sh = start(command, cstring_write_fmtv(command, MESSAGE_SIZE, 0, fmt, args), 0);

    if (sh)
    {

        struct message *message;
        struct message_status *status;

        while ((message = channel_poll(sh, 0)))
        {

            switch (message->type)
            {

            case MESSAGE_TYPE_ERROR:
            case MESSAGE_TYPE_DATA:
                channel_forward(target, message->type, message);

                break;

            case MESSAGE_TYPE_STATUS:
                status = message_validate(MESSAGE_TYPE_STATUS, message->data, message->length);

                return status && status->code == MESSAGE_STATUS_OK;

            }

        }

    }

    return 0;

}

unsigned int system_feedv(void *input, unsigned int inputcount, void *output, unsigned int outputcount, char *fmt, void **args)
{

    char command[MESSAGE_SIZE];
    unsigned int sh = start(command, cstring_write_fmtv(command, MESSAGE_SIZE, 0, fmt, args), 1);
    unsigned int total = 0;

    if (sh)
    {

        char *data = input;
        struct message *message;
        unsigned int offset;

        for (offset = 0; offset < inputcount; offset += MESSAGE_SIZE)
            channel_send(sh, MESSAGE_TYPE_DATA, (inputcount - offset < MESSAGE_SIZE) ? inputcount - offset : MESSAGE_SIZE, data + offset);

        channel_send(sh, MESSAGE_TYPE_TERM, 0, 0);

        while ((message = channel_poll(sh, 0)))
        {

            switch (message->type)
            {

            case MESSAGE_TYPE_DATA:
                total += buffer_write(output, outputcount, message->data, message->length, total);

                break;

            case MESSAGE_TYPE_STATUS:
                return total;

            }

        }

    }

    return total;

}

static struct mq_text getscalar(struct mq_document *document, unsigned int parent, char *key)
{

    unsigned int id = mq_findchild(document, parent, mq_maketext(key));

    return (mq_istyped(document, id, MQ_NODE_SCALAR)) ? mq_gettext(document, id) : mq_maketext("");

}

static unsigned int readentry(unsigned int config, char *section, char *device, char *key, char *out, unsigned int size)
{

    struct mq_document document;
    struct message *message;
    unsigned int networks;
    unsigned int entry;

    document.data = addressdata;
    document.count = 0;
    document.nodes = addressnodes;
    document.maxnodes = ADDRESSNODES;

    channel_send(config, MESSAGE_TYPE_QUERYREQUEST, cstring_length(section), section);

    while ((message = channel_poll(config, 0)) && message->type == MESSAGE_TYPE_CONFIG)
        document.count = buffer_write(addressdata, MESSAGE_SIZE, message->data, message->length, 0);

    if (!document.count || !mq_parse(&document))
        return ENTRY_NONE;

    networks = mq_findchild(&document, mq_findchild(&document, 0, mq_maketext(section)), mq_maketext("networks"));

    if (!mq_istyped(&document, networks, MQ_NODE_ARRAY))
        return ENTRY_NONE;

    for (entry = networks + 1; entry < document.nodes[networks].next; entry = document.nodes[entry].next)
    {

        struct mq_text value = getscalar(&document, entry, key);

        if (!mq_matchtext(getscalar(&document, entry, "device"), mq_maketext(device)))
            continue;

        if (value.length < size)
            cstring_write_fmt(out, size, 0, "%w\\0", value.start, &value.length);

        return (mq_matchtext(getscalar(&document, entry, "type"), mq_maketext("dynamic"))) ? ENTRY_DYNAMIC : ENTRY_STATIC;

    }

    return ENTRY_NONE;

}

char *system_address(char *device, char *value, char *key, char *out, unsigned int size)
{

    unsigned int config;

    if (cstring_length(value))
        return value;

    out[0] = '\0';
    config = channel_lookup(config_getstring("config-service"));

    if (config && readentry(config, "network", device, key, out, size) == ENTRY_DYNAMIC)
        readentry(config, "lease", device, key, out, size);

    return out;

}

unsigned int system_unixtime(char *service)
{

    unsigned int clock = channel_lookup(service);

    if (clock)
    {

        struct message_clockinfo clockinfo;

        if (!channel_request(clock, MESSAGE_TYPE_INFO, 0, 0, MESSAGE_TYPE_CLOCKINFO, sizeof (struct message_clockinfo), &clockinfo))
            return 0;

        return time_unixtime(clockinfo.year, clockinfo.month, clockinfo.day, clockinfo.hours, clockinfo.minutes, clockinfo.seconds);

    }

    return 0;

}

unsigned int system_resolve(char *domain, char *address, unsigned int size)
{

    char answers[MESSAGE_SIZE];
    unsigned int count;
    unsigned int length = 0;
    unsigned int i;
    char *key;

    count = system_feed(0, 0, answers, MESSAGE_SIZE, "dns -domain %s queryresponse>&data", domain);

    for (i = 0; (key = buffer_tindex(answers, count, '\0', i)); i += 2)
    {

        if (cstring_match(key, "data"))
        {

            char *value = key + cstring_length_zero(key);

            length = buffer_write(address, size, value, cstring_length_zero(value), 0);

        }

    }

    return length;

}

