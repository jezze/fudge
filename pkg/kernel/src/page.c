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

#if POOL_NODES != BOARD_SIZE
#error "The board needs one number for every node"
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

static void *getdata(unsigned int page)
{

    return (void *)(base + (unsigned long)(page - 1) * PAGE_SIZE);

}

static unsigned int getpage(void *data)
{

    return (data) ? ((unsigned long)data - base) / PAGE_SIZE + 1 : 0;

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

    if (!task || !isvalid(page) || count > PAGE_SIZE)
        return MESSAGE_FAILED;

    spinlock_acquire(&spinlock);

    if (rows[page].info.owner == itask && !rows[page].info.queued && task->state != TASK_STATE_DEAD)
    {

        rows[page].info.owner = mailbox->itask;
        rows[page].info.queued = 1;
        rows[page].box = 0;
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

    unsigned int page;
    unsigned int status;

    if (count > PAGE_SIZE)
        return MESSAGE_FAILED;

    spinlock_acquire(&spinlock);

    page = take(mailbox->itask);

    spinlock_release(&spinlock);

    if (!page)
        return MESSAGE_FAILED;

    buffer_copy(getdata(page), data, count);

    status = page_send(mailbox->itask, page, mailbox, event, count, source);

    if (status != MESSAGE_OK)
        page_free(mailbox->itask, page);

    return status;

}

void page_picked(unsigned int itask, unsigned int page, unsigned long box)
{

    unsigned int freed = 0;
    unsigned int i;

    spinlock_acquire(&spinlock);

    for (i = 1; i <= PAGE_COUNT; i++)
    {

        if (rows[i].info.owner == itask && rows[i].box == box && !rows[i].info.queued)
        {

            release(i);

            freed = 1;

        }

    }

    if (isvalid(page))
    {

        rows[page].info.queued = 0;
        rows[page].box = box;

    }

    if (freed)
        wakewaiting();

    spinlock_release(&spinlock);

}

unsigned int page_free(unsigned int itask, unsigned int page)
{

    unsigned int freed = 0;

    if (!isvalid(page))
        return 0;

    spinlock_acquire(&spinlock);

    if (rows[page].info.owner == itask && !rows[page].info.queued)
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

    if (rows[page].info.owner == itask && !rows[page].info.queued)
    {

        if (!task || task->state != TASK_STATE_DEAD)
        {

            if (mailbox)
                rows[page].info.owner = mailbox->itask;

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

    if (!mailbox || !isvalid(page))
        return 0;

    spinlock_acquire(&spinlock);

    if (rows[page].info.owner == mailbox->itask && !rows[page].info.queued)
        data = getdata(page);

    spinlock_release(&spinlock);

    return data;

}

unsigned int page_answer(unsigned int target, unsigned int page, unsigned int event, unsigned int count, unsigned int source)
{

    struct mailbox *mailbox = pool_getnodemailbox(target);

    if (!mailbox)
        return MESSAGE_FAILED;

    return page_send(mailbox->itask, page, mailbox, event, count, source);

}

void page_raise(unsigned int inode)
{

    struct board_entry *board = getdata(BOARD_PAGE);

    board[inode % BOARD_SIZE].number++;

}

void page_setstate(unsigned int inode, void *state)
{

    struct board_entry *board = getdata(BOARD_PAGE);

    board[inode % BOARD_SIZE].page = getpage(state);

}

void *page_reserve(void)
{

    unsigned int page;

    spinlock_acquire(&spinlock);

    page = freehead;

    if (page)
    {

        freehead = rows[page].next;
        rows[page].next = 0;
        nfree--;

        buffer_clear(getdata(page), PAGE_SIZE);

    }

    spinlock_release(&spinlock);

    return (page) ? getdata(page) : 0;

}

void page_unreserve(void *data)
{

    if (data)
    {

        spinlock_acquire(&spinlock);
        release(getpage(data));
        wakewaiting();
        spinlock_release(&spinlock);

    }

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

    for (page = PAGE_COUNT; page > BOARD_PAGE; page--)
        release(page);

    buffer_clear(getdata(BOARD_PAGE), PAGE_SIZE);

    if (PAGE_TASKLIMIT * (POOL_TASKS - 1) > PAGE_COUNT - BOARD_PAGE)
        debug_fmt(DEBUG_CRITICAL, __FILE__, __LINE__, "The page pool is smaller than every task at its limit");

}

