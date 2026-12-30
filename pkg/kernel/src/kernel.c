#include <fudge.h>
#include "node.h"
#include "mmap.h"
#include "binary.h"
#include "service.h"
#include "mailbox.h"
#include "task.h"
#include "memsrv.h"
#include "page.h"
#include "core.h"
#include "pool.h"
#include "kernel.h"
#include "namesrv.h"

static struct core *(*getcorecallback)(void);
static void (*assigncorecallback)(unsigned int itask);
static struct node events;
static struct service eventservice;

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

static void reap(unsigned int itask)
{

    struct task *task = pool_gettask(itask);
    struct message_status message;

    message.code = task->code;

    if (task->parent && node_place(task->source, task->parent, MESSAGE_TYPE_STATUS, sizeof (struct message_status), &message) == MESSAGE_RETRY)
    {

        spinlock_acquire(&task->spinlock);

        task->state = TASK_STATE_ZOMBIE;

        spinlock_release(&task->spinlock);

    }

    else
    {

        task_reset(task);
        pool_unpicktask(itask);

    }

}

static void notifyexit(struct message_taskexit *taskexit)
{

    if (events.inode)
        node_notify(&events, MESSAGE_TYPE_TASKEXIT, sizeof (struct message_taskexit), taskexit);

}

static void retiretask(unsigned int itask)
{

    struct task *task = pool_gettask(itask);
    struct message_taskexit taskexit[MESSAGE_CHANNELS];
    unsigned int code = task->code;
    unsigned int nexits = 0;
    unsigned int named = 0;
    unsigned int i;

    for (i = 0; i < MESSAGE_CHANNELS; i++)
    {

        struct mailbox *mailbox = pool_getmailbox(task->imailbox[i]);

        if (mailbox)
        {

            unsigned int inode = mailbox->node.inode;

            if (mailbox->service.inode)
                named = 1;

            mailbox_reset(mailbox);
            service_unregister(&mailbox->service);

            mailbox->node.inode = node_renew(inode);

            pool_unpickmailbox(task->imailbox[i]);

            if (!i)
                task->source = inode;

            taskexit[nexits].source = inode;
            taskexit[nexits].code = code;
            nexits++;

        }

    }

    memsrv_untask((struct mmap_header *)task->mmap);
    page_untask(itask);

    for (i = 0; i < nexits; i++)
        notifyexit(&taskexit[i]);

    if (named)
        namesrv_notify();

    reap(itask);

}

static unsigned int transition(unsigned int itask, unsigned int from, unsigned int to)
{

    struct task *task = pool_gettask(itask);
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

static void killtask(unsigned int itask, unsigned int from)
{

    if (transition(itask, from, TASK_STATE_DEAD))
        retiretask(itask);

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
                killtask(itask, TASK_STATE_BLOCKED);
            else if (task->signals.unblock && transition(itask, TASK_STATE_BLOCKED, TASK_STATE_ASSIGNED))
                assigncorecallback(itask);

            break;

        case TASK_STATE_ZOMBIE:
            if (transition(itask, TASK_STATE_ZOMBIE, TASK_STATE_DEAD))
                reap(itask);

            break;

        }

    }

}

struct core *kernel_getcore(void)
{

    return getcorecallback();

}

struct mailbox *kernel_openchannel(unsigned int itask, unsigned int ichannel)
{

    struct task *task = pool_gettask(itask);
    struct mailbox *mailbox = 0;

    if (task && ichannel < MESSAGE_CHANNELS)
    {

        mailbox = pool_getmailbox(task->imailbox[ichannel]);

        if (!mailbox)
        {

            task->imailbox[ichannel] = pool_pickmailbox(ichannel);
            mailbox = pool_getmailbox(task->imailbox[ichannel]);

            if (mailbox)
                mailbox_register(mailbox, itask, ichannel);

        }

    }

    return mailbox;

}

unsigned int kernel_getinodetask(unsigned int inode)
{

    struct mailbox *mailbox = pool_getnodemailbox(inode);

    return (mailbox) ? mailbox->itask : 0;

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
        killtask(core->itask, TASK_STATE_RUNNING);
    else if (task->signals.block)
        transition(core->itask, TASK_STATE_RUNNING, TASK_STATE_BLOCKED);
    else if (transition(core->itask, TASK_STATE_RUNNING, TASK_STATE_ASSIGNED))
        pool_placetask(core->itask, &core->tasks);

    core->itask = 0;

}

static void entertask(struct core *core)
{

    while ((core->itask = nexttask(core)))
    {

        struct task *task = pool_gettask(core->itask);

        transition(core->itask, TASK_STATE_ASSIGNED, TASK_STATE_RUNNING);

        if (!task->signals.kill)
            break;

        killtask(core->itask, TASK_STATE_RUNNING);

    }

}

static void handovertasks(struct core *core)
{

    unsigned int itask;

    while ((itask = pool_picktaskfrom(&core->tasks)))
        assigncorecallback(itask);

}

unsigned int kernel_continue(struct core *core)
{

    struct task *task = pool_gettask(core->itask);

    if (task && core->state == CORE_STATE_ACTIVE && !task->signals.kill && !task->signals.block && !task->signals.yield)
    {

        unblocktasks();

        return 1;

    }

    return 0;

}

void kernel_schedule(struct core *core, unsigned int counter)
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

void kernel_despawn(unsigned int itask, unsigned int code)
{

    struct task *task = pool_gettask(itask);

    if (task)
    {

        spinlock_acquire(&task->spinlock);
        task->code = code;
        task_signal(task, TASK_SIGNAL_KILL);
        spinlock_release(&task->spinlock);

    }

}

