#include <fudge.h>
#include <abi.h>
#include "config.h"
#include "doomdef.h"
#include "doomstat.h"
#include "d_main.h"
#include "m_argv.h"
#include "m_misc.h"
#include "g_game.h"
#include "r_fps.h"
#include "r_demo.h"
#include "z_zone.h"
#include "i_main.h"
#include "i_system.h"
#include "i_sound.h"
#include "lprintf.h"
#include "cybermind.h"
#include "e6y.h"
#include "glue.h"

#define EXITS                           32
#define ARGUMENTS                       16
#define ARGUMENTSIZE                    256
#define TIMERID                         1
#define CALIBRATETICKS                  12

int realtic_clock_rate = 100;
int endoom_mode;
int (*I_GetTime)(void);
static void (*exits[EXITS])(void);
static unsigned int nexits;
static int has_exited;
static int64_t scale = 1 << 24;
static unsigned int source;
static unsigned int timer;
static unsigned int timerhz = 60;
static uint64_t tscbase;
static uint64_t tscperms;
static unsigned int msbase;
static unsigned int closed;
static char *arguments[ARGUMENTS];
static char values[ARGUMENTSIZE];
static unsigned int valuesoffset;

static int gettimescaled(void)
{

    return (int)((int64_t)I_GetTime_RealTime() * scale >> 24);

}

static int gettimefast(void)
{

    static int fasttic;

    return fasttic++;

}

static void settime(void)
{

    if (fastdemo)
    {

        I_GetTime = gettimefast;

    }

    else if (realtic_clock_rate != 100)
    {

        scale = ((int64_t)realtic_clock_rate << 24) / 100;
        I_GetTime = gettimescaled;

    }

    else
    {

        I_GetTime = I_GetTime_RealTime;

    }

}

void I_Init(void)
{

    settime();

    if (!(nomusicparm && nosfxparm))
        I_InitSound();

    R_InitInterpolation();

}

void I_Init2(void)
{

    settime();
    R_InitInterpolation();

    force_singletics_to = gametic + BACKUPTICS;

}

static unsigned int getcounter(void)
{

    struct message_timerinfo timerinfo;

    if (timer && channel_request(timer, MESSAGE_TYPE_INFO, 0, 0, MESSAGE_TYPE_TIMERINFO, sizeof (struct message_timerinfo), &timerinfo))
    {

        if (timerinfo.hz)
            timerhz = timerinfo.hz;

    }

    else
    {

        return 0;

    }

    return timerinfo.counter;

}

/* the timer's counter, asked for when needed so no ticks pile up in the mailbox; it moves in steps of the timer's hz */
unsigned int I_GetTimerMs(void)
{

    return (uint64_t)getcounter() * 1000 / timerhz;

}

/* 0 where there is no time stamp counter, so the clock stays the timer's */
static uint64_t readtsc(void)
{

#if defined(__i386__) || defined(__x86_64__)
    unsigned int low;
    unsigned int high;

    __asm__ __volatile__ ("rdtsc" : "=a" (low), "=d" (high));

    return ((uint64_t)high << 32) | low;
#else
    return 0;
#endif

}

static unsigned int waitedge(void)
{

    unsigned int counter = getcounter();
    unsigned int next;

    while ((next = getcounter()) == counter);

    return next;

}

/* the cpu's time stamp counter is measured against the timer over CALIBRATETICKS ticks, from one tick's edge to another's */
static void calibrate(void)
{

    unsigned int counter0 = waitedge();
    uint64_t tsc0 = readtsc();
    unsigned int counter1;
    uint64_t tsc1;

    I_uSleep((unsigned long)CALIBRATETICKS * 1000000 / timerhz);

    counter1 = waitedge();
    tsc1 = readtsc();

    if (counter1 > counter0 && tsc1 > tsc0)
    {

        tscbase = tsc0;
        msbase = (uint64_t)counter0 * 1000 / timerhz;
        tscperms = (tsc1 - tsc0) * timerhz / ((uint64_t)(counter1 - counter0) * 1000);

    }

}

/* the game's clock: milliseconds from the time stamp counter once it is measured, so frames and interpolation are not held to the timer's steps */
unsigned int SDL_GetTicks(void)
{

    if (!tscperms)
        return I_GetTimerMs();

    return msbase + (readtsc() - tscbase) / tscperms;

}

/* a sleep takes messages, keys among them, until the timer expires */
void I_uSleep(unsigned long usecs)
{

    struct message_timerrequest timerrequest;

    I_UpdateSound();

    timerrequest.id = TIMERID;
    timerrequest.ms = (usecs < 1000) ? 1 : usecs / 1000;
    timerrequest.repeat = 0;

    if (!closed && channel_send(timer, MESSAGE_TYPE_TIMERREQUEST, sizeof (struct message_timerrequest), &timerrequest))
    {

        if (!channel_poll(timer, MESSAGE_TYPE_TIMEREXPIRE))
        {

            closed = 1;

            I_SafeExit(0);

        }

    }

}

int atexit(void (*function)(void))
{

    if (nexits != EXITS)
    {

        exits[nexits++] = function;

    }

    else
    {

        return -1;

    }

    return 0;

}

void exit(int status)
{

    while (nexits)
        exits[--nexits]();

    port_destroy();

    if (status && source)
        channel_notify(source, MESSAGE_NOTIFY_ERROR, "%s", port_lasterror());

    call_despawn(channel_exit());

    for (;;);

}

void abort(void)
{

    exit(1);

}

void I_SafeExit(int rc)
{

    if (!has_exited)
    {

        has_exited = rc ? 2 : 1;

        exit(rc);

    }

}

static void quit(void)
{

    if (!has_exited)
        has_exited = 1;

    if (has_exited == 1)
    {

        I_ShutdownRecording();

        if (demorecording)
            G_CheckDemoStatus();

        M_SaveDefaults();
        I_DemoExShutdown();

        if (dump_things)
            cyb_DumpEnd(dumpFile);

    }

}

/* the options become the game's own command line, a value with spaces as several arguments */
static void addargument(char *name, char *option)
{

    char *value = config_getstring(option);

    if (cstring_length(value) && myargc + 1 < ARGUMENTS && valuesoffset + cstring_length(value) + 1 <= ARGUMENTSIZE)
    {

        char *token;

        arguments[myargc++] = name;
        token = strtok(strcpy(values + valuesoffset, value), " ");
        valuesoffset += cstring_length(value) + 1;

        for (; token && myargc < ARGUMENTS; token = strtok(NULL, " "))
            arguments[myargc++] = token;

    }

}

static void onmain(struct message *message)
{

    source = message->source;
    timer = channel_lookup(config_getstring("timer-service"));

    if (timer)
    {

        if (port_init(config_getstring("data")))
        {

            calibrate();
            I_SetDataDir(config_getstring("data"));

            arguments[0] = "doom";
            myargc = 1;

            addargument("-iwad", "iwad");
            addargument("-file", "file");
            addargument("-warp", "warp");
            addargument("-skill", "skill");
            addargument("-save", "save");

            myargv = arguments;

            ParamsMatchingCheck();
            M_LoadDefaults();
            atexit(Z_Close);
            Z_Init();
            atexit(quit);
            D_DoomMain();
            I_SafeExit(0);

        }

        else
        {

            channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "No mem: file could be mapped\n");
            channel_close();

        }

    }

    else
    {

        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Could not find the timer service\n");
        channel_close();

    }

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

