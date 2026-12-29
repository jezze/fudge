#include <fudge.h>
#include <abi.h>

#define NAME                            "changetest"
#define ANNOUNCES                       40
#define FILLERS                         15
#define ROUNDS                          300

static unsigned int self;
static unsigned int changes;

static void onchange(struct message *message)
{

    if (message->source == MESSAGE_ROOT)
        changes++;

}

static unsigned int count(void)
{

    changes = 0;

    channel_wait(0);

    return changes;

}

static unsigned int checkmerged(void)
{

    unsigned int i;

    for (i = 0; i < ANNOUNCES; i++)
        channel_announce(NAME);

    return count() == 1 && count() == 0;

}

static unsigned int checkfull(void)
{

    unsigned int i;

    for (i = 0; i < FILLERS; i++)
        channel_send(self, MESSAGE_TYPE_READY, 0, 0);

    channel_announce(NAME);

    return count() == 1;

}

static unsigned int checkslept(void)
{

    unsigned int peer = fs_spawn("initrd:test/peer");
    unsigned int value = 1;
    unsigned int found;

    if (!peer || !channel_send(peer, MESSAGE_TYPE_MAIN, 0, 0))
        return 0;

    count();
    channel_announce(NAME);

    found = channel_request(peer, MESSAGE_TYPE_DATA, sizeof (unsigned int), &value, MESSAGE_TYPE_DATA, sizeof (unsigned int), &value) && channel_poll(MESSAGE_ROOT, MESSAGE_TYPE_CHANGE);

    channel_send(peer, MESSAGE_TYPE_TERM, 0, 0);

    return channel_poll(peer, MESSAGE_TYPE_STATUS) && found;

}

static unsigned int checkunlinked(void)
{

    unsigned int i;

    for (i = 0; i < ROUNDS; i++)
    {

        if (!channel_send(MESSAGE_ROOT, MESSAGE_TYPE_LINK, 0, 0))
            return 0;

        channel_announce(NAME);

        if (count() != 1)
            return 0;

        channel_send(MESSAGE_ROOT, MESSAGE_TYPE_UNLINK, 0, 0);
        channel_announce(NAME);

        if (count() != 0)
            return 0;

    }

    return 1;

}

static void onmain(struct message *message)
{

    channel_announce(NAME);

    self = channel_lookup(NAME);

    if (self && channel_send(MESSAGE_ROOT, MESSAGE_TYPE_LINK, 0, 0))
    {

        if (!checkmerged())
            channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "changes were not merged into one\n");

        if (!checkfull())
            channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "a change was lost on a full mailbox\n");

        if (!checkslept())
            channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "a change was lost while waiting for a reply\n");

        channel_send(MESSAGE_ROOT, MESSAGE_TYPE_UNLINK, 0, 0);

        if (!checkunlinked())
            channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "linking and unlinking gave the wrong changes\n");

    }

    else
    {

        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "link failed\n");

    }

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_CHANGE, onchange);
    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

