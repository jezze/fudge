#include <fudge.h>
#include <kernel.h>
#include "mouse.h"

#define STATES                          (PAGE_SIZE / sizeof (struct mouse_state))

static struct unit unit;
static struct mouse_state *states;
static unsigned int used[STATES];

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

static void toggle(struct mouse_interface *interface, unsigned int button, unsigned int pressed)
{

    unsigned int bit = 1u << (button - 1);

    if (interface->state && button <= MOUSE_BUTTONS && pressed != ((interface->buttons & bit) != 0))
    {

        struct mouse_state *state = interface->state;
        struct mouse_button *current = &state->buttons[button - 1];
        struct mouse_point *point = (pressed) ? &current->press : &current->release;

        point->x = state->point.x;
        point->y = state->point.y;
        point->positionx = state->point.positionx;
        point->positiony = state->point.positiony;
        current->count++;

        kernel_notify(&interface->resource, MESSAGE_TYPE_CHANGE, 0, 0);

    }

}

void mouse_notifymove(struct mouse_interface *interface, char relx, char rely)
{

    struct message_mousemove mousemove;

    mousemove.relx = relx;
    mousemove.rely = rely;
    mousemove.buttons = interface->buttons;

    if (interface->state)
    {

        interface->state->point.x += relx;
        interface->state->point.y += rely;

        kernel_notify(&interface->resource, MESSAGE_TYPE_CHANGE, 0, 0);

    }

    kernel_notify(&interface->resource, MESSAGE_TYPE_MOUSEMOVE, sizeof (struct message_mousemove), &mousemove);

}

void mouse_notifyposition(struct mouse_interface *interface, unsigned short x, unsigned short y)
{

    struct message_mouseposition mouseposition;

    mouseposition.x = x;
    mouseposition.y = y;
    mouseposition.buttons = interface->buttons;

    if (interface->state)
    {

        interface->state->point.positionx = x;
        interface->state->point.positiony = y;

        kernel_notify(&interface->resource, MESSAGE_TYPE_CHANGE, 0, 0);

    }

    kernel_notify(&interface->resource, MESSAGE_TYPE_MOUSEPOSITION, sizeof (struct message_mouseposition), &mouseposition);

}

void mouse_notifyscroll(struct mouse_interface *interface, char relz)
{

    struct message_mousescroll mousescroll;

    mousescroll.relz = relz;

    if (interface->state)
    {

        interface->state->z += relz;

        kernel_notify(&interface->resource, MESSAGE_TYPE_CHANGE, 0, 0);

    }

    kernel_notify(&interface->resource, MESSAGE_TYPE_MOUSESCROLL, sizeof (struct message_mousescroll), &mousescroll);

}

void mouse_notifypress(struct mouse_interface *interface, unsigned int button)
{

    struct message_mousepress mousepress;

    toggle(interface, button, 1);

    mousepress.button = button;
    interface->buttons |= 1 << (button - 1);

    kernel_notify(&interface->resource, MESSAGE_TYPE_MOUSEPRESS, sizeof (struct message_mousepress), &mousepress);

}

void mouse_notifyrelease(struct mouse_interface *interface, unsigned int button)
{

    struct message_mouserelease mouserelease;

    toggle(interface, button, 0);

    mouserelease.button = button;
    interface->buttons &= ~(1 << (button - 1));

    kernel_notify(&interface->resource, MESSAGE_TYPE_MOUSERELEASE, sizeof (struct message_mouserelease), &mouserelease);

}

void mouse_notifybuttons(struct mouse_interface *interface, unsigned int buttons)
{

    unsigned int changed = buttons ^ interface->buttons;
    unsigned int i;

    for (i = 0; i < MOUSE_BUTTONS; i++)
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

    unsigned int i;

    for (i = 0; i < STATES && used[i]; i++);

    if (states && i < STATES)
    {

        used[i] = 1;

        buffer_clear(&states[i], sizeof (struct mouse_state));

        interface->buttons = 0;
        interface->state = &states[i];

        page_setstate(pool_attachnode(&interface->resource), interface->state);

    }

    resource_register(&interface->resource);
    unit_notify(&unit);

}

void mouse_unregisterinterface(struct mouse_interface *interface)
{

    if (interface->state)
    {

        page_setstate(interface->resource.inode, 0);

        used[interface->state - states] = 0;
        interface->state = 0;

    }

    resource_unregister(&interface->resource);
    unit_notify(&unit);

}

void mouse_initinterface(struct mouse_interface *interface)
{

    resource_init(&interface->resource, RESOURCE_MOUSEINTERFACE, interface, operands_place);

    interface->buttons = 0;
    interface->state = 0;

}

void module_init(void)
{

    unit_init(&unit, RESOURCE_MOUSEINTERFACE, "mouse");

    states = page_reserve();

}

void module_register(void)
{

    unit_register(&unit);

}

void module_unregister(void)
{

    unit_unregister(&unit);
    page_unreserve(states);

    states = 0;

}

