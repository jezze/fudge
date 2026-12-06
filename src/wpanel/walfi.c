#include <fudge.h>
#include <abi.h>

#define TIMER_LOOKUP                    0
#define LOOKUPDELAY                     100
#define LOOKUPTRIES                     100
#define COMMANDSIZE                     1024

static unsigned int timer;

static unsigned int findwm(void)
{

    unsigned int i;

    for (i = 0; i < LOOKUPTRIES; i++)
    {

        unsigned int target = channel_lookup(config_getstring("wm-service"));
        struct message_timerrequest timerrequest;

        if (target)
            return target;

        timerrequest.id = TIMER_LOOKUP;
        timerrequest.ms = LOOKUPDELAY;
        timerrequest.repeat = 0;

        channel_send(timer, MESSAGE_TYPE_TIMERREQUEST, sizeof (struct message_timerrequest), &timerrequest);

        if (!channel_poll(timer, MESSAGE_TYPE_TIMEREXPIRE))
            return 0;

    }

    return 0;

}

static void onmain(struct message *message)
{

    char *alfi = config_getstring("alfi");
    unsigned int wm;

    if (!cstring_length(alfi))
        return;

    timer = channel_lookup(config_getstring("timer-service"));
    wm = (timer) ? findwm() : 0;

    if (wm)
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
        char output[COMMANDSIZE];
        char command[COMMANDSIZE];
        unsigned int count;
        unsigned int end;

        if (!kind || buffer_findbyte(data, kind, '"') < kind)
            return;

        count = system_feed(0, 0, output, COMMANDSIZE, "mq -query \".%w\" %s", data, &kind, config_getstring("commands"));
        end = buffer_findbyte(output, count, '\n');

        if (end && end < count)
        {

            cstring_write_fmt(command, COMMANDSIZE, 0, "%w\\0", output, &end);
            system_run(0, "%s &", command);

        }

    }

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_WMEVENT, onwmevent);

}

