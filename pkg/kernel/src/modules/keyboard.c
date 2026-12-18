#include <fudge.h>
#include <kernel.h>
#include "keyboard.h"

#define SCANCODE_EXTENDED               0xE0
#define SCANCODE_NUMLOCK                0x45
#define SCANCODE_CAPSLOCK               0x3A
#define SCANCODE_SCROLLLOCK             0x46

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

static unsigned char getlock(struct keyboard_interface *interface, unsigned char scancode)
{

    unsigned int extended = interface->extended;

    interface->extended = (scancode == SCANCODE_EXTENDED);

    if (extended)
        return 0;

    switch (scancode & 0x7F)
    {

    case SCANCODE_NUMLOCK:
        return KEYS_LOCK_NUM;

    case SCANCODE_CAPSLOCK:
        return KEYS_LOCK_CAPS;

    case SCANCODE_SCROLLLOCK:
        return KEYS_LOCK_SCROLL;

    }

    return 0;

}

unsigned int keyboard_notifypress(struct keyboard_interface *interface, unsigned char scancode)
{

    struct message_keypress keypress;
    unsigned char lock = getlock(interface, scancode);
    unsigned int changed = lock && !(interface->held & lock);

    if (changed)
        interface->locks ^= lock;

    interface->held |= lock;
    keypress.scancode = scancode;
    keypress.locks = interface->locks;

    kernel_notify(&interface->resource, MESSAGE_TYPE_KEYPRESS, sizeof (struct message_keypress), &keypress);

    return changed;

}

void keyboard_notifyrelease(struct keyboard_interface *interface, unsigned char scancode)
{

    struct message_keyrelease keyrelease;

    interface->held &= ~getlock(interface, scancode);
    keyrelease.scancode = scancode;
    keyrelease.locks = interface->locks;

    kernel_notify(&interface->resource, MESSAGE_TYPE_KEYRELEASE, sizeof (struct message_keyrelease), &keyrelease);

}

void keyboard_registerinterface(struct keyboard_interface *interface)
{

    resource_register(&interface->resource);
    unit_notify(&unit);

}

void keyboard_unregisterinterface(struct keyboard_interface *interface)
{

    resource_unregister(&interface->resource);
    unit_notify(&unit);

}

void keyboard_initinterface(struct keyboard_interface *interface)
{

    resource_init(&interface->resource, RESOURCE_KEYBOARDINTERFACE, interface, operands_place);

    interface->extended = 0;
    interface->held = 0;
    interface->locks = KEYS_LOCK_NUM;

}

void module_init(void)
{

    unit_init(&unit, RESOURCE_KEYBOARDINTERFACE, "keyboard");

}

void module_register(void)
{

    unit_register(&unit);

}

void module_unregister(void)
{

    unit_unregister(&unit);

}

