#include <fudge.h>
#include <abi.h>

static unsigned int isaddress(char *host)
{

    unsigned int dots = 0;

    for (; *host; host++)
    {

        if (*host == '.')
            dots++;
        else if (*host < '0' || *host > '9')
            return 0;

    }

    return dots == 3;

}

static char body[MESSAGE_SIZE];
static unsigned int bodycount;

static unsigned int isposting(void)
{

    return !cstring_match(option_getstring("method"), "GET");

}

static unsigned int writerequest(char *request, struct url *url)
{

    char *path = (url->path) ? url->path : "";
    char *mark = (url->query) ? "?" : "";
    char *query = (url->query) ? url->query : "";
    char *cookie = option_getstring("cookie");
    char *cookiename = (cookie[0]) ? "Cookie: " : "";
    char *cookieend = (cookie[0]) ? "\r\n" : "";
    unsigned int count = cstring_write_fmt(request, MESSAGE_SIZE, 0, "%s /%s%s%s HTTP/1.1\r\nHost: %s\r\nUser-Agent: %s\r\n%s%s%s", option_getstring("method"), path, mark, query, url->host, option_getstring("agent"), cookiename, cookie, cookieend);

    /* a body comes after its type and length, and the whole request is one message to the socket */
    if (isposting())
        count += cstring_write_fmt(request, MESSAGE_SIZE, count, "Content-Type: %s\r\nContent-Length: %u\r\n", option_getstring("type"), &bodycount);

    count += cstring_write(request, MESSAGE_SIZE, "Connection: close\r\n\r\n", count);

    if (count + bodycount > MESSAGE_SIZE)
        return 0;

    return count + buffer_write(request, MESSAGE_SIZE, body, bodycount, count);

}

static void opensocket(unsigned int source, struct url *url, char address[32])
{

    unsigned int secure = url->scheme && cstring_match(url->scheme, "https");
    char *mode = (secure) ? "tls" : "tcp";
    char *port = (url->port) ? url->port : ((secure) ? "443" : "80");
    char request[MESSAGE_SIZE];
    unsigned int count = writerequest(request, url);
    unsigned int target;

    if (!count)
    {

        channel_send_fmt(source, MESSAGE_TYPE_ERROR, "Request too large for %s\n", url->host);

        return;

    }

    target = fs_spawn("initrd:bin/socket");

    if (target)
    {

        struct message_pipe pipe;
        struct message *message;

        channel_sendoption(target, "mode", mode);
        channel_sendoption(target, "remote-address", address);
        channel_sendoption(target, "remote-port", port);
        channel_sendoption(target, "server-name", url->host);
        message_initpipe(&pipe);
        channel_send(target, MESSAGE_TYPE_MAIN, sizeof (struct message_pipe), &pipe);

        if ((message = channel_poll(target, MESSAGE_TYPE_READY)))
        {

            channel_send(target, MESSAGE_TYPE_QUERYREQUEST, count, request);

            while ((message = channel_poll(target, MESSAGE_TYPE_DATA)))
                channel_forward(source, MESSAGE_TYPE_DATA, message);

        }

    }

}

static void sendrequest(unsigned int source)
{

    char *opturl = option_getstring("url");
    unsigned int count = cstring_length(opturl);

    if (count)
    {

        char urldata[2048];
        char address[32];
        struct url url;

        if (cstring_length(opturl) >= 4 && buffer_match(opturl, "http", 4))
            url_parse(&url, urldata, 2048, opturl, URL_SCHEME);
        else
            url_parse(&url, urldata, 2048, opturl, URL_HOST);

        if (isaddress(url.host))
            opensocket(source, &url, url.host);
        else if (system_resolve(url.host, address, 32))
            opensocket(source, &url, address);
        else
            channel_send_fmt(source, MESSAGE_TYPE_ERROR, "Could not resolve: %s\n", url.host);

    }

}

static void ondata(struct message *message)
{

    if (isposting())
        bodycount += buffer_write(body, MESSAGE_SIZE, message->data, message->length, bodycount);

}

static void onmain(struct message *message)
{

    /* a post waits for its body, which is piped in and ends with term */
    if (!isposting())
        sendrequest(message->source);

}

static void onterm(struct message *message)
{

    if (isposting())
        sendrequest(message->source);

}

void init(void)
{

    option_add("url", "");
    option_add("cookie", "");
    option_add("agent", "Mozilla/5.0 (fudge)");
    option_add("method", "GET");
    option_add("type", "application/x-www-form-urlencoded");
    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_DATA, ondata);
    channel_bind(MESSAGE_TYPE_TERM, onterm);

}
