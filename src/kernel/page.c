#include <fudge.h>
#include "resource.h"
#include "task.h"
#include "mmap.h"
#include "pool.h"
#include "service.h"
#include "mailbox.h"
#include "kernel.h"
#include "debug.h"
#include "page.h"

struct pagerow
{

    unsigned int free;
    unsigned int origin;
    unsigned int owner;
    unsigned int count;
    unsigned int source;
    unsigned int queued;
    unsigned int next;
    struct message message;
    struct list_item item;

};

static struct pagerow rows[PAGE_COUNT + 1];
static unsigned char waiting[POOL_TASKS];
static unsigned int charged[POOL_TASKS];
static unsigned long base;
static unsigned int freehead;
static unsigned int nfree;
static struct spinlock spinlock;

static unsigned int isvalid(unsigned int page)
{

    return page && page <= PAGE_COUNT;

}

static void *getdata(unsigned int page)
{

    return (void *)(base + (unsigned long)(page - 1) * PAGE_SIZE);

}

static void release(unsigned int page)
{

    if (rows[page].free)
        debug_fmt(DEBUG_ERROR, __FILE__, __LINE__, "Page released twice");

    if (rows[page].origin)
        charged[rows[page].origin]--;

    rows[page].origin = 0;
    rows[page].owner = 0;
    rows[page].count = 0;
    rows[page].source = 0;
    rows[page].queued = 0;
    rows[page].next = freehead;
    rows[page].free = 1;
    freehead = page;
    nfree++;

}

