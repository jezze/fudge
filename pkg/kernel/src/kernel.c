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

struct core *kernel_getcore(void)
{

    return getcorecallback();

}

unsigned int kernel_getinodetask(unsigned int inode)
{

    struct mailbox *mailbox = pool_getnodemailbox(inode);

    return (mailbox) ? mailbox->itask : 0;

}

void kernel_announce(struct mailbox *mailbox, char *name)
{

    service_unregister(&mailbox->service);
    service_init(&mailbox->service, name);
    service_register(&mailbox->service, mailbox->node.inode);
    namesrv_notify();

}

static void unannounce(struct mailbox *mailbox)
{

    if (mailbox->service.inode)
    {

        service_unregister(&mailbox->service);
        namesrv_notify();

    }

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

            task->imailbox[ichannel] = pool_allocmailbox(ichannel);
            mailbox = pool_getmailbox(task->imailbox[ichannel]);

            if (mailbox)
                mailbox_connect(mailbox, itask, ichannel);

        }

    }

    return mailbox;

}

static unsigned int closechannel(unsigned int itask, unsigned int ichannel)
{

    struct task *task = pool_gettask(itask);
    struct mailbox *mailbox = pool_getmailbox(task->imailbox[ichannel]);
    unsigned int inode = 0;

    if (mailbox)
    {

        inode = mailbox->node.inode;

        unannounce(mailbox);
        mailbox_disconnect(mailbox);
        pool_freemailbox(task->imailbox[ichannel]);

        task->imailbox[ichannel] = 0;

    }

    return inode;

}

static unsigned int loadsegment(struct mmap_entry *entry, unsigned long base, unsigned int id)
{

    unsigned int head = entry->vaddress % MEMSRV_PAGESIZE;
    unsigned int span = (head + entry->size + MEMSRV_PAGESIZE - 1) & ~(MEMSRV_PAGESIZE - 1);
    unsigned int count = 0;

    entry->type = MMAP_TYPE_MEM;
    entry->paddress = memsrv_create(span, 0);
    entry->vaddress -= head;
    entry->size = span;

    if (entry->paddress && id)
        count = memsrv_copy(entry->paddress, id, entry->fsize, head, entry->foffset);
    else if (entry->paddress)
        count = memsrv_write(entry->paddress, (void *)(base + entry->foffset), entry->fsize, head);

    return entry->paddress && count == entry->fsize;

}

static unsigned int loadbinary(struct mmap_header *header, unsigned long base, unsigned int id)
{

    unsigned int i;

    for (i = 0; i < header->nentries; i++)
    {

        struct mmap_entry *entry = &header->entries[i];

        if (entry->type == MMAP_TYPE_BINARY && !loadsegment(entry, base, id))
            return 0;

    }

    return 1;

}

static unsigned int loadstack(struct mmap_header *header)
{

    struct mmap_entry *entry = mmap_alloc(header, MMAP_TYPE_MEM, 0, KERNEL_VSTACK - MEMSRV_FILESIZE, MEMSRV_FILESIZE, MMAP_FLAG_WRITEABLE | MMAP_FLAG_USERMODE);

    if (entry)
        entry->paddress = memsrv_create(MEMSRV_PAGESIZE, 1);

    return entry && entry->paddress;

}

static void notifyexit(unsigned int inode, unsigned int code)
{

    struct message_taskexit taskexit;

    taskexit.source = inode;
    taskexit.code = code;

    if (events.inode)
        node_notify(&events, MESSAGE_TYPE_TASKEXIT, sizeof (struct message_taskexit), &taskexit);

}

static void unloadtask(unsigned int itask)
{

    struct task *task = pool_gettask(itask);
    unsigned int inodes[MESSAGE_CHANNELS];
    unsigned int i;

    for (i = 0; i < MESSAGE_CHANNELS; i++)
        inodes[i] = closechannel(itask, i);

    memsrv_untask((struct mmap_header *)task->mmap);
    page_untask(itask);
    task_load(task, 0, 0, 0);

    for (i = 0; i < MESSAGE_CHANNELS; i++)
    {

        if (inodes[i])
            notifyexit(inodes[i], task->code);

    }

}

