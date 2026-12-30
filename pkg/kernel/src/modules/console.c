#include <fudge.h>
#include <kernel.h>
#include "console.h"

static struct unit unit;

static unsigned int ondata(struct console_interface *interface, struct message *message)
{

    if (interface->send)
    {

        interface->send(message->data, message->length);

        return MESSAGE_OK;

    }

    return MESSAGE_FAILED;

}

static unsigned int operands_place(unsigned int target, struct message *message)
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

    return node_placelink(target, message);

}

void console_notifydata(struct console_interface *interface, void *buffer, unsigned int count)
{

    unsigned int offset;

    for (offset = 0; offset < count; offset += MESSAGE_CONSOLESIZE)
    {

        struct message_consoledata consoledata;

        consoledata.count = buffer_write(consoledata.data, MESSAGE_CONSOLESIZE, (char *)buffer + offset, count - offset, 0);

        node_notify(&interface->node, MESSAGE_TYPE_CONSOLEDATA, sizeof (struct message_consoledata), &consoledata);

    }

}

void console_cursorset(struct console_interface *interface, unsigned int position)
{

    interface->cursor = position;

}

void console_cursorleft(struct console_interface *interface, unsigned int steps)
{

    interface->cursor -= steps;

}

void console_cursorright(struct console_interface *interface, unsigned int steps)
{

    interface->cursor += steps;

}

void console_cursorup(struct console_interface *interface, unsigned int steps)
{

    interface->cursor -= interface->width * steps;

}

void console_cursordown(struct console_interface *interface, unsigned int steps)
{

    interface->cursor += interface->width * steps;

}

void console_cursorhome(struct console_interface *interface)
{

    interface->cursor -= (interface->cursor % interface->width);

}

void console_registerinterface(struct console_interface *interface)
{

    unit_addinterface(&unit, &interface->node);

}

void console_unregisterinterface(struct console_interface *interface)
{

    unit_removeinterface(&unit, &interface->node);

}

void console_initinterface(struct console_interface *interface, unsigned int (*send)(void *buffer, unsigned int count))
{

    node_init(&interface->node, NODE_INTERFACE, interface, operands_place);

    interface->width = 0;
    interface->height = 0;
    interface->color = 0;
    interface->cursor = 0;
    interface->send = send;

}

void module_init(void)
{

    unit_init(&unit, "console");

}

void module_register(void)
{

    unit_register(&unit);

}

void module_unregister(void)
{

    unit_unregister(&unit);

}

