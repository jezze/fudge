#include <fudge.h>
#include "node.h"
#include "service.h"
#include "mailbox.h"
#include "core.h"
#include "task.h"
#include "mmap.h"
#include "pool.h"

static struct corerow {struct list_item item; struct core core;} corerows[POOL_CORES];
static struct taskrow {struct list_item item; struct task task;} taskrows[POOL_TASKS];
static struct mailboxrow {struct list_item item; struct mailbox mailbox;} mailboxrows[POOL_MAILBOXES];
static struct message_box mailboxboxes[POOL_MAILSLOTS];
static struct list_item mailboxitems[POOL_MAILSLOTS];
static struct list freetasks;
static struct list freemailboxes;
static struct list freereplyboxes;

static struct corerow *getcorerow(unsigned int icore)
{

    return (icore < POOL_CORES) ? &corerows[icore] : 0;

}

static struct mailboxrow *getmailboxrow(unsigned int imailbox)
{

    return (imailbox && imailbox < POOL_MAILBOXES) ? &mailboxrows[imailbox] : 0;

}

static struct taskrow *gettaskrow(unsigned int itask)
{

    return (itask && itask < POOL_TASKS) ? &taskrows[itask] : 0;

}

static unsigned int encodecorerow(struct corerow *corerow)
{

    return corerow - corerows;

}

static unsigned int encodemailboxrow(struct mailboxrow *mailboxrow)
{

    return mailboxrow - mailboxrows;

}

static unsigned int encodetaskrow(struct taskrow *taskrow)
{

    return taskrow - taskrows;

}

static struct list *getfreemailboxes(unsigned int imailbox)
{

    return (imailbox < POOL_TASKS) ? &freemailboxes : &freereplyboxes;

}

struct core *pool_getcore(unsigned int icore)
{

    struct corerow *corerow = getcorerow(icore);

    return corerow ? &corerow->core : 0;

}

struct mailbox *pool_getmailbox(unsigned int imailbox)
{

    struct mailboxrow *mailboxrow = getmailboxrow(imailbox);

    return mailboxrow ? &mailboxrow->mailbox : 0;

}

struct mailbox *pool_getnodemailbox(unsigned int inode)
{

    struct node *node = node_get(inode);

    return (node && node->type == NODE_MAILBOX) ? node->data : 0;

}

struct task *pool_gettask(unsigned int itask)
{

    struct taskrow *taskrow = gettaskrow(itask);

    return taskrow ? &taskrow->task : 0;

}

struct task *pool_getnodetask(unsigned int inode)
{

    struct mailbox *mailbox = pool_getnodemailbox(inode);

    return (mailbox) ? mailbox->task : 0;

}

unsigned int pool_pickcorefrom(struct list *list)
{

    struct list_item *item = list_pickhead(list);

    return (item) ? encodecorerow(item->data) : POOL_CORES;

}

unsigned int pool_allocmailbox(unsigned int ichannel)
{

    struct list_item *item = list_pickhead((ichannel) ? &freereplyboxes : &freemailboxes);

    return (item) ? encodemailboxrow(item->data) : 0;

}

unsigned int pool_alloctask(void)
{

    return pool_picktaskfrom(&freetasks);

}

unsigned int pool_picktaskfrom(struct list *list)
{

    struct list_item *item = list_pickhead(list);

    return (item) ? encodetaskrow(item->data) : 0;

}

void pool_freemailbox(unsigned int imailbox)
{

    struct mailboxrow *mailboxrow = getmailboxrow(imailbox);

    if (mailboxrow)
        list_add(getfreemailboxes(imailbox), &mailboxrow->item);

}

void pool_freetask(unsigned int itask)
{

    pool_placetask(itask, &freetasks);

}

void pool_failmailboxes(unsigned int inode)
{

    unsigned int i;

    for (i = POOL_TASKS; i < POOL_MAILBOXES; i++)
        mailbox_fail(&mailboxrows[i].mailbox, inode);

}

void pool_placecore(unsigned int icore, struct list *list)
{

    struct corerow *corerow = getcorerow(icore);

    if (corerow)
        list_add(list, &corerow->item);

}

void pool_placetask(unsigned int itask, struct list *list)
{

    struct taskrow *taskrow = gettaskrow(itask);

    if (taskrow)
        list_add(list, &taskrow->item);

}

void pool_placetaskfirst(unsigned int itask, struct list *list)
{

    struct taskrow *taskrow = gettaskrow(itask);

    if (taskrow)
    {

        spinlock_acquire(&list->spinlock);
        list_insert_unsafe(list, &taskrow->item, list->head);
        spinlock_release(&list->spinlock);

    }

}

void pool_setup(void)
{

    unsigned int slot;
    unsigned int i;

    list_init(&freetasks);
    list_init(&freemailboxes);
    list_init(&freereplyboxes);

    for (i = 0; i < POOL_CORES; i++)
    {

        struct corerow *corerow = &corerows[i];

        core_init(&corerow->core);
        list_inititem(&corerow->item, corerow);

    }

    slot = 0;

    for (i = 1; i < POOL_MAILBOXES; i++)
    {

        struct mailboxrow *mailboxrow = &mailboxrows[i];
        unsigned int slots = (i < POOL_TASKS) ? MESSAGE_SLOTS : MAILBOX_REPLYSLOTS;

        mailbox_init(&mailboxrow->mailbox, &mailboxboxes[slot], &mailboxitems[slot], slots);
        list_inititem(&mailboxrow->item, mailboxrow);
        list_add(getfreemailboxes(i), &mailboxrow->item);

        slot += slots;

    }

    for (i = 1; i < POOL_TASKS; i++)
    {

        struct taskrow *taskrow = &taskrows[i];

        task_init(&taskrow->task, i);
        list_inititem(&taskrow->item, taskrow);
        list_add(&freetasks, &taskrow->item);

    }

}

