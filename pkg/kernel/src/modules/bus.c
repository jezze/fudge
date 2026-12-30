#include <fudge.h>
#include <kernel.h>
#include "bus.h"

static struct list buses;

struct base_bus *base_getbus(unsigned int index)
{

    struct list_item *item = list_get(&buses, index);

    return (item) ? item->data : 0;

}

void base_registerbus(struct base_bus *bus)
{

    list_add(&buses, &bus->item);

    bus->setup();

}

void base_unregisterbus(struct base_bus *bus)
{

    list_remove(&buses, &bus->item);

}

void base_initbus(struct base_bus *bus, unsigned int type, char *name, void (*setup)(void), unsigned int (*next)(unsigned int id))
{

    list_inititem(&bus->item, bus);

    bus->type = type;
    bus->name = name;
    bus->setup = setup;
    bus->next = next;

}

