#include <fudge.h>
#include <kernel.h>
#include <cpu.h>
#include <arch.h>
#include "block.h"

static struct unit unit;

static unsigned int elapsed(unsigned int now, unsigned int since)
{

    unsigned int value = now - since;

    /* a transfer can end on another core than the one it started on */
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

static unsigned int oninfo(struct block_interface *interface, unsigned int source)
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

        return kernel_place(interface->resource.inode, source, MESSAGE_TYPE_BLOCKINFO, sizeof (struct message_blockinfo), &blockinfo);

    }

    return MESSAGE_FAILED;

}

static unsigned int onblockreadrequest(struct block_interface *interface, unsigned int source, unsigned int count, void *data)
{

    struct message_blockrequest *request = message_validate(MESSAGE_TYPE_BLOCKREADREQUEST, data, count);

    if (interface->startsession && request)
    {

        struct block_session *session = &interface->sessions[0];
        void *borrowed = page_borrow(source, request->page);

        if (!borrowed)
            return MESSAGE_FAILED;

        if (!session->source)
        {

            unsigned int status;

            /* the driver fills the page the requester brought, which stays the requester's */
            session->type = BLOCK_TYPE_READ;
            session->source = source;
            session->buffer = (unsigned long)borrowed;
            session->sector = request->sector;
            session->count = (request->count < PAGE_SIZE) ? request->count : PAGE_SIZE;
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

static unsigned int onblockwriterequest(struct block_interface *interface, unsigned int source, unsigned int count, void *data)
{

    struct message_blockrequest *request = message_validate(MESSAGE_TYPE_BLOCKWRITEREQUEST, data, count);

    if (interface->startsession && request)
    {

        struct block_session *session = &interface->sessions[0];
        void *borrowed = page_borrow(source, request->page);

        if (!borrowed)
            return MESSAGE_FAILED;

        if (!session->source)
        {

            unsigned int status;

            session->type = BLOCK_TYPE_WRITE;
            session->source = source;
            session->buffer = (unsigned long)borrowed;
            session->sector = request->sector;
            session->count = (request->count < PAGE_SIZE) ? request->count : PAGE_SIZE;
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

static unsigned int operands_place(unsigned int target, unsigned int source, unsigned int event, unsigned int count, void *data)
{

    struct resource *resource = pool_getnoderesource(target);

    if (resource)
    {

        struct block_interface *interface = resource->data;

        switch (event)
        {

        case MESSAGE_TYPE_INFO:
            return oninfo(interface, source);

        case MESSAGE_TYPE_BLOCKREADREQUEST:
            return onblockreadrequest(interface, source, count, data);

        case MESSAGE_TYPE_BLOCKWRITEREQUEST:
            return onblockwriterequest(interface, source, count, data);

        }

    }

    return MESSAGE_FAILED;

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

        kernel_place(interface->resource.inode, session->source, MESSAGE_TYPE_BLOCKREADRESPONSE, sizeof (struct message_blockresponse), &response);

        break;

    case BLOCK_TYPE_WRITE:
        interface->writes++;
        interface->writebytes += session->count;

        kernel_place(interface->resource.inode, session->source, MESSAGE_TYPE_BLOCKWRITERESPONSE, sizeof (struct message_blockresponse), &response);

        break;

    }

    session->source = 0;

}

void block_registerinterface(struct block_interface *interface)
{

    resource_register(&interface->resource);

}

void block_unregisterinterface(struct block_interface *interface)
{

    resource_unregister(&interface->resource);

}

void block_initinterface(struct block_interface *interface, unsigned int blocksize, unsigned int (*startsession)(struct block_session *session))
{

    resource_init(&interface->resource, RESOURCE_BLOCKINTERFACE, interface, operands_place);

    interface->blocksize = blocksize;
    interface->blockcount = 0;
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

    unit_init(&unit, RESOURCE_BLOCKINTERFACE, "block");

}

void module_register(void)
{

    unit_register(&unit);

}

void module_unregister(void)
{

    unit_unregister(&unit);

}

