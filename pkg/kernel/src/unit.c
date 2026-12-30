#include <fudge.h>
#include "node.h"
#include "service.h"
#include "unit.h"
#include "board.h"

static struct list units;

static void detach(struct list *list, struct node *node)
{

    list_remove(list, &node->item);
    node_notify(node, MESSAGE_TYPE_CHANGE, 0, 0);
    node_detach(node);

}

void unit_addinterface(struct unit *unit, struct node *interface)
{

    list_add(&unit->interfaces, &interface->item);
    node_notify(&unit->node, MESSAGE_TYPE_CHANGE, 0, 0);

}

void unit_removeinterface(struct unit *unit, struct node *interface)
{

    board_unreserve(interface->inode);
    detach(&unit->interfaces, interface);
    node_notify(&unit->node, MESSAGE_TYPE_CHANGE, 0, 0);

}

struct node *unit_findinterface(struct unit *unit, unsigned int index)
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

        struct node *node = item->data;
        struct unit *unit = node->data;

        if (length < UNIT_NAMESIZE && !unit->name[length] && buffer_match(unit->name, name, length))
            found = unit;

    }

    spinlock_release(&units.spinlock);

    return found;

}

struct unit *unit_get(unsigned int index)
{

    struct list_item *item = list_get(&units, index);
    struct node *node = (item) ? item->data : 0;

    return (node) ? node->data : 0;

}

void unit_register(struct unit *unit, char *name)
{

    node_init(&unit->node, NODE_UNIT, unit, node_placelink);
    list_init(&unit->interfaces);
    buffer_clear(unit->name, UNIT_NAMESIZE);
    buffer_copy(unit->name, name, cstring_length_zero(name));
    list_add(&units, &unit->node.item);

}

void unit_unregister(struct unit *unit)
{

    detach(&units, &unit->node);

}

