#include <fudge.h>
#include <abi.h>

static void onmain(struct message *message)
{

    unsigned int clock = channel_lookup(config_getstring("clock-service"));
    unsigned int config = channel_lookup(config_getstring("config-service"));
    struct message_clockinfo clockinfo;

    if (config)
    {

        struct message *reply;

        channel_send(config, MESSAGE_TYPE_QUERYREQUEST, cstring_length("localization"), "localization");

        while ((reply = channel_poll(config, 0)) && reply->type == MESSAGE_TYPE_CONFIG)
            config_store(reply->data, reply->length);

    }

    if (clock && channel_request(clock, MESSAGE_TYPE_INFO, 0, 0, MESSAGE_TYPE_CLOCKINFO, sizeof (struct message_clockinfo), &clockinfo))
    {

        unsigned int now = time_unixtime(clockinfo.year, clockinfo.month, clockinfo.day, clockinfo.hours, clockinfo.minutes, clockinfo.seconds);
        struct time_date date = time_fromunix(now + time_offset(config_getstring("localization.timezone"), now));

        channel_send_fmt(message->source, MESSAGE_TYPE_DATA, "%4u-%2u-%2u %2u:%2u:%2u\n", &date.year, &date.month, &date.day, &date.hours, &date.minutes, &date.seconds);

    }

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

