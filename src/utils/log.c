#include <fudge.h>
#include <abi.h>

#define LEVELS                          6

static char *levels[LEVELS] = {
    "NULL",
    "CRIT",
    "ERRO",
    "WARN",
    "INFO",
    "DATA"
};

static unsigned int output;

static void onloginfo(struct message *message)
{

    struct message_loginfo *loginfo = message_validate(MESSAGE_TYPE_LOGINFO, message->data, message->length);

    if (loginfo && loginfo->level < LEVELS && config_getdecimal("level") >= loginfo->level)
    {

        char *text = (char *)(loginfo + 1);
        unsigned int count = loginfo->count;

        while (count && text[count - 1] == '\n')
            count--;

        channel_send_fmt(output, MESSAGE_TYPE_DATA, "[%s] %w\n", levels[loginfo->level], text, &count);

    }

}

static void onmain(struct message *message)
{

    unsigned int log = channel_lookup(config_getstring("log-service"));

    if (log)
    {

        output = (cstring_length(config_getstring("output-service"))) ? channel_lookup(config_getstring("output-service")) : message->source;

        channel_send(log, MESSAGE_TYPE_LINK, 0, 0);
        channel_hold();
        channel_send(log, MESSAGE_TYPE_UNLINK, 0, 0);

    }

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_LOGINFO, onloginfo);
    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

