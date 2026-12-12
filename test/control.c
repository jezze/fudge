#include <fudge.h>
#include <abi.h>

static void onmain(struct message *message)
{

    unsigned int helper = fs_spawn("initrd:test/longmsg");
    unsigned int errors = 0;
    unsigned int sent = 0;
    struct message *current;

    if (!helper)
    {

        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "spawn failed\n");

        return;

    }

    channel_send(helper, MESSAGE_TYPE_MAIN, 0, 0);
    channel_send(helper, MESSAGE_TYPE_TERM, 0, 0);

    while ((current = channel_poll(0, 0)))
    {

        if (current->source != helper)
            continue;

        if (current->type == MESSAGE_TYPE_NOTIFY)
        {

            struct message_notify *notify = message_validate(MESSAGE_TYPE_NOTIFY, current->data, current->length);

            if (notify && buffer_match(notify->text, "Control message too long", 24))
                errors++;

        }

        if (current->type == MESSAGE_TYPE_PATH)
            sent++;

        if (current->type == MESSAGE_TYPE_STATUS)
            break;

    }

    if (errors != 1 || sent)
        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "%u errors, %u too long messages sent\n", &errors, &sent);

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

