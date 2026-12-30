#include <fudge.h>
#include "node.h"
#include "service.h"
#include "mailbox.h"
#include "task.h"
#include "pool.h"

static struct noderow {struct list_item item; struct node *node; unsigned int generation;} noderows[POOL_NODES];
static struct list freenodes;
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

    unsigned int inode;

    spinlock_acquire(&attachlock);

    inode = node->inode;
    node->inode = 0;

    spinlock_release(&attachlock);
    freenode(inode);

}

void node_setroot(struct node *node)
{

    noderows[MESSAGE_ROOT].node = node;
    node->inode = MESSAGE_ROOT;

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
    spinlock_init(&attachlock);

    for (i = MESSAGE_ROOT + 1; i < POOL_NODES; i++)
    {

        struct noderow *noderow = &noderows[i];

        list_inititem(&noderow->item, noderow);
        list_add(&freenodes, &noderow->item);

    }

}

