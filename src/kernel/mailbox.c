#include <fudge.h>
#include "resource.h"
#include "task.h"
#include "mmap.h"
#include "pool.h"
#include "service.h"
#include "mailbox.h"
#include "kernel.h"
#include "debug.h"
#include "page.h"

/* mail is copied out with its payload and its slot is free again at once; a page given to the task stays where it is */
static unsigned int pick(struct mailbox *mailbox, struct message_box *boxes, unsigned int count)
{

    unsigned int n = 0;

    while (n < count && mailbox->queued.head)
    {

        struct list_item *item = mailbox->queued.head;
        struct message *message = item->data;

        list_remove_unsafe(&mailbox->queued, item);
        buffer_copy(&boxes[n].message, message, sizeof (struct message));

        if (!message->page)
        {

            struct message_box *box = item->data;

            buffer_copy(boxes[n].payload, box->payload, message->length);

            boxes[n].message.data = boxes[n].payload;

            list_add_unsafe(&mailbox->free, item);

        }

        n++;

    }

    if (n < count)
        boxes[n].message.type = 0;

    return n;

}

static unsigned int unpromised(struct mailbox *mailbox)
{

    return mailbox->free.count - ((mailbox->pending) ? 1 : 0);

}

unsigned int mailbox_place(struct mailbox *mailbox, unsigned int mode, unsigned int source, unsigned int event, unsigned int count, void *data)
{

    unsigned int status = MESSAGE_FAILED;

    if (mailbox->itask && message_isdata(event))
    {

        status = page_deliver(mailbox, event, source, count, data);

        /* data that can't be given as a page still answers the request waiting for it */
        if (status != MESSAGE_OK)
            mailbox_fail(mailbox, source);

        return status;

    }

    if (count > MESSAGE_CONTROLSIZE)
        debug_fmt(DEBUG_ERROR, __FILE__, __LINE__, "Control message of %u bytes is too long", &count);

    if (mailbox->itask && count <= MESSAGE_CONTROLSIZE)
    {

        status = MESSAGE_RETRY;

        spinlock_acquire(&mailbox->spinlock);

        /* the first message from the target of the request is its answer, and takes the slot held for it */
        if (mailbox->pending == source)
            mailbox->pending = 0;

        /* a notify leaves a slot to task mail, so a slot freed in a flooded mailbox goes to a task retrying a send, not to the next event */
        if (unpromised(mailbox) > ((mode == MAILBOX_NOTIFY) ? MAILBOX_MAILSLOTS : 0))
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
            kernel_signal(mailbox->itask, TASK_SIGNAL_UNBLOCK);

    }

    return status;

}

void mailbox_queue(struct mailbox *mailbox, struct list_item *item, unsigned int source)
{

    spinlock_acquire(&mailbox->spinlock);
    list_add_unsafe(&mailbox->queued, item);

    /* a page takes no slot, but from the target of the request it is still the answer */
    if (mailbox->pending == source)
        mailbox->pending = 0;

    spinlock_release(&mailbox->spinlock);
    kernel_signal(mailbox->itask, TASK_SIGNAL_UNBLOCK);

}

unsigned int mailbox_pick(struct mailbox *mailbox, struct message_box *boxes, unsigned int count, unsigned int flags)
{

    unsigned int n;

    spinlock_acquire(&mailbox->spinlock);

    n = pick(mailbox, boxes, count);

    spinlock_release(&mailbox->spinlock);

    if (n)
    {

        unsigned int i;

        for (i = 0; i < n; i++)
        {

            if (boxes[i].message.page)
                page_picked(boxes[i].message.page);

        }

        return MESSAGE_OK;

    }

    if (flags & MESSAGE_FLAG_BLOCK)
        kernel_signal(mailbox->itask, TASK_SIGNAL_BLOCK);

    return MESSAGE_RETRY;

}

static unsigned int operands_place(unsigned int target, unsigned int source, unsigned int event, unsigned int count, void *data)
{

    struct mailbox *mailbox = pool_getnodemailbox(target);

    return (mailbox) ? mailbox_place(mailbox, MAILBOX_MAIL, source, event, count, data) : MESSAGE_FAILED;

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

    struct message_status message;
    unsigned int pending;

    spinlock_acquire(&mailbox->spinlock);

    pending = mailbox->pending == target;

    spinlock_release(&mailbox->spinlock);

    message.code = MESSAGE_STATUS_ABORTED;

    if (pending)
        mailbox_place(mailbox, MAILBOX_MAIL, target, MESSAGE_TYPE_STATUS, sizeof (struct message_status), &message);

}

void mailbox_reset(struct mailbox *mailbox)
{

    unsigned int i;

    mailbox->itask = 0;
    mailbox->ichannel = 0;
    mailbox->pending = 0;

    list_init(&mailbox->free);
    list_init(&mailbox->queued);

    for (i = 0; i < mailbox->slots; i++)
        list_add_unsafe(&mailbox->free, mailbox->items + i);

}

void mailbox_register(struct mailbox *mailbox, unsigned int itask, unsigned int ichannel)
{

    mailbox->itask = itask;
    mailbox->ichannel = ichannel;

}

void mailbox_init(struct mailbox *mailbox, struct message_box *boxes, struct list_item *items, unsigned int slots)
{

    unsigned int i;

    resource_init(&mailbox->resource, RESOURCE_MAILBOX, mailbox, operands_place);
    spinlock_init(&mailbox->spinlock);

    mailbox->items = items;
    mailbox->slots = slots;

    for (i = 0; i < slots; i++)
    {

        struct message_box *box = boxes + i;

        list_inititem(items + i, box);

        box->message.page = 0;

    }

    mailbox_reset(mailbox);

    mailbox->resource.inode = pool_picknode(&mailbox->resource);

}

