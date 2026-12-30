#include <fudge.h>
#include "node.h"
#include "link.h"
#include "board.h"
#include "service.h"
#include "unit.h"
#include "mailbox.h"
#include "task.h"
#include "core.h"
#include "pool.h"
#include "page.h"
#include "namesrv.h"

#define TEXTSIZE                        32

static struct node server;
static struct service service;

static struct unit *getunit(unsigned int id)
{

    struct node *node = node_get(id);

    return (node && node->type == NODE_UNIT) ? node->data : 0;

}

static struct node *finddevice(struct unit *unit, char *name, unsigned int length)
{

    char current[TEXTSIZE];
    unsigned int index = cstring_read_value(name, length, 10);

    return (cstring_write_value(current, TEXTSIZE, index, 10, 0, 0) == length && buffer_match(current, name, length)) ? unit_findinterface(unit, index) : 0;

}

static unsigned int walkchild(unsigned int id, char *name, unsigned int length)
{

    struct unit *unit = getunit(id);
    struct node *device = (unit) ? finddevice(unit, name, length) : 0;

    if (id == MESSAGE_ROOT)
        return service_find(name, length);

    return (device) ? device->inode : 0;

}

static unsigned int walk(unsigned int parent, unsigned int length, char *path)
{

    unsigned int id = (parent) ? parent : MESSAGE_ROOT;
    unsigned int offset = 0;

    while (id && offset < length)
    {

        char *cp = path + offset;
        unsigned int cl = buffer_findbyte(cp, length - offset, '/');

        if (cl == 2 && buffer_match(cp, "..", 2))
            id = MESSAGE_ROOT;
        else if (cl && (cl != 1 || !buffer_match(cp, ".", 1)))
            id = walkchild(id, cp, cl);

        offset += cl + 1;

    }

    return id;

}

static unsigned int stat(unsigned int id, struct record *record)
{

    struct unit *unit = getunit(id);

    if (id == MESSAGE_ROOT)
        record_init(record, id, RECORD_TYPE_DIRECTORY, 0, 0, 1, ".");
    else if (unit)
        record_init(record, id, RECORD_TYPE_DIRECTORY, 0, 0, cstring_length(unit->service.name), unit->service.name);

    return (id == MESSAGE_ROOT || unit) ? sizeof (struct record) : 0;

}

static void initservicerecord(struct record *record, struct service *service)
{

    record_init(record, service->inode, RECORD_TYPE_DIRECTORY, 0, 0, cstring_length(service->name), service->name);

}

static void initinterfacerecord(struct record *record, struct node *interface, unsigned int index)
{

    char name[TEXTSIZE];

    record_init(record, interface->inode, RECORD_TYPE_NORMAL, 0, 0, cstring_write_value(name, TEXTSIZE, index, 10, 0, 0), name);

}

static unsigned int fillrecord(struct record *record, unsigned int id, unsigned int index)
{

    struct unit *unit = getunit(id);
    struct service *service;
    struct node *interface;

    if (index == 0)
        record_init(record, id, RECORD_TYPE_DIRECTORY, 0, 0, 1, ".");
    else if (index == 1)
        record_init(record, MESSAGE_ROOT, RECORD_TYPE_DIRECTORY, 0, 0, 2, "..");
    else if (id == MESSAGE_ROOT && (service = service_get(index - 2)))
        initservicerecord(record, service);
    else if (unit && (interface = unit_findinterface(unit, index - 2)))
        initinterfacerecord(record, interface, index - 2);
    else
        return 0;

    return 1;

}

static unsigned int readrecords(unsigned int id, struct record *records, unsigned int count, unsigned int offset)
{

    unsigned int max = count / sizeof (struct record);
    unsigned int n;

    for (n = 0; n < max && fillrecord(&records[n], id, offset + n); n++)
        records[n].offset = offset + n + 1;

    return n * sizeof (struct record);

}

static unsigned int onreadrequest(struct message *message)
{

    struct message_readrequest *request = message_validate(message);

    if (request)
    {

        unsigned int length = (request->count < PAGE_SIZE) ? request->count : PAGE_SIZE;
        void *borrowed = page_borrow(pool_getnodetask(message->source), request->page);

        if (borrowed)
        {

            unsigned int total = (request->id == MESSAGE_ROOT || getunit(request->id)) ? readrecords(request->id, borrowed, length, request->offset) : 0;

            return mailbox_answer(pool_getnodemailbox(message->source), request->page, MESSAGE_TYPE_DATA, total, MESSAGE_ROOT);

        }

    }

    return MESSAGE_FAILED;

}

static unsigned int onstatrequest(struct message *message)
{

    struct message_statrequest *request = message_validate(message);
    struct {struct message_statresponse header; struct record record;} response;

    if (request)
    {

        response.header.count = stat(request->id, &response.record);

        return node_place(MESSAGE_ROOT, message->source, MESSAGE_TYPE_STATRESPONSE, sizeof (struct message_statresponse) + response.header.count, &response);

    }

    return MESSAGE_FAILED;

}

static unsigned int onwalkrequest(struct message *message)
{

    struct message_walkrequest *request = message_validate(message);
    struct message_walkresponse response;

    if (request)
    {

        response.id = walk(request->parent, request->length, (char *)(request + 1));

        return node_place(MESSAGE_ROOT, message->source, MESSAGE_TYPE_WALKRESPONSE, sizeof (struct message_walkresponse), &response);

    }

    return MESSAGE_FAILED;

}

static unsigned int place(unsigned int target, struct message *message)
{

    switch (message->type)
    {

    case MESSAGE_TYPE_READREQUEST:
        return onreadrequest(message);

    case MESSAGE_TYPE_STATREQUEST:
        return onstatrequest(message);

    case MESSAGE_TYPE_WALKREQUEST:
        return onwalkrequest(message);

    }

    return link_place(target, message);

}

void namesrv_notify(void)
{

    board_raise(&server);

}

void namesrv_setup(void)
{

    node_init(&server, NODE_SERVER, 0, place);
    service_init(&service, "namesrv");
    service_register(&service, MESSAGE_ROOT);
    node_setroot(&server);

}

