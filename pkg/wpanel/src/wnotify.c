#include <fudge.h>
#include <abi.h>

#define TIMER_HIDE                      0
#define TEXTSIZE                        80
#define LEVELS                          5

static char *icons[LEVELS] = {"", "critical", "error", "warning", "info"};
static unsigned int wm;
static unsigned int timer;
static char last[TEXTSIZE];
static unsigned int lastcount;
static unsigned int lastlevel;
static unsigned int repeats;

static void settimer(unsigned int id, unsigned int ms)
{

    struct message_timerrequest timerrequest;

    timerrequest.id = id;
    timerrequest.ms = ms;
    timerrequest.repeat = 0;

    channel_send(timer, MESSAGE_TYPE_TIMERREQUEST, sizeof (struct message_timerrequest), &timerrequest);

}

static void onloginfo(struct message *message)
{

    struct message_loginfo *loginfo = message_validate(MESSAGE_TYPE_LOGINFO, message->data, message->length);

    if (loginfo && loginfo->level && loginfo->level < LEVELS)
    {

        if (loginfo->level <= config_getdecimal("level"))
        {

            char *data;
            unsigned int count;

            data = (char *)(loginfo + 1);
            count = loginfo->count;

            while (count && (data[count - 1] == '\n' || data[count - 1] == '\0'))
                count--;

            if (count)
            {

                char text[TEXTSIZE];
                unsigned int i;

                if (count > TEXTSIZE - 1)
                    count = TEXTSIZE - 1;

                /* quotes and control characters would break the wm line */
                for (i = 0; i < count; i++)
                    text[i] = (data[i] == '"') ? '\'' : ((unsigned char)data[i] < ' ') ? ' ' : data[i];

                if (count == lastcount && loginfo->level == lastlevel && buffer_match(text, last, count))
                {

                    repeats++;

                }

                else
                {

                    buffer_copy(last, text, count);

                    lastcount = count;
                    lastlevel = loginfo->level;
                    repeats = 1;

                }

                channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= notify-icon source \"%s\"\n", icons[lastlevel]);

                if (repeats > 1)
                    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= notify label \"%w (%u)\"\n= notify-panel display \"block\"\n", last, &lastcount, &repeats);
                else
                    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= notify label \"%w\"\n= notify-panel display \"block\"\n", last, &lastcount);

                settimer(TIMER_HIDE, config_getdecimal("timeout") * 1000);

            }

        }

    }

}

static void onmain(struct message *message)
{

    unsigned int log = channel_lookup(config_getstring("log-service"));

    wm = channel_lookup(config_getstring("wm-service"));
    timer = channel_lookup(config_getstring("timer-service"));

    if (wm && timer && log)
    {

        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "+ panel id \"notify-panel\" in \"panel-notify\" display \"none\" flow \"horizontal\" padding \"3\" spacing \"2\"\n+ icon id \"notify-icon\" in \"notify-panel\" source \"\"\n+ text id \"notify\" in \"notify-panel\" valign \"middle\" label \"\"\n");
        channel_send(log, MESSAGE_TYPE_LINK, 0, 0);
        channel_hold();
        channel_send(log, MESSAGE_TYPE_UNLINK, 0, 0);
        settimer(TIMER_HIDE, 0);
        channel_send(wm, MESSAGE_TYPE_WMUNMAP, 0, 0);

    }

}

static void ontimerexpire(struct message *message)
{

    struct message_timerexpire *timerexpire = message_validate(MESSAGE_TYPE_TIMEREXPIRE, message->data, message->length);

    if (timerexpire && timerexpire->id == TIMER_HIDE)
    {

        lastcount = 0;
        repeats = 0;

        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= notify-panel display \"none\"\n= notify label \"\"\n");

    }

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_LOGINFO, onloginfo);
    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_TIMEREXPIRE, ontimerexpire);

}

