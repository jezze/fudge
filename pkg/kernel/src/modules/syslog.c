#include <fudge.h>
#include <kernel.h>

static struct debug_interface debuginterface;
static struct node server;
static struct service service;

static void notify(unsigned int source, unsigned int level, unsigned int count, void *data)
{

    struct {struct message_loginfo loginfo; char data[MESSAGE_SIZE - sizeof (struct message_loginfo)];} message;

    message.loginfo.source = source;
    message.loginfo.level = level;
    message.loginfo.count = buffer_write(message.data, sizeof (message.data), data, count, 0);

    if (!link_exists(&server, source))
        link_notify(&server, MESSAGE_TYPE_LOGINFO, sizeof (struct message_loginfo) + message.loginfo.count, &message);

}

static void debuginterface_write(unsigned int level, unsigned int count, char *string, char *file, unsigned int line)
{

    notify(0, level, count, string);

}

static unsigned int onnotify(struct message *message)
{

    struct message_notify *request = message_validate(message);

    if (!request)
        return MESSAGE_FAILED;

    notify(message->source, request->level, cstring_length(request->text), request->text);

    return MESSAGE_OK;

}

static unsigned int place(unsigned int target, struct message *message)
{

    switch (message->type)
    {

    case MESSAGE_TYPE_NOTIFY:
        return onnotify(message);

    }

    return link_place(target, message);

}

void module_init(void)
{

    debug_initinterface(&debuginterface, debuginterface_write);
    node_init(&server, NODE_SERVER, 0, place);
    service_init(&service, "log");

}

void module_register(void)
{

    debug_registerinterface(&debuginterface);
    service_register(&service, node_attach(&server));

}

void module_unregister(void)
{

    service_unregister(&service);
    node_detach(&server);
    link_clear(&server);
    debug_unregisterinterface(&debuginterface);

}

