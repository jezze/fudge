#include <fudge.h>
#include "node.h"
#include "mmap.h"
#include "service.h"
#include "mailbox.h"
#include "task.h"
#include "pool.h"
#include "kernel.h"
#include "frame.h"
#include "memsrv.h"
#include "page.h"

#define ROOT                            1

#if MEMSRV_PAGESIZE != FRAME_SIZE
#error "A page of a file is one frame"
#endif

struct file
{

    unsigned int used;
    unsigned int linked;
    unsigned int pinned;
    unsigned int growsdown;
    unsigned int ntasks;
    unsigned int size;
    unsigned int first;
    unsigned int last;
    unsigned int cachen;
    unsigned int cacheframe;
    unsigned int parent;
    unsigned int type;
    unsigned int length;
    char name[MEMSRV_NAMESIZE];

};

static struct spinlock spinlock;
static struct node server;
static struct service service;
static struct file files[MEMSRV_FILES];
static void (*unmapcallback)(unsigned long vaddress, unsigned int size);

static struct file *getused(unsigned int id)
{

    return (id && id <= MEMSRV_FILES && files[id - 1].used) ? &files[id - 1] : 0;

}

static struct file *getlinked(unsigned int id)
{

    struct file *file = getused(id);

    return (file && file->linked) ? file : 0;

}

static struct file *getnormal(unsigned int id)
{

    struct file *file = getlinked(id);

    return (file && file->type == RECORD_TYPE_NORMAL) ? file : 0;

}

static unsigned int isdirectory(unsigned int id)
{

    struct file *file = getlinked(id);

    return file && file->type == RECORD_TYPE_DIRECTORY;

}

static unsigned int getparent(unsigned int id)
{

    struct file *file = getlinked(id);

    return (file && file->parent) ? file->parent : ROOT;

}

static unsigned int getid(struct file *file)
{

    return file - files + 1;

}

static unsigned int countpages(unsigned int size)
{

    return (size + MEMSRV_PAGESIZE - 1) / MEMSRV_PAGESIZE;

}

static unsigned int getchunk(unsigned int offset, unsigned int count)
{

    unsigned int left = MEMSRV_PAGESIZE - offset % MEMSRV_PAGESIZE;

    return (count < left) ? count : left;

}

static unsigned char *locate(struct file *file, unsigned int offset)
{

    unsigned int n = offset / MEMSRV_PAGESIZE;

    if (file->cacheframe == FRAME_NONE || file->cachen > n)
    {

        file->cachen = 0;
        file->cacheframe = file->first;

    }

    file->cacheframe = frame_walk(file->cacheframe, n - file->cachen);
    file->cachen = n;

    return (unsigned char *)frame_getaddress(file->cacheframe) + offset % MEMSRV_PAGESIZE;

}

static unsigned long findpage(struct file *file, unsigned int offset)
{

    return (file && offset < countpages(file->size) * MEMSRV_PAGESIZE) ? (unsigned long)locate(file, offset - offset % MEMSRV_PAGESIZE) : 0;

}

static unsigned int grow(struct file *file, unsigned int size)
{

    unsigned int have = countpages(file->size);
    unsigned int need = countpages(size);

    if (size <= MEMSRV_FILESIZE && need - have <= frame_getfree() && (need == have || !file->pinned))
    {

        for (; have < need; have++)
        {

            file->last = frame_alloc((have) ? file->last : FRAME_NONE);

            if (!have)
                file->first = file->last;

        }

        file->size = size;

        return 1;

    }

    return 0;

}

static unsigned int copydata(struct file *target, struct file *source, unsigned int count, unsigned int toffset, unsigned int soffset)
{

    if (soffset <= source->size && count <= source->size - soffset && toffset <= target->size && count <= target->size - toffset)
    {

        unsigned int done;
        unsigned int chunk;

        for (done = 0; done < count; done += chunk)
        {

            chunk = getchunk(toffset + done, getchunk(soffset + done, count - done));

            buffer_copy(locate(target, toffset + done), locate(source, soffset + done), chunk);

        }

        return count;

    }

    return 0;

}

static unsigned int readdata(struct file *file, unsigned char *buffer, unsigned int count, unsigned int offset)
{

    unsigned int left = (offset < file->size) ? file->size - offset : 0;
    unsigned int total = (count < left) ? count : left;
    unsigned int done;
    unsigned int chunk;

    for (done = 0; done < total; done += chunk)
    {

        chunk = getchunk(offset + done, total - done);

        buffer_copy(buffer + done, locate(file, offset + done), chunk);

    }

    return total;

}

