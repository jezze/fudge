#include <fudge.h>
#include <abi.h>

static unsigned int output;

static void onconfig(struct message *message)
{

    char *text = message->data;
    unsigned int count = message->length;

    while (count && text[count - 1] == '\n')
        count--;

    if (count)
        channel_send_fmt(output, MESSAGE_TYPE_DATA, "%w\n", text, &count);

}

static void onmain(struct message *message)
{

    unsigned int config = channel_lookup(option_getstring("config-service"));

    if (!config)
    {

        channel_send_fmt(message->source, MESSAGE_TYPE_ERROR, "Config service not found: %s\n", option_getstring("config-service"));

        return;

    }

    output = (cstring_length(option_getstring("output-service"))) ? channel_lookup(option_getstring("output-service")) : message->source;

    channel_send(config, MESSAGE_TYPE_LINK, 0, 0);
    channel_hold();
    channel_send(config, MESSAGE_TYPE_UNLINK, 0, 0);

}

void init(void)
{

    option_add("config-service", "config");
    option_add("output-service", "");
    channel_bind(MESSAGE_TYPE_CONFIG, onconfig);
    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

