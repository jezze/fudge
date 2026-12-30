#include <fudge.h>
#include <kernel.h>
#include "power.h"

static struct unit unit;

static unsigned int onpoweroff(struct power_interface *interface, struct message *message)
{

    return (interface->poweroff) ? interface->poweroff() : MESSAGE_FAILED;

}

static unsigned int onreboot(struct power_interface *interface, struct message *message)
{

    return (interface->reboot) ? interface->reboot() : MESSAGE_FAILED;

}

static unsigned int operands_place(unsigned int target, struct message *message)
{

    struct node *node = node_get(target);

    if (node)
    {

        switch (message->type)
        {

        case MESSAGE_TYPE_POWEROFF:
            return onpoweroff(node->data, message);

        case MESSAGE_TYPE_REBOOT:
            return onreboot(node->data, message);

        }

    }

    return node_placelink(target, message);

}

void power_registerinterface(struct power_interface *interface)
{

    unit_addinterface(&unit, &interface->node);

}

void power_unregisterinterface(struct power_interface *interface)
{

    unit_removeinterface(&unit, &interface->node);

}

void power_initinterface(struct power_interface *interface, unsigned int (*poweroff)(void), unsigned int (*reboot)(void))
{

    node_init(&interface->node, NODE_INTERFACE, interface, operands_place);

    interface->poweroff = poweroff;
    interface->reboot = reboot;

}

void module_init(void)
{

    unit_init(&unit, "power");

}

void module_register(void)
{

    unit_register(&unit);

}

void module_unregister(void)
{

    unit_unregister(&unit);

}

