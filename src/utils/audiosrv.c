#include <fudge.h>
#include <abi.h>

#define CLIENTS                         4
#define RINGSIZE                        0x10000
#define RATE                            48000
#define FRAMESIZE                       4
#define FRAMEMAX                        (MESSAGE_SIZE / FRAMESIZE)
#define CUSHION                         3
#define SETTLE                          60
#define SMOOTH                          16
#define MARGIN                          (RATE / 50 * FRAMESIZE)
#define STRETCH                         1000
#define ROOT                            1
#define ROOTRECORDS                     2
#define DEVICES                         4
#define DEVICENAME                      32
#define VOLUME_FULL                     100
#define PATHSIZE                        64

struct listing
{

    struct record records[ROOTRECORDS];

};

struct statresult
{

    struct message_statresponse response;
    struct record record;

};

struct client
{

    unsigned int source;
    struct ring ring;

};

struct pace
{

    unsigned int counter;
    unsigned int started;
    unsigned int rest;
    unsigned int ahead;

};

struct resampler
{

    unsigned int phase;
    int previous[2];

};

struct drift
{

    unsigned int ticks;
    unsigned int average;
    unsigned int setpoint;
    int adjust;

};

struct device
{

    char name[DEVICENAME];
    unsigned int target;
    unsigned int enabled;
    unsigned int volume;
    unsigned int rate;
    unsigned int pending;
    struct drift drift;
    struct resampler resampler;
    unsigned char output[MESSAGE_SIZE];

};

struct devices
{

    struct device list[DEVICES];
    unsigned int count;

};

static struct client clients[CLIENTS];
static unsigned int waiting[CLIENTS];
static char buffers[CLIENTS][RINGSIZE];
static int sums[FRAMEMAX * 2];
static unsigned char samples[MESSAGE_SIZE];
static struct pace pace;
static struct devices devices;
static struct devices configured;
static unsigned int hz;

static struct client *getclient(unsigned int source)
{

    unsigned int i;

    for (i = 0; i < CLIENTS; i++)
    {

        if (clients[i].source == source)
            return &clients[i];

    }

    return 0;

}

static struct client *findclient(unsigned int source)
{

    struct client *client = getclient(source);

    if (!client)
    {

        unsigned int i;

        for (i = 0; i < CLIENTS; i++)
        {

            if (!clients[i].source)
            {

                clients[i].source = source;

                ring_reset(&clients[i].ring);

                return &clients[i];

            }

        }

        return 0;

    }

    return client;

}

static unsigned int countclients(void)
{

    unsigned int count = 0;
    unsigned int i;

    for (i = 0; i < CLIENTS; i++)
    {

        if (clients[i].source)
            count++;

    }

    return count;

}

static void sendinfo(unsigned int target)
{

    struct message_audioinfo audioinfo;

    audioinfo.rate = RATE;
    audioinfo.channels = 2;
    audioinfo.bits = 16;
    audioinfo.queued = 0;

    channel_send(target, MESSAGE_TYPE_AUDIOINFO, sizeof (struct message_audioinfo), &audioinfo);

}

static unsigned int hasroom(void)
{

    unsigned int i;

    for (i = 0; i < CLIENTS; i++)
    {

        if (clients[i].source && ring_avail(&clients[i].ring) < MESSAGE_SIZE)
            return 0;

    }

    return 1;

}

static void answerwaiting(void)
{

    unsigned int i;

    for (i = 0; i < CLIENTS; i++)
    {

        if (waiting[i])
            sendinfo(waiting[i]);

        waiting[i] = 0;

    }

}

static void putframe(unsigned char *output, unsigned int frame, int left, int right)
{

    output[frame * FRAMESIZE] = left;
    output[frame * FRAMESIZE + 1] = left >> 8;
    output[frame * FRAMESIZE + 2] = right;
    output[frame * FRAMESIZE + 3] = right >> 8;

}

static int scale(int sample, unsigned int volume)
{

    sample = sample * (int)volume / VOLUME_FULL;

    if (sample > 32767)
        return 32767;

    if (sample < -32768)
        return -32768;

    return sample;

}