static unsigned int writedata(struct file *file, unsigned char *buffer, unsigned int count, unsigned int offset)
{

    unsigned int end = offset + count;

    if (end > offset && (end <= file->size || grow(file, end)))
    {

        unsigned int done;
        unsigned int chunk;

        for (done = 0; done < count; done += chunk)
        {

            chunk = getchunk(offset + done, count - done);

            buffer_copy(locate(file, offset + done), buffer + done, chunk);

        }

        return count;

    }

    return 0;

}

static struct file *allocfile(unsigned int growsdown)
{

    unsigned int i;

    for (i = 0; i < MEMSRV_FILES; i++)
    {

        struct file *file = &files[i];

        if (!file->used)
        {

            file->used = 1;
            file->linked = 0;
            file->pinned = 0;
            file->growsdown = growsdown;
            file->ntasks = 0;
            file->size = 0;
            file->cacheframe = FRAME_NONE;
            file->parent = 0;
            file->type = RECORD_TYPE_NORMAL;
            file->length = 0;

            return file;

        }

    }

    return 0;

}

static void freeunused(struct file *file)
{

    if (file->used && !file->linked && !file->ntasks && !file->pinned)
    {

        if (file->size)
            frame_free(file->first, file->last, countpages(file->size));

        file->size = 0;
        file->cacheframe = FRAME_NONE;
        file->used = 0;

    }

}

static void leavefile(struct file *file)
{

    file->ntasks--;

    freeunused(file);

}

static unsigned int isentry(struct file *file, unsigned int parent)
{

    return file->linked && file->parent == parent;

}

static unsigned int haschildren(unsigned int id)
{

    unsigned int i;

    for (i = 0; i < MEMSRV_FILES; i++)
    {

        if (isentry(&files[i], id))
            return 1;

    }

    return 0;

}

static unsigned int findfile(unsigned int parent, char *name, unsigned int length)
{

    unsigned int i;

    for (i = 0; i < MEMSRV_FILES; i++)
    {

        if (isentry(&files[i], parent) && files[i].length == length && buffer_match(files[i].name, name, length))
            return getid(&files[i]);

    }

    return 0;

}

static unsigned int walk(unsigned int id, char *path, unsigned int length)
{

    unsigned int offset = 0;

    while (id && offset < length)
    {

        char *cp = path + offset;
        unsigned int cl = buffer_findbyte(cp, length - offset, '/');

        if (cl == 0)
            id = ROOT;
        else if (cl == 2 && cp[0] == '.' && cp[1] == '.')
            id = getparent(id);
        else if (cl != 1 || cp[0] != '.')
            id = (isdirectory(id)) ? findfile(id, cp, cl) : 0;

        offset += cl + 1;

    }

    return id;

}

static unsigned int stat(unsigned int id, struct record *record)
{

    struct file *file = getlinked(id);

    if (file)
        record_init(record, id, file->type, file->size, 0, file->length, file->name);

    return (file) ? sizeof (struct record) : 0;

}

static unsigned int fillrecord(struct record *record, unsigned int id, unsigned int index)
{

    if (index == 0)
        record_init(record, id, RECORD_TYPE_DIRECTORY, 0, 0, 1, ".");
    else if (index == 1)
        record_init(record, getparent(id), RECORD_TYPE_DIRECTORY, 0, 0, 2, "..");
    else
        return isentry(&files[index - 2], id) && stat(getid(&files[index - 2]), record);

    return 1;

}

static unsigned int readrecords(unsigned int id, struct record *records, unsigned int count, unsigned int offset)
{

    unsigned int max = count / sizeof (struct record);
    unsigned int found = 0;
    unsigned int n = 0;
    unsigned int i;

    for (i = 0; i < MEMSRV_FILES + 2 && n < max; i++)
    {

        if (fillrecord(&records[n], id, i))
        {

            found++;

            if (found > offset)
            {

                records[n].offset = found;
                n++;

            }

        }

    }

    return n * sizeof (struct record);

}

static unsigned int read(unsigned int id, void *buffer, unsigned int count, unsigned int offset)
{

    struct file *file = getlinked(id);

    if (isdirectory(id))
        return readrecords(id, buffer, count, offset);

    return (file) ? readdata(file, buffer, count, offset) : 0;

}

