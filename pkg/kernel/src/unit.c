#include <fudge.h>
#include "resource.h"
#include "service.h"
#include "mailbox.h"
#include "task.h"
#include "core.h"
#include "pool.h"
#include "unit.h"
#include "board.h"
#include "kernel.h"

static struct list units;

static void detach(struct list *list, struct resource *resource)
{

    list_remove(list, &resource->item);
    kernel_notify(resource, MESSAGE_TYPE_CHANGE, 0, 0);
    pool_detachnode(resource);

}

void unit_addinterface(struct unit *unit, struct resource *interface)
{

    list_add(&unit->interfaces, &interface->item);
    kernel_notify(&unit->resource, MESSAGE_TYPE_CHANGE, 0, 0);

}

void unit_removeinterface(struct unit *unit, struct resource *interface)
{

    board_unreserve(interface->inode);
    detach(&unit->interfaces, interface);
    kernel_notify(&unit->resource, MESSAGE_TYPE_CHANGE, 0, 0);

}

struct resource *unit_findinterface(struct unit *unit, unsigned int index)
{

    struct list_item *item = list_get(&unit->interfaces, index);

    return (item) ? item->data : 0;

}

struct unit *unit_find(char *name, unsigned int length)
{

    struct list_item *item;
    struct unit *found = 0;

    spinlock_acquire(&units.spinlock);

    for (item = units.head; item && !found; item = item->next)
    {

        struct resource *resource = item->data;
        struct unit *unit = resource->data;

        if (length < UNIT_NAMESIZE && !unit->name[length] && buffer_match(unit->name, name, length))
            found = unit;

    }

    spinlock_release(&units.spinlock);

    return found;

}

struct unit *unit_get(unsigned int index)
{

    struct list_item *item = list_get(&units, index);
    struct resource *resource = (item) ? item->data : 0;

    return (resource) ? resource->data : 0;

}

void unit_register(struct unit *unit, char *name)
{

    resource_init(&unit->resource, RESOURCE_UNIT, unit, kernel_placelink);
    list_init(&unit->interfaces);
    buffer_clear(unit->name, UNIT_NAMESIZE);
    buffer_copy(unit->name, name, cstring_length_zero(name));
    list_add(&units, &unit->resource.item);

}

void unit_unregister(struct unit *unit)
{

    detach(&units, &unit->resource);

}

