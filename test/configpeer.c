#include <fudge.h>
#include <abi.h>

static unsigned int source;
static unsigned int service;

static void onconfig(struct message *message)
{

    if (source)
        channel_send_fmt(source, MESSAGE_TYPE_DATA, "%s %s", config_getstring("b"), config_getstring("other.b"));

}

static void onchange(struct message *message)
{

    if (message->source == service)
        channel_send(service, MESSAGE_TYPE_QUERYREQUEST, 0, 0);

}

static void onmain(struct message *message)
{

    service = config_getdecimal("service");
    source = message->source;

    channel_send(service, MESSAGE_TYPE_LINK, cstring_length("configpeer other"), "configpeer other");
    channel_send(source, MESSAGE_TYPE_READY, 0, 0);
    channel_hold();
    channel_send(service, MESSAGE_TYPE_UNLINK, 0, 0);

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_CHANGE, onchange);
    channel_bind(MESSAGE_TYPE_CONFIG, onconfig);
    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