static unsigned int render(struct device *device, unsigned int frames)
{

    struct resampler *resampler = &device->resampler;
    unsigned int rate = device->rate + device->drift.adjust * (int)(device->rate / STRETCH);
    unsigned int count = 0;
    unsigned int i;

    for (i = 0; i < frames; i++)
    {

        int left = scale(sums[i * 2], device->volume);
        int right = scale(sums[i * 2 + 1], device->volume);

        if (rate == RATE)
        {

            putframe(device->output, count++, left, right);

            /* the resampler takes over from here when the drift is corrected */
            resampler->previous[0] = left;
            resampler->previous[1] = right;

            continue;

        }

        while (resampler->phase < rate)
        {

            int fraction = resampler->phase * 32768 / rate;

            putframe(device->output, count++, resampler->previous[0] + (left - resampler->previous[0]) * fraction / 32768, resampler->previous[1] + (right - resampler->previous[1]) * fraction / 32768);

            resampler->phase += RATE;

        }

        resampler->phase -= rate;
        resampler->previous[0] = left;
        resampler->previous[1] = right;

    }

    return count * FRAMESIZE;

}

static void mix(unsigned int frames)
{

    unsigned int i;
    unsigned int j;

    for (j = 0; j < frames * 2; j++)
        sums[j] = 0;

    for (i = 0; i < CLIENTS; i++)
    {

        struct client *client = &clients[i];
        unsigned int count;

        if (!client->source)
            continue;

        count = ring_read(&client->ring, samples, frames * FRAMESIZE);

        for (j = 0; j < count / 2; j++)
            sums[j] += (int)(((samples[j * 2 + 1] << 8) | samples[j * 2]) ^ 0x8000) - 0x8000;

        if (ring_isempty(&client->ring))
            client->source = 0;

    }

    if (hasroom())
        answerwaiting();

    for (i = 0; i < devices.count; i++)
        devices.list[i].pending = render(&devices.list[i], frames);

}

/* every device gets each mixed block before the next is mixed, so the slowest one paces all */
static unsigned int flush(void)
{

    unsigned int done = 1;
    unsigned int i;

    for (i = 0; i < devices.count; i++)
    {

        struct device *device = &devices.list[i];

        if (device->pending && (call_place(0, device->target, MESSAGE_TYPE_DATA, device->pending, device->output, 0) & ~MESSAGE_KERNEL) == MESSAGE_RETRY)
            done = 0;
        else
            device->pending = 0;

    }

    return done;

}

static void ondata(struct message *message)
{

    struct client *client = findclient(message->source);

    if (client)
    {

        unsigned int avail = ring_avail(&client->ring);
        unsigned int count = message->length - message->length % FRAMESIZE;

        ring_write(&client->ring, message->data, (count < avail) ? count : avail - avail % FRAMESIZE);

    }

}

static void oninfo(struct message *message)
{

    unsigned int i;

    /* a request comes from the client's reply channel, not the one its data comes from, so it is answered once every ring has room for another message */
    if (!hasroom())
    {

        for (i = 0; i < CLIENTS; i++)
        {

            if (!waiting[i])
            {

                waiting[i] = message->source;

                return;

            }

        }

    }

    sendinfo(message->source);

}

/* the device plays by its own clock, not the timer's: hold what it has queued where it settled by stretching what is sent to it a little */
static void trackdrift(struct device *device)
{

    struct drift *drift = &device->drift;
    struct message_audioinfo audioinfo;

    if (!channel_request(device->target, MESSAGE_TYPE_INFO, 0, 0, MESSAGE_TYPE_AUDIOINFO, sizeof (struct message_audioinfo), &audioinfo) || !audioinfo.queued)
    {

        drift->ticks = 0;
        drift->adjust = 0;

        return;

    }

    if (!drift->ticks)
        drift->average = audioinfo.queued;
    else if (audioinfo.queued > drift->average)
        drift->average += (audioinfo.queued - drift->average) / SMOOTH;
    else
        drift->average -= (drift->average - audioinfo.queued) / SMOOTH;

    if (drift->ticks < SETTLE)
    {

        drift->ticks++;
        drift->setpoint = drift->average;

    }

    else if (drift->average > drift->setpoint + MARGIN)
    {

        drift->adjust = -1;

    }

    else if (drift->average + MARGIN < drift->setpoint)
    {

        drift->adjust = 1;

    }

    else if ((drift->adjust < 0 && drift->average <= drift->setpoint) || (drift->adjust > 0 && drift->average >= drift->setpoint))
    {

        drift->adjust = 0;

    }

}

