#include <fudge.h>
#include <kernel.h>
#include "touch.h"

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

static void setpoint(struct touch_point *point, struct touch_contact *contact, unsigned int time)
{

    point->x = contact->x;
    point->y = contact->y;
    point->time = time;

}

static unsigned int findcontact(struct touch_frame *frame, unsigned int id)
{

    unsigned int i;

    for (i = 0; i < frame->count; i++)
    {

        if (frame->contacts[i].id == id)
            break;

    }

    return i;

}

static unsigned int findfinger(struct touch_interface *interface, unsigned int id)
{

    unsigned int i;

    for (i = 0; i < TOUCH_FINGERS; i++)
    {

        if ((interface->state->fingers[i].count & 1) && interface->ids[i] == id)
            break;

    }

    return i;

}

static void land(struct touch_interface *interface, struct touch_contact *contact, unsigned int time)
{

    unsigned int i;

    for (i = 0; i < TOUCH_FINGERS; i++)
    {

        struct touch_finger *finger = &interface->state->fingers[i];

        if (!(finger->count & 1))
        {

            interface->ids[i] = contact->id;

            setpoint(&finger->down, contact, time);
            setpoint(&finger->point, contact, time);

            finger->count++;

            break;

        }

    }

}

void touch_notifyframe(struct touch_interface *interface, struct touch_frame *frame)
{

    struct touch_state *state = interface->state;
    unsigned int i;

    state->xmax = frame->xmax;
    state->ymax = frame->ymax;

    for (i = 0; i < TOUCH_FINGERS; i++)
    {

        struct touch_finger *finger = &state->fingers[i];

        if (finger->count & 1)
        {

            unsigned int index = findcontact(frame, interface->ids[i]);

            if (index < frame->count)
            {

                setpoint(&finger->point, &frame->contacts[index], frame->time);

            }

            else
            {

                finger->point.time = frame->time;
                finger->count++;

            }

        }

    }

    for (i = 0; i < frame->count; i++)
    {

        if (findfinger(interface, frame->contacts[i].id) == TOUCH_FINGERS)
            land(interface, &frame->contacts[i], frame->time);

    }

    if (frame->button != (state->button & 1))
        state->button++;

    kernel_notify(&interface->resource, MESSAGE_TYPE_CHANGE, 0, 0);

}

void touch_registerinterface(struct touch_interface *interface)
{

    interface->state = board_reserve();

    board_setstate(pool_attachnode(&interface->resource), interface->state);
    resource_register(&interface->resource);
    unit_notify(&unit);

}

void touch_unregisterinterface(struct touch_interface *interface)
{

    board_setstate(interface->resource.inode, 0);
    resource_unregister(&interface->resource);
    unit_notify(&unit);
    board_unreserve(interface->state);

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

