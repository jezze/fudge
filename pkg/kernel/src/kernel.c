#include <fudge.h>
#include "node.h"
#include "link.h"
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

static void notifyexit(unsigned int inode, unsigned int code)
{

    struct message_taskexit taskexit;

    taskexit.source = inode;
    taskexit.code = code;

    link_notify(&events, MESSAGE_TYPE_TASKEXIT, sizeof (struct message_taskexit), &taskexit);

}

struct mailbox *kernel_openchannel(struct task *task, unsigned int ichannel)
{

    struct mailbox *mailbox = 0;

    if (task && ichannel < MESSAGE_CHANNELS)
    {

        mailbox = pool_getmailbox(task->imailbox[ichannel]);

        if (!mailbox)
        {

            task->imailbox[ichannel] = pool_allocmailbox(ichannel);
            mailbox = pool_getmailbox(task->imailbox[ichannel]);

            if (mailbox)
                mailbox_connect(mailbox, task, ichannel);

        }

    }

    return mailbox;

}

static void closechannel(struct task *task, unsigned int ichannel)
{

    struct mailbox *mailbox = pool_getmailbox(task->imailbox[ichannel]);

    if (mailbox)
    {

        unsigned int inode = mailbox->node.inode;

        unannounce(mailbox);
        mailbox_disconnect(mailbox);
        pool_failmailboxes(inode);
        pool_freemailbox(task->imailbox[ichannel]);

        task->imailbox[ichannel] = 0;

        notifyexit(inode, task->code);

    }

}

static unsigned int loadsegment(struct mmap_entry *entry, unsigned long base, unsigned int id)
{

    unsigned int head = entry->vaddress % MEMSRV_PAGESIZE;
    unsigned int span = (head + entry->size + MEMSRV_PAGESIZE - 1) & ~(MEMSRV_PAGESIZE - 1);

    entry->type = MMAP_TYPE_MEM;
    entry->paddress = memsrv_create(span, 0);
    entry->vaddress -= head;
    entry->size = span;

    if (entry->paddress)
    {

        unsigned int count = (id) ? memsrv_copy(entry->paddress, id, entry->fsize, head, entry->foffset) : memsrv_write(entry->paddress, (void *)(base + entry->foffset), entry->fsize, head);

        return count == entry->fsize;

    }

    return 0;

}

static unsigned int loadsegments(struct mmap_header *header, unsigned long base, unsigned int id)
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

static unsigned int loadmemory(struct mmap_header *header, struct binary_format *format, unsigned long base, unsigned int id)
{

    mmap_initheader(header);
    mmap_alloc(header, MMAP_TYPE_NORMAL, page_getbase(), PAGE_VBASE, PAGE_COUNT * PAGE_SIZE, MMAP_FLAG_WRITEABLE | MMAP_FLAG_USERMODE);

    return loadstack(header) && format->map(base, MEMSRV_PAGESIZE, header) && loadsegments(header, base, id);

}

static void unloadtask(struct task *task)
{

    unsigned int i;

    for (i = 0; i < MESSAGE_CHANNELS; i++)
        closechannel(task, i);

    memsrv_untask((struct mmap_header *)task->mmap);
    page_untask(task);
    task_load(task, 0, 0, 0);

}

unsigned int kernel_loadtask(struct task *task, unsigned long base, unsigned int id, unsigned long mmap)
{

    struct binary_format *format = binary_findformat(base);
    unsigned long ip = (format) ? format->findentry(base) : 0;

    if (ip)
    {

        task_reset(task);
        task_load(task, mmap, ip, KERNEL_VSTACK);

        if (loadmemory((struct mmap_header *)mmap, format, base, id))
        {

            struct mailbox *mailbox = kernel_openchannel(task, 0);

            if (mailbox)
                task->source = mailbox->node.inode;

        }

        if (!task->source)
            unloadtask(task);

        return task->source;

    }

    return 0;

}

void kernel_starttask(struct task *task, struct task *parent)
{

    struct mailbox *mailbox = kernel_openchannel(parent, 0);

    task->parent = (mailbox) ? mailbox->node.inode : 0;

    task_signal(task, TASK_SIGNAL_UNBLOCK);
    task_transition(task, TASK_STATE_DEAD, TASK_STATE_BLOCKED);

}

static unsigned int reportexit(struct task *task)
{

    struct message_status message;

    message.code = task->code;

    return !task->parent || node_place(task->source, task->parent, MESSAGE_TYPE_STATUS, sizeof (struct message_status), &message) != MESSAGE_RETRY;

}

void kernel_freetask(struct task *task)
{

    if (reportexit(task))
        pool_freetask(task->id);
    else
        task_transition(task, TASK_STATE_DEAD, TASK_STATE_ZOMBIE);

}

void kernel_destroytask(struct task *task, unsigned int from)
{

    if (task_transition(task, from, TASK_STATE_DEAD))
    {

        unloadtask(task);
        kernel_freetask(task);

    }

}

void kernel_despawn(struct task *task, unsigned int code)
{

    task->code = code;

    task_signal(task, TASK_SIGNAL_KILL);

}

void kernel_setup(void)
{

    node_init(&events, NODE_SERVER, 0, link_place);
    service_init(&eventservice, "kernel");
    service_register(&eventservice, node_attach(&events));

}

