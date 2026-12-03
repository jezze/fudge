#include <fudge.h>
#include <abi.h>

#define DATASIZE                        256
#define REFRESHMS                       1000

struct usage
{

    unsigned int total;
    unsigned int used;
    unsigned int free;

};

static unsigned int wm;

static unsigned int getvalue(char *data, unsigned int count, char *key)
{

    unsigned int length = cstring_length(key);
    unsigned int offset = 0;

    while (offset < count)
    {

        char *line = data + offset;
        unsigned int linelength = buffer_findbyte(line, count - offset, '\n');

        if (linelength > length && buffer_match(line, key, length))
            return cstring_read_value(line + length, linelength - length, 10);

        offset += linelength + 1;

    }

    return 0;

}

static struct usage readusage(void)
{

    char data[DATASIZE];
    struct usage usage;
    unsigned int count = fs_read_path(option_getstring("memory"), data, DATASIZE);
    unsigned int kib = getvalue(data, count, "  pagesize: ") / 1024;

    usage.total = getvalue(data, count, "  total: ") * kib;
    usage.free = getvalue(data, count, "  free: ") * kib;
    usage.used = (usage.total > usage.free) ? usage.total - usage.free : 0;

    return usage;

}

static void sendsize(char *id, unsigned int kib)
{

    unsigned int whole = kib / 1024;
    unsigned int tenth = (kib % 1024) * 10 / 1024;

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= %s label \"%u.%u MiB\"\n", id, &whole, &tenth);

}

static void refresh(void)
{

    struct usage usage = readusage();
    unsigned int percent;

    if (!usage.total)
    {

        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= total label \"Unknown\"\n= used label \"Unknown\"\n= free label \"Unknown\"\n= percent label \"Unknown\"\n");

        return;

    }

    sendsize("total", usage.total);
    sendsize("used", usage.used);
    sendsize("free", usage.free);

    percent = usage.used * 100 / usage.total;

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= percent label \"%u%s\"\n", &percent, "%");

}

static void settimer(unsigned int timer, unsigned int ms)
{

    struct message_timerrequest timerrequest;

    timerrequest.id = 0;
    timerrequest.ms = ms;
    timerrequest.repeat = 1;

    channel_send(timer, MESSAGE_TYPE_TIMERREQUEST, sizeof (struct message_timerrequest), &timerrequest);

}

static void onmain(struct message *message)
{

    unsigned int timer = channel_lookup(option_getstring("timer-service"));

    wm = channel_lookup(option_getstring("wm-service"));

    if (wm)
    {

        char *alfi = "initrd:data/alfi/wmem.alfi";

        channel_send(wm, MESSAGE_TYPE_WMRENDERFILE, cstring_length_zero(alfi), alfi);
        refresh();

        if (timer)
            settimer(timer, REFRESHMS);

        channel_hold();

        if (timer)
            settimer(timer, 0);

        channel_send(wm, MESSAGE_TYPE_WMUNMAP, 0, 0);

    }

}

static void ontimerexpire(struct message *message)
{

    refresh();

}

void init(void)
{

    option_add("memory", "sysinfo:memory.mq");
    option_add("timer-service", "timer:0");
    option_add("wm-service", "wm");
    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_TIMEREXPIRE, ontimerexpire);

}

