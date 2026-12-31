#include <fudge.h>
#include <kernel.h>
#include "bus.h"
#include "driver.h"

static struct list drivers;

struct driver *driver_get(unsigned int index)
{

    struct list_item *item = list_get(&drivers, index);

    return (item) ? item->data : 0;

}

static unsigned int isowned(unsigned int type, unsigned int id)
{

    struct driver *driver;
    unsigned int i;

    for (i = 0; (driver = driver_get(i)); i++)
    {

        if (driver->type == type && driver->id == id)
            return 1;

    }

    return 0;

}

static void attach(struct driver *driver, unsigned int type, unsigned int id)
{

    driver->type = type;
    driver->id = id;

    driver->init(id);
    driver->reset(id);
    driver->attach(id);

}

static void detach(struct driver *driver)
{

    driver->detach(driver->id);

    driver->type = 0;
    driver->id = 0;

}

void driver_register(struct driver *driver)
{

    struct bus *bus;
    unsigned int i;

    for (i = 0; !driver->id && (bus = bus_get(i)); i++)
    {

        unsigned int id = 0;

        while (!driver->id && (id = bus->next(id)))
        {

            if (!isowned(bus->type, id) && driver->match(bus->type, id))
                attach(driver, bus->type, id);

        }

    }

    list_add(&drivers, &driver->item);

}

void driver_unregister(struct driver *driver)
{

    if (driver->id)
        detach(driver);

    list_remove(&drivers, &driver->item);

}

void driver_attachdevice(unsigned int type, unsigned int id)
{

    if (!isowned(type, id))
    {

        struct driver *driver;
        unsigned int i;

        for (i = 0; (driver = driver_get(i)); i++)
        {

            if (!driver->id && driver->match(type, id))
            {

                attach(driver, type, id);

                break;

            }

        }

    }

}

void driver_detachdevice(unsigned int type, unsigned int id)
{

    struct driver *driver;
    unsigned int i;

    for (i = 0; (driver = driver_get(i)); i++)
    {

        if (driver->type == type && driver->id == id)
            detach(driver);

    }

}

void driver_init(struct driver *driver, char *name, void (*init)(unsigned int id), unsigned int (*match)(unsigned int type, unsigned int id), void (*reset)(unsigned int id), void (*attach)(unsigned int id), void (*detach)(unsigned int id))
{

    list_inititem(&driver->item, driver);

    driver->name = name;
    driver->type = 0;
    driver->id = 0;
    driver->init = init;
    driver->match = match;
    driver->reset = reset;
    driver->attach = attach;
    driver->detach = detach;

}

