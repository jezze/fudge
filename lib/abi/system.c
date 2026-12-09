#include <fudge.h>
#include "call.h"
#include "channel.h"
#include "fs.h"
#include "config.h"
#include "system.h"

#define ENTRYSIZE                       0x1000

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

static unsigned int readentry(char *path, char *device, char *key, char *out, unsigned int size)
{

    static char data[ENTRYSIZE];
    unsigned int count = system_feed(0, 0, data, ENTRYSIZE, "mq -query \".networks[device=%s]\" -format \"{type} {%s}\" %s", device, key, path);
    unsigned int length = buffer_findbyte(data, count, '\n');
    unsigned int typelength = buffer_findbyte(data, length, ' ');
    unsigned int valuelength;

    if (typelength == length)
        return ENTRY_NONE;

    valuelength = length - typelength - 1;

    if (valuelength < size)
        cstring_write_fmt(out, size, 0, "%w\\0", data + typelength + 1, &valuelength);

    return (typelength == 7 && buffer_match(data, "dynamic", 7)) ? ENTRY_DYNAMIC : ENTRY_STATIC;

}

unsigned int system_leasename(char *out, unsigned int size, char *device)
{

    unsigned int length = cstring_length(device);
    unsigned int slash = buffer_findbyte(device, length, '/');
    unsigned int rest = (slash < length) ? length - slash - 1 : 0;

    return cstring_write_fmt(out, size, 0, "lease-%w%w\\0", device, &slash, device + slash + 1, &rest);

}

static char *networkpath(void)
{

    char *state = CONFIG_STATEPATH "network.mq";
    unsigned int target = fs_auth(state);

    return (target && fs_walk(target, 0, state)) ? state : "initrd:data/config/network.mq";

}

char *system_address(char *device, char *value, char *key, char *out, unsigned int size)
{

    if (!cstring_length(value))
    {

        out[0] = '\0';

        if (readentry(networkpath(), device, key, out, size) == ENTRY_DYNAMIC)
        {

            char name[SYSTEM_LEASENAMESIZE];
            char lease[CONFIG_PATHSIZE];

            system_leasename(name, SYSTEM_LEASENAMESIZE, device);
            cstring_write_fmt(lease, CONFIG_PATHSIZE, 0, "%s%s.mq\\0", CONFIG_STATEPATH, name);
            readentry(lease, device, key, out, size);

        }

        return out;

    }

    return value;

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

