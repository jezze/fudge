#include <fudge.h>
#include <abi.h>

static unsigned int output;
static unsigned int config;

static void onconfig(struct message *message)
{

    char *text = message->data;
    unsigned int count = message->length;

    if (output)
    {

        while (count && text[count - 1] == '\n')
            count--;

        if (count)
            channel_send_fmt(output, MESSAGE_TYPE_DATA, "%w\n", text, &count);

    }

}

static void onchange(struct message *message)
{

    if (message->source == config)
        channel_send(config, MESSAGE_TYPE_QUERYREQUEST, message->length, message->data);

}

static void onmain(struct message *message)
{

    config = channel_lookup(config_getstring("config-service"));

    if (config)
    {

        output = (cstring_length(config_getstring("output-service"))) ? channel_lookup(config_getstring("output-service")) : message->source;

        channel_send(config, MESSAGE_TYPE_LINK, 0, 0);
        channel_hold();
        channel_send(config, MESSAGE_TYPE_UNLINK, 0, 0);

    }

    else
    {

        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Config service not found: %s\n", config_getstring("config-service"));

    }

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_CHANGE, onchange);
    channel_bind(MESSAGE_TYPE_CONFIG, onconfig);
    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

