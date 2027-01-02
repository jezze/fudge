#include <fudge.h>
#include "node.h"
#include "service.h"
#include "mailbox.h"
#include "task.h"
#include "core.h"
#include "pool.h"
#include "kernel.h"
#include "schedule.h"

#define TURNTICKS                       4

static struct core *(*getcorecallback)(void);
static void (*assigncorecallback)(unsigned int itask);
static void (*kickcorecallback)(unsigned int icore);

static struct core *getcore0(void)
{

    return pool_getcore(0);

}

static void assign0(unsigned int itask)
{

    pool_placetaskfirst(itask, &pool_getcore(0)->fresh);

}

static void kick0(unsigned int icore)
{

}

struct core *schedule_getcore(void)
{

    return getcorecallback();

}

static void checktasks(void)
{

    unsigned int itask;

    for (itask = 1; itask < POOL_TASKS; itask++)
    {

        struct task *task = pool_gettask(itask);

        switch (task->state)
        {

        case TASK_STATE_BLOCKED:
            if (task->signals.kill)
                kernel_destroytask(task, TASK_STATE_BLOCKED);
            else if (task->signals.unblock && task_transition(task, TASK_STATE_BLOCKED, TASK_STATE_ASSIGNED))
            {

                task->ticks = 0;

                assigncorecallback(itask);

            }

            break;

        case TASK_STATE_ZOMBIE:
            if (task_transition(task, TASK_STATE_ZOMBIE, TASK_STATE_DEAD))
                kernel_endtask(task);

            break;

        }

    }

}

static unsigned int picktask(struct core *core)
{

    unsigned int itask = pool_picktaskfrom(&core->fresh);

    return (itask) ? itask : pool_picktaskfrom(&core->tasks);

}

static unsigned int steal(struct core *core)
{

    unsigned int icore;

    for (icore = 0; icore < POOL_CORES; icore++)
    {

        struct core *other = pool_getcore(icore);

        if (other && other != core && other->state == CORE_STATE_ACTIVE)
        {

            unsigned int itask = picktask(other);

            if (itask)
                return itask;

        }

    }

    return 0;

}

static unsigned int nexttask(struct core *core)
{

    unsigned int itask;

    /* now and then one that has been running for long gets a place among the others */
    if (core->turn)
    {

        itask = pool_picktaskfrom(&core->tasks);

        if (itask)
            pool_placetask(itask, &core->fresh);

        core->turn = 0;

    }

    itask = picktask(core);

    return (itask) ? itask : steal(core);

}

static void leavetask(struct core *core)
{

    struct task *task = pool_gettask(core->itask);
    unsigned int fresh = task->ticks < SCHEDULE_FRESHTICKS && !task->signals.yield;

    if (task->signals.kill)
        kernel_destroytask(task, TASK_STATE_RUNNING);
    else if (task->signals.block)
        task_transition(task, TASK_STATE_RUNNING, TASK_STATE_BLOCKED);
    else if (task_transition(task, TASK_STATE_RUNNING, TASK_STATE_ASSIGNED))
        pool_placetask(core->itask, (fresh) ? &core->fresh : &core->tasks);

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

        kernel_destroytask(task, TASK_STATE_RUNNING);

    }

}

static void handovertasks(struct core *core)
{

    unsigned int itask;

    while ((itask = picktask(core)))
        assigncorecallback(itask);

}

unsigned int schedule_continue(struct core *core)
{

    struct task *task = pool_gettask(core->itask);

    if (task && core->state == CORE_STATE_ACTIVE && !task->signals.kill && !task->signals.block && !task->signals.yield)
    {

        checktasks();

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

    checktasks();

    if (core->state == CORE_STATE_ACTIVE)
        entertask(core);
    else
        handovertasks(core);

}

static unsigned int countwaiting(struct core *core)
{

    return core->fresh.count + core->tasks.count;

}

void schedule_tick(void)
{

    struct core *self = schedule_getcore();
    unsigned int waiting = 0;
    unsigned int icore;

    for (icore = 0; icore < POOL_CORES; icore++)
        waiting += countwaiting(pool_getcore(icore));

    for (icore = 0; icore < POOL_CORES; icore++)
    {

        struct core *core = pool_getcore(icore);

        if (core->state == CORE_STATE_ACTIVE)
        {

            struct task *task = pool_gettask(core->itask);

            core->ticks++;

            if (core->ticks % TURNTICKS == 0)
                core->turn = 1;

            if (task)
                task->ticks++;

            /* only one core gets the timer, the others must be told */
            if (core != self && ((task) ? countwaiting(core) : waiting))
                kickcorecallback(icore);

        }

    }

}

void schedule_setcallback(struct core *(*getcore)(void), void (*assigncore)(unsigned int itask), void (*kickcore)(unsigned int icore))
{

    getcorecallback = getcore;
    assigncorecallback = assigncore;
    kickcorecallback = kickcore;

}

void schedule_setup(void)
{

    schedule_setcallback(getcore0, assign0, kick0);

}

