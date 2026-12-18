#include <fudge.h>
#include <kernel.h>
#include "touch.h"

static struct unit unit;

static unsigned int operands_place(unsigned int target, unsigned int source, unsigned int event, unsigned int count, void *data)
{

    struct resource *resource = pool_getnoderesource(target);

    if (resource)
    {

        switch (event)
        {

        case MESSAGE_TYPE_LINK:
            return kernel_linknode(resource, source);

        case MESSAGE_TYPE_UNLINK:
            return kernel_unlinknode(resource, source);

        }

    }

    return MESSAGE_FAILED;

}

/* every finger still on the surface, so a frame the kernel drops for a full mailbox is made up for by the next */
void touch_notifyframe(struct touch_interface *interface, struct message_touchframe *frame)
{

    kernel_notify(&interface->resource, MESSAGE_TYPE_TOUCHFRAME, sizeof (struct message_touchframe), frame);

}

void touch_registerinterface(struct touch_interface *interface)
{

    resource_register(&interface->resource);
    unit_notify(&unit);

}

void touch_unregisterinterface(struct touch_interface *interface)
{

    resource_unregister(&interface->resource);
    unit_notify(&unit);

}

void touch_initinterface(struct touch_interface *interface)
{

    resource_init(&interface->resource, RESOURCE_TOUCHINTERFACE, interface, operands_place);

}

void module_init(void)
{

    unit_init(&unit, RESOURCE_TOUCHINTERFACE, "touch");

}

void module_register(void)
{

    unit_register(&unit);

}

void module_unregister(void)
{

    unit_unregister(&unit);

}

