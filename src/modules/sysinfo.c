#include <fudge.h>
#include <kernel.h>
#include <cpu.h>
#include <arch.h>
#include <modules/bus.h>
#include <modules/driver.h>

#define ROOT                            0x0001
#define ROOTRECORDS                     10
#define OUTPUTSIZE                      0x4000

static struct resource server;
static struct service service;
static struct record rootrecords[ROOTRECORDS];
static struct spinlock spinlock;
static char output[OUTPUTSIZE];
static unsigned char response[MESSAGE_SIZE];
/* the page a reader brought to carry the answer counts as free: the answer describes the pool without it */
static unsigned int asking;
static unsigned int outputcount;
static unsigned int outputid;
static unsigned int outputsource;

static unsigned int elapsed(unsigned int now, unsigned int since)
{

    unsigned int value = now - since;

    /* the counter read here can lag the one another core stored */
    return (value < 0x80000000) ? value : 0;

}

static unsigned int writecores(void)
{

    unsigned int now = arch_getcounter();
    unsigned int c = 0;
    unsigned int i;
    char *states[4] = {
        "UNKNOWN",
        "DEAD",
        "ACTIVE",
        "ISOLATED"
    };

    c += cstring_write_fmt(output, OUTPUTSIZE, c, "{\n");
    c += cstring_write_fmt(output, OUTPUTSIZE, c, "  cores: [\n");

    for (i = 0; i < POOL_CORES; i++)
    {

        struct core *core = pool_getcore(i);
        unsigned int itask = core->itask;
        unsigned int current = elapsed(now, core->since);
        unsigned int busy = core->busy + ((itask) ? current : 0);
        unsigned int idle = core->idle + ((itask) ? 0 : current);

        if (core->state == CORE_STATE_DEAD)
            continue;

        c += cstring_write_fmt(output, OUTPUTSIZE, c, "    {\n");
        c += cstring_write_fmt(output, OUTPUTSIZE, c, "      id: \"%u\"\n", &i);
        c += cstring_write_fmt(output, OUTPUTSIZE, c, "      state: \"%s\"\n", states[core->state]);
        c += cstring_write_fmt(output, OUTPUTSIZE, c, "      tasks: \"%u\"\n", &core->tasks.count);
        c += cstring_write_fmt(output, OUTPUTSIZE, c, "      running: \"%u\"\n", &itask);
        c += cstring_write_fmt(output, OUTPUTSIZE, c, "      busy: \"%u\"\n", &busy);
        c += cstring_write_fmt(output, OUTPUTSIZE, c, "      idle: \"%u\"\n", &idle);
        c += cstring_write_fmt(output, OUTPUTSIZE, c, "    }\n");

    }

    c += cstring_write_fmt(output, OUTPUTSIZE, c, "  ]\n");
    c += cstring_write_fmt(output, OUTPUTSIZE, c, "}\n");

    return c;

}

struct taskmemory
{

    unsigned int own;
    unsigned int mapped;

};

static unsigned int getrunning(unsigned int itask, unsigned int now)
{

    unsigned int i;

    for (i = 0; i < POOL_CORES; i++)
    {

        struct core *core = pool_getcore(i);

        if (core->state != CORE_STATE_DEAD && core->itask == itask)
            return elapsed(now, core->since);

    }

    return 0;

}

static struct taskmemory getmemory(struct task *task)
{

    struct mmap_header *header = (struct mmap_header *)task->mmap;
    struct taskmemory memory;
    unsigned int i;

    memory.own = 0;
    memory.mapped = 0;

    for (i = 0; header && i < header->nentries && i < MMAP_SLOTS; i++)
    {

        struct mmap_entry *entry = &header->entries[i];

        /* the message pages are mapped into every task and the header only for the kernel, so neither is counted */
        if (entry->type == MMAP_TYPE_MEM)
            memory.mapped += entry->size / 1024;
        else if ((entry->flags & MMAP_FLAG_USERMODE) && entry->vaddress != PAGE_VBASE)
            memory.own += entry->size / 1024;

    }

    return memory;

}

