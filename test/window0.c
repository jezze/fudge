#include <fudge.h>
#include <abi.h>

#define WINDOW                          MESSAGE_SLOTS

static unsigned int peer;
static unsigned int received;
static unsigned int disorder;
static unsigned int firstexpected;
static unsigned int firstvalue;

static unsigned int start(void)
{

    unsigned int target = fs_spawn("initrd:test/peer");

    if (target)
        channel_send(target, MESSAGE_TYPE_MAIN, 0, 0);

    return target;

}

static unsigned int finish(unsigned int target)
{

    channel_send(target, MESSAGE_TYPE_TERM, 0, 0);

    return (channel_poll(target, MESSAGE_TYPE_STATUS)) ? 1 : 0;

}

static void ondata(struct message *message)
{

    unsigned int value;

    if (message->source != peer || message->length != sizeof (unsigned int))
        return;

    buffer_copy(&value, message->data, sizeof (unsigned int));

    if (value != received && !disorder++)
    {

        firstexpected = received;
        firstvalue = value;

    }

    received++;

}

static void onmain(struct message *message)
{

    unsigned int i;

    peer = start();

    if (!peer)
    {

        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "peer spawn failed\n");

        return;

    }

    for (i = 0; i < WINDOW; i++)
        channel_send(peer, MESSAGE_TYPE_INFO, sizeof (unsigned int), &i);

    while (received < WINDOW && channel_wait(MESSAGE_FLAG_BLOCK));

    if (received != WINDOW)
        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "%u of %u echoes\n", &received, &i);

    if (disorder)
        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "%u echoes out of order, first was %u where %u was due\n", &disorder, &firstvalue, &firstexpected);

    if (!finish(peer))
        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "peer gave no status\n");

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_INFO, ondata);
    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

