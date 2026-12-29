#include <fudge.h>
#include <kernel.h>
#include "mouse.h"

static struct unit unit;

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

        }

    }

    return MESSAGE_FAILED;

}

unsigned int mouse_getbuttons(struct mouse_interface *interface)
{

    unsigned int buttons = 0;
    unsigned int i;

    for (i = 0; i < MOUSE_BUTTONS; i++)
        buttons |= (interface->state->buttons[i].count & 1) << i;

    return buttons;

}

void mouse_notifymove(struct mouse_interface *interface, char relx, char rely)
{

    interface->state->point.x += relx;
    interface->state->point.y += rely;

    kernel_notify(&interface->resource, MESSAGE_TYPE_CHANGE, 0, 0);

}

void mouse_notifyposition(struct mouse_interface *interface, unsigned short x, unsigned short y)
{

    interface->state->point.positionx = x;
    interface->state->point.positiony = y;

    kernel_notify(&interface->resource, MESSAGE_TYPE_CHANGE, 0, 0);

}

void mouse_notifyscroll(struct mouse_interface *interface, char relz)
{

    interface->state->z += relz;

    kernel_notify(&interface->resource, MESSAGE_TYPE_CHANGE, 0, 0);

}

void mouse_notifybuttons(struct mouse_interface *interface, unsigned int buttons)
{

    unsigned int changed = buttons ^ mouse_getbuttons(interface);
    unsigned int i;

    for (i = 0; i < MOUSE_BUTTONS; i++)
    {

        if (changed & (1u << i))
        {

            struct mouse_button *button = &interface->state->buttons[i];
            struct mouse_point *point = (buttons & (1u << i)) ? &button->press : &button->release;

            point->x = interface->state->point.x;
            point->y = interface->state->point.y;
            point->positionx = interface->state->point.positionx;
            point->positiony = interface->state->point.positiony;
            button->count++;

        }

    }

    if (changed)
        kernel_notify(&interface->resource, MESSAGE_TYPE_CHANGE, 0, 0);

}

void mouse_registerinterface(struct mouse_interface *interface)
{

    board_setstate(pool_attachnode(&interface->resource), interface->state);
    resource_register(&interface->resource);
    unit_notify(&unit);

}

void mouse_unregisterinterface(struct mouse_interface *interface)
{

    board_setstate(interface->resource.inode, 0);
    resource_unregister(&interface->resource);
    unit_notify(&unit);
    board_unreserve(interface->state);

}

void mouse_initinterface(struct mouse_interface *interface)
{

    resource_init(&interface->resource, RESOURCE_MOUSEINTERFACE, interface, operands_place);

    interface->state = board_reserve();

}

void module_init(void)
{

    unit_init(&unit, RESOURCE_MOUSEINTERFACE, "mouse");

}

void module_register(void)
{

    unit_register(&unit);

}

void module_unregister(void)
{

    unit_unregister(&unit);

}

