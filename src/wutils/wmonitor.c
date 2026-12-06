#include <fudge.h>
#include <abi.h>

#define DATASIZE                        256
#define CORESSIZE                       0x4000
#define TASKSSIZE                       0x4000
#define DEFAULTINTERVAL                 250
#define MININTERVAL                     100
#define CPUS                            256
#define DISKS                           8
#define TASKS                           32
#define DISKGRAPHS                      3
#define DISKGRAPH_USAGE                 0
#define DISKGRAPH_READ                  1
#define DISKGRAPH_WRITE                 2
#define SCALELIMIT                      0x01000000
#define GLITCHLIMIT                     0x80000000
#define MIB                             0x100000
#define SERVICENAMESIZE                 64
#define SPEEDSIZE                       32
#define SIZESIZE                        32
#define GRAPHWIDTH                      240
#define GRAPHHEIGHT                     64
#define GRAPHSIZE                       (GRAPHWIDTH * GRAPHHEIGHT * 4)
#define GRAPHNAMESIZE                   32
#define GRAPHCOLOR                      0xFF40C040
#define GRIDCOLOR                       0xFF404040
#define DEFAULTFRAMERATE                30
#define MAXFRAMERATE                    60
#define TIMER_REFRESH                   0
#define TIMER_FRAME                     1
#define INSTANCES                       16
#define AREAS                           4
#define AREA_CPU                        0
#define AREA_MEMORY                     1
#define AREA_DISK                       2
#define AREA_TASK                       3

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

struct tasksample
{

    struct sample usage;
    unsigned int seen;
    unsigned int present;

};

struct tasksize
{

    char text[SIZESIZE];

};

struct cpurow
{

    unsigned int core;
    unsigned int isolated;

};

struct graph
{

    unsigned int id;
    unsigned int *pixels;
    unsigned int count;
    unsigned int measured;
    unsigned int value;
    unsigned int scale;
    unsigned int history[GRAPHWIDTH];
    char name[GRAPHNAMESIZE];

};

static char *arealabels[AREAS] = {"CPU", "Memory", "Disk", "Task"};
static char *areaids[AREAS] = {"cpu", "memory", "disk", "task"};
static char cores[CORESSIZE];
static char tasks[TASKSSIZE];
static struct sample cpusamples[CPUS];
static struct cpurow cpurows[CPUS];
static struct disksample disksamples[DISKS];
static struct tasksample tasksamples[TASKS];
static struct graph cpugraphs[CPUS];
static struct graph diskgraphs[DISKS][DISKGRAPHS];
static unsigned int grid[GRAPHWIDTH * GRAPHHEIGHT];
static unsigned int memtarget;
static unsigned int memparent;
static unsigned int markerid;
static unsigned int instance;
static unsigned int showncpus;
static unsigned int showndisks;
static unsigned int showntasks;
static char out[MESSAGE_SIZE];
static unsigned int outcount;
static unsigned int wm;
static unsigned int smp;
static unsigned int config;
static unsigned int timer;
static unsigned int interval = DEFAULTINTERVAL;
static unsigned int framerate = DEFAULTFRAMERATE;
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
            return cstring_read_value(line + length, linelength - length - 1, 10);

        offset += linelength + 1;

    }

    return 0;

}

static unsigned int readkey(char *line, unsigned int length, char *key)
{

    unsigned int keylength = cstring_length(key);

    return cstring_read_value(line + keylength, length - keylength - 1, 10);

}

static unsigned int iskey(char *line, unsigned int length, char *key)
{

    unsigned int keylength = cstring_length(key);

    return length > keylength && buffer_match(line, key, keylength);

}

