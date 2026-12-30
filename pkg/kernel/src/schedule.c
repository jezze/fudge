#include <fudge.h>
#include "node.h"
#include "service.h"
#include "mailbox.h"
#include "task.h"
#include "core.h"
#include "pool.h"
#include "kernel.h"
#include "schedule.h"

static struct core *(*getcorecallback)(void);
static void (*assigncorecallback)(unsigned int itask);

static struct core *getcore0(void)
{

    return pool_getcore(0);

}

static void assign0(unsigned int itask)
{

    struct core *core = pool_getcore(0);

    if (core)
        pool_placetask(itask, &core->tasks);

}

struct core *schedule_getcore(void)
{

    return getcorecallback();

}

static void unblocktasks(void)
{

    unsigned int itask;

    for (itask = 1; itask < POOL_TASKS; itask++)
    {

        struct task *task = pool_gettask(itask);

        switch (task->state)
        {

        case TASK_STATE_BLOCKED:
            if (task->signals.kill)
                kernel_destroytask(itask, TASK_STATE_BLOCKED);
            else if (task->signals.unblock && task_transition(task, TASK_STATE_BLOCKED, TASK_STATE_ASSIGNED))
                assigncorecallback(itask);

            break;

        case TASK_STATE_ZOMBIE:
            if (task_transition(task, TASK_STATE_ZOMBIE, TASK_STATE_DEAD))
                kernel_freetask(itask);

            break;

        }

    }

}

static unsigned int steal(struct core *core)
{

    unsigned int icore;

    for (icore = 0; icore < POOL_CORES; icore++)
    {

        struct core *other = pool_getcore(icore);

        if (other && other != core && other->state == CORE_STATE_ACTIVE)
        {

            unsigned int itask = pool_picktaskfrom(&other->tasks);

            if (itask)
                return itask;

        }

    }

    return 0;

}

static unsigned int nexttask(struct core *core)
{

    unsigned int itask = pool_picktaskfrom(&core->tasks);

    return (itask) ? itask : steal(core);

}

static void leavetask(struct core *core)
{

    struct task *task = pool_gettask(core->itask);

    if (task->signals.kill)
        kernel_destroytask(core->itask, TASK_STATE_RUNNING);
    else if (task->signals.block)
        task_transition(task, TASK_STATE_RUNNING, TASK_STATE_BLOCKED);
    else if (task_transition(task, TASK_STATE_RUNNING, TASK_STATE_ASSIGNED))
        pool_placetask(core->itask, &core->tasks);

    core->itask = 0;

}

static void entertask(struct core *core)
{

    while ((core->itask = nexttask(core)))
    {

        struct task *task = pool_gettask(core->itask);

        task_transition(task, TASK_STATE_ASSIGNED, TASK_STATE_RUNNING);

        if (!task->signals.kill)
            break;

        kernel_destroytask(core->itask, TASK_STATE_RUNNING);

    }

}

static void handovertasks(struct core *core)
{

    unsigned int itask;

    while ((itask = pool_picktaskfrom(&core->tasks)))
        assigncorecallback(itask);

}

unsigned int schedule_continue(struct core *core)
{

    struct task *task = pool_gettask(core->itask);

    if (task && core->state == CORE_STATE_ACTIVE && !task->signals.kill && !task->signals.block && !task->signals.yield)
    {

        unblocktasks();

        return 1;

    }

    return 0;

}

void schedule_switch(struct core *core, unsigned int counter)
{

    if (core->itask)
        pool_gettask(core->itask)->busy += counter - core->since;

    core_count(core, counter);

    if (core->itask)
        leavetask(core);

    unblocktasks();

    if (core->state == CORE_STATE_ACTIVE)
        entertask(core);
    else
        handovertasks(core);

}

void schedule_setcallback(struct core *(*getcore)(void), void (*assigncore)(unsigned int itask))
{

    getcorecallback = getcore;
    assigncorecallback = assigncore;

}

void schedule_setup(void)
{

    schedule_setcallback(getcore0, assign0);

}

