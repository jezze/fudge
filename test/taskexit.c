#include <fudge.h>
#include <abi.h>

#define EVENTS                          64

static unsigned int waitexit(unsigned int kernel, unsigned int target)
{

    unsigned int i;

    for (i = 0; i < EVENTS; i++)
    {

        struct message *current = channel_poll(kernel, MESSAGE_TYPE_TASKEXIT);
        struct message_taskexit *taskexit;

        if (!current)
            return 0;

        taskexit = message_validate(MESSAGE_TYPE_TASKEXIT, current->data, current->length);

        if (taskexit && taskexit->source == target)
            return taskexit->code == MESSAGE_STATUS_ABORTED;

    }

    return 0;

}

static void onmain(struct message *message)
{

    unsigned int kernel = channel_lookup("kernel");
    unsigned int target;

    if (!kernel)
    {

        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "no kernel service\n");

        return;

    }

    if (!channel_send(kernel, MESSAGE_TYPE_LINK, 0, 0))
    {

        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "link failed\n");

        return;

    }

    target = fs_spawn("initrd:test/crash");

    if (!target)
        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "crash spawn failed\n");
    else if (!channel_send(target, MESSAGE_TYPE_MAIN, 0, 0))
        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "crash main failed\n");
    else if (!waitexit(kernel, target))
        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "no aborted task exit for the crashed task\n");

    channel_send(kernel, MESSAGE_TYPE_UNLINK, 0, 0);

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

