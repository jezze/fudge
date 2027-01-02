#include <fudge.h>
#include "core.h"

void core_count(struct core *core, unsigned int counter)
{

    if (core->itask)
        core->busy += counter - core->since;
    else
        core->idle += counter - core->since;

    core->since = counter;

}

void core_register(struct core *core)
{

    core->state = CORE_STATE_ACTIVE;

}

void core_init(struct core *core)
{

    list_init(&core->fresh);
    list_init(&core->tasks);

    core->state = CORE_STATE_DEAD;
    core->itask = 0;
    core->ticks = 0;
    core->turn = 0;
    core->busy = 0;
    core->idle = 0;
    core->since = 0;

}