static unsigned int writetasks(void)
{

    unsigned int now = arch_getcounter();
    unsigned int c = 0;
    unsigned int i;
    char *states[5] = {
        "UNKNOWN",
        "DEAD",
        "BLOCKED",
        "ASSIGNED",
        "RUNNING"
    };

    c += cstring_write_fmt(output, OUTPUTSIZE, c, "{\n");
    c += cstring_write_fmt(output, OUTPUTSIZE, c, "  counter: \"%u\"\n", &now);
    c += cstring_write_fmt(output, OUTPUTSIZE, c, "  tasks: [\n");

    for (i = 1; i < POOL_TASKS; i++)
    {

        struct task *task = pool_gettask(i);
        struct taskmemory memory;
        unsigned int busy;

        if (task->state == TASK_STATE_DEAD)
            continue;

        memory = getmemory(task);
        busy = task->busy + getrunning(i, now);

        c += cstring_write_fmt(output, OUTPUTSIZE, c, "    {\n");
        c += cstring_write_fmt(output, OUTPUTSIZE, c, "      id: \"%u\"\n", &i);
        c += cstring_write_fmt(output, OUTPUTSIZE, c, "      state: \"%s\"\n", states[task->state]);
        c += cstring_write_fmt(output, OUTPUTSIZE, c, "      busy: \"%u\"\n", &busy);
        c += cstring_write_fmt(output, OUTPUTSIZE, c, "      memory: \"%u\"\n", &memory.own);
        c += cstring_write_fmt(output, OUTPUTSIZE, c, "      mapped: \"%u\"\n", &memory.mapped);
        c += cstring_write_fmt(output, OUTPUTSIZE, c, "      signals:\n");
        c += cstring_write_fmt(output, OUTPUTSIZE, c, "        {\n");
        c += cstring_write_fmt(output, OUTPUTSIZE, c, "          kill: \"%u\"\n", &task->signals.kill);
        c += cstring_write_fmt(output, OUTPUTSIZE, c, "          block: \"%u\"\n", &task->signals.block);
        c += cstring_write_fmt(output, OUTPUTSIZE, c, "          unblock: \"%u\"\n", &task->signals.unblock);
        c += cstring_write_fmt(output, OUTPUTSIZE, c, "        }\n");
        c += cstring_write_fmt(output, OUTPUTSIZE, c, "    }\n");

    }

    c += cstring_write_fmt(output, OUTPUTSIZE, c, "  ]\n");
    c += cstring_write_fmt(output, OUTPUTSIZE, c, "}\n");

    return c;

}

static unsigned int writemailboxes(void)
{

    unsigned int c = 0;
    unsigned int i;

    c += cstring_write_fmt(output, OUTPUTSIZE, c, "{\n");
    c += cstring_write_fmt(output, OUTPUTSIZE, c, "  mailboxes: [\n");

    for (i = 1; i < POOL_MAILBOXES; i++)
    {

        struct mailbox *mailbox = pool_getmailbox(i);
        unsigned int nmessages = mailbox->slots - mailbox->free.count;

        if (!mailbox->itask)
            continue;

        c += cstring_write_fmt(output, OUTPUTSIZE, c, "    {\n");
        c += cstring_write_fmt(output, OUTPUTSIZE, c, "      itask: \"%u\"\n", &mailbox->itask);
        c += cstring_write_fmt(output, OUTPUTSIZE, c, "      ichannel: \"%u\"\n", &mailbox->ichannel);
        c += cstring_write_fmt(output, OUTPUTSIZE, c, "      inode: \"%u\"\n", &mailbox->resource.inode);
        c += cstring_write_fmt(output, OUTPUTSIZE, c, "      nmessages: \"%u\"\n", &nmessages);
        c += cstring_write_fmt(output, OUTPUTSIZE, c, "    }\n");

    }

    c += cstring_write_fmt(output, OUTPUTSIZE, c, "  ]\n");
    c += cstring_write_fmt(output, OUTPUTSIZE, c, "}\n");

    return c;

}

