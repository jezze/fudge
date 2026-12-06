#include <fudge.h>
#include <abi.h>

static void check(unsigned int source, char *path, char *expected)
{

    char *value = config_getstring(path);

    if (!cstring_match(value, expected))
        channel_send_fmt(source, MESSAGE_TYPE_ERROR, "%s is \"%s\", not \"%s\"\n", path, value, expected);

}

static void store(unsigned int source, char *text, unsigned int expected)
{

    if (config_store(text, cstring_length(text)) != expected)
        channel_send_fmt(source, MESSAGE_TYPE_ERROR, "storing %s was not %s\n", text, (expected) ? "taken" : "refused");

}

static void checkstore(unsigned int source)
{

    char *held;

    store(source, "{ a \"1\" b \"x\" list [ { k \"p\" v \"1\" } { k \"q\" v \"2\" } ] }", 1);

    held = config_getstring("b");

    /* an update keeps the keys it does not name, and a string handed out lasts one more update */
    store(source, "{\n  b \"y\"\n}\n", 1);
    check(source, "b", "y");
    check(source, "a", "1");
    check(source, "list[1].v", "2");
    check(source, ".list[k=q].v", "2");
    check(source, "list[k=r].v", "");
    check(source, "missing", "");
    check(source, "list", "");

    if (!cstring_match(held, "x"))
        channel_send_fmt(source, MESSAGE_TYPE_ERROR, "a held string changed to \"%s\"\n", held);

    if (config_getdecimal("a") != 1)
        channel_send_fmt(source, MESSAGE_TYPE_ERROR, "a is not the number 1\n");

    /* keys are lowercase letters, digits and dashes */
    store(source, "{ ip4-route2 \"z\" }", 1);
    check(source, "ip4-route2", "z");

    /* lines, other values and loose syntax are not a config */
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
    char *serviceconfig = "{ service \"testconfig\" path \"initrd:data/config/\" }";
    unsigned int service = fs_spawn("initrd:bin/configsrv");
    unsigned int peer = fs_spawn("initrd:test/configpeer");
    struct message *message;
    char text[64];

    if (!service || !peer)
    {

        channel_send_fmt(source, MESSAGE_TYPE_ERROR, "spawn failed\n");

        return;

    }

    channel_send(service, MESSAGE_TYPE_CONFIG, cstring_length(serviceconfig), serviceconfig);
    channel_send(service, MESSAGE_TYPE_MAIN, 0, 0);
    channel_send(peer, MESSAGE_TYPE_CONFIG, cstring_write_fmt(text, 64, 0, "{ service \"%u\" }", &service), text);
    channel_send(peer, MESSAGE_TYPE_MAIN, 0, 0);

    if (channel_poll(peer, MESSAGE_TYPE_READY))
    {

        /* lines are not passed to a task linked by names; its own config comes as it is, another it follows under its name */
        channel_send(service, MESSAGE_TYPE_CONFIG, cstring_length(lines), lines);
        channel_send(service, MESSAGE_TYPE_CONFIG, cstring_length(document), document);

        message = channel_poll(peer, MESSAGE_TYPE_DATA);

        if (!message || message->length != 2 || !buffer_match(message->data, "z ", 2))
            channel_send_fmt(source, MESSAGE_TYPE_ERROR, "the peer did not get its own config\n");

        message = channel_poll(peer, MESSAGE_TYPE_DATA);

        if (!message || message->length != 3 || !buffer_match(message->data, "z w", 3))
            channel_send_fmt(source, MESSAGE_TYPE_ERROR, "the peer did not get the config it follows\n");

    }

    /* a config asked for comes under its name, one that does not exist is left out */
    channel_send_fmt(service, MESSAGE_TYPE_QUERYREQUEST, "wm missing");

    message = channel_poll(service, 0);

    if (!message || message->type != MESSAGE_TYPE_CONFIG || message->length < 6 || !buffer_match(message->data, "{ wm {", 6))
        channel_send_fmt(source, MESSAGE_TYPE_ERROR, "the wm config did not come under its name\n");

    message = channel_poll(service, 0);

    if (!message || message->type != MESSAGE_TYPE_QUERYRESPONSE)
        channel_send_fmt(source, MESSAGE_TYPE_ERROR, "the response did not follow the configs\n");

    channel_send(peer, MESSAGE_TYPE_TERM, 0, 0);
    channel_send(service, MESSAGE_TYPE_TERM, 0, 0);

}

static void option(unsigned int source, char *program, char *prefix, unsigned int expected, char *names)
{

    char found[128];
    unsigned int matches = config_findoption(program, prefix, found, 128);

    if (matches != expected || !cstring_match(found, names))
        channel_send_fmt(source, MESSAGE_TYPE_ERROR, "-%s for %s found \"%s\", not \"%s\"\n", prefix, program, found, names);

}

static void checkoptions(unsigned int source)
{

    char text[MESSAGE_SIZE];
    unsigned int count = config_writeusage("initrd:bin/doom", text, MESSAGE_SIZE);

    /* defaults and settings are options, lists in the settings and anything else are not; the start of a name is enough when only one name has it */
    option(source, "wm", "service", 1, "service");
    option(source, "initrd:bin/wm", "lay", 1, "layout");
    option(source, "doom", "vol", 1, "volume");
    option(source, "wm", "se", 2, "service, settings");
    option(source, "wm", "volum", 0, "");
    option(source, "mouse", "devices", 0, "");
    option(source, "echo", "p", 1, "pwd");
    option(source, "echo", "h", 1, "help");
    option(source, "echo", "x", 0, "");

    if (count < 17 || !buffer_match(text, "Options for doom:", 17))
        channel_send_fmt(source, MESSAGE_TYPE_ERROR, "the usage of doom was not written\n");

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

