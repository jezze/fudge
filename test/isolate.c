#include <fudge.h>
#include <abi.h>

/* cores are isolated down to one, work still runs on what is left and the isolated cores hold none of it, not even a task that never calls the kernel */
#define CORESSIZE                       0x4000
#define CORES                           256
#define HELPERS                         4
#define ATTEMPTS                        1000

struct coreset
{

    unsigned int ids[CORES];
    unsigned int isolated[CORES];
    unsigned int holding[CORES];
    unsigned int count;

};

struct spinset
{

    unsigned int ids[CORES];
    unsigned int count;

};

static char data[CORESSIZE];
static struct coreset cores;
static struct spinset spinners;

static unsigned int isline(char *line, unsigned int length, char *text)
{

    return length == cstring_length(text) && buffer_match(line, text, length);

}

static unsigned int iskey(char *line, unsigned int length, char *key)
{

    unsigned int keylength = cstring_length(key);

    return length > keylength && buffer_match(line, key, keylength);

}

static unsigned int readkey(char *line, unsigned int length, char *key)
{

    unsigned int keylength = cstring_length(key);

    return cstring_read_value(line + keylength, length - keylength - 1, 10);

}

/* idle is the last value of a core */
static void readcores(struct coreset *set)
{

    unsigned int count = fs_read_path("sysinfo:cores.mq", data, CORESSIZE);
    unsigned int offset = 0;

    set->count = 0;

    while (offset < count && set->count < CORES)
    {

        char *line = data + offset;
        unsigned int length = buffer_findbyte(line, count - offset, '\n');

        if (iskey(line, length, "      id: \""))
            set->ids[set->count] = readkey(line, length, "      id: \"");

        if (iskey(line, length, "      state: \""))
            set->isolated[set->count] = isline(line, length, "      state: \"ISOLATED\"");

        if (iskey(line, length, "      tasks: \""))
            set->holding[set->count] = readkey(line, length, "      tasks: \"");

        if (iskey(line, length, "      running: \""))
            set->holding[set->count] += readkey(line, length, "      running: \"");

        if (iskey(line, length, "      idle: \""))
            set->count++;

        offset += length + 1;

    }

}

static unsigned int request(unsigned int smp, unsigned int event, unsigned int core)
{

    struct message_core message;

    message.core = core;

    return channel_send(smp, event, sizeof (struct message_core), &message) != 0;

}

static void setoption(unsigned int target, char *key, unsigned int value)
{

    channel_send_fmt(target, MESSAGE_TYPE_CONFIG, "{ %s: \"%u\" }", key, &value);

}

static void startspinners(struct spinset *set, unsigned int count)
{

    for (set->count = 0; set->count < count; set->count++)
    {

        set->ids[set->count] = fs_spawn("initrd:test/spin");

        if (!set->ids[set->count])
            break;

        channel_send(set->ids[set->count], MESSAGE_TYPE_MAIN, 0, 0);

    }

}

static void killspinners(struct spinset *set)
{

    unsigned int i;

    for (i = 0; i < set->count; i++)
        call_kill(set->ids[i]);

}

static unsigned int runhelpers(unsigned int source)
{

    unsigned int helpers[HELPERS];
    unsigned int started;
    unsigned int done = 0;
    unsigned int i;
    struct message *current;

    for (started = 0; started < HELPERS; started++)
    {

        helpers[started] = fs_spawn("initrd:test/repeat");

        if (!helpers[started])
            break;

    }

    for (i = 0; i < started; i++)
    {

        setoption(helpers[i], "command", i);
        channel_send(helpers[i], MESSAGE_TYPE_MAIN, 0, 0);
        channel_send(helpers[i], MESSAGE_TYPE_TERM, 0, 0);

    }

    while (done < started && (current = channel_poll(0, 0)))
    {

        for (i = 0; i < started && helpers[i] != current->source; i++);

        if (i == started)
            continue;

        if (current->type == MESSAGE_TYPE_ERROR)
            channel_send_fmt(source, MESSAGE_TYPE_ERROR, "%w", current->data, &current->length);

        if (current->type == MESSAGE_TYPE_STATUS)
            done++;

    }

    return started;

}

