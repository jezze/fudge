#include <fudge.h>
#include "resource.h"
#include "pool.h"
#include "unit.h"
#include "kernel.h"

static unsigned int place(unsigned int target, unsigned int source, unsigned int event, unsigned int count, void *data)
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

void unit_notify(struct unit *unit)
{

    kernel_notify(&unit->resource, MESSAGE_TYPE_CHANGE, 0, 0);

}

void unit_register(struct unit *unit)
{

    resource_register(&unit->resource);

}

void unit_unregister(struct unit *unit)
{

    resource_unregister(&unit->resource);

}

void unit_init(struct unit *unit, unsigned int type, char *name)
{

    resource_init(&unit->resource, RESOURCE_UNIT, unit, place);
    buffer_clear(unit->name, UNIT_NAMESIZE);
    buffer_copy(unit->name, name, cstring_length_zero(name));

    unit->type = type;

}

