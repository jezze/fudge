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

    board_raise(&interface->node);

}

void mouse_notifyposition(struct mouse_interface *interface, unsigned short x, unsigned short y)
{

    interface->state->point.positionx = x;
    interface->state->point.positiony = y;

    board_raise(&interface->node);

}

void mouse_notifyscroll(struct mouse_interface *interface, char relz)
{

    interface->state->z += relz;

    board_raise(&interface->node);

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
        board_raise(&interface->node);

}

void mouse_registerinterface(struct mouse_interface *interface)
{

    interface->state = board_alloc(&interface->node, &interface->local, sizeof (struct mouse_state));

    unit_addinterface(&unit, &interface->node);

}

void mouse_unregisterinterface(struct mouse_interface *interface)
{

    interface->state = &interface->local;

    board_free(&interface->node);
    unit_removeinterface(&unit, &interface->node);

}

void mouse_initinterface(struct mouse_interface *interface)
{

    node_init(&interface->node, NODE_INTERFACE, interface, link_place);
    buffer_clear(&interface->local, sizeof (struct mouse_state));

    interface->state = &interface->local;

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

