#include <fudge.h>
#include <abi.h>

static void onmain(struct message *message)
{

    volatile unsigned int *address = (void *)(unsigned long)(message->length + 0x10);

    address[0] = 1;

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