static void wakewaiting(void)
{

    unsigned int itask;

    for (itask = 1; itask < POOL_TASKS; itask++)
    {

        if (waiting[itask])
        {

            waiting[itask] = 0;

            kernel_signal(itask, TASK_SIGNAL_UNBLOCK);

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

unsigned int page_getheld(unsigned int itask)
{

    unsigned int count = 0;
    unsigned int page;

    for (page = 1; page <= PAGE_COUNT; page++)
    {

        if (rows[page].owner == itask)
            count++;

    }

    return count;

}

struct page_info page_getinfo(unsigned int page)
{

    struct page_info info;

    info.owner = (isvalid(page)) ? rows[page].owner : 0;
    info.origin = (isvalid(page)) ? rows[page].origin : 0;
    info.queued = (isvalid(page)) ? rows[page].queued : 0;
    info.count = (isvalid(page)) ? rows[page].count : 0;
    info.source = (isvalid(page)) ? rows[page].source : 0;

    return info;

}

unsigned int page_alloc(unsigned int itask)
{

    unsigned int page;

    spinlock_acquire(&spinlock);

    page = (charged[itask] < PAGE_TASKLIMIT) ? freehead : 0;

    if (page)
    {

        if (!rows[page].free || rows[page].owner)
            debug_fmt(DEBUG_ERROR, __FILE__, __LINE__, "Page taken from the pool is in use");

        rows[page].free = 0;
        freehead = rows[page].next;
        nfree--;
        charged[itask]++;
        rows[page].origin = itask;
        rows[page].owner = itask;
        rows[page].next = 0;

    }

    else
    {

        waiting[itask] = 1;

    }

    spinlock_release(&spinlock);

    return page;

}

unsigned int page_send(unsigned int itask, unsigned int page, struct mailbox *mailbox, unsigned int event, unsigned int count, unsigned int source)
{

    struct task *task = pool_gettask(mailbox->itask);
    unsigned int status = MESSAGE_FAILED;

    if (!task || !isvalid(page) || count > PAGE_SIZE)
        return MESSAGE_FAILED;

    spinlock_acquire(&spinlock);

    if (rows[page].owner == itask && !rows[page].queued && task->state != TASK_STATE_DEAD)
    {

        rows[page].owner = mailbox->itask;
        rows[page].count = count;
        rows[page].source = source;
        rows[page].queued = 1;
        status = MESSAGE_OK;

    }

    spinlock_release(&spinlock);

    if (status != MESSAGE_OK)
        return status;

    message_init(&rows[page].message, event, source, count, (void *)(PAGE_VBASE + (unsigned long)(page - 1) * PAGE_SIZE));

    rows[page].message.page = page;

    list_inititem(&rows[page].item, &rows[page].message);
    mailbox_queue(mailbox, &rows[page].item, source);

    return MESSAGE_OK;

}

unsigned int page_deliver(struct mailbox *mailbox, unsigned int event, unsigned int source, unsigned int count, void *data)
{

    unsigned int page = (count <= PAGE_SIZE) ? page_alloc(mailbox->itask) : 0;
    unsigned int status;

    if (!page)
        return MESSAGE_FAILED;

    buffer_copy(getdata(page), data, count);

    status = page_send(mailbox->itask, page, mailbox, event, count, source);

    if (status != MESSAGE_OK)
        page_free(mailbox->itask, page);

    return status;

}

void page_picked(unsigned int page)
{

    if (!isvalid(page))
        return;

    spinlock_acquire(&spinlock);

    rows[page].queued = 0;

    spinlock_release(&spinlock);

}

unsigned int page_free(unsigned int itask, unsigned int page)
{

    unsigned int freed = 0;

    if (!isvalid(page))
        return 0;

    spinlock_acquire(&spinlock);

    if (rows[page].owner == itask && !rows[page].queued)
    {

        release(page);
        wakewaiting();

        freed = 1;

    }

    spinlock_release(&spinlock);

    return freed;

}

unsigned int page_hand(unsigned int itask, unsigned int page, unsigned int target)
{

    struct mailbox *mailbox = pool_getnodemailbox(target);
    struct task *task = (mailbox) ? pool_gettask(mailbox->itask) : 0;
    unsigned int status = MESSAGE_FAILED;

    if (!isvalid(page))
        return MESSAGE_FAILED;

    spinlock_acquire(&spinlock);

    if (rows[page].owner == itask && !rows[page].queued && (!task || task->state != TASK_STATE_DEAD))
    {

        if (mailbox)
            rows[page].owner = mailbox->itask;

        status = MESSAGE_OK;

    }

    spinlock_release(&spinlock);

    return status;

}

struct page_lease page_borrow(unsigned int source, unsigned int page)
{

    struct mailbox *mailbox = pool_getnodemailbox(source);
    struct page_lease lease;

    lease.page = 0;
    lease.status = MESSAGE_FAILED;
    lease.data = 0;

    if (!mailbox || !isvalid(page))
        return lease;

    spinlock_acquire(&spinlock);

    if (rows[page].owner == mailbox->itask && !rows[page].queued)
    {

        lease.page = page;
        lease.status = MESSAGE_OK;
        lease.data = getdata(page);

    }

    spinlock_release(&spinlock);

    return lease;

}

unsigned int page_answer(unsigned int target, struct page_lease *lease, unsigned int count, unsigned int source)
{

    struct mailbox *mailbox = pool_getnodemailbox(target);

    if (!mailbox)
        return MESSAGE_FAILED;

    return page_send(mailbox->itask, lease->page, mailbox, MESSAGE_TYPE_DATA, count, source);

}

void page_untask(unsigned int itask)
{

    unsigned int page;

    spinlock_acquire(&spinlock);

    for (page = 1; page <= PAGE_COUNT; page++)
    {

        if (rows[page].owner == itask)
            release(page);
        else if (rows[page].origin == itask)
            rows[page].origin = 0;

    }

    charged[itask] = 0;
    waiting[itask] = 0;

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

    for (page = PAGE_COUNT; page > 0; page--)
        release(page);

    if (PAGE_TASKLIMIT * (POOL_TASKS - 1) > PAGE_COUNT)
        debug_fmt(DEBUG_CRITICAL, __FILE__, __LINE__, "The page pool is smaller than every task at its limit");

}

