#include <fudge.h>
#include "call.h"
#include "page.h"
#include "channel.h"
#include "config.h"

#define CHANNEL_EVENTS                  256
#define CHANNEL_STATE_OPENED            0
#define CHANNEL_STATE_CLOSING           1
#define CHANNEL_STATE_CLOSED            2
#define CHANNEL_POLLS                   8

static void (*listeners[CHANNEL_EVENTS])(struct message *message);
static struct message_box held[CHANNEL_POLLS];
static struct message_box replies[MESSAGE_CHANNELS];
static unsigned int state;
static unsigned int depth;
static unsigned int polls;
static unsigned int owner;
static unsigned int exitcode;
static struct message_pipe pipe;

static struct message_route *findroute(unsigned int target, unsigned int event)
{

    unsigned int i;

    if (target != owner && !(pipe.prev && target == pipe.prev))
        return 0;

    for (i = 0; i < pipe.nroutes; i++)
    {

        if (pipe.routes[i].event == event)
            return &pipe.routes[i];

    }

    return 0;

}

static unsigned int resolve(unsigned int target)
{

    return (target) ? target : owner;

}

static unsigned int routeevent(unsigned int target, unsigned int event)
{

    struct message_route *found = findroute(target, event);

    return (found) ? found->to : event;

}

static unsigned int routetarget(unsigned int target, unsigned int event)
{

    struct message_route *found = findroute(target, event);

    return (found) ? resolve(found->target) : target;

}

static void setpipe(struct message *message)
{

    struct message_pipe *received = message_validate(MESSAGE_TYPE_PIPE, message->data, message->length);

    if (received)
    {

        buffer_copy(&pipe, received, sizeof (struct message_pipe));

        if (pipe.nroutes > PIPE_ROUTES)
            pipe.nroutes = PIPE_ROUTES;

        if (pipe.nterms > PIPE_ROUTES)
            pipe.nterms = PIPE_ROUTES;

    }

}

static unsigned int canpick(void)
{

    return state != CHANNEL_STATE_CLOSED;

}

static void apply(struct message *message)
{

    switch (message->type)
    {

    case MESSAGE_TYPE_MAIN:
        owner = message->source;

        break;

    case MESSAGE_TYPE_PIPE:
        setpipe(message);

        break;

    case MESSAGE_TYPE_TERM:
        if (state == CHANNEL_STATE_OPENED)
            state = CHANNEL_STATE_CLOSING;

        break;

    case MESSAGE_TYPE_INTERRUPT:
        state = CHANNEL_STATE_CLOSED;

        break;

    }

}

static unsigned int pick(struct message_box *box)
{

    while (!depth && canpick())
    {

        switch (call_pick(0, box, MESSAGE_FLAG_BLOCK))
        {

        case MESSAGE_OK:
            return box->message.type;

        case MESSAGE_FAILED:
            return 0;

        }

    }

    return 0;

}

static unsigned int deliver(unsigned int ichannel, unsigned int target, unsigned int event, unsigned int count, void *data, unsigned int page)
{

    unsigned int status;

    while (((status = call_place(ichannel, target, event, count, data, page)) & ~MESSAGE_KERNEL) == MESSAGE_RETRY)
    {

        if (!(status & MESSAGE_KERNEL))
            channel_drain();

    }

    return ((status & ~MESSAGE_KERNEL) == MESSAGE_OK) ? status : 0;

}

static unsigned int isrequest(unsigned int event)
{

    switch (event)
    {

    case MESSAGE_TYPE_INFO:
    case MESSAGE_TYPE_WALKREQUEST:
    case MESSAGE_TYPE_READREQUEST:
    case MESSAGE_TYPE_WRITEREQUEST:
    case MESSAGE_TYPE_STATREQUEST:
    case MESSAGE_TYPE_CREATEREQUEST:
    case MESSAGE_TYPE_REMOVEREQUEST:
        return 1;

    }

    return 0;

}

static unsigned int handedpage(struct message *message)
{

    struct message_readrequest *readrequest;
    struct message_writerequest *writerequest;

    switch (message->type)
    {

    case MESSAGE_TYPE_READREQUEST:
        readrequest = message_validate(MESSAGE_TYPE_READREQUEST, message->data, message->length);

        return (readrequest) ? readrequest->page : 0;

    case MESSAGE_TYPE_WRITEREQUEST:
        writerequest = message_validate(MESSAGE_TYPE_WRITEREQUEST, message->data, message->length);

        return (writerequest) ? writerequest->page : 0;

    }

    return 0;

}

