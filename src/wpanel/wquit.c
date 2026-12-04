#include <fudge.h>
#include <abi.h>

#define TIMER_LOOKUP                    0
#define LOOKUPDELAY                     100
#define LOOKUPTRIES                     100

static unsigned int timer;
static unsigned int shown;

static unsigned int findwm(void)
{

    unsigned int i;

    for (i = 0; i < LOOKUPTRIES; i++)
    {

        unsigned int target = channel_lookup(option_getstring("wm-service"));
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

static void openwindow(unsigned int wm)
{

    if (!shown)
        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "+ window id \"window\" label \"Quit\" flow \"vertical-stretch\" onclose \"close\"\n+ panel id \"base\" in \"window\" flow \"vertical-stretch\" padding \"2\" spacing \"2\" span \"1\"\n+ layout id \"buttons\" in \"base\" flow \"horizontal-stretch\" spacing \"2\"\n+ button in \"buttons\" label \"Reboot\" span \"1\" onclick \"reboot\"\n+ button in \"buttons\" label \"Shutdown\" span \"1\" onclick \"shutdown\"\n");

    shown = 1;

}

static void closewindow(unsigned int wm)
{

    if (shown)
        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "- window\n");

    shown = 0;

}

static void power(unsigned int event)
{

    unsigned int target = channel_lookup(option_getstring("power-service"));

    if (target)
        channel_send(target, event, 0, 0);

}

static void onmain(struct message *message)
{

    unsigned int wm;

    timer = channel_lookup(option_getstring("timer-service"));
    wm = (timer) ? findwm() : 0;

    if (wm)
    {

        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "+ panel id \"quit-panel\" in \"panel-quit\" padding \"3\"\n+ icon in \"quit-panel\" source \"power\" onclick \"open\"\n");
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

        if (line_iskind(data, length, "open"))
            openwindow(message->source);
        else if (line_iskind(data, length, "close"))
            closewindow(message->source);
        else if (line_iskind(data, length, "reboot"))
            power(MESSAGE_TYPE_REBOOT);
        else if (line_iskind(data, length, "shutdown"))
            power(MESSAGE_TYPE_POWEROFF);

    }

}

void init(void)
{

    option_add("wm-service", "wm");
    option_add("timer-service", "timer/0");
    option_add("power-service", "power/0");
    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_WMEVENT, onwmevent);

}

