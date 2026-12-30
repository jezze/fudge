#include <fudge.h>
#include "node.h"
#include "mmap.h"
#include "binary.h"
#include "service.h"
#include "mailbox.h"
#include "task.h"
#include "memsrv.h"
#include "page.h"
#include "pool.h"
#include "kernel.h"
#include "namesrv.h"

static struct node events;
static struct service eventservice;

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

void kernel_starttask(unsigned int itask, unsigned int iparent)
{

    struct task *task = pool_gettask(itask);
    struct mailbox *parent = kernel_openchannel(iparent, 0);

    task->parent = (parent) ? parent->node.inode : 0;

    kernel_signal(itask, TASK_SIGNAL_UNBLOCK);
    task_transition(task, TASK_STATE_DEAD, TASK_STATE_BLOCKED);

}

static unsigned int stoptask(unsigned int itask, unsigned int from)
{

    return task_transition(pool_gettask(itask), from, TASK_STATE_DEAD);

}

static unsigned int reportexit(unsigned int itask)
{

    struct task *task = pool_gettask(itask);
    struct message_status message;

    message.code = task->code;

    return !task->parent || node_place(task->source, task->parent, MESSAGE_TYPE_STATUS, sizeof (struct message_status), &message) != MESSAGE_RETRY;

}

void kernel_freetask(unsigned int itask)
{

    if (reportexit(itask))
        pool_freetask(itask);
    else
        task_transition(pool_gettask(itask), TASK_STATE_DEAD, TASK_STATE_ZOMBIE);

}

void kernel_destroytask(unsigned int itask, unsigned int from)
{

    if (stoptask(itask, from))
    {

        unloadtask(itask);
        kernel_freetask(itask);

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

void kernel_setupevents(void)
{

    node_init(&events, NODE_SERVER, 0, node_placelink);
    service_init(&eventservice, "kernel");
    service_register(&eventservice, node_attach(&events));

}

