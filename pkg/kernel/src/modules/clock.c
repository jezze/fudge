#include <fudge.h>
#include <kernel.h>
#include "clock.h"

static struct unit unit;

static unsigned int oninfo(struct clock_interface *interface, struct message *message)
{

    struct message_clockinfo clockinfo;

    interface->gettime(&clockinfo);

    return kernel_place(interface->resource.inode, message->source, MESSAGE_TYPE_CLOCKINFO, sizeof (struct message_clockinfo), &clockinfo);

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

        case MESSAGE_TYPE_INFO:
            return oninfo(resource->data, message);

        }

    }

    return MESSAGE_FAILED;

}

void clock_registerinterface(struct clock_interface *interface)
{

    resource_register(&interface->resource);
    unit_notify(&unit);

}

void clock_unregisterinterface(struct clock_interface *interface)
{

    resource_unregister(&interface->resource);
    unit_notify(&unit);

}

void clock_initinterface(struct clock_interface *interface, void (*gettime)(struct message_clockinfo *clockinfo))
{

    resource_init(&interface->resource, RESOURCE_CLOCKINTERFACE, interface, operands_place);

    interface->gettime = gettime;

}

void module_init(void)
{

    unit_init(&unit, RESOURCE_CLOCKINTERFACE, "clock");

}

void module_register(void)
{

    unit_register(&unit);

}

void module_unregister(void)
{

    unit_unregister(&unit);

}