static unsigned int isline(char *line, unsigned int length, char *text)
{

    return length == cstring_length(text) && buffer_match(line, text, length);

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
    unsigned int count = fs_read_path(config_getstring("memory"), data, DATASIZE);
    unsigned int kib = getvalue(data, count, "  pagesize: \"") / 1024;

    usage.total = getvalue(data, count, "  total: \"") * kib;
    usage.free = getvalue(data, count, "  free: \"") * kib;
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

/* the marker claims a number, so two monitors don't draw into the same files */
static unsigned int createmarker(void)
{

    char name[GRAPHNAMESIZE];
    unsigned int i;

    memtarget = fs_auth("mem:");
    memparent = (memtarget) ? fs_walk(memtarget, 0, "mem:") : 0;

    for (i = 0; i < INSTANCES && memparent && !markerid; i++)
    {

        cstring_write_fmt(name, GRAPHNAMESIZE, 0, "monitor%u\\0", &i);

        markerid = fs_create(memtarget, memparent, name, cstring_length(name));
        instance = i;

    }

    return markerid != 0;

}

/* scale is the value drawn at the top, or 0 to scale to the highest visible value */
static void creategraph(struct graph *graph, char *kind, unsigned int index, char *suffix, unsigned int scale)
{

    unsigned int zero = 0;

    cstring_write_fmt(graph->name, GRAPHNAMESIZE, 0, "monitor%u-%s%u%s\\0", &instance, kind, &index, suffix);

    graph->scale = scale;

    graph->id = fs_create(memtarget, memparent, graph->name, cstring_length(graph->name));

    if (graph->id && fs_write(memtarget, graph->id, &zero, 4, GRAPHSIZE - 4) == 4)
        graph->pixels = fs_mmap(memtarget, graph->id, 0);

}

static void destroygraph(struct graph *graph)
{

    if (graph->pixels)
        fs_munmap(memtarget, graph->id);

    if (graph->id)
        fs_remove(memtarget, memparent, graph->id);

}

static void destroygraphs(void)
{

    unsigned int i;
    unsigned int k;

    for (i = 0; i < CPUS; i++)
        destroygraph(&cpugraphs[i]);

    for (i = 0; i < DISKS; i++)
    {

        for (k = 0; k < DISKGRAPHS; k++)
            destroygraph(&diskgraphs[i][k]);

    }

    if (markerid)
        fs_remove(memtarget, memparent, markerid);

}

static void addsample(struct graph *graph, unsigned int value)
{

    unsigned int i;

    for (i = 1; i < GRAPHWIDTH; i++)
        graph->history[i - 1] = graph->history[i];

    graph->history[GRAPHWIDTH - 1] = value;

    if (graph->count < GRAPHWIDTH)
        graph->count++;

}

static unsigned int getgraphy(unsigned int value, unsigned int limit)
{

    return (GRAPHHEIGHT - 1) - value * (GRAPHHEIGHT - 1) / limit;

}

static unsigned int getlimit(struct graph *graph)
{

    unsigned int limit = graph->scale;
    unsigned int x;

    if (limit)
        return limit;

    for (x = GRAPHWIDTH - graph->count; x < GRAPHWIDTH; x++)
    {

        if (graph->history[x] > limit)
            limit = graph->history[x];

    }

    return (limit) ? limit : 1;

}

static unsigned int isgrid(unsigned int y)
{

    unsigned int percent;

    for (percent = 0; percent <= 100; percent += 25)
    {

        if (y == getgraphy(percent, 100))
            return 1;

    }

    return 0;

}

static void setupgrid(void)
{

    unsigned int x;
    unsigned int y;

    for (y = 0; y < GRAPHHEIGHT; y++)
    {

        for (x = 0; x < GRAPHWIDTH; x++)
            grid[y * GRAPHWIDTH + x] = (isgrid(y)) ? GRIDCOLOR : 0;

    }

}

/* the newest sample is the rightmost column, so the graph fills from the right */
static void drawgraph(struct graph *graph)
{

    unsigned int start = GRAPHWIDTH - graph->count;
    unsigned int limit = getlimit(graph);
    unsigned int x;
    unsigned int y;

    buffer_copy(graph->pixels, grid, GRAPHSIZE);

    for (x = start; x < GRAPHWIDTH; x++)
    {

        unsigned int current = getgraphy(graph->history[x], limit);
        unsigned int previous = (x > start) ? getgraphy(graph->history[x - 1], limit) : current;
        unsigned int top = (current < previous) ? current : previous;
        unsigned int bottom = (current < previous) ? previous : current;

        for (y = top; y <= bottom; y++)
            graph->pixels[y * GRAPHWIDTH + x] = GRAPHCOLOR;

    }

}

/* the first measure covers the time since boot, so only later ones are drawn */
static void setgraph(struct graph *graph, char *kind, unsigned int index, char *suffix, unsigned int scale, unsigned int value)
{

    if (!graph->id && markerid)
    {

        creategraph(graph, kind, index, suffix, scale);

        if (graph->pixels)
            drawgraph(graph);

    }

    graph->measured++;
    graph->value = value;

}

static unsigned int countactive(unsigned int count)
{

    unsigned int offset = 0;
    unsigned int nactive = 0;

    while (offset < count)
    {

        char *line = cores + offset;
        unsigned int linelength = buffer_findbyte(line, count - offset, '\n');

        if (isline(line, linelength, "      state: \"ACTIVE\""))
            nactive++;

        offset += linelength + 1;

    }

    return nactive;

}

/* the last active core can not be isolated, so its button is disabled */
static char *getactionmode(struct cpurow *row, unsigned int nactive)
{

    return (smp && (row->isolated || nactive > 1)) ? "normal" : "disabled";

}

static void refreshcpu(void)
{

    unsigned int count = fs_read_path(config_getstring("cores"), cores, CORESSIZE);
    unsigned int nactive = countactive(count);
    unsigned int offset = 0;
    unsigned int ncpus = 0;
    unsigned int core = 0;
    unsigned int isolated = 0;
    unsigned int busy = 0;

    while (offset < count)
    {

        char *line = cores + offset;
        unsigned int linelength = buffer_findbyte(line, count - offset, '\n');

        if (iskey(line, linelength, "      id: \""))
            core = readkey(line, linelength, "      id: \"");

        if (iskey(line, linelength, "      state: \""))
            isolated = isline(line, linelength, "      state: \"ISOLATED\"");

        if (iskey(line, linelength, "      busy: \""))
            busy = readkey(line, linelength, "      busy: \"");

        /* idle is the last value of a core */
        if (iskey(line, linelength, "      idle: \"") && core < CPUS)
        {

            struct graph *graph = &cpugraphs[core];
            struct cpurow *row = &cpurows[ncpus];
            unsigned int usage = measure(&cpusamples[core], busy, readkey(line, linelength, "      idle: \""));

            row->core = core;
            row->isolated = isolated;

            setgraph(graph, "cpu", core, "", 100, (usage < 100) ? usage : 100);

            reserve();

            outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "@ cpus %u core \"%u\" usage \"%u\" graph \"mem:%s\" state \"%s\" action \"%s\" actionmode \"%s\"\n", &ncpus, &core, &usage, graph->name, (isolated) ? " (isolated)" : "", (isolated) ? "Restore" : "Isolate", getactionmode(row, nactive));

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

static unsigned int getspeed(unsigned int bytes)
{

    return bytes / 1024 * 1000 / interval;

}

static void writespeed(char *buffer, unsigned int kib)
{

    unsigned int whole = kib / 1024;
    unsigned int tenth = (kib % 1024) * 10 / 1024;

    if (whole)
        cstring_write_fmt(buffer, SPEEDSIZE, 0, "%u.%u MiB/s\\0", &whole, &tenth);
    else
        cstring_write_fmt(buffer, SPEEDSIZE, 0, "%u KiB/s\\0", &kib);

}

static void refreshdisk(void)
{

    char *service = config_getstring("block-service");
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
            struct graph *usagegraph = &diskgraphs[i][DISKGRAPH_USAGE];
            struct graph *readgraph = &diskgraphs[i][DISKGRAPH_READ];
            struct graph *writegraph = &diskgraphs[i][DISKGRAPH_WRITE];
            unsigned int size = info.blockcount / (MIB / info.blocksize);
            unsigned int usage = measure(&sample->usage, info.busy, info.idle);
            /* the first read has nothing to compare with */
            unsigned int readkib = (sample->seen) ? getspeed(info.readbytes - sample->readbytes) : 0;
            unsigned int writekib = (sample->seen) ? getspeed(info.writebytes - sample->writebytes) : 0;
            /* filesystem usage is not known yet */
            unsigned int used = 0;
            char read[SPEEDSIZE];
            char write[SPEEDSIZE];

            sample->readbytes = info.readbytes;
            sample->writebytes = info.writebytes;
            sample->seen = 1;

            setgraph(usagegraph, "disk", i, "-usage", 100, (usage < 100) ? usage : 100);
            setgraph(readgraph, "disk", i, "-read", 0, readkib);
            setgraph(writegraph, "disk", i, "-write", 0, writekib);
            writespeed(read, readkib);
            writespeed(write, writekib);
            reserve();

            /* a record holds at most 8 fields in the wm, so the graphs share one field and the layout adds usage, read or write */
            outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "@ disks %u name \"%s\" size \"%u\" used \"%u\" usage \"%u\" read \"%s\" write \"%s\" graph \"mem:monitor%u-disk%u-\"\n", &ndisks, name, &size, &used, &usage, read, write, &instance, &i);

            ndisks++;

        }

    }

    showndisks = removestale("disks", ndisks, showndisks);

}

