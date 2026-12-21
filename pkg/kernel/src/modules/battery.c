#include <fudge.h>
#include <kernel.h>
#include "battery.h"

static struct unit unit;

static unsigned int oninfo(struct battery_interface *interface, struct message *message)
{

    struct message_batteryinfo batteryinfo;

    batteryinfo.present = interface->getpresent();
    batteryinfo.unit = interface->unit;
    batteryinfo.state = (batteryinfo.present) ? interface->getstate() : 0;
    batteryinfo.rate = (batteryinfo.present) ? interface->getrate() : MESSAGE_BATTERY_UNKNOWN;
    batteryinfo.remaining = (batteryinfo.present) ? interface->getremaining() : MESSAGE_BATTERY_UNKNOWN;
    batteryinfo.full = (batteryinfo.present) ? interface->getfull() : MESSAGE_BATTERY_UNKNOWN;
    batteryinfo.design = (batteryinfo.present) ? interface->getdesign() : MESSAGE_BATTERY_UNKNOWN;
    batteryinfo.voltage = (batteryinfo.present) ? interface->getvoltage() : MESSAGE_BATTERY_UNKNOWN;

    return kernel_place(interface->resource.inode, message->source, MESSAGE_TYPE_BATTERYINFO, sizeof (struct message_batteryinfo), &batteryinfo);

}

static unsigned int operands_place(unsigned int target, struct message *message)
{

    struct resource *resource = pool_getnoderesource(target);

    if (resource)
    {

        struct battery_interface *interface = resource->data;

        switch (message->type)
        {

        case MESSAGE_TYPE_LINK:
            return kernel_linknode(resource, message->source);

        case MESSAGE_TYPE_UNLINK:
            return kernel_unlinknode(resource, message->source);

        case MESSAGE_TYPE_INFO:
            return oninfo(interface, message);

        }

    }

    return MESSAGE_FAILED;

}

void battery_registerinterface(struct battery_interface *interface)
{

    resource_register(&interface->resource);
    unit_notify(&unit);

}

void battery_unregisterinterface(struct battery_interface *interface)
{

    resource_unregister(&interface->resource);
    unit_notify(&unit);

}

void battery_initinterface(struct battery_interface *interface, unsigned int unit, unsigned int (*getpresent)(void), unsigned int (*getstate)(void), unsigned int (*getrate)(void), unsigned int (*getremaining)(void), unsigned int (*getfull)(void), unsigned int (*getdesign)(void), unsigned int (*getvoltage)(void))
{

    resource_init(&interface->resource, RESOURCE_BATTERYINTERFACE, interface, operands_place);

    interface->unit = unit;
    interface->getpresent = getpresent;
    interface->getstate = getstate;
    interface->getrate = getrate;
    interface->getremaining = getremaining;
    interface->getfull = getfull;
    interface->getdesign = getdesign;
    interface->getvoltage = getvoltage;

}

void module_init(void)
{

    unit_init(&unit, RESOURCE_BATTERYINTERFACE, "battery");

}

void module_register(void)
{

    unit_register(&unit);

}

void module_unregister(void)
{

    unit_unregister(&unit);

}

