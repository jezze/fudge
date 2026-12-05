#include <fudge.h>
#include <abi.h>

#define NUM_LINKS                       32
#define REQUESTS                        8
#define NAMESSIZE                       128
#define ENTRIESSIZE                     0x400
#define LINESSIZE                       0x4000

struct request
{

    unsigned int source;
    char names[NAMESSIZE];

};

static unsigned int links[NUM_LINKS];
static unsigned int nlinks;
static struct request requests[REQUESTS];
static unsigned int firstrequest;
static unsigned int nrequests;
static unsigned int serving;
static char entries[ENTRIESSIZE];
static char lines[LINESSIZE];

static unsigned int findlink(unsigned int target)
{

    unsigned int i;

    for (i = 0; i < nlinks; i++)
    {

        if (links[i] == target)
            return i;

    }

    return nlinks;

}

static void removelink(unsigned int index)
{

    nlinks--;
    links[index] = links[nlinks];

}

static void onconfig(struct message *message)
{

    unsigned int i = nlinks;

    if (option_config(message))
        return;

    while (i--)
    {

        if (links[i] != message->source && !channel_send(links[i], MESSAGE_TYPE_CONFIG, message->length, message->data))
            removelink(i);

    }

}

static void sendlines(unsigned int target, unsigned int count)
{

    unsigned int offset = 0;

    while (offset < count)
    {

        unsigned int length = count - offset;

        if (length > MESSAGE_SIZE)
        {

            length = MESSAGE_SIZE;

            while (length && lines[offset + length - 1] != '\n')
                length--;

            if (!length)
                return;

        }

        channel_send(target, MESSAGE_TYPE_CONFIG, length, lines + offset);

        offset += length;

    }

}

/* each apply entry of the schema is a line to send, the lines of a kind from the config, or both */
static void sendconfig(unsigned int target, char *name, unsigned int namelength)
{

    char *path = option_getstring("path");
    unsigned int count = system_feed(0, 0, entries, ENTRIESSIZE, "mq -query .apply -format \"{line}|{query}|{kind}\" %s%w.mqs", path, name, &namelength);
    unsigned int length;
    char *entry;

    for (entry = entries; entry < entries + count; entry += length + 1)
    {

        unsigned int linelength;
        unsigned int querylength;
        unsigned int kindlength;
        char *query;
        char *kind;

        length = buffer_findbyte(entry, entries + count - entry, '\n');
        linelength = buffer_findbyte(entry, length, '|');

        if (linelength == length)
            continue;

        query = entry + linelength + 1;
        querylength = buffer_findbyte(query, length - linelength - 1, '|');

        if (linelength + querylength + 1 == length)
            continue;

        kind = query + querylength + 1;
        kindlength = length - linelength - querylength - 2;

        if (linelength)
            channel_send_fmt(target, MESSAGE_TYPE_CONFIG, "%w\n", entry, &linelength);

        if (kindlength)
            sendlines(target, system_feed(0, 0, lines, LINESSIZE, "mq -query .%w -kind %w %s%w.mq", query, &querylength, kind, &kindlength, path, name, &namelength));

    }

}

static void serve(struct request *request)
{

    unsigned int length = cstring_length(request->names);
    unsigned int offset = 0;

    while (offset < length)
    {

        unsigned int count = buffer_findbyte(request->names + offset, length - offset, ' ');

        if (count)
            sendconfig(request->source, request->names + offset, count);

        offset += count + 1;

    }

    /* the lines came first, so this only says there are no more */
    channel_send(request->source, MESSAGE_TYPE_QUERYRESPONSE, 0, 0);

}

static void onqueryrequest(struct message *message)
{

    struct request *request;

    if (nrequests == REQUESTS || message->length >= NAMESSIZE)
    {

        channel_send_fmt(message->source, MESSAGE_TYPE_ERROR, "Could not take request on service: %s\n", option_getstring("service"));

        return;

    }

    request = &requests[(firstrequest + nrequests) % REQUESTS];
    request->source = message->source;

    buffer_write(request->names, NAMESSIZE, message->data, message->length, 0);

    request->names[message->length] = '\0';
    nrequests++;

    /* mq is waited for, and a request coming meanwhile is served after this one rather than on top of it */
    if (serving)
        return;

    serving = 1;

    while (nrequests)
    {

        struct request current;

        buffer_copy(&current, &requests[firstrequest], sizeof (struct request));

        firstrequest = (firstrequest + 1) % REQUESTS;
        nrequests--;

        serve(&current);

    }

    serving = 0;

}

static void onlink(struct message *message)
{

    if (findlink(message->source) < nlinks)
        return;

    if (nlinks < NUM_LINKS)
        links[nlinks++] = message->source;
    else
        channel_send_fmt(message->source, MESSAGE_TYPE_ERROR, "Too many links to service: %s\n", option_getstring("service"));

}

static void onunlink(struct message *message)
{

    unsigned int index = findlink(message->source);

    if (index < nlinks)
        removelink(index);

}

static void onmain(struct message *message)
{

    if (!channel_announce(option_getstring("service")))
    {

        channel_send_fmt(message->source, MESSAGE_TYPE_ERROR, "Could not announce service: %s\n", option_getstring("service"));

        return;

    }

    channel_hold();

}

void init(void)
{

    option_add("service", "config");
    option_add("path", "initrd:data/config/");
    channel_bind(MESSAGE_TYPE_CONFIG, onconfig);
    channel_bind(MESSAGE_TYPE_LINK, onlink);
    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_QUERYREQUEST, onqueryrequest);
    channel_bind(MESSAGE_TYPE_UNLINK, onunlink);

}