static struct tasksize writesize(unsigned int kib)
{

    struct tasksize size;
    unsigned int whole = kib / 1024;
    unsigned int tenth = (kib % 1024) * 10 / 1024;

    if (whole)
        cstring_write_fmt(size.text, SIZESIZE, 0, "%u.%u MiB\\0", &whole, &tenth);
    else
        cstring_write_fmt(size.text, SIZESIZE, 0, "%u KiB\\0", &kib);

    return size;

}

static void refreshtask(unsigned int key, unsigned int id, unsigned int busy, unsigned int counter, unsigned int memory, unsigned int mapped)
{

    struct tasksample *sample = &tasksamples[id];
    /* a task runs on one core at a time, so its usage is its busy time over the time that passed */
    unsigned int usage = measure(&sample->usage, busy, counter - busy);
    struct tasksize own = writesize(memory);
    struct tasksize shared = writesize(mapped);

    /* the first measure covers the time since the task started */
    if (!sample->seen)
        usage = 0;

    sample->seen = 1;
    sample->present = 1;

    reserve();

    outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "@ tasks %u id \"%u\" usage \"%u\" memory \"%s (%s mapped)\"\n", &key, &id, &usage, own.text, shared.text);

}

static void forgettasks(void)
{

    unsigned int i;

    for (i = 0; i < TASKS; i++)
    {

        /* a slot left empty is measured from scratch by the next task to take it */
        if (!tasksamples[i].present)
            tasksamples[i].seen = 0;

        tasksamples[i].present = 0;

    }

}

