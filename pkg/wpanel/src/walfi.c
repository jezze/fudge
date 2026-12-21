#include <fudge.h>
#include <abi.h>

#define COMMANDSIZE                     1024

static void onmain(struct message *message)
{

    char *alfi = config_getstring("alfi");
    unsigned int wm = channel_lookup(config_getstring("wm-service"));

    if (wm && cstring_length(alfi))
    {

        channel_send(wm, MESSAGE_TYPE_WMRENDERFILE, cstring_length_zero(alfi), alfi);
        channel_hold();
        channel_send(wm, MESSAGE_TYPE_WMUNMAP, 0, 0);

    }

}

static void onwmevent(struct message *message)
{

    struct message_wmevent *event = message_validate(MESSAGE_TYPE_WMEVENT, message->data, message->length);

    if (event)
    {

        char *data = (char *)(event + 1);
        unsigned int length = buffer_findbyte(data, event->length - 1, '\n');
        unsigned int kind = buffer_findbyte(data, length, ' ');

        if (kind && buffer_findbyte(data, kind, '"') >= kind)
        {

            char output[COMMANDSIZE];
            char command[COMMANDSIZE];
            unsigned int count;
            unsigned int end;

            count = system_feed(0, 0, output, COMMANDSIZE, "mq -query \".%w\" %s", data, &kind, config_getstring("commands"));
            end = buffer_findbyte(output, count, '\n');

            if (end && end < count)
            {

                cstring_write_fmt(command, COMMANDSIZE, 0, "%w\\0", output, &end);
                system_run(0, "%s &", command);

            }

        }

    }

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_WMEVENT, onwmevent);

}

