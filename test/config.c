#include <fudge.h>
#include <abi.h>

static void check(unsigned int source, char *path, char *expected)
{

    char *value = config_getstring(path);

    if (!cstring_match(value, expected))
        channel_notify(source, MESSAGE_NOTIFY_ERROR, "%s is \"%s\", not \"%s\"\n", path, value, expected);

}

static void store(unsigned int source, char *text, unsigned int expected)
{

    if (config_store(text, cstring_length(text)) != expected)
        channel_notify(source, MESSAGE_NOTIFY_ERROR, "storing %s was not %s\n", text, (expected) ? "taken" : "refused");

}

static void checkstore(unsigned int source)
{

    char *held;

    store(source, "{ a \"1\" b \"x\" list [ { k \"p\" v \"1\" } { k \"q\" v \"2\" } ] }", 1);

    held = config_getstring("b");

    store(source, "{\n  b \"y\"\n}\n", 1);
    check(source, "b", "y");
    check(source, "a", "1");
    check(source, "list[1].v", "2");
    check(source, ".list[k=q].v", "2");
    check(source, "list[k=r].v", "");
    check(source, "missing", "");
    check(source, "list", "");

    if (!cstring_match(held, "x"))
        channel_notify(source, MESSAGE_NOTIFY_ERROR, "a held string changed to \"%s\"\n", held);

    if (config_getdecimal("a") != 1)
        channel_notify(source, MESSAGE_NOTIFY_ERROR, "a is not the number 1\n");

    store(source, "{ ip4-route2 \"z\" }", 1);
    check(source, "ip4-route2", "z");

    store(source, "test b \"q\"\n", 0);
    store(source, "[ \"1\" \"2\" ]", 0);
    store(source, "{ b q }", 0);
    store(source, "{ B \"q\" }", 0);
    store(source, "{ b_c \"q\" }", 0);
    store(source, "{ b: \"q\" }", 0);
    store(source, "{ b\"q\" }", 0);
    store(source, "{ b, \"q\" }", 0);
    store(source, "{ \"b\" \"q\" }", 0);
    store(source, "{ b \"q\"c \"q\" }", 0);
    store(source, "{ b [ \"q\" q ] }", 0);
    check(source, "b", "y");

}

static void checkservice(unsigned int source)
{

    char *lines = "configpeer b \"q\"\n";
    char *document = "{\n  configpeer { b \"z\" }\n  other { b \"w\" }\n  unlinked { b \"x\" }\n}\n";
    char *serviceconfig = "{ service \"testconfig\" path \"initrd:data/mq/\" }";
    unsigned int service = fs_spawn("initrd:bin/configsrv");
    unsigned int peer = fs_spawn("initrd:test/configpeer");
    struct message *message;
    char text[64];

    if (!service || !peer)
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "spawn failed\n");

        return;

    }

    channel_send(service, MESSAGE_TYPE_CONFIG, cstring_length(serviceconfig), serviceconfig);
    channel_send(service, MESSAGE_TYPE_MAIN, 0, 0);
    channel_send(peer, MESSAGE_TYPE_CONFIG, cstring_write_fmt(text, 64, 0, "{ service \"%u\" }", &service), text);
    channel_send(peer, MESSAGE_TYPE_MAIN, 0, 0);

    if (channel_poll(peer, MESSAGE_TYPE_READY))
    {

        channel_send(service, MESSAGE_TYPE_CONFIG, cstring_length(lines), lines);
        channel_send(service, MESSAGE_TYPE_CONFIG, cstring_length(document), document);

        message = channel_poll(peer, MESSAGE_TYPE_DATA);

        if (!message || message->length != 2 || !buffer_match(message->data, "z ", 2))
            channel_notify(source, MESSAGE_NOTIFY_ERROR, "the peer did not get its own config\n");

        message = channel_poll(peer, MESSAGE_TYPE_DATA);

        if (!message || message->length != 3 || !buffer_match(message->data, "z w", 3))
            channel_notify(source, MESSAGE_NOTIFY_ERROR, "the peer did not get the config it follows\n");

    }

    channel_send_fmt(service, MESSAGE_TYPE_QUERYREQUEST, "wm missing");

    message = channel_poll(service, 0);

    if (!message || message->type != MESSAGE_TYPE_CONFIG || message->length < 6 || !buffer_match(message->data, "{ wm {", 6))
        channel_notify(source, MESSAGE_NOTIFY_ERROR, "the wm config did not come under its name\n");

    message = channel_poll(service, 0);

    if (!message || message->type != MESSAGE_TYPE_QUERYRESPONSE)
        channel_notify(source, MESSAGE_NOTIFY_ERROR, "the response did not follow the configs\n");

    channel_send(peer, MESSAGE_TYPE_TERM, 0, 0);
    channel_send(service, MESSAGE_TYPE_TERM, 0, 0);

}

static void option(unsigned int source, char *program, char *prefix, unsigned int expected, char *names)
{

    char found[128];
    unsigned int matches = config_findoption(program, prefix, found, 128);

    if (matches != expected || !cstring_match(found, names))
        channel_notify(source, MESSAGE_NOTIFY_ERROR, "-%s for %s found \"%s\", not \"%s\"\n", prefix, program, found, names);

}

static void checkoptions(unsigned int source)
{

    char text[MESSAGE_SIZE];
    unsigned int count = config_writeusage("initrd:bin/automount", text, MESSAGE_SIZE);

    option(source, "wm", "service", 1, "service");
    option(source, "initrd:bin/wm", "lay", 1, "layout");
    option(source, "automount", "part", 1, "partition");
    option(source, "wm", "se", 2, "service, settings");
    option(source, "wm", "volum", 0, "");
    option(source, "mouse", "devices", 0, "");
    option(source, "echo", "p", 1, "pwd");
    option(source, "echo", "h", 1, "help");
    option(source, "echo", "x", 0, "");

    if (count < 22 || !buffer_match(text, "Options for automount:", 22))
        channel_notify(source, MESSAGE_NOTIFY_ERROR, "the usage of automount was not written\n");

}

static void onmain(struct message *message)
{

    checkstore(message->source);
    checkoptions(message->source);
    checkservice(message->source);

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

