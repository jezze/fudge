#include <fudge.h>
#include <abi.h>

/* keeps its core busy without a call into the kernel until it is killed */
static void onmain(struct message *message)
{

    for (;;);

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

