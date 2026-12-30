#include <fudge.h>
#include "node.h"
#include "service.h"
#include "unit.h"
#include "board.h"

void unit_addinterface(struct unit *unit, struct node *interface)
{

    list_add(&unit->interfaces, &interface->item);
    node_notify(&unit->node, MESSAGE_TYPE_CHANGE, 0, 0);

}

void unit_removeinterface(struct unit *unit, struct node *interface)
{

    board_unreserve(interface->inode);
    list_remove(&unit->interfaces, &interface->item);
    node_notify(interface, MESSAGE_TYPE_CHANGE, 0, 0);
    node_detach(interface);
    node_notify(&unit->node, MESSAGE_TYPE_CHANGE, 0, 0);

}

struct node *unit_findinterface(struct unit *unit, unsigned int index)
{

    struct list_item *item = list_get(&unit->interfaces, index);

    return (item) ? item->data : 0;

}

void unit_register(struct unit *unit)
{

    service_register(&unit->service, node_attach(&unit->node));

}

void unit_unregister(struct unit *unit)
{

    service_unregister(&unit->service);
    node_notify(&unit->node, MESSAGE_TYPE_CHANGE, 0, 0);
    node_detach(&unit->node);

}

void unit_init(struct unit *unit, char *name)
{

    node_init(&unit->node, NODE_UNIT, unit, node_placelink);
    list_init(&unit->interfaces);
    service_init(&unit->service, name);

}