static void ontimertick(struct message *message)
{

    struct message_timertick *timertick = message_validate(MESSAGE_TYPE_TIMERTICK, message->data, message->length);

    if (timertick)
    {

        unsigned int elapsed = timertick->counter - pace.counter;
        unsigned int played;
        unsigned int i;

        if (!pace.started || elapsed > hz)
            elapsed = 0;

        pace.counter = timertick->counter;
        pace.started = 1;
        pace.rest += elapsed * RATE;
        played = pace.rest / hz;
        pace.rest %= hz;
        pace.ahead = (played < pace.ahead) ? pace.ahead - played : 0;

        for (i = 0; i < devices.count; i++)
            trackdrift(&devices.list[i]);

        if (!flush())
            return;

        while (countclients() && pace.ahead < CUSHION * RATE / hz)
        {

            unsigned int frames = RATE / hz;

            if (frames > FRAMEMAX)
                frames = FRAMEMAX;

            mix(frames);

            pace.ahead += frames;

            if (!flush())
                break;

        }

    }

}

static unsigned int setformat(unsigned int target, unsigned int value)
{

    struct message_audioconf audioconf;

    audioconf.rate = value;
    audioconf.channels = 2;
    audioconf.bits = 16;

    return channel_send(target, MESSAGE_TYPE_AUDIOCONF, sizeof (struct message_audioconf), &audioconf);

}

static struct device *finddevice(unsigned int target)
{

    unsigned int i;

    for (i = 0; i < devices.count; i++)
    {

        if (devices.list[i].target == target)
            return &devices.list[i];

    }

    return 0;

}

static unsigned int findconfigured(char *name)
{

    unsigned int i;

    for (i = 0; i < configured.count; i++)
    {

        if (cstring_match(configured.list[i].name, name))
            return i;

    }

    return configured.count;

}

/* a device listed again keeps its place */
static void adddevice(char *name, unsigned int volume, unsigned int enabled)
{

    unsigned int index = findconfigured(name);
    struct device *device;

    if (index == DEVICES)
        return;

    if (index == configured.count)
        configured.count++;

    device = &configured.list[index];

    buffer_clear(device, sizeof (struct device));
    cstring_write_fmt(device->name, DEVICENAME, 0, "%s\\0", name);

    device->volume = (volume > VOLUME_FULL) ? VOLUME_FULL : volume;
    device->enabled = enabled;

}

/* devices present but not in the config get the defaults */
static void adddefaults(void)
{

    unsigned int i;

    for (i = 0; i < DEVICES; i++)
    {

        char name[DEVICENAME];

        cstring_write_fmt(name, DEVICENAME, 0, "audio/%u\\0", &i);

        if (!channel_lookup(name))
            break;

        if (findconfigured(name) == configured.count)
            adddevice(name, VOLUME_FULL, 1);

    }

}

static char *getfield(unsigned int index, char *key)
{

    char path[PATHSIZE];

    cstring_write_fmt(path, PATHSIZE, 0, "audio.devices[%u].%s\\0", &index, key);

    return config_getstring(path);

}

static void readconfig(void)
{

    unsigned int i;

    configured.count = 0;

    for (i = 0; i < DEVICES; i++)
    {

        char *device = getfield(i, "device");
        char *volume = getfield(i, "volume");

        if (!device[0])
            break;

        if (cstring_length(device) < DEVICENAME)
            adddevice(device, (volume[0]) ? cstring_read_value(volume, cstring_length(volume), 10) : VOLUME_FULL, !cstring_match(getfield(i, "enabled"), "off"));

    }

}

/* devices already playing keep their format and position; new ones are configured once */
static void applyconfig(void)
{

    struct devices next;
    unsigned int i;

    next.count = 0;

    for (i = 0; i < configured.count; i++)
    {

        unsigned int target = (configured.list[i].enabled) ? channel_lookup(configured.list[i].name) : 0;
        struct device *old = (target) ? finddevice(target) : 0;
        struct device *device = &next.list[next.count];

        if (!target)
            continue;

        if (old)
        {

            buffer_copy(device, old, sizeof (struct device));

        }

        else
        {

            buffer_clear(device, sizeof (struct device));

            device->target = target;

            if (setformat(target, RATE))
                device->rate = RATE;
            else if (setformat(target, 44100))
                device->rate = 44100;

            if (!device->rate)
                continue;

        }

        buffer_copy(device->name, configured.list[i].name, DEVICENAME);

        device->volume = configured.list[i].volume;
        next.count++;

    }

    buffer_copy(&devices, &next, sizeof (struct devices));

}

static void onconfig(struct message *message)
{

    readconfig();
    adddefaults();
    applyconfig();

}

