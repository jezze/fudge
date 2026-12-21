#include <fudge.h>
#include "resource.h"
#include "pool.h"
#include "service.h"
#include "unit.h"
#include "mailbox.h"
#include "kernel.h"
#include "page.h"
#include "namesrv.h"

#define LISTRECORDS                     8
#define TEXTSIZE                        32

static struct resource server;
static struct service service;

static unsigned int findservice(char *name, unsigned int length)
{

    struct resource *resource = 0;
    unsigned int inode = 0;

    resource_lock();

    while ((resource = resource_foreachtype_unsafe(resource, RESOURCE_SERVICE)))
    {

        struct service *current = resource->data;

        if (length < SERVICE_NAMESIZE && !current->name[length] && buffer_match(current->name, name, length))
        {

            inode = current->inode;

            break;

        }

    }

    resource_unlock();

    return inode;

}

static struct resource *findunit(char *name, unsigned int length)
{

    struct resource *resource = 0;

    resource_lock();

    while ((resource = resource_foreachtype_unsafe(resource, RESOURCE_UNIT)))
    {

        struct unit *current = resource->data;

        if (length < UNIT_NAMESIZE && !current->name[length] && buffer_match(current->name, name, length))
            break;

    }

    resource_unlock();

    return resource;

}

static struct unit *getunit(unsigned int id)
{

    struct resource *resource = pool_getnoderesource(id);

    return (resource && resource->type == RESOURCE_UNIT) ? resource->data : 0;

}

static struct resource *getdevice(struct unit *unit, unsigned int index)
{

    struct resource *resource = 0;
    unsigned int i = 0;

    resource_lock();

    while ((resource = resource_foreachtype_unsafe(resource, unit->type)) && i++ < index);

    resource_unlock();

    return resource;

}

static struct resource *getrootentry(unsigned int index)
{

    struct resource *resource = 0;
    unsigned int i = 0;

    resource_lock();

    while ((resource = resource_foreachtype_unsafe(resource, RESOURCE_SERVICE)) && i++ < index);

    if (!resource)
        while ((resource = resource_foreachtype_unsafe(resource, RESOURCE_UNIT)) && i++ < index);

    resource_unlock();

    return resource;

}

static unsigned int walkchild(unsigned int id, char *name, unsigned int length)
{

    struct unit *unit;

    if (id == MESSAGE_ROOT)
    {

        unsigned int inode = findservice(name, length);
        struct resource *resource = (inode) ? 0 : findunit(name, length);

        return (resource) ? pool_attachnode(resource) : inode;

    }

    unit = getunit(id);

    if (unit)
    {

        char current[TEXTSIZE];
        unsigned int index = cstring_read_value(name, length, 10);
        struct resource *device = (cstring_write_value(current, TEXTSIZE, index, 10, 0, 0) == length && buffer_match(current, name, length)) ? getdevice(unit, index) : 0;

        return (device) ? pool_attachnode(device) : 0;

    }

    return 0;

}

static unsigned int walk(unsigned int parent, unsigned int length, char *path)
{

    unsigned int id = (parent) ? parent : MESSAGE_ROOT;
    unsigned int offset = 0;

    while (offset < length)
    {

        char *cp = path + offset;
        unsigned int cl = buffer_findbyte(cp, length - offset, '/');

        if (cl == 2 && buffer_match(cp, "..", 2))
            id = MESSAGE_ROOT;
        else if (cl && (cl != 1 || !buffer_match(cp, ".", 1)))
            id = walkchild(id, cp, cl);

        if (!id)
            return 0;

        offset += cl + 1;

    }

    return id;

}

static void initrootrecord(struct record *record, struct resource *resource, unsigned int offset)
{

    if (resource->type == RESOURCE_SERVICE)
    {

        struct service *current = resource->data;

        record_init(record, current->inode, RECORD_TYPE_DIRECTORY, 0, offset, cstring_length(current->name), current->name);

    }

    else
    {

        struct unit *current = resource->data;

        record_init(record, pool_attachnode(resource), RECORD_TYPE_DIRECTORY, 0, offset, cstring_length(current->name), current->name);

    }

}

