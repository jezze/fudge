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

void unit_addinterface(struct unit *unit, struct resource *interface)
{

    list_add(&unit->interfaces, &interface->item);
    kernel_notify(&unit->resource, MESSAGE_TYPE_CHANGE, 0, 0);

}

void unit_removeinterface(struct unit *unit, struct resource *interface)
{

    board_unreserve(interface->inode);
    list_remove(&unit->interfaces, &interface->item);
    kernel_notify(interface, MESSAGE_TYPE_CHANGE, 0, 0);
    pool_detachnode(interface);
    kernel_notify(&unit->resource, MESSAGE_TYPE_CHANGE, 0, 0);

}

struct resource *unit_findinterface(struct unit *unit, unsigned int index)
{

    struct list_item *current;

    spinlock_acquire(&unit->interfaces.spinlock);

    for (current = unit->interfaces.head; current && index; current = current->next)
        index--;

    spinlock_release(&unit->interfaces.spinlock);

    return (current) ? current->data : 0;

}

void unit_register(struct unit *unit, char *name)
{

    resource_init(&unit->resource, RESOURCE_UNIT, unit, kernel_placelink);
    list_init(&unit->interfaces);
    buffer_clear(unit->name, UNIT_NAMESIZE);
    buffer_copy(unit->name, name, cstring_length_zero(name));
    resource_register(&unit->resource);

}

void unit_unregister(struct unit *unit)
{

    resource_unregister(&unit->resource);

}

