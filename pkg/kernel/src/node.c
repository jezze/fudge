#include <fudge.h>
#include "node.h"
#include "service.h"
#include "mailbox.h"
#include "task.h"
#include "pool.h"
#include "kernel.h"

static struct noderow {struct list_item item; struct node *node; unsigned int generation;} noderows[POOL_NODES];
static struct linkrow {struct list_item item; unsigned int target;} linkrows[POOL_LINKS];
static struct list freenodes;
static struct list freelinks;
static struct spinlock attachlock;

static struct noderow *getnoderow(unsigned int inode)
{

    unsigned int index = inode % POOL_NODES;

    return (index && noderows[index].generation == inode / POOL_NODES) ? &noderows[index] : 0;

}

static unsigned int encodenoderow(struct noderow *noderow)
{

    return (noderow - noderows) + POOL_NODES * noderow->generation;

}

static unsigned int getlinktarget(struct list_item *item)
{

    struct linkrow *linkrow = item->data;

    return linkrow->target;

}

struct node *node_get(unsigned int inode)
{

    struct noderow *noderow = getnoderow(inode);

    return noderow ? noderow->node : 0;

}

static unsigned int allocnode(struct node *node)
{

    struct list_item *item = list_pickhead(&freenodes);

    if (item)
    {

        struct noderow *noderow = item->data;

        noderow->node = node;

        return encodenoderow(noderow);

    }

    return 0;

}

static void freenode(unsigned int inode)
{

    struct noderow *noderow = getnoderow(inode);

    if (noderow)
    {

        unsigned int i;

        for (i = POOL_TASKS; i < POOL_MAILBOXES; i++)
            mailbox_fail(pool_getmailbox(i), inode);

        noderow->generation = (noderow->generation + 1) % POOL_GENERATIONS;

        list_add(&freenodes, &noderow->item);

    }

}

unsigned int node_attach(struct node *node)
{

    unsigned int inode;

    spinlock_acquire(&attachlock);

    if (!node->inode)
        node->inode = allocnode(node);

    inode = node->inode;

    spinlock_release(&attachlock);

    return inode;

}

void node_detach(struct node *node)
{

    struct list_item *item;
    unsigned int inode;

    spinlock_acquire(&attachlock);

    inode = node->inode;
    node->inode = 0;

    spinlock_release(&attachlock);

    while ((item = list_pickhead(&node->links)))
        list_add(&freelinks, item);

    freenode(inode);

}

void node_setroot(struct node *node)
{

    noderows[MESSAGE_ROOT].node = node;
    node->inode = MESSAGE_ROOT;

}

unsigned int node_islinked(struct node *node, unsigned int source)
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

unsigned int node_place(unsigned int source, unsigned int target, unsigned int event, unsigned int count, void *data)
{

    struct node *node = node_get(target);

    if (node && node->place)
    {

        struct message message;

        message_init(&message, event, source, count, data);

        return node->place(target, &message);

    }

    return MESSAGE_FAILED;

}

unsigned int node_placelink(unsigned int target, struct message *message)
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

void node_notify(struct node *node, unsigned int event, unsigned int count, void *data)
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

void node_wake(struct node *node)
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

void node_init(struct node *node, unsigned int type, void *data, unsigned int (*place)(unsigned int target, struct message *message))
{

    list_inititem(&node->item, node);
    list_init(&node->links);

    node->type = type;
    node->data = data;
    node->inode = 0;
    node->place = place;

}

void node_setup(void)
{

    unsigned int i;

    list_init(&freenodes);
    list_init(&freelinks);
    spinlock_init(&attachlock);

    for (i = MESSAGE_ROOT + 1; i < POOL_NODES; i++)
    {

        struct noderow *noderow = &noderows[i];

        list_inititem(&noderow->item, noderow);
        list_add(&freenodes, &noderow->item);

    }

    for (i = 0; i < POOL_LINKS; i++)
    {

        struct linkrow *linkrow = &linkrows[i];

        list_inititem(&linkrow->item, linkrow);
        list_add(&freelinks, &linkrow->item);

    }

}

