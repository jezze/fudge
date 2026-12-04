#include <fudge.h>
#include <abi.h>

#define TIMER_CLOCK                     0
#define TIMER_LOOKUP                    1
#define LOOKUPDELAY                     100
#define LOOKUPTRIES                     100

static unsigned int wm;
static unsigned int clock;
static unsigned int timer;

static void settimer(unsigned int id, unsigned int ms)
{

    struct message_timerrequest timerrequest;

    timerrequest.id = id;
    timerrequest.ms = ms;
    timerrequest.repeat = 0;

    channel_send(timer, MESSAGE_TYPE_TIMERREQUEST, sizeof (struct message_timerrequest), &timerrequest);

}

static unsigned int findwm(void)
{

    unsigned int i;

    for (i = 0; i < LOOKUPTRIES; i++)
    {

        unsigned int target = channel_lookup(option_getstring("wm-service"));

        if (target)
            return target;

        settimer(TIMER_LOOKUP, LOOKUPDELAY);

        if (!channel_poll(timer, MESSAGE_TYPE_TIMEREXPIRE))
            return 0;

    }

    return 0;

}

static void showclock(void)
{

    struct message_clockinfo clockinfo;

    if (channel_request(clock, MESSAGE_TYPE_INFO, 0, 0, MESSAGE_TYPE_CLOCKINFO, sizeof (struct message_clockinfo), &clockinfo))
    {

        unsigned char hours = (clockinfo.hours % 12) ? clockinfo.hours % 12 : 12;

        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= clock label \"%2c:%2c %s\"\n", &hours, &clockinfo.minutes, (clockinfo.hours < 12) ? "AM" : "PM");
        settimer(TIMER_CLOCK, (60 - ((clockinfo.seconds < 59) ? clockinfo.seconds : 59)) * 1000);

    }

}

static void onmain(struct message *message)
{

    clock = channel_lookup(option_getstring("clock-service"));
    timer = channel_lookup(option_getstring("timer-service"));

    if (clock && timer)
        wm = findwm();

    if (wm)
    {

        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "+ panel id \"clock-panel\" in \"panel-clock\" padding \"3\"\n+ text id \"clock\" in \"clock-panel\" label \"--:-- --\"\n");
        showclock();
        channel_hold();
        settimer(TIMER_CLOCK, 0);
        channel_send(wm, MESSAGE_TYPE_WMUNMAP, 0, 0);

    }

}

static void ontimerexpire(struct message *message)
{

    struct message_timerexpire *timerexpire = message_validate(MESSAGE_TYPE_TIMEREXPIRE, message->data, message->length);

    if (timerexpire && timerexpire->id == TIMER_CLOCK)
        showclock();

}

void init(void)
{

    option_add("wm-service", "wm");
    option_add("clock-service", "clock/0");
    option_add("timer-service", "timer/0");
    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_TIMEREXPIRE, ontimerexpire);

}