static unsigned int walk(unsigned int parent, unsigned int length, char *path)
{

    if (!parent || parent == ROOT)
    {

        unsigned int offset = 0;

        while (offset < length)
        {

            char *cp = path + offset;
            unsigned int cl = buffer_findbyte(cp, length - offset, '/');

            if (cl > 2 || (cl && !buffer_match(cp, "..", cl)))
                return 0;

            offset += cl + 1;

        }

        return ROOT;

    }

    return 0;

}

/* the records go in the page the reader handed over with the request, which goes back filled */
static void onreadrequest(struct message *message)
{

    struct message_readrequest *request = message_validate(MESSAGE_TYPE_READREQUEST, message->data, message->length);
    struct listing *listing = (request) ? page_address(request->page) : 0;
    unsigned int c = 0;
    unsigned int i;

    if (!listing)
        return;

    for (i = request->offset; request->id == ROOT && i < ROOTRECORDS && (c + 1) * sizeof (struct record) <= request->count; i++)
        record_init(&listing->records[c++], ROOT, RECORD_TYPE_DIRECTORY, 0, i + 1, i + 1, "..");

    channel_give(message->source, MESSAGE_TYPE_DATA, c * sizeof (struct record), listing);

}

static void onstatrequest(struct message *message)
{

    struct message_statrequest *request = message_validate(MESSAGE_TYPE_STATREQUEST, message->data, message->length);
    struct statresult result;

    if (request)
    {

        record_init(&result.record, ROOT, RECORD_TYPE_DIRECTORY, 0, 1, 1, ".");

        result.response.count = (request->id == ROOT) ? sizeof (struct record) : 0;

        channel_send(message->source, MESSAGE_TYPE_STATRESPONSE, sizeof (struct message_statresponse) + result.response.count, &result);

    }

}

static void onwalkrequest(struct message *message)
{

    struct message_walkrequest *request = message_validate(MESSAGE_TYPE_WALKREQUEST, message->data, message->length);
    struct message_walkresponse response;

    if (request)
    {

        response.id = walk(request->parent, request->length, (char *)(request + 1));

        channel_send(message->source, MESSAGE_TYPE_WALKRESPONSE, sizeof (struct message_walkresponse), &response);

    }

}

static void loadconfig(unsigned int config)
{

    struct message *message;

    channel_send_fmt(config, MESSAGE_TYPE_QUERYREQUEST, "audio");

    /* a polled config is not stored on its own */
    while ((message = channel_poll(config, 0)) && message->type == MESSAGE_TYPE_CONFIG)
        config_store(message->data, message->length);

}

static void onmain(struct message *message)
{

    unsigned int timer = channel_lookup(config_getstring("timer-service"));
    unsigned int config = channel_lookup(config_getstring("config-service"));
    struct message_timerinfo timerinfo;

    if (config)
        loadconfig(config);

    readconfig();
    adddefaults();
    applyconfig();

    if (!devices.count)
        return;

    if (!timer)
    {

        channel_send_fmt(message->source, MESSAGE_TYPE_ERROR, "Timer service not found: %s\n", config_getstring("timer-service"));

        return;

    }

    if (!channel_request(timer, MESSAGE_TYPE_INFO, 0, 0, MESSAGE_TYPE_TIMERINFO, sizeof (struct message_timerinfo), &timerinfo) || !timerinfo.hz)
        return;

    hz = timerinfo.hz;

    if (!channel_announce(config_getstring("service")))
    {

        channel_send_fmt(message->source, MESSAGE_TYPE_ERROR, "Could not announce service: %s\n", config_getstring("service"));

        return;

    }

    channel_send(timer, MESSAGE_TYPE_LINK, 0, 0);

    if (config)
        channel_send(config, MESSAGE_TYPE_LINK, cstring_length("audiosrv audio"), "audiosrv audio");

    channel_hold();

    if (config)
        channel_send(config, MESSAGE_TYPE_UNLINK, 0, 0);

    channel_send(timer, MESSAGE_TYPE_UNLINK, 0, 0);

}

void init(void)
{

    unsigned int i;

    for (i = 0; i < CLIENTS; i++)
        ring_init(&clients[i].ring, RINGSIZE, buffers[i]);

    channel_bind(MESSAGE_TYPE_CONFIG, onconfig);
    channel_bind(MESSAGE_TYPE_DATA, ondata);
    channel_bind(MESSAGE_TYPE_INFO, oninfo);
    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_READREQUEST, onreadrequest);
    channel_bind(MESSAGE_TYPE_STATREQUEST, onstatrequest);
    channel_bind(MESSAGE_TYPE_TIMERTICK, ontimertick);
    channel_bind(MESSAGE_TYPE_WALKREQUEST, onwalkrequest);

}

