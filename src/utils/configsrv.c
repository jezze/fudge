#include <fudge.h>
#include <abi.h>

#define NUM_LINKS                       32

static unsigned int links[NUM_LINKS];
static unsigned int nlinks;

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

    while (i--)
    {

        if (links[i] != message->source && !channel_send(links[i], MESSAGE_TYPE_CONFIG, message->length, message->data))
            removelink(i);

    }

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
    channel_bind(MESSAGE_TYPE_CONFIG, onconfig);
    channel_bind(MESSAGE_TYPE_LINK, onlink);
    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_UNLINK, onunlink);

}