static void refuse(struct message *message)
{

    void *data = page_address(handedpage(message));
    struct message_notify notify;

    buffer_clear(&notify, sizeof (struct message_notify));
    cstring_write(notify.text, MESSAGE_TEXTSIZE, "Request not supported", 0);

    notify.level = MESSAGE_NOTIFY_ERROR;

    if (data)
        buffer_copy(data, &notify, sizeof (struct message_notify));

    if (!data || !deliver(0, message->source, MESSAGE_TYPE_NOTIFY, sizeof (struct message_notify), 0, page_number(data)))
        deliver(0, message->source, MESSAGE_TYPE_NOTIFY, sizeof (struct message_notify), &notify, 0);

}

static unsigned int place(unsigned int target, unsigned int event, unsigned int count, void *data);

static void dispatch(struct message *message)
{

    apply(message);

    if (message->type == MESSAGE_TYPE_CONFIG)
        config_store(message->data, message->length);

    if (message->type < CHANNEL_EVENTS && listeners[message->type])
        listeners[message->type](message);
    else if (isrequest(message->type))
        refuse(message);
    else if (message->type == MESSAGE_TYPE_NOTIFY && owner && message->source != owner)
        place(routetarget(owner, MESSAGE_TYPE_NOTIFY), routeevent(owner, MESSAGE_TYPE_NOTIFY), message->length, message->data);

}

static unsigned int notify(unsigned int target, unsigned int level, unsigned int count, void *text)
{

    struct message_notify message;

    if (count >= MESSAGE_TEXTSIZE)
        return channel_toolong();

    buffer_clear(&message, sizeof (struct message_notify));
    buffer_copy(message.text, text, count);

    message.level = level;

    return channel_send(resolve(target), MESSAGE_TYPE_NOTIFY, sizeof (struct message_notify), &message);

}

unsigned int channel_toolong(void)
{

    char *text = "Control message too long\n";

    if (owner)
        notify(owner, MESSAGE_NOTIFY_ERROR, cstring_length(text), text);

    return 0;

}

static unsigned int place(unsigned int target, unsigned int event, unsigned int count, void *data)
{

    if (message_isdata(event))
    {

        void *page;

        if (count > PAGE_SIZE)
            return 0;

        page = page_alloc();

        buffer_copy(page, data, count);

        return (deliver(0, target, event, count, 0, page_number(page))) ? event : 0;

    }

    if (count > MESSAGE_CONTROLSIZE)
        return channel_toolong();

    return (deliver(0, target, event, count, data, 0)) ? event : 0;

}

unsigned int channel_send(unsigned int target, unsigned int event, unsigned int count, void *data)
{

    if (event == MESSAGE_TYPE_NOTIFY)
    {

        struct message_notify *message = message_validate(MESSAGE_TYPE_NOTIFY, data, count);

        if (!message)
            return 0;

        if (message->level <= MESSAGE_NOTIFY_ERROR && exitcode == MESSAGE_STATUS_OK)
            exitcode = MESSAGE_STATUS_ERROR;

    }

    return place(routetarget(target, event), routeevent(target, event), count, data);

}

unsigned int channel_give(unsigned int target, unsigned int event, unsigned int count, void *page)
{

    return (deliver(0, target, event, count, 0, page_number(page))) ? event : 0;

}

unsigned int channel_forward(unsigned int target, unsigned int event, struct message *message)
{

    unsigned int to = routeevent(target, event);

    if (message->page && message_isdata(to))
    {

        if (!deliver(0, routetarget(target, event), to, message->length, 0, message->page))
            return 0;

        message->page = 0;

        return to;

    }

    return channel_send(target, event, message->length, message->data);

}

unsigned int channel_sendid(unsigned int target, unsigned int event, char *id)
{

    struct message_id message;

    if (cstring_length(id) >= MESSAGE_IDSIZE)
        return channel_toolong();

    buffer_clear(&message, sizeof (struct message_id));
    buffer_copy(message.id, id, cstring_length(id));

    return channel_send(target, event, sizeof (struct message_id), &message);

}

unsigned int channel_sendpath(unsigned int target, char *path)
{

    struct message_path message;

    if (cstring_length(path) >= MESSAGE_PATHSIZE)
        return channel_toolong();

    buffer_clear(&message, sizeof (struct message_path));
    buffer_copy(message.path, path, cstring_length(path));

    return channel_send(target, MESSAGE_TYPE_PATH, sizeof (struct message_path), &message);

}

unsigned int channel_send_fmtv(unsigned int target, unsigned int event, char *fmt, void **args)
{

    char buffer[MESSAGE_SIZE];

    return channel_send(target, event, cstring_write_fmtv(buffer, MESSAGE_SIZE, 0, fmt, args), buffer);

}

unsigned int channel_notifyv(unsigned int target, unsigned int level, char *fmt, void **args)
{

    char buffer[MESSAGE_SIZE];

    return notify(target, level, cstring_write_fmtv(buffer, MESSAGE_SIZE, 0, fmt, args), buffer);

}

struct message *channel_ask(unsigned int target, unsigned int event, unsigned int count, void *data, unsigned int reply, struct message_box *box)
{

    unsigned int picked = MESSAGE_FAILED;

