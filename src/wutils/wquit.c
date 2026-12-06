#include <fudge.h>
#include <abi.h>

static void power(unsigned int event)
{

    unsigned int target = channel_lookup(config_getstring("power-service"));

    if (target)
        channel_send(target, event, 0, 0);

}

static void onmain(struct message *message)
{

    unsigned int wm = channel_lookup(config_getstring("wm-service"));

    if (wm)
    {

        char *alfi = "initrd:data/alfi/wquit.alfi";

        channel_send(wm, MESSAGE_TYPE_WMRENDERFILE, cstring_length_zero(alfi), alfi);
        channel_hold();
        channel_send(wm, MESSAGE_TYPE_WMUNMAP, 0, 0);

    }

}

static void onwmevent(struct message *message)
{

    struct message_wmevent *event = message_validate(MESSAGE_TYPE_WMEVENT, message->data, message->length);

    if (event)
    {

        char *data = (char *)(event + 1);
        unsigned int length = buffer_findbyte(data, event->length - 1, '\n');

        if (line_iskind(data, length, "reboot"))
            power(MESSAGE_TYPE_REBOOT);
        else if (line_iskind(data, length, "shutdown"))
            power(MESSAGE_TYPE_POWEROFF);

    }

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_WMEVENT, onwmevent);

}