static unsigned int writebuses(void)
{

    struct resource *resource = 0;
    unsigned int c = 0;

    c += cstring_write_fmt(output, OUTPUTSIZE, c, "{\n");
    c += cstring_write_fmt(output, OUTPUTSIZE, c, "  buses: [\n");

    resource_lock();

    while ((resource = resource_foreachtype_unsafe(resource, RESOURCE_BUS)))
    {

        struct base_bus *bus = resource->data;

        c += cstring_write_fmt(output, OUTPUTSIZE, c, "    {\n");
        c += cstring_write_fmt(output, OUTPUTSIZE, c, "      name: \"%s\"\n", bus->name);
        c += cstring_write_fmt(output, OUTPUTSIZE, c, "    }\n");

    }

    resource_unlock();

    c += cstring_write_fmt(output, OUTPUTSIZE, c, "  ]\n");
    c += cstring_write_fmt(output, OUTPUTSIZE, c, "}\n");

    return c;

}

static unsigned int writedrivers(void)
{

    struct resource *resource = 0;
    unsigned int c = 0;

    c += cstring_write_fmt(output, OUTPUTSIZE, c, "{\n");
    c += cstring_write_fmt(output, OUTPUTSIZE, c, "  drivers: [\n");

    resource_lock();

    while ((resource = resource_foreachtype_unsafe(resource, RESOURCE_DRIVER)))
    {

        struct base_driver *driver = resource->data;

        c += cstring_write_fmt(output, OUTPUTSIZE, c, "    {\n");
        c += cstring_write_fmt(output, OUTPUTSIZE, c, "      name: \"%s\"\n", driver->name);
        c += cstring_write_fmt(output, OUTPUTSIZE, c, "    }\n");

    }

    resource_unlock();

    c += cstring_write_fmt(output, OUTPUTSIZE, c, "  ]\n");
    c += cstring_write_fmt(output, OUTPUTSIZE, c, "}\n");

    return c;

}

static unsigned int writeservices(void)
{

    struct resource *resource = 0;
    unsigned int c = 0;

    c += cstring_write_fmt(output, OUTPUTSIZE, c, "{\n");
    c += cstring_write_fmt(output, OUTPUTSIZE, c, "  services: [\n");

    resource_lock();

    while ((resource = resource_foreachtype_unsafe(resource, RESOURCE_SERVICE)))
    {

        struct service *service = resource->data;

        c += cstring_write_fmt(output, OUTPUTSIZE, c, "    {\n");
        c += cstring_write_fmt(output, OUTPUTSIZE, c, "      name: \"%s\"\n", service->name);
        c += cstring_write_fmt(output, OUTPUTSIZE, c, "      inode: \"%u\"\n", &service->inode);
        c += cstring_write_fmt(output, OUTPUTSIZE, c, "    }\n");

    }

    resource_unlock();

    c += cstring_write_fmt(output, OUTPUTSIZE, c, "  ]\n");
    c += cstring_write_fmt(output, OUTPUTSIZE, c, "}\n");

    return c;

}

static unsigned int writepages(void)
{

    unsigned int c = 0;
    unsigned int free = page_getfree() + ((asking) ? 1 : 0);
    unsigned int count = PAGE_COUNT;
    unsigned int limit = PAGE_TASKLIMIT;
    unsigned int page;

    c += cstring_write_fmt(output, OUTPUTSIZE, c, "{\n");
    c += cstring_write_fmt(output, OUTPUTSIZE, c, "  free: \"%u\"\n", &free);
    c += cstring_write_fmt(output, OUTPUTSIZE, c, "  count: \"%u\"\n", &count);
    c += cstring_write_fmt(output, OUTPUTSIZE, c, "  limit: \"%u\"\n", &limit);
    c += cstring_write_fmt(output, OUTPUTSIZE, c, "  held: [\n");

    for (page = 1; page <= PAGE_COUNT; page++)
    {

        struct page_info *info = page_getinfo(page);

        if (info->owner && page != asking)
            c += cstring_write_fmt(output, OUTPUTSIZE, c, "    { page: \"%u\" owner: \"%u\" origin: \"%u\" queued: \"%u\" count: \"%u\" source: \"%u\" }\n", &page, &info->owner, &info->origin, &info->queued, &info->count, &info->source);

    }

    c += cstring_write_fmt(output, OUTPUTSIZE, c, "  ]\n");
    c += cstring_write_fmt(output, OUTPUTSIZE, c, "}\n");

    return c;

}

