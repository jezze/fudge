#include <fudge.h>
#include <abi.h>

static void onmain(struct message *message)
{

    unsigned int target = fs_spawn("initrd:test/crash");
    unsigned int value = 0;

    if (!target)
    {

        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "crash spawn failed\n");

        return;

    }

    if (channel_request(target, MESSAGE_TYPE_MAIN, 0, 0, MESSAGE_TYPE_DATA, sizeof (unsigned int), &value))
        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "a crashed task replied\n");

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

