#include <fudge.h>
#include "call.h"
#include "page.h"
#include "channel.h"
#include "config.h"
#include "fs.h"

#define CHANNEL_EVENTS                  256
#define CHANNEL_STATE_OPENED            0
#define CHANNEL_STATE_CLOSING           1
#define CHANNEL_STATE_CLOSED            2
#define CHANNEL_POLLS                   8
#define CHANNEL_WAITS                   8

struct watch
{

    unsigned int target;
    unsigned int number;

};

static void (*listeners[CHANNEL_EVENTS])(struct message *message);
static struct message_box held[CHANNEL_POLLS];
static struct message_box waited[CHANNEL_WAITS];
static struct message_box replies[MESSAGE_CHANNELS];
static struct message_box dropped;
static unsigned int state;
static unsigned int depth;
static unsigned int polls;
static unsigned int waits;
static unsigned int owner;
static unsigned int exitcode;
static struct message_pipe pipe;
static struct watch watches[BOARD_SIZE];
static unsigned int nwatches;
static unsigned int turn;

static unsigned int toolong(void);

static void route(struct message_route *out, unsigned int target, unsigned int event)
{

    unsigned int i;

    out->to = event;
    out->target = target;

    if (target != owner && !(pipe.prev && target == pipe.prev))
        return;

    for (i = 0; i < pipe.nroutes; i++)
    {

        if (pipe.routes[i].event == event)
        {

            out->to = pipe.routes[i].to;
            out->target = (pipe.routes[i].target) ? pipe.routes[i].target : owner;

            return;

        }

    }

}

