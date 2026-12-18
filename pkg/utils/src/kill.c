#include <fudge.h>
#include <abi.h>

static void onmain(struct message *message)
{

    unsigned int target = config_getdecimal("target");

    if (target)
        call_kill(target);

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