void kernel_signal(unsigned int itask, unsigned int signal)
{

    struct task *task = pool_gettask(itask);

    if (task)
    {

        spinlock_acquire(&task->spinlock);
        task_signal(task, signal);
        spinlock_release(&task->spinlock);

    }

}

static unsigned int placepage(unsigned int itask, unsigned int source, unsigned int target, unsigned int event, unsigned int count, unsigned int page)
{

    struct mailbox *mailbox = pool_getnodemailbox(target);
    void *borrowed;
    unsigned int status;

    if (mailbox)
    {

        status = page_send(itask, page, mailbox, event, count, source);

        if (status != MESSAGE_OK)
            page_free(itask, page);

        return status;

    }

    borrowed = page_borrow(source, page);
    status = (borrowed) ? node_place(source, target, event, count, borrowed) : MESSAGE_FAILED;

    if (status != MESSAGE_RETRY)
        page_free(itask, page);

    return status;

}

static unsigned int placedata(unsigned int itask, unsigned int source, unsigned int target, unsigned int event, unsigned int count, void *data)
{

    unsigned int page;

    if (count > PAGE_SIZE)
        return MESSAGE_FAILED;

    if (!pool_getnodemailbox(target))
        return node_place(source, target, event, count, data);

    page = page_alloc(itask);

    if (!page)
        return MESSAGE_RETRY | MESSAGE_KERNEL;

    buffer_copy(page_borrow(source, page), data, count);

    return placepage(itask, source, target, event, count, page);

}

unsigned int kernel_placetask(unsigned int itask, unsigned int source, unsigned int target, unsigned int event, unsigned int count, void *data, unsigned int page)
{

    if (page)
        return placepage(itask, source, target, event, count, page);

    if (message_isdata(event))
        return placedata(itask, source, target, event, count, data);

    return node_place(source, target, event, count, data);

}

void kernel_announce(struct mailbox *mailbox, char *name)
{

    service_unregister(&mailbox->service);
    service_init(&mailbox->service, name);
    service_register(&mailbox->service, mailbox->node.inode);
    namesrv_notify();

}

static unsigned int loadbinary(struct mmap_header *header, unsigned long base, unsigned int id)
{

    unsigned int i;

    for (i = 0; i < header->nentries; i++)
    {

        struct mmap_entry *entry = &header->entries[i];
        unsigned int head;
        unsigned int span;
        unsigned int count;

        if (entry->type == MMAP_TYPE_BINARY)
        {

            head = entry->vaddress % MEMSRV_PAGESIZE;
            span = (head + entry->size + MEMSRV_PAGESIZE - 1) & ~(MEMSRV_PAGESIZE - 1);

            entry->type = MMAP_TYPE_MEM;
            entry->paddress = memsrv_create(span, 0);
            entry->vaddress -= head;
            entry->size = span;

            if (!entry->paddress)
                return 0;

            if (id)
                count = memsrv_copy(entry->paddress, id, entry->fsize, head, entry->foffset);
            else
                count = memsrv_write(entry->paddress, (void *)(base + entry->foffset), entry->fsize, head);

            if (count != entry->fsize)
                return 0;

        }

    }

    return 1;

}

static unsigned int loadstack(struct mmap_header *header)
{

    struct mmap_entry *entry = mmap_allocate(header, MMAP_TYPE_MEM, 0, KERNEL_VSTACK - MEMSRV_FILESIZE, MEMSRV_FILESIZE, MMAP_FLAG_WRITEABLE | MMAP_FLAG_USERMODE);

    if (entry)
        entry->paddress = memsrv_create(MEMSRV_PAGESIZE, 1);

    return entry && entry->paddress;

}

unsigned int kernel_loadtask(unsigned int itask, unsigned long base, unsigned int id, unsigned long mmap)
{

    struct task *task = pool_gettask(itask);
    struct binary_format *format = binary_findformat(base);
    unsigned int inode = 0;

    if (task && format)
    {

        struct mmap_header *header = (struct mmap_header *)mmap;
        struct mailbox *mailbox;

        task_reset(task);
        mmap_initheader(header);
        mmap_allocate(header, MMAP_TYPE_NORMAL, page_getbase(), PAGE_VBASE, PAGE_COUNT * PAGE_SIZE, MMAP_FLAG_WRITEABLE | MMAP_FLAG_USERMODE);

        if (loadstack(header) && format->map(base, MEMSRV_PAGESIZE, header) && loadbinary(header, base, id))
            task_load(task, mmap, format->findentry(base), KERNEL_VSTACK);

        mailbox = (task->thread.ip) ? kernel_openchannel(itask, 0) : 0;

        if (mailbox)
            inode = mailbox->node.inode;
        else
        {

            memsrv_untask(header);
            task_reset(task);

        }

    }

    return inode;

}

void kernel_starttask(unsigned int itask)
{

    struct core *core = kernel_getcore();
    struct task *task = pool_gettask(itask);
    struct mailbox *parent = (core) ? kernel_openchannel(core->itask, 0) : 0;

    task->parent = (parent) ? parent->node.inode : 0;

    if (transition(itask, TASK_STATE_DEAD, TASK_STATE_ASSIGNED))
        assigncorecallback(itask);

}

void kernel_setcallback(struct core *(*getcore)(void), void (*assigncore)(unsigned int itask))
{

    getcorecallback = getcore;
    assigncorecallback = assigncore;

}

void kernel_setupevents(void)
{

    node_init(&events, NODE_SERVER, 0, node_placelink);
    service_init(&eventservice, "kernel");
    service_register(&eventservice, node_attach(&events));

}

void kernel_setup(void)
{

    kernel_setcallback(getcore0, assign0);

}

