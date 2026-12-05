#include <fudge.h>
#include <abi.h>

static void onmain(struct message *message)
{

    channel_send_fmt(message->source, MESSAGE_TYPE_DATA, "%s\n", config_getstring("pwd"));

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

