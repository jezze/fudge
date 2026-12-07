#include <fudge.h>
#include <kernel.h>
#include "mouse.h"

#define BUTTONS                         8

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

void mouse_notifymove(struct mouse_interface *interface, char relx, char rely)
{

    struct message_mousemove mousemove;

    mousemove.relx = relx;
    mousemove.rely = rely;
    mousemove.buttons = interface->buttons;

    kernel_notify(&interface->resource, MESSAGE_TYPE_MOUSEMOVE, sizeof (struct message_mousemove), &mousemove);

}

/* an absolute position, 0 to 65535 across each axis of whatever the device covers */
void mouse_notifyposition(struct mouse_interface *interface, unsigned short x, unsigned short y)
{

    struct message_mouseposition mouseposition;

    mouseposition.x = x;
    mouseposition.y = y;
    mouseposition.buttons = interface->buttons;

    kernel_notify(&interface->resource, MESSAGE_TYPE_MOUSEPOSITION, sizeof (struct message_mouseposition), &mouseposition);

}

void mouse_notifyscroll(struct mouse_interface *interface, char relz)
{

    struct message_mousescroll mousescroll;

    mousescroll.relz = relz;

    kernel_notify(&interface->resource, MESSAGE_TYPE_MOUSESCROLL, sizeof (struct message_mousescroll), &mousescroll);

}

void mouse_notifypress(struct mouse_interface *interface, unsigned int button)
{

    struct message_mousepress mousepress;

    mousepress.button = button;
    interface->buttons |= 1 << (button - 1);

    kernel_notify(&interface->resource, MESSAGE_TYPE_MOUSEPRESS, sizeof (struct message_mousepress), &mousepress);

}

void mouse_notifyrelease(struct mouse_interface *interface, unsigned int button)
{

    struct message_mouserelease mouserelease;

    mouserelease.button = button;
    interface->buttons &= ~(1 << (button - 1));

    kernel_notify(&interface->resource, MESSAGE_TYPE_MOUSERELEASE, sizeof (struct message_mouserelease), &mouserelease);

}

/* a mask of all buttons held, bit 0 for button 1; presses and releases are told for the ones that changed */
void mouse_notifybuttons(struct mouse_interface *interface, unsigned int buttons)
{

    unsigned int changed = buttons ^ interface->buttons;
    unsigned int i;

    for (i = 0; i < BUTTONS; i++)
    {

        unsigned int bit = 1u << i;

        if ((changed & bit) && (buttons & bit))
            mouse_notifypress(interface, i + 1);

        if ((changed & bit) && !(buttons & bit))
            mouse_notifyrelease(interface, i + 1);

    }

}

void mouse_registerinterface(struct mouse_interface *interface)
{

    resource_register(&interface->resource);

}

void mouse_unregisterinterface(struct mouse_interface *interface)
{

    resource_unregister(&interface->resource);

}

void mouse_initinterface(struct mouse_interface *interface)
{

    resource_init(&interface->resource, RESOURCE_MOUSEINTERFACE, interface, operands_place);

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

