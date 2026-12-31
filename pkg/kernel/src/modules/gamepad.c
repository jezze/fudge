#include <fudge.h>
#include <kernel.h>
#include "gamepad.h"

static struct unit unit;

static void setcounts(unsigned int *counts, unsigned int count, unsigned int held)
{

    unsigned int i;

    for (i = 0; i < count; i++)
    {

        if ((counts[i] & 1) != ((held >> i) & 1))
            counts[i]++;

    }

}

void gamepad_notifyframe(struct gamepad_interface *interface, struct gamepad_frame *frame)
{

    if (interface->state && !buffer_match(&interface->frame, frame, sizeof (struct gamepad_frame)))
    {

        struct gamepad_state *state = interface->state;
        unsigned int i;

        for (i = 0; i < GAMEPAD_STICKS; i++)
        {

            state->sticks[i].x = frame->sticks[i].x;
            state->sticks[i].y = frame->sticks[i].y;

        }

        for (i = 0; i < GAMEPAD_TRIGGERS; i++)
            state->triggers[i] = frame->triggers[i];

        setcounts(state->directions, GAMEPAD_DIRECTIONS, frame->directions);
        setcounts(state->buttons, GAMEPAD_BUTTONS, frame->buttons);
        buffer_copy(&interface->frame, frame, sizeof (struct gamepad_frame));
        board_raise(&interface->node);

    }

}

void gamepad_registerinterface(struct gamepad_interface *interface)
{

    interface->state = board_alloc(&interface->node, &interface->local, sizeof (struct gamepad_state));

    unit_addinterface(&unit, &interface->node);

}

void gamepad_unregisterinterface(struct gamepad_interface *interface)
{

    interface->state = &interface->local;

    board_free(&interface->node);
    unit_removeinterface(&unit, &interface->node);

}

void gamepad_initinterface(struct gamepad_interface *interface)
{

    node_init(&interface->node, NODE_INTERFACE, interface, link_place);
    buffer_clear(&interface->local, sizeof (struct gamepad_state));
    buffer_clear(&interface->frame, sizeof (struct gamepad_frame));

    interface->state = &interface->local;

}

void module_init(void)
{

    unit_init(&unit, "gamepad");

}

void module_register(void)
{

    unit_register(&unit);

}

void module_unregister(void)
{

    unit_unregister(&unit);

}

