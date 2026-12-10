#include <fudge.h>
#include <abi.h>

static void onmain(struct message *message)
{

    unsigned int power = channel_lookup(config_getstring("power-service"));

    if (!power)
        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Service not found: %s\n", config_getstring("power-service"));
    else if (!channel_send(power, MESSAGE_TYPE_REBOOT, 0, 0))
        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Could not reboot: %s\n", config_getstring("power-service"));

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