    if (depth + 1 >= MESSAGE_CHANNELS)
        return 0;

    depth++;

    if (deliver(depth, target, event, count, data, 0))
    {

        picked = call_pick(depth, box, 0);

        while (picked == MESSAGE_RETRY)
            picked = call_pick(depth, box, MESSAGE_FLAG_BLOCK);

    }

    depth--;

    return (picked == MESSAGE_OK && box->message.type == reply) ? &box->message : 0;

}

unsigned int channel_request(unsigned int target, unsigned int event, unsigned int count, void *data, unsigned int reply, unsigned int capacity, void *buffer)
{

    struct message *message = (depth + 1 < MESSAGE_CHANNELS) ? channel_ask(target, event, count, data, reply, &replies[depth + 1]) : 0;

    return (message) ? buffer_read(buffer, capacity, message->data, message->length, 0) : 0;

}

unsigned int channel_process(void)
{

    struct message_box box;

    if (pick(&box))
    {

        dispatch(&box.message);

        return box.message.type;

    }

    return 0;

}

unsigned int channel_drain(void)
{

    struct message_box box;
    unsigned int status = MESSAGE_FAILED;

    while (canpick() && (status = call_pick(0, &box, 0)) == MESSAGE_OK)
    {

        dispatch(&box.message);

    }

    return canpick() && status == MESSAGE_RETRY;

}

void channel_hold(void)
{

    while (channel_process());

}

void channel_loop(void)
{

    while (state == CHANNEL_STATE_OPENED && channel_process());

}

struct message *channel_poll(unsigned int source, unsigned int event)
{

    struct message_box *box;
    struct message *found = 0;

    if (polls >= CHANNEL_POLLS)
        return 0;

    box = &held[polls++];

    while (pick(box))
    {

        if ((!source || box->message.source == source) && (!event || box->message.type == event))
        {

            apply(&box->message);

            found = &box->message;

            break;

        }

        dispatch(&box->message);

        if (box->message.source == source && box->message.type == MESSAGE_TYPE_STATUS)
            break;

    }

    polls--;

    return found;

}

unsigned int channel_walk(unsigned int target, unsigned int parent, char *path)
{

    struct {struct message_walkrequest request; char path[MESSAGE_PATHSIZE];} message;
    struct message_walkresponse response;
    unsigned int length = cstring_length(path);

    if (length > MESSAGE_PATHSIZE)
        return channel_toolong();

    buffer_clear(&message, sizeof (message));
    buffer_copy(message.path, path, length);

    message.request.parent = parent;
    message.request.length = length;

    return (channel_request(target, MESSAGE_TYPE_WALKREQUEST, sizeof (message), &message, MESSAGE_TYPE_WALKRESPONSE, sizeof (struct message_walkresponse), &response)) ? response.id : 0;

}

unsigned int channel_lookup(char *name)
{

    return channel_walk(MESSAGE_ROOT, 0, name);

}

unsigned int channel_announce(char *name)
{

    return call_announce(0, cstring_length(name), name) == MESSAGE_OK;

}

void channel_bind(unsigned int event, void (*callback)(struct message *message))
{

    listeners[event] = callback;

}

void channel_close(void)
{

    state = CHANNEL_STATE_CLOSED;

}

void channel_setstatus(unsigned int code)
{

    exitcode = code;

}

void channel_exit(void)
{

    unsigned int i;

    for (i = 0; i < pipe.nterms; i++)
        place(resolve(pipe.terms[i].target), pipe.terms[i].to, 0, 0);

    if (owner)
    {

        struct message_status message;

        message.code = exitcode;

        place(owner, MESSAGE_TYPE_STATUS, sizeof (struct message_status), &message);

    }

}

static void abortplace(unsigned int target, unsigned int event, unsigned int count, void *data)
{

    while ((call_place(0, target, event, count, data, 0) & ~MESSAGE_KERNEL) == MESSAGE_RETRY)
    {

        struct message_box box;

        call_pick(0, &box, 0);

    }

}

void channel_abort(void)
{

    unsigned int i;

    if (owner)
    {

        struct message_notify message;

        buffer_clear(&message, sizeof (struct message_notify));
        buffer_copy(message.text, "Process aborted\n", 16);

        message.level = MESSAGE_NOTIFY_ERROR;

        abortplace(routetarget(owner, MESSAGE_TYPE_NOTIFY), routeevent(owner, MESSAGE_TYPE_NOTIFY), sizeof (struct message_notify), &message);

    }

    for (i = 0; i < pipe.nterms; i++)
        abortplace(resolve(pipe.terms[i].target), pipe.terms[i].to, 0, 0);

    if (owner)
    {

        struct message_status message;

        message.code = MESSAGE_STATUS_ABORTED;

        abortplace(owner, MESSAGE_TYPE_STATUS, sizeof (struct message_status), &message);

    }

}

