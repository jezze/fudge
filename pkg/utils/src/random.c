#include <fudge.h>
#include <abi.h>

static void onmain(struct message *message)
{

    struct mtwist_state state;
    unsigned int value;

    mtwist_seed1(&state, system_unixtime(config_getstring("clock-service")));

    value = mtwist_rand(&state);

    channel_send_fmt(message->source, MESSAGE_TYPE_DATA, "%u\n", &value);

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