static unsigned int writememory(void)
{

    struct memsrv_usage usage = memsrv_getusage();
    unsigned int pagesize = MEMSRV_PAGESIZE;
    unsigned int c = 0;

    c += cstring_write_fmt(output, OUTPUTSIZE, c, "{\n");
    c += cstring_write_fmt(output, OUTPUTSIZE, c, "  pagesize: \"%u\"\n", &pagesize);
    c += cstring_write_fmt(output, OUTPUTSIZE, c, "  total: \"%u\"\n", &usage.total);
    c += cstring_write_fmt(output, OUTPUTSIZE, c, "  free: \"%u\"\n", &usage.free);
    c += cstring_write_fmt(output, OUTPUTSIZE, c, "}\n");

    return c;

}

static unsigned int readroot(unsigned int id, unsigned int offset, unsigned int count, void *data)
{

    struct record *records = data;
    unsigned int nrecords = count / sizeof (struct record);
    unsigned int c = 0;
    unsigned int i;

    for (i = offset; i < ROOTRECORDS && c < nrecords; i++)
    {

        buffer_copy(&records[c], &rootrecords[i], sizeof (struct record));

        c++;

    }

    return c * sizeof (struct record);

}

static unsigned int write(unsigned int id)
{

    switch (id)
    {

    case 0x1001:
        return writecores();

    case 0x1002:
        return writetasks();

    case 0x1003:
        return writemailboxes();

    case 0x1004:
        return writeservices();

    case 0x1005:
        return writebuses();

    case 0x1006:
        return writedrivers();

    case 0x1007:
        return writepages();

    case 0x1008:
        return writememory();

    }

    return 0;

}

static unsigned int read(unsigned int source, unsigned int id, unsigned int offset, unsigned int count, void *data)
{

    if (id == ROOT)
        return readroot(id, offset, count, data);

    if (!offset || id != outputid || source != outputsource)
    {

        outputcount = write(id);
        outputid = id;
        outputsource = source;

    }

    return buffer_read(data, count, output, outputcount, offset);

}

static unsigned int stat(unsigned int id, void *data)
{

    unsigned int group = id >> 12;
    unsigned int i;

    switch (group)
    {

    case 0:
        if (id == ROOT)
        {

            buffer_copy(data, &rootrecords[0], sizeof (struct record));

            return sizeof (struct record);

        }

        break;

    case 1:
        for (i = 0; i < ROOTRECORDS; i++)
        {

            struct record *current = &rootrecords[i];

            if (current->id == id)
            {

                buffer_copy(data, current, sizeof (struct record));

                return sizeof (struct record);

            }

        }

        break;

    }

    return 0;

}

static unsigned int walkroot(char *name, unsigned int length)
{

    unsigned int i;

    for (i = 2; i < ROOTRECORDS; i++)
    {

        struct record *record = &rootrecords[i];

        if (record->length == length && buffer_match(record->name, name, length))
            return record->id;

    }

    return 0;

}

static unsigned int walk(unsigned int id, unsigned int length, char *path)
{

    unsigned int offset = 0;

    while (offset < length)
    {

        char *cp = path + offset;
        unsigned int cl = buffer_findbyte(cp, length - offset, '/');

        if (cl == 2 && cp[0] == '.' && cp[1] == '.')
            id = ROOT;
        else if (cl && (cl != 1 || cp[0] != '.'))
            id = (id == ROOT) ? walkroot(cp, cl) : 0;

        if (!id)
            return 0;

        offset += cl + 1;

    }

    return id;

}

