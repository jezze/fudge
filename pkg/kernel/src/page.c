#include <fudge.h>
#include "task.h"
#include "pool.h"
#include "page.h"

#if PAGE_TASKLIMIT * (POOL_TASKS - 1) > PAGE_COUNT
#error "The page pool is smaller than every task at its limit"
#endif

struct pagerow
{

    struct page_info info;
    unsigned int next;
    unsigned long box;
    struct message message;
    struct list_item item;

};

static struct pagerow rows[PAGE_COUNT + 1];
static struct task *waiting[POOL_TASKS];
static unsigned int charged[POOL_TASKS];
static unsigned long base;
static unsigned int freehead;
static unsigned int nfree;
static struct spinlock spinlock;

static unsigned int isvalid(unsigned int page)
{

    return page && page <= PAGE_COUNT;

}

static unsigned int isheld(unsigned int page, struct task *task)
{

    return task && isvalid(page) && rows[page].info.owner == task->id && !rows[page].info.queued;

}

static void *getdata(unsigned int page)
{

    return (void *)(base + (unsigned long)(page - 1) * PAGE_SIZE);

}

static void *getaddress(unsigned int page)
{

    return (void *)(PAGE_VBASE + (unsigned long)(page - 1) * PAGE_SIZE);

}

static unsigned int canalloc(struct task *task)
{

    return freehead && charged[task->id] < PAGE_TASKLIMIT;

}

static unsigned int allocpage(struct task *task)
{

    unsigned int page = (canalloc(task)) ? freehead : 0;

    if (page)
    {

        freehead = rows[page].next;
        nfree--;
        charged[task->id]++;
        rows[page].info.origin = task->id;
        rows[page].info.owner = task->id;
        rows[page].next = 0;

    }

    return page;

}

static void freepage(unsigned int page)
{

    if (rows[page].info.origin)
        charged[rows[page].info.origin]--;

    rows[page].info.origin = 0;
    rows[page].info.owner = 0;
    rows[page].info.queued = 0;
    rows[page].box = 0;
    rows[page].next = freehead;
    freehead = page;
    nfree++;

}

static unsigned int freebox(struct task *task, unsigned long box)
{

    unsigned int released = 0;
    unsigned int page;

    for (page = 1; page <= PAGE_COUNT; page++)
    {

        if (isheld(page, task) && rows[page].box == box)
        {

            freepage(page);

            released = 1;

        }

    }

    return released;

}

static void wakewaiting(void)
{

    unsigned int i;

    for (i = 1; i < POOL_TASKS; i++)
    {

        if (waiting[i])
        {

            task_signal(waiting[i], TASK_SIGNAL_UNBLOCK);

            waiting[i] = 0;

        }

    }

}

unsigned long page_getbase(void)
{

    return base;

}

unsigned int page_getfree(void)
{

    return nfree;

}

struct list_item *page_getitem(unsigned int page)
{

    return &rows[page].item;

}

struct page_info *page_getinfo(unsigned int page)
{

    return (isvalid(page)) ? &rows[page].info : 0;

}

unsigned int page_alloc(struct task *task)
{

    unsigned int page;

    spinlock_acquire(&spinlock);

    page = allocpage(task);

    spinlock_release(&spinlock);

    return page;

}

void page_wait(struct task *task)
{

    spinlock_acquire(&spinlock);

    if (!canalloc(task))
    {

        waiting[task->id] = task;

        task_signal(task, TASK_SIGNAL_BLOCK);

    }

    spinlock_release(&spinlock);

}

unsigned int page_give(struct task *task, unsigned int page, struct task *owner)
{

    unsigned int held;

    spinlock_acquire(&spinlock);

    held = isheld(page, task);

    if (held)
    {

        rows[page].info.owner = owner->id;
        rows[page].info.queued = 1;
        rows[page].box = 0;

    }

    spinlock_release(&spinlock);

    return held;

}

void page_picked(struct task *task, unsigned int page, unsigned long box)
{

    spinlock_acquire(&spinlock);

    if (freebox(task, box))
        wakewaiting();

    if (isvalid(page))
    {

        rows[page].info.queued = 0;
        rows[page].box = box;

    }

    spinlock_release(&spinlock);

}

unsigned int page_free(struct task *task, unsigned int page)
{

    unsigned int held;

    spinlock_acquire(&spinlock);

    held = isheld(page, task);

    if (held)
    {

        freepage(page);
        wakewaiting();

    }

    spinlock_release(&spinlock);

    return held;

}

unsigned int page_hand(struct task *task, unsigned int page, struct task *owner)
{

    unsigned int status = MESSAGE_FAILED;

    spinlock_acquire(&spinlock);

    if (isheld(page, task))
    {

        if (owner && owner->state != TASK_STATE_DEAD)
        {

            rows[page].info.owner = owner->id;
            rows[page].box = 0;
            status = MESSAGE_OK;

        }

        else
        {

            freepage(page);
            wakewaiting();

        }

    }

    spinlock_release(&spinlock);

    return status;

}

void *page_borrow(struct task *task, unsigned int page)
{

    void *data = 0;

    spinlock_acquire(&spinlock);

    if (isheld(page, task))
        data = getdata(page);

    spinlock_release(&spinlock);

    return data;

}

void page_untask(struct task *task)
{

    unsigned int page;

    spinlock_acquire(&spinlock);

    for (page = 1; page <= PAGE_COUNT; page++)
    {

        if (rows[page].info.owner == task->id)
            freepage(page);
        else if (rows[page].info.origin == task->id)
            rows[page].info.origin = 0;

    }

    charged[task->id] = 0;
    waiting[task->id] = 0;

    wakewaiting();
    spinlock_release(&spinlock);

}

void page_setup(unsigned long address)
{

    unsigned int page;

    spinlock_init(&spinlock);

    base = address;
    freehead = 0;
    nfree = 0;

    for (page = PAGE_COUNT; page; page--)
    {

        message_init(&rows[page].message, 0, 0, 0, getaddress(page));

        rows[page].message.page = page;

        list_inititem(&rows[page].item, &rows[page].message);
        freepage(page);

    }

}

