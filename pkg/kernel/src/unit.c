#include <fudge.h>
#include "node.h"
#include "link.h"
#include "board.h"
#include "service.h"
#include "mailbox.h"
#include "task.h"
#include "core.h"
#include "pool.h"
#include "unit.h"

void unit_addinterface(struct unit *unit, struct node *interface)
{

    node_attach(interface);
    list_add(&unit->interfaces, &interface->item);
    board_raise(&unit->node);

}

void unit_removeinterface(struct unit *unit, struct node *interface)
{

    unsigned int inode = interface->inode;

    list_remove(&unit->interfaces, &interface->item);
    board_raise(interface);
    node_detach(interface);
    link_clear(interface);
    pool_failmailboxes(inode);
    board_raise(&unit->node);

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
    board_raise(&unit->node);
    node_detach(&unit->node);
    link_clear(&unit->node);

}

void unit_init(struct unit *unit, char *name)
{

    node_init(&unit->node, NODE_UNIT, unit, link_place);
    list_init(&unit->interfaces);
    service_init(&unit->service, name);

}

