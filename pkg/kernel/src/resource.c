#include <fudge.h>
#include "resource.h"
#include "pool.h"
#include "kernel.h"
#include "board.h"

static struct list resources;

static struct resource *nextresource(struct resource *resource)
{

    struct list_item *next = list_next_unsafe(&resources, &resource->item);

    return (next) ? next->data : 0;

}

struct resource *resource_foreachtype_unsafe(struct resource *resource, unsigned int type)
{

    while ((resource = nextresource(resource)))
    {

        if (resource->type == type)
            break;

    }

    return resource;

}

struct resource *resource_foreachtype(struct resource *resource, unsigned int type)
{

    spinlock_acquire(&resources.spinlock);

    resource = resource_foreachtype_unsafe(resource, type);

    spinlock_release(&resources.spinlock);

    return resource;

}

void resource_lock(void)
{

    spinlock_acquire(&resources.spinlock);

}

void resource_unlock(void)
{

    spinlock_release(&resources.spinlock);

}

void resource_register(struct resource *resource)
{

    list_add(&resources, &resource->item);

}

void resource_unregister(struct resource *resource)
{

    board_unreserve(resource->inode);
    list_remove(&resources, &resource->item);
    kernel_notify(resource, MESSAGE_TYPE_CHANGE, 0, 0);
    pool_detachnode(resource);

}

void resource_init(struct resource *resource, unsigned int type, void *data, unsigned int (*place)(unsigned int target, struct message *message))
{

    list_inititem(&resource->item, resource);
    list_init(&resource->links);

    resource->type = type;
    resource->data = data;
    resource->inode = 0;
    resource->place = place;

}

void resource_setup(void)
{

    list_init(&resources);

}

