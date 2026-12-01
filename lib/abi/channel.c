#include <fudge.h>
#include "call.h"
#include "page.h"
#include "channel.h"

#define CHANNEL_EVENTS                  256
#define CHANNEL_STATE_OPENED            0
#define CHANNEL_STATE_CLOSING           1
#define CHANNEL_STATE_CLOSED            2

struct inbox
{

    struct message_box boxes[MESSAGE_SLOTS];
    struct message_box held;
    unsigned int index;
    unsigned int count;
    unsigned int state;

};

static void (*listeners[CHANNEL_EVENTS])(struct message *message);
static struct inbox inbox;
static unsigned int depth;
static unsigned int owner;
static unsigned int status;
static struct message_pipe pipe;

static struct message_route *findroute(unsigned int event)
{

    unsigned int i;

    for (i = 0; i < pipe.nroutes && i < PIPE_ROUTES; i++)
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

static struct message_route route(unsigned int target, unsigned int event)
{

    /* where a message to the owner or the previous stage really goes: to = the event sent, target = the task */
    struct message_route result;

    result.event = event;
    result.to = event;
    result.target = target;

    if (target == owner || (pipe.prev && target == pipe.prev))
    {

        struct message_route *found = findroute(event);

        if (found)
        {

            result.to = found->to;
            result.target = resolve(found->target);

        }

    }

    return result;

}

static void setpipe(struct message *message)
{

    struct message_pipe *received = message_validate(MESSAGE_TYPE_MAIN, message->data, message->length);

    owner = message->source;

    if (received)
    {

        buffer_copy(&pipe, received, sizeof (struct message_pipe));

        if (pipe.nroutes > PIPE_ROUTES)
            pipe.nroutes = PIPE_ROUTES;

        if (pipe.nterms > PIPE_ROUTES)
            pipe.nterms = PIPE_ROUTES;

    }

    else
        message_initpipe(&pipe);

}

static unsigned int frominput(unsigned int source)
{

    if (pipe.prev)
        return source == pipe.prev;

    if (owner)
        return source == owner;

    return 1;

}

static void finish(struct message *message)
{

    /* mail was copied out when picked, so only a page given with a message is left to give back */
    if (message->page)
        page_free(message->data);

    message->page = 0;

}

static void copybox(struct message_box *to, struct message_box *from)
{

    /* a box is moved or copied whole: mail data is its own payload, a page stays where it is */
    buffer_copy(to, from, sizeof (struct message_box));

    if (from->message.data == from->payload)
        to->message.data = to->payload;

}

static unsigned int fill(unsigned int flags)
{

    unsigned int status;
    unsigned int i;

    for (i = 0; inbox.index + i < inbox.count; i++)
        copybox(&inbox.boxes[i], &inbox.boxes[inbox.index + i]);

    inbox.index = 0;
    inbox.count = i;

    if (inbox.count == MESSAGE_SLOTS)
        return MESSAGE_OK;

    status = call_pick(0, &inbox.boxes[inbox.count], MESSAGE_SLOTS - inbox.count, flags);

    if (status == MESSAGE_OK)
    {

        while (inbox.count < MESSAGE_SLOTS && inbox.boxes[inbox.count].message.type)
            inbox.count++;

    }

    return status;

}

static unsigned int take(struct message_box *box, unsigned int flags)
{

    /* the message held from the last pick is finished with: a handler may pick more before it is done with its own */
    finish(&inbox.held.message);

    if (inbox.index == inbox.count)
    {

        unsigned int status = fill(flags);

        if (status != MESSAGE_OK)
            return status;

    }

    copybox(box, &inbox.boxes[inbox.index++]);

    return MESSAGE_OK;

}

static struct message *hand(struct message_box *box)
{

    /* the message is the caller's until its next pick, and so is a page given with it */
    copybox(&inbox.held, box);