static unsigned int write(unsigned int id, void *buffer, unsigned int count, unsigned int offset)
{

    struct file *file = getnormal(id);

    return (file) ? writedata(file, buffer, count, offset) : 0;

}

static unsigned int isvalidname(char *name, unsigned int length)
{

    unsigned int isdots = length <= 2 && buffer_match(name, "..", length);

    return length && length <= MEMSRV_NAMESIZE && !isdots && buffer_findbyte(name, length, '/') == length;

}

static unsigned int createlinked(unsigned int parent, unsigned int type, char *name, unsigned int length)
{

    struct file *file = allocfile(0);

    if (file)
    {

        file->linked = 1;
        file->parent = parent;
        file->type = type;
        file->length = length;

        buffer_copy(file->name, name, length);

        return getid(file);

    }

    return 0;

}

static unsigned int create(unsigned int parent, unsigned int type, char *name, unsigned int length)
{

    if (isdirectory(parent) && (type == RECORD_TYPE_NORMAL || type == RECORD_TYPE_DIRECTORY) && isvalidname(name, length) && !findfile(parent, name, length))
        return createlinked(parent, type, name, length);

    return 0;

}

static unsigned int createanon(unsigned int size, unsigned int growsdown)
{

    struct file *file = allocfile(growsdown);

    if (file)
    {

        if (grow(file, size))
        {

            file->ntasks = 1;

            return getid(file);

        }

        freeunused(file);

    }

    return 0;

}

static unsigned int remove(unsigned int parent, unsigned int id)
{

    struct file *file = getlinked(id);

    if (file && id != ROOT && file->parent == parent && !haschildren(id))
    {

        file->linked = 0;

        freeunused(file);

        return 1;

    }

    return 0;

}

static unsigned long pin(unsigned int id)
{

    struct file *file = getnormal(id);

    if (file && !file->pinned && file->size && !file->ntasks)
    {

        unsigned int count = countpages(file->size);
        unsigned int first = frame_gather(file->first, count);

        if (first != FRAME_NONE)
        {

            file->first = first;
            file->last = first + count - 1;
            file->cacheframe = FRAME_NONE;
            file->pinned = 1;

        }

    }

    return (file && file->pinned) ? frame_getaddress(file->first) : 0;

}

static struct mmap_entry *findmapping(struct mmap_header *header, unsigned int id)
{

    unsigned int i;

    for (i = 0; i < header->nentries; i++)
    {

        struct mmap_entry *entry = &header->entries[i];

        if (entry->type == MMAP_TYPE_MEM && entry->paddress == id)
            return entry;

    }

    return 0;

}

static struct mmap_entry *addmapping(struct mmap_header *header, struct file *file, unsigned int size)
{

    unsigned long vaddress = mmap_findgap(header, KERNEL_VMEM, KERNEL_VMEMEND, size);
    struct mmap_entry *entry = (vaddress) ? mmap_alloc(header, MMAP_TYPE_MEM, getid(file), vaddress, size, MMAP_FLAG_WRITEABLE | MMAP_FLAG_USERMODE) : 0;

    if (entry)
        file->ntasks++;

    return entry;

}

static void removemapping(struct mmap_header *header, struct file *file, struct mmap_entry *entry)
{

    unmapcallback(entry->vaddress, entry->size);
    mmap_free(header, entry);
    leavefile(file);

}

static unsigned long map(unsigned int source, unsigned int id, unsigned int size)
{

    struct file *file = getnormal(id);
    struct task *task = pool_getnodetask(source);

    if (file && task)
    {

        unsigned int length = (size) ? size : file->size;

        if (length && (length <= file->size || grow(file, length)))
        {

            struct mmap_header *header = (struct mmap_header *)task->mmap;
            struct mmap_entry *entry = findmapping(header, id);
            unsigned int span = countpages(length) * MEMSRV_PAGESIZE;

            if (!entry)
                entry = addmapping(header, file, span);

            if (entry && entry->size >= span)
                return entry->vaddress;

        }

    }

    return 0;

}

static unsigned int unmap(unsigned int source, unsigned int id)
{

    struct file *file = getused(id);
    struct task *task = pool_getnodetask(source);

    if (file && task)
    {

        struct mmap_header *header = (struct mmap_header *)task->mmap;
        struct mmap_entry *entry = findmapping(header, id);

        if (entry)
        {

            removemapping(header, file, entry);

            return 1;

        }

    }

    return 0;

}

