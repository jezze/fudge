#include <fudge.h>
#include "node.h"
#include "debug.h"
#include "mmap.h"
#include "binary.h"
#include "service.h"
#include "mailbox.h"
#include "task.h"
#include "pool.h"
#include "kernel.h"
#include "page.h"
#include "memsrv.h"

#define CALLS                           16

static unsigned int (*calls[CALLS])(unsigned int itask, void *stack);

static void touch(void *address, unsigned int count)
{

    volatile unsigned char *bytes = address;
    unsigned int offset;

    for (offset = 0; offset < count; offset += PAGE_SIZE)
        bytes[offset];

    if (count)
        bytes[count - 1];

}

static unsigned int checkargs(void *address, unsigned int count)
{

    unsigned long vaddress = (unsigned long)address;
    struct mmap_header *header = (struct mmap_header *)KERNEL_VMMAP;
    struct mmap_entry *entry = mmap_find(header, vaddress);

    if (entry && (entry->flags & MMAP_FLAG_USERMODE) && count <= entry->size - (vaddress - entry->vaddress))
    {

        /* a page fault while a lock is held can deadlock, so everything is mapped before any lock is taken */
        touch(address, count);

        return 1;

    }

    return 0;

}

static unsigned int checkmessage(struct task *task, void *data, unsigned int count, unsigned int page)
{

    if (count > PAGE_SIZE)
        return 0;

    if (page)
        return page_borrow(task, page) != 0;

    return !count || checkargs(data, count);

}

static unsigned int debug(unsigned int itask, void *stack)
{

    struct {void *caller; char *message;} *args = stack;

    debug_fmt(DEBUG_INFO, __FILE__, __LINE__, "%s", args->message);

    return MESSAGE_OK;

}

static unsigned int kill(unsigned int itask, void *stack)
{

    struct {void *caller; unsigned int target;} *args = stack;
    struct task *task = pool_getnodetask(args->target);

    if (task)
    {

        task_signal(task, TASK_SIGNAL_KILL);

        return MESSAGE_OK;

    }

    return MESSAGE_FAILED;

}

static unsigned int callmodule(unsigned int target, unsigned int id, char *name)
{

    unsigned long address = memsrv_locate(target, id);
    struct binary_format *format = (address) ? binary_findformat(address) : 0;
    void (*call)(void) = (format) ? (void (*)(void))(format->findsymbol(address, cstring_length(name), name)) : 0;

    if (call)
        call();

    return format != 0;

}

static unsigned int load(unsigned int itask, void *stack)
{

    struct {void *caller; unsigned int target; unsigned int id;} *args = stack;

    if (callmodule(args->target, args->id, "module_init") && callmodule(args->target, args->id, "module_register"))
        return MESSAGE_OK;

    debug_fmt(DEBUG_ERROR, __FILE__, __LINE__, "load failed");

    return MESSAGE_FAILED;

}

static unsigned int unload(unsigned int itask, void *stack)
{

    struct {void *caller; unsigned int target; unsigned int id;} *args = stack;

    if (callmodule(args->target, args->id, "module_unregister"))
        return MESSAGE_OK;

    debug_fmt(DEBUG_ERROR, __FILE__, __LINE__, "unload failed");

    return MESSAGE_FAILED;

}

static unsigned int spawn(unsigned int itask, void *stack)
{

    return 0;

}

static unsigned int despawn(unsigned int itask, void *stack)
{

    struct {void *caller; unsigned int code;} *args = stack;

    kernel_despawn(pool_gettask(itask), args->code);

    return MESSAGE_OK;

}

static unsigned int pick(unsigned int itask, void *stack)
{

    struct {void *caller; unsigned int ichannel; struct message_box *box; unsigned int flags;} *args = stack;

    if (args->box && checkargs(args->box, sizeof (struct message_box)))
    {

        struct mailbox *mailbox = kernel_openchannel(pool_gettask(itask), args->ichannel);

        return (mailbox) ? mailbox_pick(mailbox, args->box, args->flags) : MESSAGE_FAILED;

    }

    debug_fmt(DEBUG_ERROR, __FILE__, __LINE__, "pick check failed");

    return MESSAGE_FAILED;

}

static unsigned int fillpage(struct task *task, struct message *message)
{

    message->page = page_alloc(task, PAGE_SENT);

    if (message->page)
        buffer_copy(page_borrow(task, message->page), message->data, message->length);
    else
        page_wait(task);

    return message->page;

}

static unsigned int placetask(struct task *task, struct mailbox *mailbox, struct message *message)
{

    if (message_isdata(message->type) && !message->page && !fillpage(task, message))
        return MESSAGE_RETRY | MESSAGE_KERNEL;

    if (message->page)
    {

        unsigned int status = mailbox_send(mailbox, task, message->page, message->type, message->length, message->source);

        if (status != MESSAGE_OK)
            page_free(task, message->page);

        return status;

    }

    return mailbox_place(mailbox, 0, message->source, message->type, message->length, message->data);

}

