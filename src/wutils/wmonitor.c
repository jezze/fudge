#include <fudge.h>
#include <abi.h>

#define DATASIZE                        256
#define CORESSIZE                       0x4000
#define DEFAULTINTERVAL                 1000
#define MININTERVAL                     100
#define CPUS                            256
#define DISKS                           8
#define SCALELIMIT                      0x01000000
#define GLITCHLIMIT                     0x80000000
#define MIB                             0x100000
#define SERVICENAMESIZE                 64
#define SPEEDSIZE                       32
#define AREAS                           3
#define AREA_CPU                        0
#define AREA_MEMORY                     1
#define AREA_DISK                       2

struct usage
{

    unsigned int total;
    unsigned int used;
    unsigned int free;

};

struct sample
{

    unsigned int busy;
    unsigned int idle;

};

struct disksample
{

    struct sample usage;
    unsigned int readbytes;
    unsigned int writebytes;
    unsigned int seen;

};

static char *arealabels[AREAS] = {"CPU", "Memory", "Disk"};
static char *areaids[AREAS] = {"cpu", "memory", "disk"};
static char cores[CORESSIZE];
static struct sample cpusamples[CPUS];
static struct disksample disksamples[DISKS];
static unsigned int showncpus;
static unsigned int showndisks;
static char out[MESSAGE_SIZE];
static unsigned int outcount;
static unsigned int wm;
static unsigned int config;
static unsigned int timer;
static unsigned int interval = DEFAULTINTERVAL;
static unsigned int area;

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

static unsigned int readkey(char *line, unsigned int length, char *key)
{

    unsigned int keylength = cstring_length(key);

    return cstring_read_value(line + keylength, length - keylength, 10);

}

static unsigned int iskey(char *line, unsigned int length, char *key)
{

    unsigned int keylength = cstring_length(key);

    return length > keylength && buffer_match(line, key, keylength);

}

static unsigned int measure(struct sample *sample, unsigned int busy, unsigned int idle)
{

    unsigned int busydelta = busy - sample->busy;
    unsigned int idledelta = idle - sample->idle;
    unsigned int total;

    sample->busy = busy;
    sample->idle = idle;

    /* a counter that went backwards was read halfway through an update */
    if (busydelta >= GLITCHLIMIT || idledelta >= GLITCHLIMIT)
        return 0;

    total = busydelta + idledelta;

    while (total >= SCALELIMIT)
    {

        busydelta >>= 1;
        total >>= 1;

    }

    return (total) ? busydelta * 100 / total : 0;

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

static void flush(void)
{

    if (outcount)
        channel_send(wm, MESSAGE_TYPE_DATA, outcount, out);

    outcount = 0;

}

static void reserve(void)
{

    if (outcount + 256 > MESSAGE_SIZE)
        flush();

}

static void addsize(char *id, unsigned int kib)
{

    unsigned int whole = kib / 1024;
    unsigned int tenth = (kib % 1024) * 10 / 1024;

    reserve();

    outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "= %s label \"%u.%u MiB\"\n", id, &whole, &tenth);

}

/* records are updated in place by key and only the extra ones removed, as unsetting a whole set scrolls its box back to the top */
static unsigned int removestale(char *set, unsigned int count, unsigned int shown)
{

    unsigned int key;

    for (key = count; key < shown; key++)
    {

        reserve();

        outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "@- %s %u\n", set, &key);

    }

    return count;

}

static void refreshcpu(void)
{

    unsigned int count = fs_read_path(option_getstring("cores"), cores, CORESSIZE);
    unsigned int offset = 0;
    unsigned int ncpus = 0;
    unsigned int core = 0;
    unsigned int busy = 0;

    while (offset < count)
    {

        char *line = cores + offset;
        unsigned int linelength = buffer_findbyte(line, count - offset, '\n');

        if (iskey(line, linelength, "      id: "))
            core = readkey(line, linelength, "      id: ");

        if (iskey(line, linelength, "      busy: "))
            busy = readkey(line, linelength, "      busy: ");

        /* idle is the last value of a core */
        if (iskey(line, linelength, "      idle: ") && core < CPUS)
        {

            unsigned int usage = measure(&cpusamples[core], busy, readkey(line, linelength, "      idle: "));

            reserve();

            outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "@ cpus %u core \"%u\" usage \"%u\"\n", &ncpus, &core, &usage);

            ncpus++;

        }

        offset += linelength + 1;

    }

    showncpus = removestale("cpus", ncpus, showncpus);

}

static void refreshmemory(void)
{

    struct usage usage = readusage();
    unsigned int percent;

    if (!usage.total)
    {

        reserve();

        outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "= total label \"Unknown\"\n= used label \"Unknown\"\n= free label \"Unknown\"\n= percent label \"Unknown\"\n");

        return;

    }

    addsize("total", usage.total);
    addsize("used", usage.used);
    addsize("free", usage.free);

    percent = usage.used * 100 / usage.total;

    reserve();

    outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "= percent label \"%u%s\"\n", &percent, "%");

}

static void writespeed(char *buffer, unsigned int bytes)
{

    unsigned int kib = bytes / 1024 * 1000 / interval;
    unsigned int whole = kib / 1024;
    unsigned int tenth = (kib % 1024) * 10 / 1024;

    if (whole)
        cstring_write_fmt(buffer, SPEEDSIZE, 0, "%u.%u MiB/s\\0", &whole, &tenth);
    else
        cstring_write_fmt(buffer, SPEEDSIZE, 0, "%u KiB/s\\0", &kib);

}

