#include <fudge.h>
#include "task.h"
#include "pool.h"
#include "page.h"

#if PAGE_TASKLIMIT * PAGE_ACCOUNTS * (POOL_TASKS - 1) > PAGE_COUNT
#error "The page pool is smaller than every task at its limit"
#endif

struct pagerow
{

    struct page_info info;
    unsigned long box;
    struct message message;
    struct list_item item;

};

static struct pagerow rows[PAGE_COUNT + 1];
static struct task *waiting[POOL_TASKS];
static unsigned int charged[PAGE_ACCOUNTS][POOL_TASKS];
static unsigned long base;
static struct list free;
static struct spinlock spinlock;

static unsigned int isvalid(unsigned int page)
{

    return page && page <= PAGE_COUNT;

}

static unsigned int isheld(struct task *task, unsigned int page)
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

static unsigned int canalloc(struct task *task, unsigned int account)
{

    return free.count && charged[account][task->id] < PAGE_TASKLIMIT;

}

static void takepage(struct task *task, unsigned int account, unsigned int page)
{

    list_remove_unsafe(&free, &rows[page].item);

    charged[account][task->id]++;
    rows[page].info.origin = task->id;
    rows[page].info.account = account;
    rows[page].info.owner = task->id;

}

static unsigned int allocpage(struct task *task, unsigned int account)
{

    if (canalloc(task, account))
    {

        struct message *message = free.head->data;

        takepage(task, account, message->page);

        return message->page;

    }

    return 0;

}

static unsigned int findrow(unsigned int count)
{

    unsigned int length = 0;
    unsigned int page;

    for (page = 1; page <= PAGE_COUNT; page++)
    {

        length = (rows[page].info.owner) ? 0 : length + 1;

        if (length == count)
            return page - count + 1;

    }

    return 0;

}

static unsigned int allocrow(struct task *task, unsigned int account, unsigned int count)
{

    if (count && count <= PAGE_TASKLIMIT - charged[account][task->id])
    {

        unsigned int first = findrow(count);

        if (first)
        {

            unsigned int i;

            for (i = 0; i < count; i++)
                takepage(task, account, first + i);

        }

        return first;

    }

    return 0;

}

static void setowner(unsigned int page, struct task *owner, unsigned int queued)
{

    rows[page].info.owner = owner->id;
    rows[page].info.queued = queued;
    rows[page].box = 0;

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

static void freepage(unsigned int page)
{

    if (rows[page].info.origin)
        charged[rows[page].info.account][rows[page].info.origin]--;

    rows[page].info.origin = 0;
    rows[page].info.account = 0;
    rows[page].info.owner = 0;
    rows[page].info.queued = 0;
    rows[page].box = 0;

    list_add_unsafe(&free, &rows[page].item);
    wakewaiting();

}

static void freebox(struct task *task, unsigned long box)
{

    unsigned int page;

    for (page = 1; page <= PAGE_COUNT; page++)
    {

        if (isheld(task, page) && rows[page].box == box)
            freepage(page);

    }

}

unsigned long page_getbase(void)
{

    return base;

}

unsigned int page_getfree(void)
{

    return free.count;

}

struct list_item *page_getitem(unsigned int page)
{

    return &rows[page].item;

}

struct page_info *page_getinfo(unsigned int page)
{

    return (isvalid(page)) ? &rows[page].info : 0;

}

unsigned int page_alloc(struct task *task, unsigned int account)
{

    unsigned int page;

    spinlock_acquire(&spinlock);

    page = allocpage(task, account);

    spinlock_release(&spinlock);

    return page;

}

unsigned int page_allocrow(struct task *task, unsigned int account, unsigned int count)
{

    unsigned int page;

    spinlock_acquire(&spinlock);

    page = allocrow(task, account, count);

    spinlock_release(&spinlock);

    return page;

}

void page_wait(struct task *task)
{

    spinlock_acquire(&spinlock);

    if (!canalloc(task, PAGE_SENT))
    {

        waiting[task->id] = task;

        task_signal(task, TASK_SIGNAL_BLOCK);

    }

    spinlock_release(&spinlock);

}

unsigned int page_place(struct task *task, unsigned int page, struct task *owner)
{

    unsigned int held;

    spinlock_acquire(&spinlock);

    held = isheld(task, page);

    if (held)
        setowner(page, owner, 1);

    spinlock_release(&spinlock);

    return held;

}

void page_pick(struct task *task, unsigned int page, unsigned long box)
{

    spinlock_acquire(&spinlock);

    freebox(task, box);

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

    held = isheld(task, page);

    if (held)
        freepage(page);

    spinlock_release(&spinlock);

    return held;

}

unsigned int page_hand(struct task *task, unsigned int page, struct task *owner)
{

    unsigned int held;

    spinlock_acquire(&spinlock);

    held = isheld(task, page) && owner && owner->state != TASK_STATE_DEAD;

    if (held)
        setowner(page, owner, 0);

    spinlock_release(&spinlock);

    return held;

}

void *page_borrow(struct task *task, unsigned int page)
{

    void *data = 0;

    spinlock_acquire(&spinlock);

    if (isheld(task, page))
        data = getdata(page);

    spinlock_release(&spinlock);

    return data;

}

void page_untask(struct task *task)
{

    unsigned int page;

    spinlock_acquire(&spinlock);

    waiting[task->id] = 0;

    for (page = 1; page <= PAGE_COUNT; page++)
    {

        if (rows[page].info.owner == task->id)
            freepage(page);
        else if (rows[page].info.origin == task->id)
            rows[page].info.origin = 0;

    }

    charged[PAGE_SENT][task->id] = 0;
    charged[PAGE_RECEIVED][task->id] = 0;

    spinlock_release(&spinlock);

}

void page_setup(unsigned long address)
{

    unsigned int page;

    spinlock_init(&spinlock);
    list_init(&free);

    base = address;

    for (page = 1; page <= PAGE_COUNT; page++)
    {

        message_init(&rows[page].message, 0, 0, 0, getaddress(page));

        rows[page].message.page = page;

        list_inititem(&rows[page].item, &rows[page].message);
        freepage(page);

    }

}

