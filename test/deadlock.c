#include <fudge.h>
#include <abi.h>

#define WINDOW                          (MESSAGE_SLOTS * 4)

static unsigned int peer;
static unsigned int echoes;

static unsigned int start(void)
{

    unsigned int target = fs_spawn("initrd:test/peer");

    if (target)
    {

        struct message_pipe pipe;

        message_initpipe(&pipe);
        channel_send(target, MESSAGE_TYPE_MAIN, sizeof (struct message_pipe), &pipe);

    }

    return target;

}

static void oninfo(struct message *message)
{

    if (message->source == peer)
        echoes++;

}

static void onmain(struct message *message)
{

    unsigned int failed = 0;
    unsigned int i;

    peer = start();

    if (!peer)
    {

        channel_send_fmt(message->source, MESSAGE_TYPE_ERROR, "peer spawn failed\n");

        return;

    }

    /* far more mail than both sides can hold, without reading the echoes first: a refused send handles its own mail, so neither side waits on the other */
    for (i = 0; i < WINDOW; i++)
    {

        if (!channel_send(peer, MESSAGE_TYPE_INFO, sizeof (unsigned int), &i))
            failed++;

    }

    channel_send(peer, MESSAGE_TYPE_TERM, 0, 0);
    channel_poll(peer, MESSAGE_TYPE_STATUS);

    if (failed || echoes != WINDOW)
        channel_send_fmt(message->source, MESSAGE_TYPE_ERROR, "%u sends failed, %u of %u echoes came back\n", &failed, &echoes, &i);

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_INFO, oninfo);

}

