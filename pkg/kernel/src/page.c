#include <fudge.h>
#include "node.h"
#include "task.h"
#include "mmap.h"
#include "pool.h"
#include "service.h"
#include "mailbox.h"
#include "kernel.h"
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

static unsigned int isheld(unsigned int page, unsigned int itask)
{

    return isvalid(page) && rows[page].info.owner == itask && !rows[page].info.queued;

}

static void *getdata(unsigned int page)
{

    return (void *)(base + (unsigned long)(page - 1) * PAGE_SIZE);

}

static void *getaddress(unsigned int page)
{

    return (void *)(PAGE_VBASE + (unsigned long)(page - 1) * PAGE_SIZE);

}

static unsigned int take(unsigned int itask)
{

    unsigned int page = (charged[itask] < PAGE_TASKLIMIT) ? freehead : 0;

    if (page)
    {

        freehead = rows[page].next;
        nfree--;
        charged[itask]++;
        rows[page].info.origin = itask;
        rows[page].info.owner = itask;
        rows[page].next = 0;

    }

    return page;

}

static void release(unsigned int page)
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

static unsigned int releasebox(unsigned int itask, unsigned long box)
{

    unsigned int released = 0;
    unsigned int page;

    for (page = 1; page <= PAGE_COUNT; page++)
    {

        if (isheld(page, itask) && rows[page].box == box)
        {

            release(page);

            released = 1;

        }

    }

    return released;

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

struct page_info *page_getinfo(unsigned int page)
{

    return (isvalid(page)) ? &rows[page].info : 0;

}

unsigned int page_alloc(unsigned int itask)
{

    unsigned int page;

    spinlock_acquire(&spinlock);

    page = take(itask);

    if (!page)
        waiting[itask] = 1;

    spinlock_release(&spinlock);

    if (!page)
        kernel_signal(itask, TASK_SIGNAL_BLOCK);

    return page;

}

unsigned int page_send(unsigned int itask, unsigned int page, struct mailbox *mailbox, unsigned int event, unsigned int count, unsigned int source)
{

    struct task *task = pool_gettask(mailbox->itask);
    unsigned int status = MESSAGE_FAILED;

    if (task && count <= PAGE_SIZE)
    {

        spinlock_acquire(&spinlock);

        if (isheld(page, itask) && task->state != TASK_STATE_DEAD)
        {

            rows[page].info.owner = mailbox->itask;
            rows[page].info.queued = 1;
            rows[page].box = 0;
            status = MESSAGE_OK;

        }

        spinlock_release(&spinlock);

    }

    if (status == MESSAGE_OK)
    {

        message_init(&rows[page].message, event, source, count, getaddress(page));

        rows[page].message.page = page;

        list_inititem(&rows[page].item, &rows[page].message);
        mailbox_queue(mailbox, &rows[page].item, source);

    }

    return status;

}

unsigned int page_deliver(struct mailbox *mailbox, unsigned int event, unsigned int count, unsigned int source, void *data)
{

    unsigned int status = MESSAGE_FAILED;

    if (count <= PAGE_SIZE)
    {

        unsigned int page;

        spinlock_acquire(&spinlock);

        page = take(mailbox->itask);

        spinlock_release(&spinlock);

        if (page)
        {

            buffer_copy(getdata(page), data, count);

            status = page_send(mailbox->itask, page, mailbox, event, count, source);

            if (status != MESSAGE_OK)
                page_free(mailbox->itask, page);

        }

    }

    return status;

}

void page_picked(unsigned int itask, unsigned int page, unsigned long box)
{

    spinlock_acquire(&spinlock);

    if (releasebox(itask, box))
        wakewaiting();

    if (isvalid(page))
    {

        rows[page].info.queued = 0;
        rows[page].box = box;

    }

    spinlock_release(&spinlock);

}

unsigned int page_free(unsigned int itask, unsigned int page)
{

    unsigned int held;

    spinlock_acquire(&spinlock);

    held = isheld(page, itask);

    if (held)
    {

        release(page);
        wakewaiting();

    }

    spinlock_release(&spinlock);

    return held;

}

unsigned int page_hand(unsigned int itask, unsigned int page, unsigned int target)
{

    struct mailbox *mailbox = pool_getnodemailbox(target);
    unsigned int owner = (mailbox) ? mailbox->itask : itask;
    struct task *task = pool_gettask(owner);
    unsigned int status = MESSAGE_FAILED;

    spinlock_acquire(&spinlock);

    if (isheld(page, itask))
    {

        if (task && task->state != TASK_STATE_DEAD)
        {

            rows[page].info.owner = owner;
            rows[page].box = 0;
            status = MESSAGE_OK;

        }

        else
        {

            release(page);
            wakewaiting();

        }

    }

    spinlock_release(&spinlock);

    return status;

}

void *page_borrow(unsigned int source, unsigned int page)
{

    struct mailbox *mailbox = pool_getnodemailbox(source);
    void *data = 0;

    if (mailbox)
    {

        spinlock_acquire(&spinlock);

        if (isheld(page, mailbox->itask))
            data = getdata(page);

        spinlock_release(&spinlock);

    }

    return data;

}

unsigned int page_answer(unsigned int target, unsigned int page, unsigned int event, unsigned int count, unsigned int source)
{

    struct mailbox *mailbox = pool_getnodemailbox(target);

    return (mailbox) ? page_send(mailbox->itask, page, mailbox, event, count, source) : MESSAGE_FAILED;

}

void page_untask(unsigned int itask)
{

    unsigned int page;

    spinlock_acquire(&spinlock);

    for (page = 1; page <= PAGE_COUNT; page++)
    {

        if (rows[page].info.owner == itask)
            release(page);
        else if (rows[page].info.origin == itask)
            rows[page].info.origin = 0;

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

    for (page = PAGE_COUNT; page; page--)
        release(page);

}