unsigned int kernel_loadtask(unsigned int itask, unsigned long base, unsigned int id, unsigned long mmap)
{

    struct task *task = pool_gettask(itask);
    struct binary_format *format = binary_findformat(base);

    if (task && format)
    {

        struct mmap_header *header = (struct mmap_header *)mmap;

        task_reset(task);
        task_load(task, mmap, format->findentry(base), KERNEL_VSTACK);
        mmap_initheader(header);
        mmap_alloc(header, MMAP_TYPE_NORMAL, page_getbase(), PAGE_VBASE, PAGE_COUNT * PAGE_SIZE, MMAP_FLAG_WRITEABLE | MMAP_FLAG_USERMODE);

        if (task->thread.ip && loadstack(header) && format->map(base, MEMSRV_PAGESIZE, header) && loadbinary(header, base, id))
        {

            struct mailbox *mailbox = kernel_openchannel(itask, 0);

            if (mailbox)
                task->source = mailbox->node.inode;

        }

        if (!task->source)
            unloadtask(itask);

        return task->source;

    }

    return 0;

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

static unsigned int stoptask(unsigned int itask, unsigned int from)
{

    return transition(itask, from, TASK_STATE_DEAD);

}

static unsigned int reportexit(unsigned int itask)
{

    struct task *task = pool_gettask(itask);
    struct message_status message;

    message.code = task->code;

    return !task->parent || node_place(task->source, task->parent, MESSAGE_TYPE_STATUS, sizeof (struct message_status), &message) != MESSAGE_RETRY;

}

static void freetask(unsigned int itask)
{

    if (reportexit(itask))
        pool_freetask(itask);
    else
        transition(itask, TASK_STATE_DEAD, TASK_STATE_ZOMBIE);

}

static void destroytask(unsigned int itask, unsigned int from)
{

    if (stoptask(itask, from))
    {

        unloadtask(itask);
        freetask(itask);

    }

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
                destroytask(itask, TASK_STATE_BLOCKED);
            else if (task->signals.unblock && transition(itask, TASK_STATE_BLOCKED, TASK_STATE_ASSIGNED))
                assigncorecallback(itask);

            break;

        case TASK_STATE_ZOMBIE:
            if (transition(itask, TASK_STATE_ZOMBIE, TASK_STATE_DEAD))
                freetask(itask);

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
        destroytask(core->itask, TASK_STATE_RUNNING);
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

        destroytask(core->itask, TASK_STATE_RUNNING);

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
    unsigned int status;

    if (mailbox)
    {

        status = page_send(itask, page, mailbox, event, count, source);

        if (status != MESSAGE_OK)
            page_free(itask, page);

    }

    else
    {

        void *borrowed = page_borrow(source, page);

        status = (borrowed) ? node_place(source, target, event, count, borrowed) : MESSAGE_FAILED;

        if (status != MESSAGE_RETRY)
            page_free(itask, page);

    }

    return status;

}

static unsigned int placedata(unsigned int itask, unsigned int source, unsigned int target, unsigned int event, unsigned int count, void *data)
{

    unsigned int page = page_alloc(itask);

    if (page)
    {

        buffer_copy(page_borrow(source, page), data, count);

        return placepage(itask, source, target, event, count, page);

    }

    return MESSAGE_RETRY | MESSAGE_KERNEL;

}

unsigned int kernel_placetask(unsigned int itask, unsigned int source, unsigned int target, unsigned int event, unsigned int count, void *data, unsigned int page)
{

    if (page)
        return placepage(itask, source, target, event, count, page);

    if (message_isdata(event) && count > PAGE_SIZE)
        return MESSAGE_FAILED;

    if (message_isdata(event) && pool_getnodemailbox(target))
        return placedata(itask, source, target, event, count, data);

    return node_place(source, target, event, count, data);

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

