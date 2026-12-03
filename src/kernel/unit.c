#include <fudge.h>
#include "resource.h"
#include "unit.h"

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

    resource_init(&unit->resource, RESOURCE_UNIT, unit, 0);
    buffer_clear(unit->name, UNIT_NAMESIZE);
    buffer_copy(unit->name, name, cstring_length_zero(name));

    unit->type = type;

}

