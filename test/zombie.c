#include <fudge.h>
#include <abi.h>

#define WAITS                           50000
#define TASKSSIZE                       0x8000

static char tasks[TASKSSIZE];

static unsigned int haszombie(void)
{

    unsigned int count = fs_read_path("sysinfo:tasks.mq", tasks, TASKSSIZE);
    unsigned int i;

    for (i = 0; i + 6 <= count; i++)
    {

        if (buffer_match(tasks + i, "ZOMBIE", 6))
            return 1;

    }

    return 0;

}

static void onmain(struct message *message)
{

    unsigned int target = fs_spawn("initrd:test/fill");
    struct message *current;
    struct message_status *status;
    unsigned int found = 0;
    unsigned int i;

    if (!target)
    {

        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "fill spawn failed\n");

        return;

    }

    channel_send(target, MESSAGE_TYPE_MAIN, 0, 0);

    for (i = 0; i < WAITS && !found; i++)
        found = haszombie();

    if (!found)
        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "sysinfo shows no zombie\n");

    if (!(current = channel_poll(target, MESSAGE_TYPE_STATUS)))
    {

        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "fill gave no status\n");

        return;

    }

    status = message_validate(current);

    if (!status || status->code != MESSAGE_STATUS_OK)
        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "status was not ok\n");

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

