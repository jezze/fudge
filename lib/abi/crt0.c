#include <fudge.h>
#include <abi.h>

extern void init(void);

void panic(unsigned int source, char *file, unsigned int line)
{

    channel_notify(source, MESSAGE_NOTIFY_ERROR, "Process panic! File %s on line %u\n", file, &line);
    call_despawn(channel_exit());

}

void main(void)
{

    init();
    channel_loop();
    call_despawn(channel_exit());

}

