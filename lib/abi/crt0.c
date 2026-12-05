#include <fudge.h>
#include <abi.h>

extern void init(void);

static unsigned int started;

static void onconfig(struct message *message)
{

    option_config(message);

}

void panic(unsigned int source, char *file, unsigned int line)
{

    channel_send_fmt(source, MESSAGE_TYPE_ERROR, "Process panic! File %s on line %u\n", file, &line);
    channel_exit();
    call_despawn();

}

void main(void)
{

    if (started)
    {

        channel_abort();
        call_despawn();

    }

    started = 1;

    option_add("pwd", "");
    channel_bind(MESSAGE_TYPE_CONFIG, onconfig);
    init();
    channel_loop();
    channel_exit();
    call_despawn();

}

