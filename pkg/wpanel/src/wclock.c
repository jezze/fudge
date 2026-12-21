#include <fudge.h>
#include <abi.h>

#define TIMER_CLOCK                     0

static unsigned int wm;
static unsigned int clock;
static unsigned int timer;
static unsigned int config;

static void settimer(unsigned int id, unsigned int ms)
{

    struct message_timerrequest timerrequest;

    timerrequest.id = id;
    timerrequest.ms = ms;
    timerrequest.repeat = 0;

    channel_send(timer, MESSAGE_TYPE_TIMERREQUEST, sizeof (struct message_timerrequest), &timerrequest);

}

static unsigned int drawclock(void)
{

    struct message_clockinfo clockinfo;
    struct time_date date;

    if (channel_request(clock, MESSAGE_TYPE_INFO, 0, 0, MESSAGE_TYPE_CLOCKINFO, sizeof (struct message_clockinfo), &clockinfo))
    {

        unsigned int now;

        now = time_unixtime(clockinfo.year, clockinfo.month, clockinfo.day, clockinfo.hours, clockinfo.minutes, clockinfo.seconds);
        date = time_fromunix(now + time_offset(config_getstring("localization.timezone"), now));

        if (cstring_match(config_getstring("localization.clock"), "24"))
        {

            channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= clock label \"%2u:%2u\"\n", &date.hours, &date.minutes);

        }

        else
        {

            unsigned int hours = (date.hours % 12) ? date.hours % 12 : 12;

            channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= clock label \"%2u:%2u %s\"\n", &hours, &date.minutes, (date.hours < 12) ? "AM" : "PM");

        }

    }

    else
    {

        return 0;

    }

    return 60 - ((date.seconds < 59) ? date.seconds : 59);

}

static void showclock(void)
{

    unsigned int seconds = drawclock();

    if (seconds)
        settimer(TIMER_CLOCK, seconds * 1000);

}

static void onconfig(struct message *message)
{

    if (wm)
        drawclock();

}

static void onchange(struct message *message)
{

    if (message->source == config)
        channel_send(config, MESSAGE_TYPE_QUERYREQUEST, 0, 0);

}

static void onmain(struct message *message)
{

    wm = channel_lookup(config_getstring("wm-service"));
    clock = channel_lookup(config_getstring("clock-service"));
    timer = channel_lookup(config_getstring("timer-service"));
    config = channel_lookup(config_getstring("config-service"));

    if (wm && clock && timer)
    {

        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "+ panel id \"clock-panel\" in \"panel-clock\" padding \"3\"\n+ text id \"clock\" in \"clock-panel\" label \"--:-- --\"\n");
        showclock();

        if (config)
        {

            channel_send(config, MESSAGE_TYPE_LINK, cstring_length("wclock localization"), "wclock localization");
            channel_send(config, MESSAGE_TYPE_QUERYREQUEST, 0, 0);

        }

        channel_hold();

        if (config)
            channel_send(config, MESSAGE_TYPE_UNLINK, 0, 0);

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

    channel_bind(MESSAGE_TYPE_CHANGE, onchange);
    channel_bind(MESSAGE_TYPE_CONFIG, onconfig);
    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_TIMEREXPIRE, ontimerexpire);

}

