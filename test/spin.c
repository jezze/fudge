#include <fudge.h>
#include <abi.h>

static void onmain(struct message *message)
{

    for (;;);

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

