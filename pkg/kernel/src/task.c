#include <fudge.h>
#include "task.h"

void task_signal(struct task *task, unsigned int signal)
{

    spinlock_acquire(&task->spinlock);

    switch (signal)
    {

    case TASK_SIGNAL_KILL:
        task->signals.kill++;

        break;

    case TASK_SIGNAL_BLOCK:
        task->signals.block++;

        break;

    case TASK_SIGNAL_UNBLOCK:
        task->signals.unblock++;

        break;

    case TASK_SIGNAL_YIELD:
        task->signals.yield++;

        break;

    }

    spinlock_release(&task->spinlock);

}

unsigned int task_transition(struct task *task, unsigned int from, unsigned int to)
{

    unsigned int changed;

    spinlock_acquire(&task->spinlock);

    changed = task->state == from;

    if (changed)
    {

        task->state = to;

        switch (to)
        {

        case TASK_STATE_BLOCKED:
            task->signals.block = 0;

            break;

        case TASK_STATE_ASSIGNED:
            if (from == TASK_STATE_BLOCKED)
                task->signals.unblock = 0;

            task->signals.yield = 0;

            break;

        }

    }

    spinlock_release(&task->spinlock);

    return changed;

}

void task_load(struct task *task, unsigned long mmap, unsigned long ip, unsigned long sp)
{

    task->mmap = mmap;
    task->thread.ip = ip;
    task->thread.sp = sp;

}

void task_reset(struct task *task)
{

    unsigned int i;

    task->state = TASK_STATE_DEAD;
    task->parent = 0;
    task->source = 0;
    task->code = MESSAGE_STATUS_ABORTED;
    task->busy = 0;
    task->ticks = 0;
    task->near = 0;
    task->signals.kill = 0;
    task->signals.block = 0;
    task->signals.unblock = 0;
    task->signals.yield = 0;

    task_load(task, 0, 0, 0);

    for (i = 0; i < MESSAGE_CHANNELS; i++)
        task->imailbox[i] = 0;

}

void task_init(struct task *task, unsigned int id)
{

    spinlock_init(&task->spinlock);
    task_reset(task);

    task->id = id;

}

