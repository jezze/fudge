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

    node_notify(&interface->node, MESSAGE_TYPE_CHANGE, 0, 0);

}

void mouse_notifyposition(struct mouse_interface *interface, unsigned short x, unsigned short y)
{

    interface->state->point.positionx = x;
    interface->state->point.positiony = y;

    node_notify(&interface->node, MESSAGE_TYPE_CHANGE, 0, 0);

}

void mouse_notifyscroll(struct mouse_interface *interface, char relz)
{

    interface->state->z += relz;

    node_notify(&interface->node, MESSAGE_TYPE_CHANGE, 0, 0);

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
        node_notify(&interface->node, MESSAGE_TYPE_CHANGE, 0, 0);

}

void mouse_registerinterface(struct mouse_interface *interface)
{

    unit_addinterface(&unit, &interface->node);

}

void mouse_unregisterinterface(struct mouse_interface *interface)
{

    board_free(&interface->node);
    unit_removeinterface(&unit, &interface->node);

}

void mouse_initinterface(struct mouse_interface *interface)
{

    node_init(&interface->node, NODE_INTERFACE, interface, node_placelink);

    interface->state = board_alloc(&interface->node);

}

void module_init(void)
{

    unit_init(&unit, "mouse");

}

void module_register(void)
{

    unit_register(&unit);

}

void module_unregister(void)
{

    unit_unregister(&unit);

}

