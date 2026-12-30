#include <fudge.h>
#include <kernel.h>
#include "mouse.h"

static struct unit unit;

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

    resource_register(&interface->resource);
    unit_notify(&unit);

}

void mouse_unregisterinterface(struct mouse_interface *interface)
{

    resource_unregister(&interface->resource);
    unit_notify(&unit);

}

void mouse_initinterface(struct mouse_interface *interface)
{

    resource_init(&interface->resource, RESOURCE_MOUSEINTERFACE, interface, kernel_placelink);

    interface->state = board_reserve(&interface->resource);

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

