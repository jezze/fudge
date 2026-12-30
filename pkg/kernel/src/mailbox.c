#include <fudge.h>
#include "node.h"
#include "task.h"
#include "mmap.h"
#include "service.h"
#include "mailbox.h"
#include "debug.h"
#include "page.h"

static unsigned int unreserved(struct mailbox *mailbox)
{

    return mailbox->free.count - ((mailbox->pending) ? 1 : 0);

}

static void release(struct mailbox *mailbox, unsigned int target)
{

    if (mailbox->pending == target)
        mailbox->pending = 0;

}

static void reset(struct mailbox *mailbox)
{

    unsigned int i;

    spinlock_acquire(&mailbox->spinlock);

    mailbox->task = 0;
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
    struct task *task;

    spinlock_acquire(&mailbox->spinlock);

    task = mailbox->task;

    release(mailbox, source);

    if (!task)
        status = MESSAGE_FAILED;
    else if (unreserved(mailbox) > keep)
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
        task_signal(task, TASK_SIGNAL_UNBLOCK);

    return status;

}

static unsigned int placedata(struct mailbox *mailbox, unsigned int source, unsigned int event, unsigned int count, void *data)
{

    struct task *task = mailbox->task;
    unsigned int page = (task && count <= PAGE_SIZE) ? page_alloc(task) : 0;
    unsigned int status = MESSAGE_FAILED;

    if (page)
    {

        buffer_copy(page_borrow(task, page), data, count);

        status = mailbox_send(mailbox, task, page, event, count, source);

        if (status != MESSAGE_OK)
            page_free(task, page);

    }

    return status;

}

unsigned int mailbox_place(struct mailbox *mailbox, unsigned int keep, unsigned int source, unsigned int event, unsigned int count, void *data)
{

    unsigned int status = MESSAGE_FAILED;

    if (message_isdata(event))
    {

        status = placedata(mailbox, source, event, count, data);

        if (status != MESSAGE_OK)
            mailbox_fail(mailbox, source);

    }

    else if (count <= MESSAGE_CONTROLSIZE)
        status = placecontrol(mailbox, keep, source, event, count, data);
    else
        debug_fmt(DEBUG_ERROR, __FILE__, __LINE__, "Control message of %u bytes is too long", &count);

    return status;

}

unsigned int mailbox_send(struct mailbox *mailbox, struct task *task, unsigned int page, unsigned int event, unsigned int count, unsigned int source)
{

    unsigned int status = MESSAGE_FAILED;
    struct task *owner;

    spinlock_acquire(&mailbox->spinlock);

    owner = mailbox->task;

    if (owner && count <= PAGE_SIZE && page_give(task, page, owner))
    {

        struct list_item *item = page_getitem(page);
        struct message *message = item->data;

        message->type = event;
        message->source = source;
        message->length = count;

        list_add_unsafe(&mailbox->queued, item);
        release(mailbox, source);

        status = MESSAGE_OK;

    }

    spinlock_release(&mailbox->spinlock);

    if (status == MESSAGE_OK)
        task_signal(owner, TASK_SIGNAL_UNBLOCK);

    return status;

}

unsigned int mailbox_answer(struct mailbox *mailbox, unsigned int page, unsigned int event, unsigned int count, unsigned int source)
{

    return (mailbox) ? mailbox_send(mailbox, mailbox->task, page, event, count, source) : MESSAGE_FAILED;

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

        page_picked(mailbox->task, page, (unsigned long)box);

        return MESSAGE_OK;

    }

    if (flags & MESSAGE_FLAG_BLOCK)
        task_signal(mailbox->task, TASK_SIGNAL_BLOCK);

    return MESSAGE_RETRY;

}

static unsigned int place(unsigned int target, struct message *message)
{

    struct node *node = node_get(target);

    return (node) ? mailbox_place(node->data, 0, message->source, message->type, message->length, message->data) : MESSAGE_FAILED;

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
    release(mailbox, target);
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

void mailbox_connect(struct mailbox *mailbox, struct task *task, unsigned int ichannel)
{

    node_attach(&mailbox->node);

    mailbox->task = task;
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

    node_init(&mailbox->node, NODE_MAILBOX, mailbox, place);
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

