#include <fudge.h>
#include "node.h"
#include "service.h"
#include "unit.h"
#include "mailbox.h"
#include "page.h"
#include "namesrv.h"

#define LISTRECORDS                     8
#define TEXTSIZE                        32

static struct node server;
static struct service service;

static struct unit *getunit(unsigned int id)
{

    struct node *node = node_get(id);

    return (node && node->type == NODE_UNIT) ? node->data : 0;

}

static unsigned int walkchild(unsigned int id, char *name, unsigned int length)
{

    struct unit *unit;

    if (id == MESSAGE_ROOT)
    {

        unsigned int inode = service_find(name, length);

        unit = (inode) ? 0 : unit_find(name, length);

        return (unit) ? node_attach(&unit->node) : inode;

    }

    unit = getunit(id);

    if (unit)
    {

        char current[TEXTSIZE];
        unsigned int index = cstring_read_value(name, length, 10);
        struct node *device = (cstring_write_value(current, TEXTSIZE, index, 10, 0, 0) == length && buffer_match(current, name, length)) ? unit_findinterface(unit, index) : 0;

        return (device) ? node_attach(device) : 0;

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

static unsigned int initrootrecord(struct record *record, unsigned int index, unsigned int offset)
{

    struct service *service = service_get(index);
    struct unit *unit = (service) ? 0 : unit_get(index - service_count());

    if (service)
        record_init(record, service->inode, RECORD_TYPE_DIRECTORY, 0, offset, cstring_length(service->name), service->name);
    else if (unit)
        record_init(record, node_attach(&unit->node), RECORD_TYPE_DIRECTORY, 0, offset, cstring_length(unit->name), unit->name);

    return service || unit;

}

static void initdevicerecord(struct record *record, struct node *device, unsigned int index, unsigned int offset)
{

    char name[TEXTSIZE];

    record_init(record, node_attach(device), RECORD_TYPE_NORMAL, 0, offset, cstring_write_value(name, TEXTSIZE, index, 10, 0, 0), name);

}

static unsigned int onreadrequest(struct message *message)
{

    struct message_readrequest *request = message_validate(message);

    if (request)
    {

        void *borrowed = page_borrow(message->source, request->page);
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

            struct node *node;

            if (i < 2)
                record_init(&records[c++], request->id, RECORD_TYPE_DIRECTORY, 0, i + 1, i + 1, "..");
            else if (root && initrootrecord(&records[c], i - 2, i + 1))
                c++;
            else if (unit && (node = unit_findinterface(unit, i - 2)))
                initdevicerecord(&records[c++], node, i - 2, i + 1);
            else
                break;

        }

        return page_answer(message->source, request->page, MESSAGE_TYPE_DATA, c * sizeof (struct record), MESSAGE_ROOT);

    }

    return MESSAGE_FAILED;

}

static unsigned int onstatrequest(struct message *message)
{

    struct message_statrequest *request = message_validate(message);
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

        return node_place(MESSAGE_ROOT, message->source, MESSAGE_TYPE_STATRESPONSE, sizeof (struct message_statresponse) + response->count, buffer);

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

static unsigned int operands_place(unsigned int target, struct message *message)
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

    return node_placelink(target, message);

}

void namesrv_notify(void)
{

    node_notify(&server, MESSAGE_TYPE_CHANGE, 0, 0);

}

void namesrv_setup(void)
{

    node_init(&server, NODE_SERVER, 0, operands_place);
    service_init(&service, "namesrv");
    service_register(&service, MESSAGE_ROOT);
    node_setroot(&server);

}