static void refreshtasks(void)
{

    unsigned int count = fs_read_path(config_getstring("tasks"), tasks, TASKSSIZE);
    unsigned int offset = 0;
    unsigned int ntasks = 0;
    unsigned int counter = 0;
    unsigned int id = 0;
    unsigned int busy = 0;
    unsigned int memory = 0;
    while (offset < count)
    {

        char *line = tasks + offset;
        unsigned int linelength = buffer_findbyte(line, count - offset, '\n');

        if (iskey(line, linelength, "  counter: \""))
            counter = readkey(line, linelength, "  counter: \"");

        if (iskey(line, linelength, "      id: \""))
            id = readkey(line, linelength, "      id: \"");

        if (iskey(line, linelength, "      busy: \""))
            busy = readkey(line, linelength, "      busy: \"");

        if (iskey(line, linelength, "      memory: \""))
            memory = readkey(line, linelength, "      memory: \"");

        /* mapped is the last value of a task */
        if (iskey(line, linelength, "      mapped: \"") && id < TASKS)
        {

            refreshtask(ntasks, id, busy, counter, memory, readkey(line, linelength, "      mapped: \""));

            ntasks++;

        }

        offset += linelength + 1;

    }

    forgettasks();

    showntasks = removestale("tasks", ntasks, showntasks);

}

static void refresh(void)
{

    /* one message per refresh, so the wm never draws a list between its unset and its records */
    refreshcpu();
    refreshmemory();
    refreshdisk();
    refreshtasks();
    flush();

}

static void sendareas(void)
{

    unsigned int i;

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "@- areas\n");

    for (i = 0; i < AREAS; i++)
        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "@ areas %u label \"%s\"\n", &i, arealabels[i]);

}

static void flushgraph(struct graph *graph)
{

    if (graph->pixels)
        drawgraph(graph);

}

/* only the graphs of the shown area are drawn */
static void flushgraphs(void)
{

    unsigned int i;
    unsigned int k;

    if (area == AREA_CPU)
    {

        for (i = 0; i < CPUS; i++)
            flushgraph(&cpugraphs[i]);

    }

    if (area == AREA_DISK)
    {

        for (i = 0; i < DISKS; i++)
        {

            for (k = 0; k < DISKGRAPHS; k++)
                flushgraph(&diskgraphs[i][k]);

        }

    }

    if (area == AREA_CPU || area == AREA_DISK)
        channel_sendid(wm, MESSAGE_TYPE_WMFLUSH, areaids[area]);

}

