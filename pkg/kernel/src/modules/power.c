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

    struct resource *resource = pool_getnoderesource(target);

    if (resource)
    {

        switch (message->type)
        {

        case MESSAGE_TYPE_LINK:
            return kernel_linknode(resource, message->source);

        case MESSAGE_TYPE_UNLINK:
            return kernel_unlinknode(resource, message->source);

        case MESSAGE_TYPE_POWEROFF:
            return onpoweroff(resource->data, message);

        case MESSAGE_TYPE_REBOOT:
            return onreboot(resource->data, message);

        }

    }

    return MESSAGE_FAILED;

}

void power_registerinterface(struct power_interface *interface)
{

    resource_register(&interface->resource);
    unit_notify(&unit);

}

void power_unregisterinterface(struct power_interface *interface)
{

    resource_unregister(&interface->resource);
    unit_notify(&unit);

}

void power_initinterface(struct power_interface *interface, unsigned int (*poweroff)(void), unsigned int (*reboot)(void))
{

    resource_init(&interface->resource, RESOURCE_POWERINTERFACE, interface, operands_place);

    interface->poweroff = poweroff;
    interface->reboot = reboot;

}

void module_init(void)
{

    unit_init(&unit, RESOURCE_POWERINTERFACE, "power");

}

void module_register(void)
{

    unit_register(&unit);

}

void module_unregister(void)
{

    unit_unregister(&unit);

}