static unsigned int placekernel(struct task *task, unsigned int target, struct message *message)
{

    void *data = (message->page) ? page_borrow(task, message->page) : message->data;
    unsigned int status = node_place(message->source, target, message->type, message->length, data);

    if (status == MESSAGE_RETRY)
        return MESSAGE_RETRY | MESSAGE_KERNEL;

    if (message->page)
        page_free(task, message->page);

    return status;

}

static unsigned int placemessage(struct task *task, unsigned int target, struct message *message)
{

    struct mailbox *mailbox = pool_getnodemailbox(target);

    return (mailbox) ? placetask(task, mailbox, message) : placekernel(task, target, message);

}

static unsigned int placefrom(struct mailbox *mailbox, unsigned int target, struct message *message)
{

    unsigned int status = (mailbox->ichannel) ? mailbox_reserve(mailbox, target) : MESSAGE_OK;

    if (status == MESSAGE_OK)
    {

        status = placemessage(mailbox->task, target, message);

        if (status != MESSAGE_OK)
            mailbox_release(mailbox, target);

    }

    return status;

}

static void staynear(struct task *task, struct mailbox *mailbox, struct mailbox *target)
{

    /* a task that asks waits for the answer, and one that has answered its last message waits for the next */
    if (target && target->task)
        target->task->near = (mailbox->ichannel || (target->ichannel && !mailbox->queued.count)) ? task->id : 0;

}

static unsigned int place(unsigned int itask, void *stack)
{

    struct {void *caller; unsigned int ichannel; unsigned int target; unsigned int event; unsigned int count; void *data; unsigned int page;} *args = stack;
    struct task *task = pool_gettask(itask);

    if (checkmessage(task, args->data, args->count, args->page))
    {

        struct mailbox *mailbox = kernel_openchannel(task, args->ichannel);

        if (mailbox)
        {

            struct message message;
            unsigned int status;

            message_init(&message, args->event, mailbox->node.inode, args->count, args->data);

            message.page = args->page;
            status = placefrom(mailbox, args->target, &message);

            if (status == MESSAGE_OK)
                staynear(task, mailbox, pool_getnodemailbox(args->target));

            if ((status & ~MESSAGE_KERNEL) == MESSAGE_RETRY)
                task_signal(task, TASK_SIGNAL_YIELD);

            return status;

        }

    }

    else
        debug_fmt(DEBUG_ERROR, __FILE__, __LINE__, "place check failed");

    page_free(task, args->page);

    return MESSAGE_FAILED;

}

static unsigned int announce(unsigned int itask, void *stack)
{

    struct {void *caller; unsigned int ichannel; unsigned int length; char *name;} *args = stack;

    if (args->name && args->length < SERVICE_NAMESIZE && checkargs(args->name, args->length))
    {

        struct mailbox *mailbox = kernel_openchannel(pool_gettask(itask), args->ichannel);
        char name[SERVICE_NAMESIZE];

        if (mailbox)
        {

            buffer_clear(name, SERVICE_NAMESIZE);
            buffer_copy(name, args->name, args->length);
            kernel_announce(mailbox, name);

            return MESSAGE_OK;

        }

        return MESSAGE_FAILED;

    }

    debug_fmt(DEBUG_ERROR, __FILE__, __LINE__, "announce check failed");

    return MESSAGE_FAILED;

}

static unsigned int pagealloc(unsigned int itask, void *stack)
{

    struct {void *caller; unsigned int count;} *args = stack;
    struct task *task = pool_gettask(itask);
    unsigned int single = args->count == 1;
    unsigned int page = (single) ? page_alloc(task, PAGE_SENT) : page_allocrow(task, PAGE_SENT, args->count);

    if (!page && single)
        page_wait(task);

    return page;

}

static unsigned int pagehand(unsigned int itask, void *stack)
{

    struct {void *caller; unsigned int page; unsigned int target;} *args = stack;
    struct task *task = pool_gettask(itask);
    struct mailbox *mailbox = pool_getnodemailbox(args->target);

    if (page_hand(task, args->page, (mailbox) ? mailbox->task : task))
        return MESSAGE_OK;

    page_free(task, args->page);

    return MESSAGE_FAILED;

}

unsigned int abi_call(unsigned int index, unsigned int itask, void *stack)
{

    return index < CALLS ? calls[index](itask, stack) : MESSAGE_FAILED;

}

void abi_setcallback(unsigned int index, unsigned int (*callback)(unsigned int itask, void *stack))
{

    calls[index] = callback;

}

void abi_setup(void)
{

    abi_setcallback(0x00, debug);
    abi_setcallback(0x01, pick);
    abi_setcallback(0x02, place);
    abi_setcallback(0x03, spawn);
    abi_setcallback(0x04, despawn);
    abi_setcallback(0x05, kill);
    abi_setcallback(0x06, debug);
    abi_setcallback(0x07, load);
    abi_setcallback(0x08, unload);
    abi_setcallback(0x09, announce);
    abi_setcallback(0x0A, pagealloc);
    abi_setcallback(0x0B, debug);
    abi_setcallback(0x0C, pagehand);
    abi_setcallback(0x0D, debug);
    abi_setcallback(0x0E, debug);
    abi_setcallback(0x0F, debug);

}