static unsigned int isdrained(struct coreset *set)
{

    unsigned int i;

    for (i = 0; i < set->count; i++)
    {

        if (set->isolated[i] && set->holding[i])
            return 0;

    }

    return 1;

}

/* an isolated core hands its tasks over when it next schedules, which the request only asks for */
static void checkisolated(unsigned int source, unsigned int expected)
{

    unsigned int nisolated = 0;
    unsigned int attempt;
    unsigned int i;

    for (attempt = 1; attempt <= ATTEMPTS; attempt++)
    {

        readcores(&cores);

        if (isdrained(&cores))
            break;

    }

    if (attempt > 1)
        channel_send_fmt(source, MESSAGE_TYPE_DATA, "drained after %u reads\n", &attempt);

    for (i = 0; i < cores.count; i++)
    {

        if (cores.isolated[i])
        {

            nisolated++;

            if (cores.holding[i])
                channel_send_fmt(source, MESSAGE_TYPE_ERROR, "isolated core %u holds %u tasks\n", &cores.ids[i], &cores.holding[i]);

        }

    }

    if (nisolated != expected)
        channel_send_fmt(source, MESSAGE_TYPE_ERROR, "%u cores isolated, expected %u\n", &nisolated, &expected);

}

static void onmain(struct message *message)
{

    unsigned int smp = channel_lookup("smp");
    unsigned int last;
    unsigned int i;

    if (!smp)
    {

        channel_send_fmt(message->source, MESSAGE_TYPE_DATA, "skipped: no smp\n");

        return;

    }

    readcores(&cores);

    if (cores.count < 2)
    {

        channel_send_fmt(message->source, MESSAGE_TYPE_DATA, "skipped: one core\n");

        return;

    }

    last = cores.count - 1;

    /* one spinner for each other core; they never block, so only isolation moves them */
    startspinners(&spinners, last);

    if (spinners.count < last)
        channel_send_fmt(message->source, MESSAGE_TYPE_ERROR, "only %u spinners started\n", &spinners.count);

    /* the first core is kept, as the boot core is the one that takes the timer and shares itself between the spinners; the core this runs on may be among the others, so a task is moved off a core it is running on */
    for (i = 1; i < cores.count; i++)
    {

        if (!request(smp, MESSAGE_TYPE_COREISOLATE, cores.ids[i]))
            channel_send_fmt(message->source, MESSAGE_TYPE_ERROR, "core %u was not isolated\n", &cores.ids[i]);

    }

    if (request(smp, MESSAGE_TYPE_COREISOLATE, cores.ids[0]))
        channel_send_fmt(message->source, MESSAGE_TYPE_ERROR, "the last active core %u was isolated\n", &cores.ids[0]);

    if (request(smp, MESSAGE_TYPE_COREISOLATE, cores.ids[1]))
        channel_send_fmt(message->source, MESSAGE_TYPE_ERROR, "core %u was isolated twice\n", &cores.ids[1]);

    if (request(smp, MESSAGE_TYPE_CORERESTORE, cores.ids[0]))
        channel_send_fmt(message->source, MESSAGE_TYPE_ERROR, "the active core %u was restored\n", &cores.ids[0]);

    if (request(smp, MESSAGE_TYPE_COREISOLATE, CORES))
        channel_send_fmt(message->source, MESSAGE_TYPE_ERROR, "a core that does not exist was isolated\n");

    checkisolated(message->source, last);

    killspinners(&spinners);

    if (runhelpers(message->source) < HELPERS)
        channel_send_fmt(message->source, MESSAGE_TYPE_ERROR, "helpers did not start with one core\n");

    checkisolated(message->source, last);

    for (i = 1; i < cores.count; i++)
    {

        if (!request(smp, MESSAGE_TYPE_CORERESTORE, cores.ids[i]))
            channel_send_fmt(message->source, MESSAGE_TYPE_ERROR, "core %u was not restored\n", &cores.ids[i]);

    }

    if (runhelpers(message->source) < HELPERS)
        channel_send_fmt(message->source, MESSAGE_TYPE_ERROR, "helpers did not start after restoring\n");

    checkisolated(message->source, 0);

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