static unsigned int oncreaterequest(struct message *message)
{

    struct message_createrequest *request = message_validate(message);
    struct message_createresponse response;

    if (request)
    {

        response.id = create((request->parent) ? request->parent : ROOT, request->type, (char *)(request + 1), request->count);

        return node_place(server.inode, message->source, MESSAGE_TYPE_CREATERESPONSE, sizeof (struct message_createresponse), &response);

    }

    return MESSAGE_FAILED;

}

static unsigned int onmaprequest(struct message *message)
{

    struct message_maprequest *request = message_validate(message);
    struct message_mapresponse response;

    if (request)
    {

        response.address = pin(request->id);

        return node_place(server.inode, message->source, MESSAGE_TYPE_MAPRESPONSE, sizeof (struct message_mapresponse), &response);

    }

    return MESSAGE_FAILED;

}

static unsigned int onmmaprequest(struct message *message)
{

    struct message_mmaprequest *request = message_validate(message);
    struct message_mmapresponse response;

    if (request)
    {

        response.address = map(message->source, request->id, request->size);

        return node_place(server.inode, message->source, MESSAGE_TYPE_MMAPRESPONSE, sizeof (struct message_mmapresponse), &response);

    }

    return MESSAGE_FAILED;

}

static unsigned int onmunmaprequest(struct message *message)
{

    struct message_munmaprequest *request = message_validate(message);
    struct message_munmapresponse response;

    if (request)
    {

        response.status = unmap(message->source, request->id);

        return node_place(server.inode, message->source, MESSAGE_TYPE_MUNMAPRESPONSE, sizeof (struct message_munmapresponse), &response);

    }

    return MESSAGE_FAILED;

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

            unsigned int total = read(request->id, borrowed, length, request->offset);

            return mailbox_answer(pool_getnodemailbox(message->source), request->page, MESSAGE_TYPE_DATA, total, server.inode);

        }

    }

    return MESSAGE_FAILED;

}

static unsigned int onremoverequest(struct message *message)
{

    struct message_removerequest *request = message_validate(message);
    struct message_removeresponse response;

    if (request)
    {

        response.status = remove(request->parent, request->id);

        return node_place(server.inode, message->source, MESSAGE_TYPE_REMOVERESPONSE, sizeof (struct message_removeresponse), &response);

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

        return node_place(server.inode, message->source, MESSAGE_TYPE_STATRESPONSE, sizeof (struct message_statresponse) + response.header.count, &response);

    }

    return MESSAGE_FAILED;

}

static unsigned int onwalkrequest(struct message *message)
{

    struct message_walkrequest *request = message_validate(message);
    struct message_walkresponse response;

    if (request)
    {

        response.id = walk((request->parent) ? request->parent : ROOT, (char *)(request + 1), request->length);

        return node_place(server.inode, message->source, MESSAGE_TYPE_WALKRESPONSE, sizeof (struct message_walkresponse), &response);

    }

    return MESSAGE_FAILED;

}

static unsigned int onwriterequest(struct message *message)
{

    struct message_writerequest *request = message_validate(message);
    struct message_writeresponse response;

    if (request)
    {

        unsigned int length = (request->count < PAGE_SIZE) ? request->count : PAGE_SIZE;
        void *borrowed = page_borrow(pool_getnodetask(message->source), request->page);

        response.count = (borrowed) ? write(request->id, borrowed, length, request->offset) : 0;

        if (borrowed)
        {

            buffer_copy(borrowed, &response, sizeof (struct message_writeresponse));

            return mailbox_answer(pool_getnodemailbox(message->source), request->page, MESSAGE_TYPE_WRITERESPONSE, sizeof (struct message_writeresponse), server.inode);

        }

        return node_place(server.inode, message->source, MESSAGE_TYPE_WRITERESPONSE, sizeof (struct message_writeresponse), &response);

    }

    return MESSAGE_FAILED;

}

static unsigned int handle(struct message *message)
{

    switch (message->type)
    {

    case MESSAGE_TYPE_CREATEREQUEST:
        return oncreaterequest(message);

    case MESSAGE_TYPE_MAPREQUEST:
        return onmaprequest(message);

    case MESSAGE_TYPE_MMAPREQUEST:
        return onmmaprequest(message);

    case MESSAGE_TYPE_MUNMAPREQUEST:
        return onmunmaprequest(message);

    case MESSAGE_TYPE_READREQUEST:
        return onreadrequest(message);

    case MESSAGE_TYPE_REMOVEREQUEST:
        return onremoverequest(message);

    case MESSAGE_TYPE_STATREQUEST:
        return onstatrequest(message);

    case MESSAGE_TYPE_WALKREQUEST:
        return onwalkrequest(message);

    case MESSAGE_TYPE_WRITEREQUEST:
        return onwriterequest(message);

    }

    return MESSAGE_FAILED;

}

