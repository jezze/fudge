#include <fudge.h>
#include "node.h"
#include "service.h"
#include "mailbox.h"
#include "task.h"
#include "pool.h"
#include "link.h"

static struct linkrow {struct list_item item; unsigned int target;} linkrows[POOL_LINKS];
static struct list freelinks;

static unsigned int getlinktarget(struct list_item *item)
{

    struct linkrow *linkrow = item->data;

    return linkrow->target;

}

static unsigned int link(struct node *node, unsigned int source)
{

    struct list_item *item = (node_get(source)) ? list_pickhead(&freelinks) : 0;

    if (item)
    {

        struct linkrow *linkrow = item->data;

        linkrow->target = source;

        list_add(&node->links, item);

    }

    return (item) ? MESSAGE_OK : MESSAGE_FAILED;

}

static unsigned int unlink(struct node *node, unsigned int source)
{

    struct list *links = &node->links;
    struct list_item *current;
    struct list_item *next;

    spinlock_acquire(&links->spinlock);

    for (current = links->head; current; current = next)
    {

        next = current->next;

        if (getlinktarget(current) == source)
        {

            list_remove_unsafe(links, current);
            list_add(&freelinks, current);

        }

    }

    spinlock_release(&links->spinlock);

    return MESSAGE_OK;

}

static void prunelinks(struct list *links)
{

    struct list_item *current;
    struct list_item *next;

    for (current = links->head; current; current = next)
    {

        next = current->next;

        if (!node_get(getlinktarget(current)))
        {

            list_remove_unsafe(links, current);
            list_add(&freelinks, current);

        }

    }

}

unsigned int link_exists(struct node *node, unsigned int source)
{

    struct list *links = &node->links;
    struct list_item *current;
    unsigned int linked = 0;

    spinlock_acquire(&links->spinlock);

    for (current = links->head; current; current = current->next)
    {

        if (getlinktarget(current) == source)
            linked = 1;

    }

    spinlock_release(&links->spinlock);

    return linked;

}

unsigned int link_place(unsigned int target, struct message *message)
{

    struct node *node = node_get(target);

    if (node)
    {

        switch (message->type)
        {

        case MESSAGE_TYPE_LINK:
            return link(node, message->source);

        case MESSAGE_TYPE_UNLINK:
            return unlink(node, message->source);

        }

    }

    return MESSAGE_FAILED;

}

void link_notify(struct node *node, unsigned int event, unsigned int count, void *data)
{

    struct list *links = &node->links;
    struct list_item *current;

    spinlock_acquire(&links->spinlock);
    prunelinks(links);

    for (current = links->head; current; current = current->next)
    {

        unsigned int target = getlinktarget(current);
        struct mailbox *mailbox = pool_getnodemailbox(target);

        if (mailbox)
            mailbox_place(mailbox, MAILBOX_KEEP, node->inode, event, count, data);
        else
            node_place(node->inode, target, event, count, data);

    }

    spinlock_release(&links->spinlock);

}

void link_wake(struct node *node)
{

    struct list *links = &node->links;
    struct list_item *current;

    spinlock_acquire(&links->spinlock);
    prunelinks(links);

    for (current = links->head; current; current = current->next)
    {

        struct task *task = pool_getnodetask(getlinktarget(current));

        if (task)
            task_signal(task, TASK_SIGNAL_UNBLOCK);

    }

    spinlock_release(&links->spinlock);

}

void link_clear(struct node *node)
{

    struct list_item *item;

    while ((item = list_pickhead(&node->links)))
        list_add(&freelinks, item);

}

void link_setup(void)
{

    unsigned int i;

    list_init(&freelinks);

    for (i = 0; i < POOL_LINKS; i++)
    {

        struct linkrow *linkrow = &linkrows[i];

        list_inititem(&linkrow->item, linkrow);
        list_add(&freelinks, &linkrow->item);

    }

}