static void initdevicerecord(struct record *record, struct resource *device, unsigned int index, unsigned int offset)
{

    char name[TEXTSIZE];

    record_init(record, pool_attachnode(device), RECORD_TYPE_NORMAL, 0, offset, cstring_write_value(name, TEXTSIZE, index, 10, 0, 0), name);

}

static unsigned int onreadrequest(unsigned int source, unsigned int count, void *data)
{

    struct message_readrequest *request = message_validate(MESSAGE_TYPE_READREQUEST, data, count);

    if (request)
    {

        void *borrowed = page_borrow(source, request->page);
        unsigned int length = (request->count < PAGE_SIZE) ? request->count : PAGE_SIZE;
        unsigned int root = request->id == MESSAGE_ROOT;
        struct unit *unit = getunit(request->id);
        struct record *records = borrowed;
        unsigned int c = 0;
        unsigned int i;

        if (!borrowed)
            return MESSAGE_FAILED;

        for (i = request->offset; (root || unit) && c < LISTRECORDS && (c + 1) * sizeof (struct record) <= length; i++)
        {

            struct resource *resource;

            if (i < 2)
                record_init(&records[c++], request->id, RECORD_TYPE_DIRECTORY, 0, i + 1, i + 1, "..");
            else if (root && (resource = getrootentry(i - 2)))
                initrootrecord(&records[c++], resource, i + 1);
            else if (unit && (resource = getdevice(unit, i - 2)))
                initdevicerecord(&records[c++], resource, i - 2, i + 1);
            else
                break;

        }

        return page_answer(source, request->page, MESSAGE_TYPE_DATA, c * sizeof (struct record), MESSAGE_ROOT);

    }

    return MESSAGE_FAILED;

}

static unsigned int onstatrequest(unsigned int source, unsigned int count, void *data)
{

    struct message_statrequest *request = message_validate(MESSAGE_TYPE_STATREQUEST, data, count);
    unsigned char buffer[sizeof (struct message_statresponse) + sizeof (struct record)];
    struct message_statresponse *response = (struct message_statresponse *)buffer;
    struct record *record = (struct record *)(response + 1);

    if (request)
    {

        struct unit *unit = getunit(request->id);

        response->count = sizeof (struct record);

        if (request->id == MESSAGE_ROOT)
            record_init(record, MESSAGE_ROOT, RECORD_TYPE_DIRECTORY, 0, 1, 1, ".");
        else if (unit)
            record_init(record, request->id, RECORD_TYPE_DIRECTORY, 0, 0, cstring_length(unit->name), unit->name);
        else
            response->count = 0;

        return kernel_place(MESSAGE_ROOT, source, MESSAGE_TYPE_STATRESPONSE, sizeof (struct message_statresponse) + response->count, buffer);

    }

    return MESSAGE_FAILED;

}

static unsigned int onwalkrequest(unsigned int source, unsigned int count, void *data)
{

    struct message_walkrequest *request = message_validate(MESSAGE_TYPE_WALKREQUEST, data, count);
    struct message_walkresponse response;

    if (request)
    {

        response.id = walk(request->parent, request->length, (char *)(request + 1));

        return kernel_place(MESSAGE_ROOT, source, MESSAGE_TYPE_WALKRESPONSE, sizeof (struct message_walkresponse), &response);

    }

    return MESSAGE_FAILED;

}

static unsigned int operands_place(unsigned int target, struct message *message)
{

    switch (message->type)
    {

    case MESSAGE_TYPE_READREQUEST:
        return onreadrequest(message->source, message->length, message->data);

    case MESSAGE_TYPE_STATREQUEST:
        return onstatrequest(message->source, message->length, message->data);

    case MESSAGE_TYPE_WALKREQUEST:
        return onwalkrequest(message->source, message->length, message->data);

    case MESSAGE_TYPE_LINK:
        return kernel_linknode(&server, message->source);

    case MESSAGE_TYPE_UNLINK:
        return kernel_unlinknode(&server, message->source);

    }

    return MESSAGE_FAILED;

}

void namesrv_notify(void)
{

    kernel_notify(&server, MESSAGE_TYPE_CHANGE, 0, 0);

}

void namesrv_setup(void)
{

    resource_init(&server, 0, 0, operands_place);
    service_init(&service, "namesrv");
    service_register(&service, MESSAGE_ROOT);
    pool_setroot(&server);

}

