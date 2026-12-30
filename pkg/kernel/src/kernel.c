#include <fudge.h>
#include "resource.h"
#include "mmap.h"
#include "binary.h"
#include "service.h"
#include "mailbox.h"
#include "task.h"
#include "memsrv.h"
#include "page.h"
#include "board.h"
#include "core.h"
#include "pool.h"
#include "kernel.h"
#include "namesrv.h"
#include <cpu.h>
#include <arch.h>

static struct core *(*getcorecallback)(void);
static void (*assigncorecallback)(unsigned int itask);
static struct resource events;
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

    if (task->parent && kernel_place(task->source, task->parent, MESSAGE_TYPE_STATUS, sizeof (struct message_status), &message) == MESSAGE_RETRY)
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

            unsigned int inode = mailbox->resource.inode;

            if (mailbox->service.inode)
                named = 1;

            mailbox_reset(mailbox);
            service_unregister(&mailbox->service);

            mailbox->resource.inode = pool_renewnode(inode);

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
        kernel_event(MESSAGE_TYPE_TASKEXIT, sizeof (struct message_taskexit), &taskexit[i]);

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

    if (changed && to == TASK_STATE_DEAD && from != TASK_STATE_ZOMBIE)
        retiretask(itask);

    return changed;

}

static void unblocktasks(void)
{

    unsigned int itask;

    for (itask = 1; itask < POOL_TASKS; itask++)
    {

        struct task *task = pool_gettask(itask);

        if (task->state == TASK_STATE_BLOCKED)
        {

            if (task->signals.kill)
                transition(itask, TASK_STATE_BLOCKED, TASK_STATE_DEAD);
            else if (task->signals.unblock && transition(itask, TASK_STATE_BLOCKED, TASK_STATE_ASSIGNED))
                assigncorecallback(itask);

        }

        else if (task->state == TASK_STATE_ZOMBIE && transition(itask, TASK_STATE_ZOMBIE, TASK_STATE_DEAD))
            reap(itask);

    }

}

struct core *kernel_getcore(void)
{

    return getcorecallback();

}

unsigned int kernel_getchannelinode(unsigned int itask, unsigned int ichannel)
{

    struct task *task = pool_gettask(itask);

    if (task && ichannel < MESSAGE_CHANNELS)
    {

        struct mailbox *mailbox = pool_getmailbox(task->imailbox[ichannel]);

        if (!mailbox)
        {

            task->imailbox[ichannel] = pool_pickmailbox(ichannel);

            if (task->imailbox[ichannel])
            {

                mailbox = pool_getmailbox(task->imailbox[ichannel]);

                mailbox_register(mailbox, itask, ichannel);

            }

        }

        return (mailbox) ? mailbox->resource.inode : 0;

    }

    return 0;

}

unsigned int kernel_getinodetask(unsigned int inode)
{

    struct mailbox *mailbox = pool_getnodemailbox(inode);

    return (mailbox) ? mailbox->itask : 0;

}

unsigned int kernel_linknode(struct resource *resource, unsigned int source)
{

    return (pool_getnoderesource(source) && pool_link(&resource->links, source)) ? MESSAGE_OK : MESSAGE_FAILED;

}