static void advancegraph(struct graph *graph)
{

    if (graph->pixels && graph->measured > 1)
        addsample(graph, graph->value);

}

/* the graphs move one column per frame and hold the last measure for the whole interval, or with framerate 0 (sync) one column per measure */
static void advancegraphs(void)
{

    unsigned int i;
    unsigned int k;

    for (i = 0; i < CPUS; i++)
        advancegraph(&cpugraphs[i]);

    for (i = 0; i < DISKS; i++)
    {

        for (k = 0; k < DISKGRAPHS; k++)
            advancegraph(&diskgraphs[i][k]);

    }

    flushgraphs();

}

static void setarea(unsigned int index)
{

    unsigned int i;

    area = index;

    for (i = 0; i < AREAS; i++)
        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= %s display \"%s\"\n", areaids[i], (i == area) ? "block" : "none");

    flushgraphs();

}

static void settimer(unsigned int id, unsigned int ms)
{

    struct message_timerrequest timerrequest;

    timerrequest.id = id;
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
            struct line_value rate = line_getvalue(line, length, "framerate");

            if (value.length)
            {

                unsigned int ms = cstring_read_value(value.start, value.length, 10);

                if (ms >= MININTERVAL)
                    interval = ms;

            }

            if (rate.length == 4 && buffer_match(rate.start, "sync", 4))
            {

                framerate = 0;

            }

            else if (rate.length)
            {

                unsigned int hz = cstring_read_value(rate.start, rate.length, 10);

                if (hz && hz <= MAXFRAMERATE)
                    framerate = hz;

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

static void setframetimer(void)
{

    settimer(TIMER_FRAME, (framerate) ? 1000 / framerate : 0);

}

static void onconfig(struct message *message)
{

    unsigned int oldinterval = interval;
    unsigned int oldframerate = framerate;

    configlines(message->data, message->length);

    if (timer && interval != oldinterval)
        settimer(TIMER_REFRESH, interval);

    if (timer && framerate != oldframerate)
        setframetimer();

}

static void onmain(struct message *message)
{

    config = channel_lookup(config_getstring("config-service"));

    if (config)
        loadconfig();

    timer = channel_lookup(config_getstring("timer-service"));
    smp = channel_lookup(config_getstring("smp-service"));
    wm = channel_lookup(config_getstring("wm-service"));

    if (wm)
    {

        char *alfi = "initrd:data/alfi/wmonitor.alfi";

        createmarker();
        setupgrid();
        channel_send(wm, MESSAGE_TYPE_WMRENDERFILE, cstring_length_zero(alfi), alfi);
        sendareas();
        refresh();

        if (timer)
        {

            settimer(TIMER_REFRESH, interval);
            setframetimer();

        }

        if (config)
            channel_send(config, MESSAGE_TYPE_LINK, 0, 0);

        channel_hold();

        if (config)
            channel_send(config, MESSAGE_TYPE_UNLINK, 0, 0);

        if (timer)
        {

            settimer(TIMER_REFRESH, 0);
            settimer(TIMER_FRAME, 0);

        }

        channel_send(wm, MESSAGE_TYPE_WMUNMAP, 0, 0);
        destroygraphs();

    }

}

static void ontimerexpire(struct message *message)
{

    struct message_timerexpire *timerexpire = message_validate(MESSAGE_TYPE_TIMEREXPIRE, message->data, message->length);

    if (timerexpire && timerexpire->id == TIMER_FRAME)
    {

        advancegraphs();

    }

    else if (timerexpire)
    {

        refresh();

        if (!framerate)
            advancegraphs();

    }

}

/* the new state shows at once, without waiting for the next refresh */
static void toggleisolated(struct cpurow *row)
{

    struct message_core request;

    request.core = row->core;

    channel_send(smp, (row->isolated) ? MESSAGE_TYPE_CORERESTORE : MESSAGE_TYPE_COREISOLATE, sizeof (struct message_core), &request);
    refreshcpu();
    flush();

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

        if (line_iskind(data, length, "isolate") && key.length && smp)
        {

            unsigned int index = cstring_read_value(key.start, key.length, 10);

            if (index < showncpus)
                toggleisolated(&cpurows[index]);

        }

    }

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_TIMEREXPIRE, ontimerexpire);
    channel_bind(MESSAGE_TYPE_CONFIG, onconfig);
    channel_bind(MESSAGE_TYPE_WMEVENT, onwmevent);

}

