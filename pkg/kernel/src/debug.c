#include <fudge.h>
#include "debug.h"

static struct list interfaces;

static void debug(unsigned int level, unsigned int count, char *string, char *file, unsigned int line)
{

    struct list_item *item;
    unsigned int i;

    for (i = 0; (item = list_get(&interfaces, i)); i++)
    {

        struct debug_interface *interface = item->data;

        interface->write(level, count, string, file, line);

    }

}

void debug_fmtv(unsigned int level, char *file, unsigned int line, char *fmt, void **args)
{

    char buffer[DEBUG_MESSAGESIZE];

    debug(level, cstring_write_fmtv(buffer, DEBUG_MESSAGESIZE, 0, fmt, args), buffer, file, line);

}

void debug_registerinterface(struct debug_interface *interface)
{

    list_add(&interfaces, &interface->item);

}

void debug_unregisterinterface(struct debug_interface *interface)
{

    list_remove(&interfaces, &interface->item);

}

void debug_initinterface(struct debug_interface *interface, void (*write)(unsigned int level, unsigned int count, char *string, char *file, unsigned int line))
{

    list_inititem(&interface->item, interface);

    interface->write = write;

}