static void refreshdisk(void)
{

    char *service = option_getstring("block-service");
    unsigned int ndisks = 0;
    unsigned int i;

    for (i = 0; i < DISKS; i++)
    {

        struct message_blockinfo info;
        char name[SERVICENAMESIZE];
        unsigned int target;

        cstring_write_fmt(name, SERVICENAMESIZE, 0, "%s/%u\\0", service, &i);

        target = channel_lookup(name);

        if (target && channel_request(target, MESSAGE_TYPE_INFO, 0, 0, MESSAGE_TYPE_BLOCKINFO, sizeof (struct message_blockinfo), &info) && info.blocksize >= MESSAGE_SECTORSIZE && MIB % info.blocksize == 0)
        {

            struct disksample *sample = &disksamples[i];
            unsigned int size = info.blockcount / (MIB / info.blocksize);
            unsigned int usage = measure(&sample->usage, info.busy, info.idle);
            /* the first read has nothing to compare with */
            unsigned int readbytes = (sample->seen) ? info.readbytes - sample->readbytes : 0;
            unsigned int writebytes = (sample->seen) ? info.writebytes - sample->writebytes : 0;
            /* filesystem usage is not known yet */
            unsigned int used = 0;
            char read[SPEEDSIZE];
            char write[SPEEDSIZE];

            sample->readbytes = info.readbytes;
            sample->writebytes = info.writebytes;
            sample->seen = 1;

            writespeed(read, readbytes);
            writespeed(write, writebytes);
            reserve();

            outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "@ disks %u name \"%s\" size \"%u\" used \"%u\" usage \"%u\" read \"%s\" write \"%s\"\n", &ndisks, name, &size, &used, &usage, read, write);

            ndisks++;

        }

    }

    showndisks = removestale("disks", ndisks, showndisks);

}

static void refresh(void)
{

    /* one message per refresh, so the wm never draws a list between its unset and its records */
    refreshcpu();
    refreshmemory();
    refreshdisk();
    flush();

}

static void sendareas(void)
{

    unsigned int i;

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "@- areas\n");

    for (i = 0; i < AREAS; i++)
        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "@ areas %u label \"%s\"\n", &i, arealabels[i]);

}

static void setarea(unsigned int index)
{

    unsigned int i;

    area = index;

    for (i = 0; i < AREAS; i++)
        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= %s display \"%s\"\n", areaids[i], (i == area) ? "block" : "none");

}

static void settimer(unsigned int ms)
{

    struct message_timerrequest timerrequest;

    timerrequest.id = 0;
    timerrequest.ms = ms;
    timerrequest.repeat = 1;

    channel_send(timer, MESSAGE_TYPE_TIMERREQUEST, sizeof (struct message_timerrequest), &timerrequest);

}

static void configlines(char *data, unsigned int count)
{

    unsigned int length;
    char *line;

    for (line = data; line < data + count; line += length + 1)
    {

        length = buffer_findbyte(line, data + count - line, '\n');

        if (line_iskind(line, length, "wmonitor"))
        {

            struct line_value value = line_getvalue(line, length, "interval");

            if (value.length)
            {

                unsigned int ms = cstring_read_value(value.start, value.length, 10);

                if (ms >= MININTERVAL)
                    interval = ms;

            }

        }

    }

}

static void loadconfig(void)
{

    struct message *message;

    channel_send_fmt(config, MESSAGE_TYPE_QUERYREQUEST, "wmonitor");

    while ((message = channel_poll(config, 0)) && message->type == MESSAGE_TYPE_CONFIG)
        configlines(message->data, message->length);

}

static void onconfig(struct message *message)
{

    unsigned int old = interval;

    configlines(message->data, message->length);

    if (timer && interval != old)
        settimer(interval);

}

static void onmain(struct message *message)
{

    config = channel_lookup(option_getstring("config-service"));

    if (config)
        loadconfig();

    timer = channel_lookup(option_getstring("timer-service"));
    wm = channel_lookup(option_getstring("wm-service"));

    if (wm)
    {

        char *alfi = "initrd:data/alfi/wmonitor.alfi";

        channel_send(wm, MESSAGE_TYPE_WMRENDERFILE, cstring_length_zero(alfi), alfi);
        sendareas();
        refresh();

        if (timer)
            settimer(interval);

        if (config)
            channel_send(config, MESSAGE_TYPE_LINK, 0, 0);

        channel_hold();

        if (config)
            channel_send(config, MESSAGE_TYPE_UNLINK, 0, 0);

        if (timer)
            settimer(0);

        channel_send(wm, MESSAGE_TYPE_WMUNMAP, 0, 0);

    }

}

static void ontimerexpire(struct message *message)
{

    refresh();

}

static void onwmevent(struct message *message)
{

    struct message_wmevent *event = message_validate(MESSAGE_TYPE_WMEVENT, message->data, message->length);

    if (event)
    {

        char *data = (char *)(event + 1);
        unsigned int length = buffer_findbyte(data, event->length - 1, '\n');
        struct line_value key = line_getvalue(data, length, "key");

        if (line_iskind(data, length, "area") && key.length)
        {

            unsigned int index = cstring_read_value(key.start, key.length, 10);

            if (index < AREAS && index != area)
                setarea(index);

        }

    }

}

void init(void)
{

    option_add("cores", "sysinfo:cores.mq");
    option_add("memory", "sysinfo:memory.mq");
    option_add("block-service", "block");
    option_add("config-service", "config");
    option_add("timer-service", "timer/0");
    option_add("wm-service", "wm");
    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_TIMEREXPIRE, ontimerexpire);
    channel_bind(MESSAGE_TYPE_CONFIG, onconfig);
    channel_bind(MESSAGE_TYPE_WMEVENT, onwmevent);

}

