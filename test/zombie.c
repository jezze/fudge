#include <fudge.h>
#include <abi.h>

#define SPINS                           100000000

static void onmain(struct message *message)
{

    unsigned int target = fs_spawn("initrd:test/fill");
    struct message *current;
    struct message_status *status;
    volatile unsigned int i;

    if (!target)
    {

        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "fill spawn failed\n");

        return;

    }

    channel_send(target, MESSAGE_TYPE_MAIN, 0, 0);

    for (i = 0; i < SPINS; i++);

    if (!(current = channel_poll(target, MESSAGE_TYPE_STATUS)))
    {

        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "fill gave no status\n");

        return;

    }

    status = message_validate(MESSAGE_TYPE_STATUS, current->data, current->length);

    if (!status || status->code != MESSAGE_STATUS_OK)
        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "status was not ok\n");

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

