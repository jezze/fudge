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

static void toggle(struct mouse_interface *interface, unsigned int button, unsigned int pressed)
{

    unsigned int bit = 1u << (button - 1);

    if (button <= MOUSE_BUTTONS && pressed != ((interface->buttons & bit) != 0))
    {

        struct mouse_state *state = interface->state;
        struct mouse_button *current = &state->buttons[button - 1];
        struct mouse_point *point = (pressed) ? &current->press : &current->release;

        point->x = state->point.x;
        point->y = state->point.y;
        point->positionx = state->point.positionx;
        point->positiony = state->point.positiony;
        current->count++;
        interface->buttons ^= bit;

        kernel_notify(&interface->resource, MESSAGE_TYPE_CHANGE, 0, 0);

    }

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

void mouse_notifypress(struct mouse_interface *interface, unsigned int button)
{

    toggle(interface, button, 1);

}

void mouse_notifyrelease(struct mouse_interface *interface, unsigned int button)
{

    toggle(interface, button, 0);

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

    interface->buttons = 0;
    interface->state = page_reserve();

    page_setstate(pool_attachnode(&interface->resource), interface->state);
    resource_register(&interface->resource);
    unit_notify(&unit);

}

void mouse_unregisterinterface(struct mouse_interface *interface)
{

    page_setstate(interface->resource.inode, 0);
    resource_unregister(&interface->resource);
    unit_notify(&unit);
    page_unreserve(interface->state);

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

