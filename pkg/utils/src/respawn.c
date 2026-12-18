#include <fudge.h>
#include <abi.h>

static void onmain(struct message *message)
{

    while (system_run(message->source, "%s", config_getstring("command")));

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

