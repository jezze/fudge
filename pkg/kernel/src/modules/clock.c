#include <fudge.h>
#include <kernel.h>
#include "clock.h"

static struct unit unit;

static unsigned int oninfo(struct clock_interface *interface, struct message *message)
{

    struct message_clockinfo clockinfo;

    interface->gettime(&clockinfo);

    return node_place(interface->node.inode, message->source, MESSAGE_TYPE_CLOCKINFO, sizeof (struct message_clockinfo), &clockinfo);

}

static unsigned int operands_place(unsigned int target, struct message *message)
{

    struct node *node = node_get(target);

    if (node)
    {

        switch (message->type)
        {

        case MESSAGE_TYPE_INFO:
            return oninfo(node->data, message);

        }

    }

    return node_placelink(target, message);

}

void clock_registerinterface(struct clock_interface *interface)
{

    unit_addinterface(&unit, &interface->node);

}

void clock_unregisterinterface(struct clock_interface *interface)
{

    unit_removeinterface(&unit, &interface->node);

}

void clock_initinterface(struct clock_interface *interface, void (*gettime)(struct message_clockinfo *clockinfo))
{

    node_init(&interface->node, NODE_INTERFACE, interface, operands_place);

    interface->gettime = gettime;

}

void module_init(void)
{

    unit_init(&unit, "clock");

}

void module_register(void)
{

    unit_register(&unit);

}

void module_unregister(void)
{

    unit_unregister(&unit);

}

