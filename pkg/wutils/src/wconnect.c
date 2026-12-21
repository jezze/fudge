#include <fudge.h>
#include <abi.h>

#define URLSIZE                         256
#define RESPONSESIZE                    0x8000
#define STATUSSIZE                      128

static char url[URLSIZE] = "http://";
static char response[RESPONSESIZE];

static void render(unsigned int wm, char *data, unsigned int count)
{

    unsigned int offset = 0;

    while (offset < count)
    {

        unsigned int length = count - offset;

        if (length > MESSAGE_SIZE)
        {

            length = buffer_lastbyte(data + offset, MESSAGE_SIZE, '\n');

            if (!length)
                length = MESSAGE_SIZE;

        }

        channel_send(wm, MESSAGE_TYPE_DATA, length, data + offset);

        offset += length;

    }

}

static unsigned int isvalid(char *s, unsigned int count)
{

    unsigned int i;

    for (i = 0; i < count; i++)
    {

        if (s[i] == '"')
            return 0;

    }

    return 1;

}

static void seturl(char *s)
{

    cstring_write_fmt(url, URLSIZE, 0, "%s\\0", s);

    url[URLSIZE - 1] = '\0';

}

static void open(unsigned int wm)
{

    if (isvalid(url, cstring_length(url)))
    {

        char urldata[URLSIZE * 2];
        struct url parsed;

        url_parse(&parsed, urldata, URLSIZE * 2, url, (buffer_match(url, "http", 4)) ? URL_SCHEME : URL_HOST);

        if (parsed.host && cstring_length(parsed.host))
        {

            unsigned int count;
            unsigned int i;

            channel_notify(0, MESSAGE_NOTIFY_INFO, "Connecting to %s\n", parsed.host);

            count = system_feed(0, 0, response, RESPONSESIZE, "webc -url \"%s\"", url);

            for (i = 0; i + 4 <= count; i++)
            {

                if (buffer_match(response + i, "\r\n\r\n", 4))
                {

                    unsigned int length = buffer_findbyte(response, count, '\r');

                    if (count > 12 && buffer_match(response + 8, " 200", 4))
                    {

                        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "- window\n");
                        render(wm, response + i + 4, count - i - 4);

                    }

                    else
                    {

                        if (length > STATUSSIZE)
                            length = STATUSSIZE;

                        channel_notify(0, MESSAGE_NOTIFY_ERROR, "%s answered: %w\n", parsed.host, response, &length);

                    }

                    return;

                }

            }

            channel_notify(0, MESSAGE_NOTIFY_ERROR, "Could not load from %s\n", parsed.host);

        }

        else
        {

            channel_notify(0, MESSAGE_NOTIFY_WARNING, "Enter an address to open\n");

        }

    }

    else
    {

        channel_notify(0, MESSAGE_NOTIFY_WARNING, "The address can not contain quotes\n");

    }

}

static void onmain(struct message *message)
{

    unsigned int wm = channel_lookup(config_getstring("wm-service"));

    if (wm)
    {

        char *alfi = "initrd:data/wutils/alfi/wconnect.alfi";

        channel_send(wm, MESSAGE_TYPE_WMRENDERFILE, cstring_length_zero(alfi), alfi);

        if (cstring_length(config_getstring("url")))
        {

            seturl(config_getstring("url"));
            channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= address label \"%s\"\n", url);
            open(wm);

        }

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
        unsigned int count = event->length - 1;
        unsigned int length = buffer_findbyte(data, count, '\n');
        char *text = data + length + (length < count);

        if (line_iskind(data, length, "address"))
            seturl(text);
        else if (line_iskind(data, length, "open"))
            open(message->source);

    }

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_WMEVENT, onwmevent);

}