static unsigned int place(unsigned int target, struct message *message)
{

    unsigned int status;

    spinlock_acquire(&spinlock);

    status = handle(message);

    spinlock_release(&spinlock);

    return status;

}

unsigned long memsrv_getpage(struct mmap_entry *entry, unsigned long vaddress)
{

    unsigned int offset = vaddress - entry->vaddress;
    unsigned long paddress;
    struct file *file;

    spinlock_acquire(&spinlock);

    file = getused(entry->paddress);

    if (file && file->growsdown)
    {

        offset = entry->size - MEMSRV_PAGESIZE - (offset - offset % MEMSRV_PAGESIZE);

        if (offset >= file->size)
            grow(file, offset + MEMSRV_PAGESIZE);

    }

    paddress = findpage(file, offset);

    spinlock_release(&spinlock);

    return paddress;

}

unsigned long memsrv_getbase(unsigned int target, unsigned int id)
{

    unsigned long paddress;

    spinlock_acquire(&spinlock);

    paddress = (target == server.inode) ? findpage(getnormal(id), 0) : 0;

    spinlock_release(&spinlock);

    return paddress;

}

unsigned long memsrv_locate(unsigned int target, unsigned int id)
{

    struct file *file;
    unsigned long address = 0;

    spinlock_acquire(&spinlock);

    file = getused(id);

    if (target == server.inode && file && file->pinned)
        address = frame_getaddress(file->first);

    spinlock_release(&spinlock);

    return address;

}

unsigned int memsrv_create(unsigned int size, unsigned int growsdown)
{

    unsigned int id;

    spinlock_acquire(&spinlock);

    id = createanon(size, growsdown);

    spinlock_release(&spinlock);

    return id;

}

unsigned int memsrv_write(unsigned int id, void *buffer, unsigned int count, unsigned int offset)
{

    struct file *file;
    unsigned int done = 0;

    spinlock_acquire(&spinlock);

    file = getused(id);

    if (file)
        done = writedata(file, buffer, count, offset);

    spinlock_release(&spinlock);

    return done;

}

unsigned int memsrv_copy(unsigned int target, unsigned int source, unsigned int count, unsigned int toffset, unsigned int soffset)
{

    struct file *tfile;
    struct file *sfile;
    unsigned int done = 0;

    spinlock_acquire(&spinlock);

    tfile = getused(target);
    sfile = getnormal(source);

    if (tfile && sfile)
        done = copydata(tfile, sfile, count, toffset, soffset);

    spinlock_release(&spinlock);

    return done;

}

void memsrv_getusage(struct memsrv_usage *usage)
{

    unsigned int i;

    spinlock_acquire(&spinlock);

    usage->free = frame_getfree();
    usage->total = usage->free;

    for (i = 0; i < MEMSRV_FILES; i++)
    {

        if (files[i].used)
            usage->total += countpages(files[i].size);

    }

    spinlock_release(&spinlock);

}

void memsrv_untask(struct mmap_header *header)
{

    if (header)
    {

        unsigned int i;

        spinlock_acquire(&spinlock);

        for (i = 0; i < header->nentries; i++)
        {

            struct mmap_entry *entry = &header->entries[i];
            struct file *file = (entry->type == MMAP_TYPE_MEM) ? getused(entry->paddress) : 0;

            if (file && file->ntasks)
                leavefile(file);

        }

        spinlock_release(&spinlock);

    }

}

void memsrv_addmemory(unsigned long address, unsigned long size)
{

    spinlock_acquire(&spinlock);
    frame_addmemory(address, size);
    spinlock_release(&spinlock);

}

void memsrv_setup(unsigned long start, unsigned long end, void (*unmap)(unsigned long vaddress, unsigned int size))
{

    spinlock_init(&spinlock);
    frame_setup(start, end);
    createlinked(0, RECORD_TYPE_DIRECTORY, ".", 1);
    node_init(&server, NODE_SERVER, 0, place);
    service_init(&service, "mem");
    service_register(&service, node_attach(&server));

    unmapcallback = unmap;

}