unsigned int kernel_unlinknode(struct resource *resource, unsigned int source)
{

    struct list *links = &resource->links;
    struct list_item *current;
    struct list_item *next;

    spinlock_acquire(&links->spinlock);

    for (current = links->head; current; current = next)
    {

        next = current->next;

        if (pool_getlinktarget(current) == source)
        {

            list_remove_unsafe(links, current);
            pool_unlink(current);

        }

    }

    spinlock_release(&links->spinlock);

    return MESSAGE_OK;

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

unsigned int kernel_continue(struct core *core)
{

    if (core->itask)
    {

        struct task *task = pool_gettask(core->itask);

        if (core->state == CORE_STATE_ACTIVE && !task->signals.kill && !task->signals.block && !task->signals.yield)
        {

            unblocktasks();

            return 1;

        }

    }

    return 0;

}

void kernel_schedule(struct core *core, unsigned int counter)
{

    if (core->itask)
        pool_gettask(core->itask)->busy += counter - core->since;

    core_count(core, counter);

    if (core->itask)
    {

        struct task *task = pool_gettask(core->itask);

        if (task->signals.kill)
            transition(core->itask, TASK_STATE_RUNNING, TASK_STATE_DEAD);
        else if (task->signals.block)
            transition(core->itask, TASK_STATE_RUNNING, TASK_STATE_BLOCKED);
        else if (transition(core->itask, TASK_STATE_RUNNING, TASK_STATE_ASSIGNED))
            pool_placetask(core->itask, &core->tasks);

        core->itask = 0;

    }

    unblocktasks();

    if (core->state != CORE_STATE_ACTIVE)
    {

        unsigned int itask;

        while ((itask = pool_picktaskfrom(&core->tasks)))
            assigncorecallback(itask);

        return;

    }

    while ((core->itask = pool_picktaskfrom(&core->tasks)) || (core->itask = steal(core)))
    {

        struct task *task = pool_gettask(core->itask);

        transition(core->itask, TASK_STATE_ASSIGNED, TASK_STATE_RUNNING);

        if (!task->signals.kill)
            break;

        transition(core->itask, TASK_STATE_RUNNING, TASK_STATE_DEAD);

    }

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

unsigned int kernel_place(unsigned int source, unsigned int target, unsigned int event, unsigned int count, void *data)
{

    struct resource *resource = pool_getnoderesource(target);

    if (resource && resource->place)
    {

        struct message message;

        message_init(&message, event, source, count, data);

        return resource->place(target, &message);

    }

    return MESSAGE_FAILED;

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
    status = (borrowed) ? kernel_place(source, target, event, count, borrowed) : MESSAGE_FAILED;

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
        return kernel_place(source, target, event, count, data);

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

    return kernel_place(source, target, event, count, data);

}

unsigned int kernel_announce(unsigned int inode, char *name)
{

    struct mailbox *mailbox = pool_getnodemailbox(inode);

    if (mailbox)
    {

        service_unregister(&mailbox->service);
        service_init(&mailbox->service, name);
        service_register(&mailbox->service, inode);
        namesrv_notify();

        return MESSAGE_OK;

    }

    return MESSAGE_FAILED;

}

unsigned int kernel_placelink(unsigned int target, struct message *message)
{

    struct resource *resource = pool_getnoderesource(target);

    if (resource)
    {

        switch (message->type)
        {

        case MESSAGE_TYPE_LINK:
            return kernel_linknode(resource, message->source);

        case MESSAGE_TYPE_UNLINK:
            return kernel_unlinknode(resource, message->source);

        }

    }

    return MESSAGE_FAILED;

}

void kernel_notify(struct resource *resource, unsigned int event, unsigned int count, void *data)
{

    struct list *links = &resource->links;
    struct list_item *current;
    struct list_item *next;

    spinlock_acquire(&links->spinlock);

    if (event == MESSAGE_TYPE_CHANGE)
        board_raise(resource->inode);

    for (current = links->head; current; current = next)
    {

        unsigned int target = pool_getlinktarget(current);

        next = current->next;

        if (pool_getnoderesource(target))
        {

            struct mailbox *mailbox = pool_getnodemailbox(target);

            if (mailbox && event == MESSAGE_TYPE_CHANGE)
                kernel_signal(mailbox->itask, TASK_SIGNAL_UNBLOCK);
            else if (mailbox)
                mailbox_place(mailbox, MAILBOX_KEEP, resource->inode, event, count, data);
            else
                kernel_place(resource->inode, target, event, count, data);

        }

        else
        {

            list_remove_unsafe(links, current);
            pool_unlink(current);

        }

    }

    spinlock_release(&links->spinlock);

}

void kernel_event(unsigned int event, unsigned int count, void *data)
{

    if (events.inode)
        kernel_notify(&events, event, count, data);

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

        task_reset(task);
        mmap_initheader(header);
        mmap_allocate(header, MMAP_TYPE_NORMAL, page_getbase(), PAGE_VBASE, PAGE_COUNT * PAGE_SIZE, MMAP_FLAG_WRITEABLE | MMAP_FLAG_USERMODE);

        if (loadstack(header) && format->map(base, MEMSRV_PAGESIZE, header) && loadbinary(header, base, id))
            task_load(task, mmap, format->findentry(base), KERNEL_VSTACK);

        inode = (task->thread.ip) ? kernel_getchannelinode(itask, 0) : 0;

        if (!inode)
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

    task->parent = (core && core->itask) ? kernel_getchannelinode(core->itask, 0) : 0;

    if (transition(itask, TASK_STATE_DEAD, TASK_STATE_ASSIGNED))
        assigncorecallback(itask);

}

unsigned long kernel_map(unsigned long paddress, unsigned int size, unsigned int flags)
{

    struct mmap_header *header = (struct mmap_header *)ARCH_MMAP_BASE;
    unsigned long vaddress;
    unsigned int i;

    for (i = 0; i < header->nentries; i++)
    {

        struct mmap_entry *entry = &header->entries[i];

        if (entry->vaddress >= KERNEL_VWINDOW && entry->vaddress < KERNEL_VWINDOWEND && entry->paddress == paddress && entry->size >= size && entry->flags == flags)
            return entry->vaddress;

    }

    vaddress = mmap_findgap(header, KERNEL_VWINDOW, KERNEL_VWINDOWEND, size);

    if (vaddress)
        arch_kmap(paddress, vaddress, size, flags);

    return vaddress;

}

void kernel_setcallback(struct core *(*getcore)(void), void (*assigncore)(unsigned int itask))
{

    getcorecallback = getcore;
    assigncorecallback = assigncore;

}

void kernel_setupevents(void)
{

    resource_init(&events, RESOURCE_SERVER, 0, kernel_placelink);
    service_init(&eventservice, "kernel");
    service_register(&eventservice, pool_attachnode(&events));

}

void kernel_setup(void)
{

    kernel_setcallback(getcore0, assign0);

}

