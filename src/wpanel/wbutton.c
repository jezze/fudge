#include <fudge.h>
#include <abi.h>

#define TIMER_LOOKUP                    0
#define LOOKUPDELAY                     100
#define LOOKUPTRIES                     100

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

static unsigned int isquotable(char *value)
{

    unsigned int length = cstring_length(value);

    return buffer_findbyte(value, length, '"') == length;

}

static void onmain(struct message *message)
{

    char *in = config_getstring("in");
    char *label = config_getstring("label");
    char *icon = config_getstring("icon");
    unsigned int wm;

    if (!cstring_length(in) || !isquotable(in) || !isquotable(label) || !isquotable(icon))
        return;

    timer = channel_lookup(config_getstring("timer-service"));
    wm = (timer) ? findwm() : 0;

    if (wm)
    {

        if (cstring_length(icon))
            channel_send_fmt(wm, MESSAGE_TYPE_DATA, "+ button in \"%s\" label \"%s\" source \"%s\" onclick \"run\"\n", in, label, icon);
        else
            channel_send_fmt(wm, MESSAGE_TYPE_DATA, "+ button in \"%s\" label \"%s\" onclick \"run\"\n", in, label);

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
        char *command = config_getstring("command");

        if (line_iskind(data, length, "run") && cstring_length(command))
            system_run(0, "%s &", command);

    }

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_WMEVENT, onwmevent);

}

