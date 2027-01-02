#include <fudge.h>
#include <kernel.h>
#include <cpu.h>
#include <arch.h>
#include "block.h"

static struct unit unit;

static unsigned int elapsed(unsigned int now, unsigned int since)
{

    unsigned int value = now - since;

    return (value < 0x80000000) ? value : 0;

}

static void account(struct block_interface *interface, unsigned int busy)
{

    unsigned int now = arch_getcounter();

    if (busy)
        interface->busy += elapsed(now, interface->since);
    else
        interface->idle += elapsed(now, interface->since);

    interface->since = now;

}

static unsigned int oninfo(struct block_interface *interface, struct message *message)
{

    if (interface->blocksize)
    {

        struct message_blockinfo blockinfo;
        unsigned int busy = interface->sessions[0].source != 0;
        unsigned int current = elapsed(arch_getcounter(), interface->since);

        blockinfo.blocksize = interface->blocksize;
        blockinfo.blockcount = interface->blockcount;
        blockinfo.busy = interface->busy + ((busy) ? current : 0);
        blockinfo.idle = interface->idle + ((busy) ? 0 : current);
        blockinfo.reads = interface->reads;
        blockinfo.writes = interface->writes;
        blockinfo.readbytes = interface->readbytes;
        blockinfo.writebytes = interface->writebytes;
        blockinfo.limit = interface->limit;

        return node_place(interface->node.inode, message->source, MESSAGE_TYPE_BLOCKINFO, sizeof (struct message_blockinfo), &blockinfo);

    }

    return MESSAGE_FAILED;

}

static unsigned int claimsession(struct block_interface *interface, struct block_session *session, unsigned int source)
{

    unsigned int claimed;

    spinlock_acquire(&interface->spinlock);

    claimed = !session->source;

    if (claimed)
        session->source = source;

    spinlock_release(&interface->spinlock);

    return claimed;

}

static void *borrow(struct task *task, unsigned int page, unsigned int count)
{

    unsigned int offset;

    for (offset = PAGE_SIZE; offset < count; offset += PAGE_SIZE)
    {

        if (!page_borrow(task, page + offset / PAGE_SIZE))
            return 0;

    }

    return page_borrow(task, page);

}

static unsigned int onblockrequest(struct block_interface *interface, struct message *message, unsigned int type)
{

    struct message_blockrequest *request = message_validate(message);

    if (interface->startsession && request)
    {

        struct block_session *session = &interface->sessions[0];
        unsigned int count = (request->count < interface->limit) ? request->count : interface->limit;
        void *borrowed = borrow(pool_getnodetask(message->source), request->page, count);

        if (!borrowed)
            return MESSAGE_FAILED;

        if (claimsession(interface, session, message->source))
        {

            unsigned int status;

            session->type = type;
            session->buffer = (unsigned long)borrowed;
            session->sector = request->sector;
            session->count = count;
            session->offset = 0;

            account(interface, 0);

            status = interface->startsession(session);

            if (status != MESSAGE_OK)
                session->source = 0;

            return status;

        }

        return MESSAGE_RETRY;

    }

    return MESSAGE_FAILED;

}

static unsigned int place(unsigned int target, struct message *message)
{

    struct node *node = node_get(target);

    if (node)
    {

        switch (message->type)
        {

        case MESSAGE_TYPE_INFO:
            return oninfo(node->data, message);

        case MESSAGE_TYPE_BLOCKREADREQUEST:
            return onblockrequest(node->data, message, BLOCK_TYPE_READ);

        case MESSAGE_TYPE_BLOCKWRITEREQUEST:
            return onblockrequest(node->data, message, BLOCK_TYPE_WRITE);

        }

    }

    return link_place(target, message);

}

struct block_session *block_getsession(struct block_interface *interface)
{

    return &interface->sessions[0];

}

void block_session_done(struct block_interface *interface, struct block_session *session)
{

    struct message_blockresponse response;

    response.count = session->count;

    account(interface, 1);

    switch (session->type)
    {

    case BLOCK_TYPE_READ:
        interface->reads++;
        interface->readbytes += session->count;

        node_place(interface->node.inode, session->source, MESSAGE_TYPE_BLOCKREADRESPONSE, sizeof (struct message_blockresponse), &response);

        break;

    case BLOCK_TYPE_WRITE:
        interface->writes++;
        interface->writebytes += session->count;

        node_place(interface->node.inode, session->source, MESSAGE_TYPE_BLOCKWRITERESPONSE, sizeof (struct message_blockresponse), &response);

        break;

    }

    session->source = 0;

}

void block_registerinterface(struct block_interface *interface)
{

    unit_addinterface(&unit, &interface->node);

}

void block_unregisterinterface(struct block_interface *interface)
{

    unit_removeinterface(&unit, &interface->node);

}

void block_initinterface(struct block_interface *interface, unsigned int blocksize, unsigned int (*startsession)(struct block_session *session))
{

    node_init(&interface->node, NODE_INTERFACE, interface, place);
    spinlock_init(&interface->spinlock);

    interface->blocksize = blocksize;
    interface->blockcount = 0;
    interface->limit = PAGE_SIZE;
    interface->busy = 0;
    interface->idle = 0;
    interface->since = arch_getcounter();
    interface->reads = 0;
    interface->writes = 0;
    interface->readbytes = 0;
    interface->writebytes = 0;
    interface->startsession = startsession;

}

void module_init(void)
{

    unit_init(&unit, "block");

}

void module_register(void)
{

    unit_register(&unit);

}

void module_unregister(void)
{

    unit_unregister(&unit);

}