static unsigned int onreadrequest(unsigned int source, unsigned int count, void *data)
{

    struct message_readrequest *request = message_validate(MESSAGE_TYPE_READREQUEST, data, count);

    if (request)
    {

        void *borrowed;
        unsigned int total;

        /* what is read describes the system before the page for the answer is taken from the pool */
        spinlock_acquire(&spinlock);

        asking = request->page;
        total = read(source, request->id, request->offset, (request->count < MESSAGE_SIZE) ? request->count : MESSAGE_SIZE, response);
        asking = 0;
        borrowed = page_borrow(source, request->page);

        if (borrowed)
            buffer_copy(borrowed, response, total);

        spinlock_release(&spinlock);

        return (borrowed) ? page_answer(source, request->page, total, server.inode) : MESSAGE_FAILED;

    }

    return MESSAGE_FAILED;

}

static unsigned int onstatrequest(unsigned int source, unsigned int count, void *data)
{

    struct message_statrequest *request = message_validate(MESSAGE_TYPE_STATREQUEST, data, count);
    struct message_statresponse *statresponse = (struct message_statresponse *)response;

    if (request)
    {

        unsigned int status;

        spinlock_acquire(&spinlock);

        statresponse->count = stat(request->id, statresponse + 1);
        status = kernel_place(server.inode, source, MESSAGE_TYPE_STATRESPONSE, sizeof (struct message_statresponse) + statresponse->count, response);

        spinlock_release(&spinlock);

        return status;

    }

    return MESSAGE_FAILED;

}

static unsigned int onwalkrequest(unsigned int source, unsigned int count, void *data)
{

    struct message_walkrequest *request = message_validate(MESSAGE_TYPE_WALKREQUEST, data, count);
    struct message_walkresponse response;

    if (request)
    {

        response.id = walk(request->parent ? request->parent : ROOT, request->length, (char *)(request + 1));

        return kernel_place(server.inode, source, MESSAGE_TYPE_WALKRESPONSE, sizeof (struct message_walkresponse), &response);

    }

    return MESSAGE_FAILED;

}

static unsigned int operands_place(unsigned int target, unsigned int source, unsigned int event, unsigned int count, void *data)
{

    switch (event)
    {

    case MESSAGE_TYPE_READREQUEST:
        return onreadrequest(source, count, data);

    case MESSAGE_TYPE_STATREQUEST:
        return onstatrequest(source, count, data);

    case MESSAGE_TYPE_WALKREQUEST:
        return onwalkrequest(source, count, data);

    }

    return MESSAGE_FAILED;

}

void module_init(void)
{

    record_init(&rootrecords[0], ROOT, RECORD_TYPE_DIRECTORY, 0, 1, 1, ".");
    record_init(&rootrecords[1], ROOT, RECORD_TYPE_DIRECTORY, 0, 2, 2, "..");
    record_init(&rootrecords[2], 0x1001, RECORD_TYPE_NORMAL, 0, 3, 8, "cores.mq");
    record_init(&rootrecords[3], 0x1002, RECORD_TYPE_NORMAL, 0, 4, 8, "tasks.mq");
    record_init(&rootrecords[4], 0x1003, RECORD_TYPE_NORMAL, 0, 5, 12, "mailboxes.mq");
    record_init(&rootrecords[5], 0x1004, RECORD_TYPE_NORMAL, 0, 6, 11, "services.mq");
    record_init(&rootrecords[6], 0x1005, RECORD_TYPE_NORMAL, 0, 7, 8, "buses.mq");
    record_init(&rootrecords[7], 0x1006, RECORD_TYPE_NORMAL, 0, 8, 10, "drivers.mq");
    record_init(&rootrecords[8], 0x1007, RECORD_TYPE_NORMAL, 0, 9, 8, "pages.mq");
    record_init(&rootrecords[9], 0x1008, RECORD_TYPE_NORMAL, 0, 10, 9, "memory.mq");
    spinlock_init(&spinlock);
    resource_init(&server, 0, 0, operands_place);
    service_init(&service, "sysinfo");

}

void module_register(void)
{

    service_register(&service, pool_attachnode(&server));

}

void module_unregister(void)
{

    service_unregister(&service);
    pool_detachnode(&server);

}

