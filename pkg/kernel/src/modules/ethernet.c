#include <fudge.h>
#include <net.h>
#include <kernel.h>
#include "ethernet.h"

static struct unit unit;

static unsigned int ondata(struct ethernet_interface *interface, struct message *message)
{

    if (interface->send)
    {

        interface->send(interface, message->data, message->length);

        return MESSAGE_OK;

    }

    return MESSAGE_FAILED;

}

static unsigned int place(unsigned int target, struct message *message)
{

    struct node *node = node_get(target);

    if (node)
    {

        switch (message->type)
        {

        case MESSAGE_TYPE_DATA:
            return ondata(node->data, message);

        }

    }

    return link_place(target, message);

}

void ethernet_notifydata(struct ethernet_interface *interface, void *buffer, unsigned int count)
{

    link_notify(&interface->node, MESSAGE_TYPE_DATA, count, buffer);

}

void ethernet_setconnected(struct ethernet_interface *interface, unsigned int connected)
{

    if (interface->state->connected != connected)
    {

        interface->state->connected = connected;

        board_raise(&interface->node);

    }

}

void ethernet_registerinterface(struct ethernet_interface *interface)
{

    interface->state = board_alloc(&interface->node, &interface->local, sizeof (struct ethernet_state));

    unit_addinterface(&unit, &interface->node);

}

void ethernet_unregisterinterface(struct ethernet_interface *interface)
{

    interface->state = &interface->local;

    board_free(&interface->node);
    unit_removeinterface(&unit, &interface->node);

}

void ethernet_initinterface(struct ethernet_interface *interface, unsigned int (*send)(struct ethernet_interface *interface, void *buffer, unsigned int count))
{

    node_init(&interface->node, NODE_INTERFACE, interface, place);
    buffer_clear(&interface->local, sizeof (struct ethernet_state));

    interface->state = &interface->local;
    interface->state->connected = 1;
    interface->send = send;

}

void module_init(void)
{

    unit_init(&unit, "ethernet");

}

void module_register(void)
{

    unit_register(&unit);

}

void module_unregister(void)
{

    unit_unregister(&unit);

}