    return &inbox.held.message;

}

static unsigned int canpick(void)
{

    return inbox.state != CHANNEL_STATE_CLOSED;

}

static void apply(struct message *message)
{

    /* what a message does to the channel itself, before any listener sees it */
    switch (message->type)
    {

    case MESSAGE_TYPE_MAIN:
        setpipe(message);

        break;

    case MESSAGE_TYPE_TERM:
        if (inbox.state == CHANNEL_STATE_OPENED && frominput(message->source))
            inbox.state = CHANNEL_STATE_CLOSING;

        break;

    case MESSAGE_TYPE_INTERRUPT:
        inbox.state = CHANNEL_STATE_CLOSED;

        break;

    }

}

static void dispatch(struct message *message)
{

    apply(message);

    if (message->type < CHANNEL_EVENTS && listeners[message->type])
        listeners[message->type](message);

}

static unsigned int pick(struct message_box *box)
{

    /* a blocking pick waits for any mail at all, so it is only allowed outside a request */
    while (!depth && canpick())
    {

        switch (take(box, MESSAGE_FLAG_BLOCK))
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

    /* a refused send handles this task's own mail before it tries again: whoever waits on this task may be the one in the way, but a kernel server never is */
    while (((status = call_place(ichannel, target, event, count, data, page)) & ~MESSAGE_KERNEL) == MESSAGE_RETRY)
    {

        if (!(status & MESSAGE_KERNEL))
            channel_drain();

    }

    return ((status & ~MESSAGE_KERNEL) == MESSAGE_OK) ? status : 0;

}

static unsigned int placepage(unsigned int target, unsigned int event, unsigned int count, void *data)
{

    /* the payload goes in a new page; the page is the receiver's to free once read */
    void *page;

    if (count > PAGE_SIZE)
        return 0;

    page = page_alloc();

    buffer_copy(page, data, count);

    if (channel_give(target, event, count, page))
        return event;

    page_free(page);

    return 0;

}

unsigned int channel_toolong(void)
{

    /* control is small and never cut short: one too large fails, reported where this task reports its errors */
    char *error = "Control message too long\n";

    if (owner)
        channel_send(owner, MESSAGE_TYPE_ERROR, cstring_length(error), error);

    return 0;

}

static unsigned int place(unsigned int target, unsigned int event, unsigned int count, void *data)
{

    if (message_isdata(event))
        return placepage(target, event, count, data);

    if (count > MESSAGE_CONTROLSIZE)
        return channel_toolong();

    return (deliver(0, target, event, count, data, 0)) ? event : 0;

}

static void flush(unsigned int ichannel)
{

    /* anything still in a reply channel when a request starts is from an earlier one */
    struct message_box box;

    while (call_pick(ichannel, &box, 1, 0) == MESSAGE_OK)
        finish(&box.message);

}

static unsigned int await(unsigned int ichannel, unsigned int target, unsigned int kernel, struct message_box *box)
{

    /* the reply comes first; the task's own mail is handled while there is none, and it sleeps only when both are empty; a kernel server never waits on a task, so its reply is waited for alone */
    for (;;)
    {

        unsigned int status = call_pick(ichannel, box, 1, 0);

        if (status == MESSAGE_RETRY)
        {

            if (!kernel)
                channel_drain();

            status = call_pick(ichannel, box, 1, MESSAGE_FLAG_BLOCK);

        }

        if (status == MESSAGE_FAILED)
            return 0;

        if (status == MESSAGE_OK && box->message.source == target)
            return 1;

        if (status == MESSAGE_OK)
            finish(&box->message);

    }

}

unsigned int channel_send(unsigned int target, unsigned int event, unsigned int count, void *data)
{

    struct message_route to;
    struct message_error error;

    /* an error is a fixed control message: the text given, up to its end, goes in the struct */
    if (event == MESSAGE_TYPE_ERROR)
    {

        unsigned int length = buffer_findbyte(data, count, '\0');

        if (length >= MESSAGE_TEXTSIZE)
            return channel_toolong();

        buffer_clear(&error, sizeof (struct message_error));
        buffer_copy(error.text, data, length);

        count = sizeof (struct message_error);
        data = &error;

        if (status == MESSAGE_STATUS_OK)
            status = MESSAGE_STATUS_ERROR;

    }

    to = route(target, event);

    return place(to.target, to.to, count, data);

}

unsigned int channel_give(unsigned int target, unsigned int event, unsigned int count, void *page)
{

    /* a page this task holds goes to the target as named, unrouted; once given it is the receiver's */
    return (count <= PAGE_SIZE && deliver(0, target, event, count, 0, page_number(page))) ? event : 0;

}

unsigned int channel_forward(unsigned int target, unsigned int event, struct message *message)
{

    /* data that came in a page goes on in that page; the message no longer holds it */
    struct message_route to = route(target, event);

    if (message->page && message_isdata(to.to))
    {

        if (!deliver(0, to.target, to.to, message->length, 0, message->page))
            return 0;

        message->page = 0;

        return to.to;

    }

    return channel_send(target, event, message->length, message->data);

}

unsigned int channel_sendoption(unsigned int target, char *key, char *value)
{

    struct message_option option;

    if (cstring_length(key) >= MESSAGE_KEYSIZE || cstring_length(value) >= MESSAGE_VALUESIZE)
        return channel_toolong();

    buffer_clear(&option, sizeof (struct message_option));
    buffer_copy(option.key, key, cstring_length(key));
    buffer_copy(option.value, value, cstring_length(value));

    return channel_send(target, MESSAGE_TYPE_OPTION, sizeof (struct message_option), &option);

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

unsigned int channel_request(unsigned int target, unsigned int event, unsigned int count, void *data, unsigned int reply, unsigned int capacity, void *buffer)
{

    struct message_box box;
    unsigned int length = 0;
    unsigned int status;

    /* the request goes out on the channel below the caller, which takes only its reply; the reply's payload is copied out if it is the event asked for */
    if (depth + 1 >= MESSAGE_CHANNELS)
        return 0;

    depth++;

    flush(depth);

    status = deliver(depth, target, event, count, data, 0);

    if (status && await(depth, target, status & MESSAGE_KERNEL, &box))
    {

        if (box.message.type == reply)
            length = buffer_read(buffer, capacity, box.message.data, box.message.length, 0);

        finish(&box.message);

    }

    depth--;

    return length;

}

struct message *channel_pick(void)
{

    /* the caller handles the message itself; only what it does to the channel is applied */
    struct message_box box;

    if (pick(&box))
    {

        apply(&box.message);

        return hand(&box);

    }

    return 0;

}

unsigned int channel_process(void)
{

    struct message_box box;

    if (pick(&box))
    {

        dispatch(&box.message);
        finish(&box.message);

        return box.message.type;

    }

    return 0;

}

unsigned int channel_drain(void)
{

    /* what is waiting is handled without blocking: 1 if the channel is empty now, 0 if it closed */
    struct message_box box;
    unsigned int status = MESSAGE_FAILED;

    while (canpick() && (status = take(&box, 0)) == MESSAGE_OK)
    {

        dispatch(&box.message);
        finish(&box.message);

    }

    return canpick() && status == MESSAGE_RETRY;

}

void channel_hold(void)
{

    /* until the channel is closed; a term only ends channel_loop */
    while (channel_process());

}

void channel_loop(void)
{

    while (inbox.state == CHANNEL_STATE_OPENED && channel_process());

}

struct message *channel_poll(unsigned int source, unsigned int event)
{

    /* mail from the source is the caller's when it is the event asked for, or any event if none is; all other mail is handled */
    struct message_box box;

    while (pick(&box))
    {

        if (box.message.source == source && (!event || box.message.type == event))
            return hand(&box);

        dispatch(&box.message);
        finish(&box.message);

        if (box.message.source == source && box.message.type == MESSAGE_TYPE_STATUS)
            return 0;

    }

    return 0;

}

unsigned int channel_wait(unsigned int source, unsigned int event, unsigned int count, void *data)
{

    struct message *message = channel_poll(source, event);

    return (message) ? buffer_read(data, count, message->data, message->length, 0) : 0;

}

static unsigned int walk(unsigned int target, unsigned int parent, char *path, unsigned int length)
{

    struct {struct message_walkrequest request; char path[MESSAGE_PATHSIZE];} message;
    struct message_walkresponse response;

    if (length > MESSAGE_PATHSIZE)
        return channel_toolong();

    buffer_clear(&message, sizeof (message));
    buffer_copy(message.path, path, length);

    message.request.parent = parent;
    message.request.length = length;

    return (channel_request(target, MESSAGE_TYPE_WALKREQUEST, sizeof (message), &message, MESSAGE_TYPE_WALKRESPONSE, sizeof (struct message_walkresponse), &response)) ? response.id : 0;

}

static unsigned int readvalue(unsigned int target, unsigned int id)
{

    struct message_readrequest request;
    char value[16];
    void *page = page_alloc();
    unsigned int count = 0;

    request.id = id;
    request.offset = 0;
    request.count = 16;
    request.flags = 0;
    request.page = page_hand(page, target);

    if (request.page)
        count = channel_request(target, MESSAGE_TYPE_READREQUEST, sizeof (struct message_readrequest), &request, MESSAGE_TYPE_DATA, 16, value);

    /* a page that came back as the reply is freed already; one that did not is still this task's unless a task took it */
    page_free(page);

    return cstring_read_value(value, count, 10);

}

unsigned int channel_lookup(char *name)
{

    unsigned int length = cstring_length(name);
    unsigned int offset = buffer_eachbyte(name, length, ':', 0);
    unsigned int target = walk(MESSAGE_ROOT, 0, name, (offset) ? offset - 1 : length);

    if (target && offset && offset != length)
    {

        unsigned int directory;
        unsigned int file;

        directory = walk(target, 0, name + offset, length - offset);

        if (!directory)
            return 0;

        file = walk(target, directory, "inode", 5);

        return (file) ? readvalue(target, file) : 0;

    }

    return target;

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

    inbox.state = CHANNEL_STATE_CLOSED;

}

void channel_setstatus(unsigned int code)
{

    status = code;

}

void channel_exit(void)
{

    unsigned int i;

    for (i = 0; i < pipe.nterms; i++)
        place(resolve(pipe.terms[i].target), pipe.terms[i].to, 0, 0);

    if (owner)
    {

        struct message_status message;

        message.code = status;

        place(owner, MESSAGE_TYPE_STATUS, sizeof (struct message_status), &message);

    }

}

static void abortplace(unsigned int target, unsigned int event, unsigned int count, void *data)
{

    /* the task is going: what waits for it is dropped unread, only to make room for whoever is refused by it */
    struct message_box boxes[MESSAGE_SLOTS];

    while ((call_place(0, target, event, count, data, 0) & ~MESSAGE_KERNEL) == MESSAGE_RETRY)
    {

        unsigned int i;

        if (call_pick(0, boxes, MESSAGE_SLOTS, 0) != MESSAGE_OK)
            continue;

        for (i = 0; i < MESSAGE_SLOTS && boxes[i].message.type; i++)
            finish(&boxes[i].message);

    }

}

void channel_abort(void)
{

    unsigned int i;

    depth = 0;

    if (owner)
    {

        struct message_error error;
        struct message_route to = route(owner, MESSAGE_TYPE_ERROR);

        buffer_clear(&error, sizeof (struct message_error));
        buffer_copy(error.text, "Process aborted\n", 16);
        abortplace(to.target, to.to, sizeof (struct message_error), &error);

    }

    for (i = 0; i < pipe.nterms && i < PIPE_ROUTES; i++)
        abortplace(resolve(pipe.terms[i].target), pipe.terms[i].to, 0, 0);

    if (owner)
    {

        struct message_status message;

        message.code = MESSAGE_STATUS_ABORTED;

        abortplace(owner, MESSAGE_TYPE_STATUS, sizeof (struct message_status), &message);

    }

}

