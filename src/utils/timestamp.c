#include <fudge.h>
#include <abi.h>

static void onmain(struct message *message)
{

    unsigned int timestamp = system_unixtime(config_getstring("clock-service"));

    if (timestamp)
        channel_send_fmt(message->source, MESSAGE_TYPE_DATA, "%u\n", &timestamp);

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

