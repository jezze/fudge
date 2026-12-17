#include <fudge.h>
#include <abi.h>

static void onmain(struct message *message)
{

    unsigned int value = 0;

    while (call_place(0, message->source, MESSAGE_TYPE_TIMERTICK, sizeof (unsigned int), &value, 0) == MESSAGE_OK)
        value++;

    channel_close();

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

