#include <fudge.h>
#include "node.h"
#include "task.h"
#include "mmap.h"
#include "pool.h"
#include "service.h"
#include "mailbox.h"
#include "kernel.h"
#include "debug.h"
#include "page.h"

static unsigned int unpromised(struct mailbox *mailbox)
{

    return mailbox->free.count - ((mailbox->pending) ? 1 : 0);

}

static void reset(struct mailbox *mailbox)
{

    unsigned int i;

    spinlock_acquire(&mailbox->spinlock);

    mailbox->itask = 0;
    mailbox->ichannel = 0;
    mailbox->pending = 0;

    list_init(&mailbox->free);
    list_init(&mailbox->queued);

    for (i = 0; i < mailbox->slots; i++)
        list_add_unsafe(&mailbox->free, mailbox->items + i);

    spinlock_release(&mailbox->spinlock);

}

static unsigned int placecontrol(struct mailbox *mailbox, unsigned int keep, unsigned int source, unsigned int event, unsigned int count, void *data)
{

    unsigned int status = MESSAGE_RETRY;
    unsigned int itask;

    spinlock_acquire(&mailbox->spinlock);

    itask = mailbox->itask;

    if (mailbox->pending == source)
        mailbox->pending = 0;

    if (!itask)
        status = MESSAGE_FAILED;
    else if (unpromised(mailbox) > keep)
    {

        struct list_item *item = mailbox->free.head;
        struct message_box *box = item->data;

        message_init(&box->message, event, source, count, 0);
        buffer_copy(box->payload, data, count);
        list_move_unsafe(&mailbox->queued, &mailbox->free, item);

        status = MESSAGE_OK;

    }

    spinlock_release(&mailbox->spinlock);

    if (status == MESSAGE_OK)
        task_signal(pool_gettask(itask), TASK_SIGNAL_UNBLOCK);

    return status;

}

unsigned int mailbox_place(struct mailbox *mailbox, unsigned int keep, unsigned int source, unsigned int event, unsigned int count, void *data)
{

    unsigned int status = MESSAGE_FAILED;

    if (message_isdata(event))
    {

        status = page_deliver(mailbox, event, count, source, data);

        if (status != MESSAGE_OK)
            mailbox_fail(mailbox, source);

    }

    else if (count <= MESSAGE_CONTROLSIZE)
        status = placecontrol(mailbox, keep, source, event, count, data);
    else
        debug_fmt(DEBUG_ERROR, __FILE__, __LINE__, "Control message of %u bytes is too long", &count);

    return status;

}

unsigned int mailbox_queue(struct mailbox *mailbox, struct list_item *item, unsigned int source)
{

    unsigned int itask;

    spinlock_acquire(&mailbox->spinlock);

    itask = mailbox->itask;

    if (itask)
        list_add_unsafe(&mailbox->queued, item);

    if (mailbox->pending == source)
        mailbox->pending = 0;

    spinlock_release(&mailbox->spinlock);

    if (itask)
        task_signal(pool_gettask(itask), TASK_SIGNAL_UNBLOCK);

    return itask;

}

unsigned int mailbox_pick(struct mailbox *mailbox, struct message_box *box, unsigned int flags)
{

    struct list_item *item;
    unsigned int page = 0;

    spinlock_acquire(&mailbox->spinlock);

    item = mailbox->queued.head;

    if (item)
    {

        struct message *message = item->data;

        page = message->page;

        list_remove_unsafe(&mailbox->queued, item);
        buffer_copy(&box->message, message, sizeof (struct message));

        if (!page)
        {

            struct message_box *mail = item->data;

            buffer_copy(box->payload, mail->payload, message->length);

            box->message.data = box->payload;

            list_add_unsafe(&mailbox->free, item);

        }

    }

    spinlock_release(&mailbox->spinlock);

    if (item)
    {

        page_picked(mailbox->itask, page, (unsigned long)box);

        return MESSAGE_OK;

    }

    if (flags & MESSAGE_FLAG_BLOCK)
        task_signal(pool_gettask(mailbox->itask), TASK_SIGNAL_BLOCK);

    return MESSAGE_RETRY;

}

static unsigned int operands_place(unsigned int target, struct message *message)
{

    struct mailbox *mailbox = pool_getnodemailbox(target);

    return (mailbox) ? mailbox_place(mailbox, 0, message->source, message->type, message->length, message->data) : MESSAGE_FAILED;

}

unsigned int mailbox_reserve(struct mailbox *mailbox, unsigned int target)
{

    unsigned int status;

    spinlock_acquire(&mailbox->spinlock);

    status = (mailbox->pending || mailbox->free.count) ? MESSAGE_OK : MESSAGE_RETRY;

    if (status == MESSAGE_OK)
        mailbox->pending = target;

    spinlock_release(&mailbox->spinlock);

    return status;

}

void mailbox_release(struct mailbox *mailbox, unsigned int target)
{

    spinlock_acquire(&mailbox->spinlock);

    if (mailbox->pending == target)
        mailbox->pending = 0;

    spinlock_release(&mailbox->spinlock);

}

void mailbox_fail(struct mailbox *mailbox, unsigned int target)
{

    unsigned int pending;

    spinlock_acquire(&mailbox->spinlock);

    pending = mailbox->pending == target;

    spinlock_release(&mailbox->spinlock);

    if (pending)
    {

        struct message_status message;

        message.code = MESSAGE_STATUS_ABORTED;

        mailbox_place(mailbox, 0, target, MESSAGE_TYPE_STATUS, sizeof (struct message_status), &message);

    }

}

void mailbox_connect(struct mailbox *mailbox, unsigned int itask, unsigned int ichannel)
{

    node_attach(&mailbox->node);

    mailbox->itask = itask;
    mailbox->ichannel = ichannel;

}

void mailbox_disconnect(struct mailbox *mailbox)
{

    reset(mailbox);
    node_detach(&mailbox->node);

}

void mailbox_init(struct mailbox *mailbox, struct message_box *boxes, struct list_item *items, unsigned int slots)
{

    unsigned int i;

    node_init(&mailbox->node, NODE_MAILBOX, mailbox, operands_place);
    spinlock_init(&mailbox->spinlock);

    mailbox->items = items;
    mailbox->slots = slots;

    for (i = 0; i < slots; i++)
    {

        struct message_box *box = boxes + i;

        list_inititem(items + i, box);

        box->message.page = 0;

    }

    reset(mailbox);

}

