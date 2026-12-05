#include <fudge.h>
#include <abi.h>

static void onmain(struct message *message)
{

    unsigned int count = config_getdecimal("count");
    unsigned int i;

    for (i = 0; i < count; i++)
        channel_send(message->source, MESSAGE_TYPE_DATA, sizeof (unsigned int), &i);

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