static void apply(struct message *message)
{

    struct message_pipe *received;

    switch (message->type)
    {

    case MESSAGE_TYPE_MAIN:
        owner = message->source;

        break;

    case MESSAGE_TYPE_PIPE:
        received = message_validate(message);

        if (received)
        {

            buffer_copy(&pipe, received, sizeof (struct message_pipe));

            if (pipe.nroutes > PIPE_ROUTES)
                pipe.nroutes = PIPE_ROUTES;

            if (pipe.nterms > PIPE_ROUTES)
                pipe.nterms = PIPE_ROUTES;

        }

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

static unsigned int getnumber(unsigned int target)
{

    struct board_entry *board = (struct board_entry *)BOARD_VBASE;

    return board[target % BOARD_SIZE].number;

}

static unsigned int findwatch(unsigned int target)
{

    unsigned int i;

    for (i = 0; i < nwatches; i++)
    {

        if (watches[i].target % BOARD_SIZE == target % BOARD_SIZE)
            break;

    }

    return i;

}

static void watch(unsigned int target)
{

    unsigned int i = findwatch(target);

    if (i == nwatches || watches[i].target != target)
    {

        watches[i].target = target;
        watches[i].number = getnumber(target);

        if (i == nwatches)
            nwatches++;

    }

}

static void unwatch(unsigned int target)
{

    unsigned int i = findwatch(target);

    if (i < nwatches && watches[i].target == target)
    {

        nwatches--;

        watches[i].target = watches[nwatches].target;
        watches[i].number = watches[nwatches].number;

    }

}

static unsigned int findchange(void)
{

    unsigned int i;

    for (i = 0; i < nwatches; i++)
    {

        unsigned int index = (turn + i) % nwatches;

        if (watches[index].number != getnumber(watches[index].target))
            return index;

    }

    return nwatches;

}

static unsigned int pickchange(struct message_box *box)
{

    unsigned int index = findchange();

    if (index < nwatches)
    {

        watches[index].number = getnumber(watches[index].target);
        turn = index + 1;

        message_init(&box->message, MESSAGE_TYPE_CHANGE, watches[index].target, 0, box->payload);

        return MESSAGE_OK;

    }

    return MESSAGE_RETRY;

}

static unsigned int picknext(struct message_box *box, unsigned int flags)
{

    unsigned int status = call_pick(0, box, (findchange() < nwatches) ? 0 : flags);

    return (status == MESSAGE_RETRY) ? pickchange(box) : status;

}

static unsigned int pick(struct message_box *box)
{

    while (!depth && state != CHANNEL_STATE_CLOSED)
    {

        switch (picknext(box, MESSAGE_FLAG_BLOCK))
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
        {

            if (state != CHANNEL_STATE_CLOSED)
                channel_wait(0);
            else
                call_pick(0, &dropped, 0);

        }

    }

    return ((status & ~MESSAGE_KERNEL) == MESSAGE_OK) ? status : 0;

}

static unsigned int place(unsigned int target, unsigned int event, unsigned int count, void *data, unsigned int page)
{

    if (!page && !message_isdata(event) && count > MESSAGE_CONTROLSIZE)
        return toolong();

    if (deliver(0, target, event, count, data, page))
    {

        if (event == MESSAGE_TYPE_LINK)
            watch(target);

        if (event == MESSAGE_TYPE_UNLINK)
            unwatch(target);

        return event;

    }

    return 0;

}

static void unhandled(struct message *message)
{

    struct message_readrequest *readrequest;
    struct message_writerequest *writerequest;
    struct message_route notifyroute;
    struct message_notify notify;
    void *data = 0;

    switch (message->type)
    {

    case MESSAGE_TYPE_READREQUEST:
        readrequest = message_validate(message);
        data = (readrequest) ? page_address(readrequest->page) : 0;

        break;

    case MESSAGE_TYPE_WRITEREQUEST:
        writerequest = message_validate(message);
        data = (writerequest) ? page_address(writerequest->page) : 0;

        break;

    case MESSAGE_TYPE_INFO:
    case MESSAGE_TYPE_WALKREQUEST:
    case MESSAGE_TYPE_STATREQUEST:
    case MESSAGE_TYPE_CREATEREQUEST:
    case MESSAGE_TYPE_REMOVEREQUEST:
        break;

    case MESSAGE_TYPE_NOTIFY:
        if (owner && message->source != owner)
        {

            route(&notifyroute, owner, MESSAGE_TYPE_NOTIFY);
            place(notifyroute.target, notifyroute.to, message->length, message->data, 0);

        }

        return;

    default:
        return;

    }

    buffer_clear(&notify, sizeof (struct message_notify));
    cstring_write(notify.text, MESSAGE_TEXTSIZE, "Request not supported", 0);

    notify.level = MESSAGE_NOTIFY_ERROR;

    if (data)
        buffer_copy(data, &notify, sizeof (struct message_notify));

    if (!data || !place(message->source, MESSAGE_TYPE_NOTIFY, sizeof (struct message_notify), 0, page_number(data)))
        place(message->source, MESSAGE_TYPE_NOTIFY, sizeof (struct message_notify), &notify, 0);

}

static void dispatch(struct message *message)
{

    apply(message);

    switch (message->type)
    {

    case MESSAGE_TYPE_CONFIG:
        config_store(message->data, message->length);

        break;

    case MESSAGE_TYPE_PWD:
        if (!message->length)
            place(message->source, MESSAGE_TYPE_PWD, cstring_length_zero(fs_getpwd()), fs_getpwd(), 0);

        if (message_validate(message))
            fs_setpwd(message->data);

        break;

    }

    if (message->type < CHANNEL_EVENTS && listeners[message->type])
        listeners[message->type](message);
    else
        unhandled(message);

}

static unsigned int notify(unsigned int target, unsigned int level, unsigned int count, void *text)
{

    struct message_notify message;

    if (count >= MESSAGE_TEXTSIZE)
        return toolong();

    buffer_clear(&message, sizeof (struct message_notify));
    buffer_copy(message.text, text, count);

    message.level = level;

    return channel_send((target) ? target : owner, MESSAGE_TYPE_NOTIFY, sizeof (struct message_notify), &message);

}

static unsigned int toolong(void)
{

    char *text = "Control message too long\n";

    if (owner)
        notify(owner, MESSAGE_NOTIFY_ERROR, cstring_length(text), text);

    return 0;

}

unsigned int channel_send(unsigned int target, unsigned int event, unsigned int count, void *data)
{

    struct message_route found;

    if (event == MESSAGE_TYPE_NOTIFY)
    {

        struct message message;
        struct message_notify *request;

        message_init(&message, event, owner, count, data);

        request = message_validate(&message);

        if (!request)
            return 0;

        if (request->level <= MESSAGE_NOTIFY_ERROR && exitcode == MESSAGE_STATUS_OK)
            exitcode = MESSAGE_STATUS_ERROR;

    }

    route(&found, target, event);

    return place(found.target, found.to, count, data, 0);

}

unsigned int channel_give(unsigned int target, unsigned int event, unsigned int count, void *page)
{

    unsigned int number = page_number(page);

    return (number) ? place(target, event, count, 0, number) : 0;

}

unsigned int channel_forward(unsigned int target, unsigned int event, struct message *message)
{

    struct message_route found;

    route(&found, target, event);

    if (message->page && message_isdata(found.to))
    {

        if (!place(found.target, found.to, message->length, 0, message->page))
            return 0;

        message->page = 0;

        return found.to;

    }

    return channel_send(target, event, message->length, message->data);

}

unsigned int channel_sendpath(unsigned int target, char *path)
{

    struct message_path message;
    char trimmed[MESSAGE_PATHSIZE];
    unsigned int length = cstring_length(path);

    if (length >= MESSAGE_PATHSIZE)
        return toolong();

    buffer_clear(&message, sizeof (struct message_path));
    buffer_copy(message.path, path, length);
    buffer_copy(trimmed, path, length + 1);

    while (length > 1 && trimmed[length - 1] == '/' && trimmed[length - 2] != ':')
        trimmed[--length] = '\0';

    message.target = fs_auth(trimmed);
    message.parent = (message.target) ? fs_walkparent(message.target, trimmed) : 0;
    message.id = (message.target) ? fs_walk(message.target, 0, trimmed) : 0;

    return channel_send(target, MESSAGE_TYPE_PATH, sizeof (struct message_path), &message);

}

unsigned int channel_sendtext(unsigned int target, unsigned int event, char *text)
{

    struct message_id message;
    unsigned int length = cstring_length(text);

    if (length >= MESSAGE_IDSIZE)
        return toolong();

    buffer_clear(&message, sizeof (struct message_id));
    buffer_copy(message.id, text, length);

    return channel_send(target, event, sizeof (struct message_id), &message);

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

unsigned int channel_request(unsigned int target, unsigned int event, unsigned int count, void *data, unsigned int reply, unsigned int capacity, void *buffer)
{

    if (depth + 1 < MESSAGE_CHANNELS)
    {

        struct message_box *box;
        unsigned int picked = MESSAGE_FAILED;

        depth++;

        box = &replies[depth];

        if (deliver(depth, target, event, count, data, 0))
        {

            picked = call_pick(depth, box, 0);

            while (picked == MESSAGE_RETRY)
                picked = call_pick(depth, box, MESSAGE_FLAG_BLOCK);

        }

        depth--;

        return (picked == MESSAGE_OK && box->message.type == reply) ? buffer_read(buffer, capacity, box->message.data, box->message.length, 0) : 0;

    }

    return 0;

}

unsigned int channel_wait(unsigned int flags)
{

    struct message_box *box;
    unsigned int status;
    unsigned int open = 0;

    if ((depth && flags) || waits >= CHANNEL_WAITS)
        return 0;

    box = &waited[waits++];

    while (state != CHANNEL_STATE_CLOSED && (status = picknext(box, flags)) != MESSAGE_FAILED)
    {

        if (status == MESSAGE_OK)
        {

            dispatch(&box->message);

            flags = 0;

        }

        else if (!flags)
        {

            open = 1;

            break;

        }

    }

    waits--;

    return open;

}

void channel_hold(void)
{

    while (channel_wait(MESSAGE_FLAG_BLOCK));

}

void channel_loop(void)
{

    struct message_box *box;

    if (waits >= CHANNEL_WAITS)
        return;

    box = &waited[waits++];

    while (state == CHANNEL_STATE_OPENED && pick(box))
        dispatch(&box->message);

    waits--;

}

struct message *channel_poll(unsigned int source, unsigned int event)
{

    if (polls < CHANNEL_POLLS)
    {

        struct message_box *box = &held[polls++];
        struct message *found = 0;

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

    return 0;

}

unsigned int channel_lookup(char *name)
{

    return fs_walk(MESSAGE_ROOT, 0, name);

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

unsigned int channel_exit(void)
{

    unsigned int i;

    for (i = 0; i < pipe.nterms; i++)
        place((pipe.terms[i].target) ? pipe.terms[i].target : owner, pipe.terms[i].to, 0, 0, 0);

    return exitcode;

}

