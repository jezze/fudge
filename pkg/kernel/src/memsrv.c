#include <fudge.h>
#include "resource.h"
#include "mmap.h"
#include "service.h"
#include "task.h"
#include "pool.h"
#include "mailbox.h"
#include "kernel.h"
#include "memsrv.h"
#include "page.h"

#define ROOT                            1
#define FILEPAGES                       (MEMSRV_FILESIZE / MEMSRV_PAGESIZE)
#define NONE                            0xFFFFFFFF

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
    unsigned int cachepage;
    unsigned int parent;
    unsigned int type;
    unsigned int length;
    char name[MEMSRV_NAMESIZE];

};

static struct spinlock spinlock;
static struct resource server;
static struct service service;
static struct file files[MEMSRV_FILES];
static unsigned int *next;
static unsigned char *freemap;
static unsigned int npages;
static unsigned int freepages;
static unsigned int nfree;
static unsigned long base;
static void (*unmapcallback)(unsigned long vaddress, unsigned int size);

static struct file *getused(unsigned int id)
{

    return (id > ROOT && id - ROOT - 1 < MEMSRV_FILES && files[id - ROOT - 1].used) ? &files[id - ROOT - 1] : 0;

}

static struct file *getfile(unsigned int id)
{

    struct file *file = getused(id);

    return (file && file->linked) ? file : 0;

}

static struct file *getdata(unsigned int id)
{

    struct file *file = getfile(id);

    return (file && file->type == RECORD_TYPE_NORMAL) ? file : 0;

}

static unsigned int isdirectory(unsigned int id)
{

    struct file *file = getfile(id);

    return id == ROOT || (file && file->type == RECORD_TYPE_DIRECTORY);

}

static unsigned int getparent(unsigned int id)
{

    struct file *file = getfile(id);

    return (file) ? file->parent : ROOT;

}

static unsigned int getid(struct file *file)
{

    return file - files + ROOT + 1;

}

static unsigned long getaddress(unsigned int page)
{

    return base + (unsigned long)page * MEMSRV_PAGESIZE;

}

static unsigned int countpages(unsigned int size)
{

    return (size + MEMSRV_PAGESIZE - 1) / MEMSRV_PAGESIZE;

}

static unsigned char *getpage(struct file *file, unsigned int offset)
{

    unsigned int n = offset / MEMSRV_PAGESIZE;
    unsigned int page = file->first;
    unsigned int i = 0;

    if (file->cachepage != NONE && file->cachen <= n)
    {

        page = file->cachepage;
        i = file->cachen;

    }

    for (; i < n; i++)
        page = next[page];

    file->cachen = n;
    file->cachepage = page;

    return (unsigned char *)getaddress(page) + offset % MEMSRV_PAGESIZE;

}

static unsigned long findpage(struct file *file, unsigned int offset)
{

    return (file && offset < countpages(file->size) * MEMSRV_PAGESIZE) ? (unsigned long)getpage(file, offset - offset % MEMSRV_PAGESIZE) : 0;

}

static unsigned int grow(struct file *file, unsigned int size)
{

    unsigned int have = countpages(file->size);
    unsigned int need = countpages(size);

    if (need > FILEPAGES || need - have > nfree || (file->pinned && need > have))
        return 0;

    for (; have < need; have++)
    {

        unsigned int page = freepages;

        freepages = next[page];
        next[page] = NONE;
        nfree--;

        if (have)
            next[file->last] = page;
        else
            file->first = page;

        file->last = page;

        buffer_clear((void *)getaddress(page), MEMSRV_PAGESIZE);

    }

    file->size = size;

    return 1;

}

static void copydata(struct file *file, unsigned char *buffer, unsigned int count, unsigned int offset, unsigned int write)
{

    unsigned int done = 0;

    while (done < count)
    {

        unsigned char *page = getpage(file, offset + done);
        unsigned int chunk = MEMSRV_PAGESIZE - (offset + done) % MEMSRV_PAGESIZE;

        if (chunk > count - done)
            chunk = count - done;

        if (write)
            buffer_copy(page, buffer + done, chunk);
        else
            buffer_copy(buffer + done, page, chunk);

        done += chunk;

    }

}

static unsigned int copyfile(struct file *target, struct file *source, unsigned int count, unsigned int toffset, unsigned int soffset)
{

    unsigned int done = 0;

    if (soffset > source->size || count > source->size - soffset || toffset > target->size || count > target->size - toffset)
        return 0;

    while (done < count)
    {

        unsigned int tchunk = MEMSRV_PAGESIZE - (toffset + done) % MEMSRV_PAGESIZE;
        unsigned int schunk = MEMSRV_PAGESIZE - (soffset + done) % MEMSRV_PAGESIZE;
        unsigned int chunk = (tchunk < schunk) ? tchunk : schunk;

        if (chunk > count - done)
            chunk = count - done;

        buffer_copy(getpage(target, toffset + done), getpage(source, soffset + done), chunk);

        done += chunk;

    }

    return count;

}

static unsigned int readdata(struct file *file, unsigned char *buffer, unsigned int count, unsigned int offset)
{

    if (offset >= file->size)
        return 0;

    if (count > file->size - offset)
        count = file->size - offset;

    copydata(file, buffer, count, offset, 0);

    return count;

}

static unsigned int writedata(struct file *file, unsigned char *buffer, unsigned int count, unsigned int offset)
{

    if (!count || offset + count < offset)
        return 0;

    if (offset + count > file->size && !grow(file, offset + count))
        return 0;

    copydata(file, buffer, count, offset, 1);

    return count;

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

static struct mmap_entry *findoverlap(struct mmap_header *header, unsigned long vaddress, unsigned int size)
{

    unsigned int i;

    for (i = 0; i < header->nentries; i++)
    {

        struct mmap_entry *entry = &header->entries[i];

        if (entry->type == MMAP_TYPE_MEM && entry->vaddress < vaddress + size && vaddress < entry->vaddress + entry->size)
            return entry;

    }

    return 0;

}

static unsigned long findgap(struct mmap_header *header, unsigned int size)
{

    unsigned long vaddress = KERNEL_VMEM;
    struct mmap_entry *entry;

    while (vaddress + size <= KERNEL_VMEMEND)
    {

        if (!(entry = findoverlap(header, vaddress, size)))
            return vaddress;

        vaddress = entry->vaddress + entry->size;

    }

    return 0;

}

static void release(struct file *file)
{

    if (file->used && !file->linked && !file->ntasks && !file->pinned)
    {

        if (file->size)
        {

            next[file->last] = freepages;
            freepages = file->first;
            nfree += countpages(file->size);

        }

        file->size = 0;
        file->cachepage = NONE;
        file->used = 0;

    }

}

static unsigned int findfile(unsigned int parent, char *name, unsigned int length)
{

    unsigned int i;

    for (i = 0; i < MEMSRV_FILES; i++)
    {

        if (files[i].linked && files[i].parent == parent && files[i].length == length && buffer_match(files[i].name, name, length))
            return getid(&files[i]);

    }

    return 0;

}

static unsigned int walk(unsigned int id, char *path, unsigned int length)
{

    unsigned int offset = 0;

    while (offset < length)
    {

        char *cp = path + offset;
        unsigned int cl = buffer_findbyte(cp, length - offset, '/');

        if (cl == 0)
            id = ROOT;
        else if (cl == 2 && cp[0] == '.' && cp[1] == '.')
            id = getparent(id);
        else if (cl != 1 || cp[0] != '.')
            id = (isdirectory(id)) ? findfile(id, cp, cl) : 0;

        if (!id)
            return 0;

        offset += cl + 1;

    }

    return id;

}

static unsigned int stat(unsigned int id, struct record *record)
{

    struct file *file = getfile(id);

    if (id == ROOT)
    {

        record_init(record, ROOT, RECORD_TYPE_DIRECTORY, 0, 0, 1, ".");

        return sizeof (struct record);

    }

    if (file)
    {

        record_init(record, id, file->type, file->size, 0, file->length, file->name);

        return sizeof (struct record);

    }

    return 0;

}

static unsigned int readrecords(unsigned int id, struct record *records, unsigned int count, unsigned int offset)
{

    unsigned int index = 0;
    unsigned int n = 0;
    unsigned int i;

    for (i = 0; i < MEMSRV_FILES + 2; i++)
    {

        struct record *record = &records[n / sizeof (struct record)];

        if (i > 1 && (!files[i - 2].linked || files[i - 2].parent != id))
            continue;

        if (index++ < offset)
            continue;

        if (n + sizeof (struct record) > count)
            break;

        if (i == 0)
            record_init(record, id, RECORD_TYPE_DIRECTORY, 0, 0, 1, ".");
        else if (i == 1)
            record_init(record, getparent(id), RECORD_TYPE_DIRECTORY, 0, 0, 2, "..");
        else
            stat(getid(&files[i - 2]), record);

        record->offset = index;
        n += sizeof (struct record);

    }

    return n;

}

static struct file *pickfile(unsigned int growsdown)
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
            file->cachepage = NONE;
            file->parent = 0;
            file->type = RECORD_TYPE_NORMAL;
            file->length = 0;

            return file;

        }

    }

    return 0;

}

static unsigned int haschildren(unsigned int id)
{

    unsigned int i;

    for (i = 0; i < MEMSRV_FILES; i++)
    {

        if (files[i].linked && files[i].parent == id)
            return 1;

    }

    return 0;

}

static unsigned int create(unsigned int parent, unsigned int type, char *name, unsigned int length)
{

    struct file *file;

    if (!isdirectory(parent) || (type != RECORD_TYPE_NORMAL && type != RECORD_TYPE_DIRECTORY) || !length || length > MEMSRV_NAMESIZE || buffer_findbyte(name, length, '/') < length || (length <= 2 && buffer_match(name, "..", length)) || findfile(parent, name, length))
        return 0;

    file = pickfile(0);

    if (!file)
        return 0;

    file->linked = 1;
    file->parent = parent;
    file->type = type;
    file->length = length;

    buffer_copy(file->name, name, length);

    return getid(file);

}

static unsigned int createanon(unsigned int size, unsigned int growsdown)
{

    struct file *file = pickfile(growsdown);

    if (!file)
        return 0;

    if (!grow(file, size))
    {

        release(file);

        return 0;

    }

    file->ntasks = 1;

    return getid(file);

}

static unsigned int remove(unsigned int parent, unsigned int id)
{

    struct file *file = getfile(id);

    if (!file || file->parent != parent || (file->type == RECORD_TYPE_DIRECTORY && haschildren(id)))
        return 0;

    file->linked = 0;

    release(file);

    return 1;

}

static unsigned long map(unsigned int source, unsigned int id, unsigned int size)
{

    struct file *file = getdata(id);
    struct task *task = pool_gettask(kernel_getinodetask(source));

    if (!file || !task)
        return 0;

    if (!size)
        size = file->size;

    if (size && size <= MEMSRV_FILESIZE)
    {

        struct mmap_header *header;
        struct mmap_entry *entry;
        unsigned long vaddress;

        if (size > file->size && !grow(file, size))
            return 0;

        size = countpages(size) * MEMSRV_PAGESIZE;
        header = (struct mmap_header *)task->mmap;
        entry = findmapping(header, id);

        if (entry)
            return (entry->size >= size) ? entry->vaddress : 0;

        vaddress = findgap(header, size);

        if (!vaddress || !mmap_allocate(header, MMAP_TYPE_MEM, id, vaddress, size, MMAP_FLAG_WRITEABLE | MMAP_FLAG_USERMODE))
            return 0;

        file->ntasks++;

        return vaddress;

    }

    return 0;

}

static unsigned int unmap(unsigned int source, unsigned int id)
{

    struct file *file = getused(id);
    struct task *task = pool_gettask(kernel_getinodetask(source));
    struct mmap_entry *entry = (file && task) ? findmapping((struct mmap_header *)task->mmap, id) : 0;

    if (entry)
    {

        unmapcallback(entry->vaddress, entry->size);
        mmap_remove((struct mmap_header *)task->mmap, entry);

        file->ntasks--;

        release(file);

        return 1;

    }

    return 0;

}

static unsigned int iscontiguous(struct file *file)
{

    unsigned int count = countpages(file->size);
    unsigned int page = file->first;
    unsigned int i;

    for (i = 1; i < count; i++, page = next[page])
    {

        if (next[page] != page + 1)
            return 0;

    }

    return 1;

}

static unsigned int findrun(unsigned int count)
{

    unsigned int run = 0;
    unsigned int i;

    for (i = 0; i < npages; i++)
    {

        run = (freemap[i]) ? run + 1 : 0;

        if (run == count)
            return i + 1 - count;

    }

    return NONE;

}

static void markfree(void)
{

    unsigned int page;

    buffer_clear(freemap, npages);

    for (page = freepages; page != NONE; page = next[page])
        freemap[page] = 1;

}

static void rebuildfree(void)
{

    unsigned int i;

    freepages = NONE;
    nfree = 0;

    for (i = npages; i > 0; i--)
    {

        if (freemap[i - 1])
        {

            next[i - 1] = freepages;
            freepages = i - 1;
            nfree++;

        }

    }

}

static unsigned int pin(struct file *file)
{

    unsigned int count = countpages(file->size);

    if (file->pinned)
        return 1;

    if (!count || file->ntasks)
        return 0;

    if (!iscontiguous(file))
    {

        unsigned int start;
        unsigned int page;
        unsigned int i;

        markfree();

        start = findrun(count);

        if (start == NONE)
            return 0;

        for (i = 0, page = file->first; i < count; i++, page = next[page])
        {

            buffer_copy((void *)getaddress(start + i), (void *)getaddress(page), MEMSRV_PAGESIZE);

            freemap[page] = 1;
            freemap[start + i] = 0;

        }

        for (i = 0; i < count; i++)
            next[start + i] = (i + 1 < count) ? start + i + 1 : NONE;

        file->first = start;
        file->last = start + count - 1;
        file->cachepage = NONE;

        rebuildfree();

    }

    file->pinned = 1;

    return 1;

}

static unsigned int oncreaterequest(unsigned int source, unsigned int count, void *data)
{

    struct message_createrequest *request = message_validate(MESSAGE_TYPE_CREATEREQUEST, data, count);
    struct message_createresponse response;

    if (request)
    {

        response.id = create((request->parent) ? request->parent : ROOT, request->type, (char *)(request + 1), request->count);

        return kernel_place(server.inode, source, MESSAGE_TYPE_CREATERESPONSE, sizeof (struct message_createresponse), &response);

    }

    return MESSAGE_FAILED;

}

static unsigned int onmaprequest(unsigned int source, unsigned int count, void *data)
{

    struct message_maprequest *request = message_validate(MESSAGE_TYPE_MAPREQUEST, data, count);
    struct message_mapresponse response;

    if (request)
    {

        struct file *file = getdata(request->id);

        response.address = (file && pin(file)) ? getaddress(file->first) : 0;

        return kernel_place(server.inode, source, MESSAGE_TYPE_MAPRESPONSE, sizeof (struct message_mapresponse), &response);

    }

    return MESSAGE_FAILED;

}

static unsigned int onmmaprequest(unsigned int source, unsigned int count, void *data)
{

    struct message_mmaprequest *request = message_validate(MESSAGE_TYPE_MMAPREQUEST, data, count);
    struct message_mmapresponse response;

    if (request)
    {

        response.address = map(source, request->id, request->size);

        return kernel_place(server.inode, source, MESSAGE_TYPE_MMAPRESPONSE, sizeof (struct message_mmapresponse), &response);

    }

    return MESSAGE_FAILED;

}

static unsigned int onmunmaprequest(unsigned int source, unsigned int count, void *data)
{

    struct message_munmaprequest *request = message_validate(MESSAGE_TYPE_MUNMAPREQUEST, data, count);
    struct message_munmapresponse response;

    if (request)
    {

        response.status = unmap(source, request->id);

        return kernel_place(server.inode, source, MESSAGE_TYPE_MUNMAPRESPONSE, sizeof (struct message_munmapresponse), &response);

    }

    return MESSAGE_FAILED;

}

static unsigned int onreadrequest(unsigned int source, unsigned int count, void *data)
{

    struct message_readrequest *request = message_validate(MESSAGE_TYPE_READREQUEST, data, count);

    if (request)
    {

        unsigned int length = (request->count < PAGE_SIZE) ? request->count : PAGE_SIZE;
        struct file *file = getfile(request->id);
        void *borrowed = page_borrow(source, request->page);
        unsigned int total = 0;

        if (!borrowed)
            return MESSAGE_FAILED;

        if (isdirectory(request->id))
            total = readrecords(request->id, borrowed, length, request->offset);
        else if (file)
            total = readdata(file, borrowed, length, request->offset);

        return page_answer(source, request->page, MESSAGE_TYPE_DATA, total, server.inode);

    }

    return MESSAGE_FAILED;

}

static unsigned int onremoverequest(unsigned int source, unsigned int count, void *data)
{

    struct message_removerequest *request = message_validate(MESSAGE_TYPE_REMOVEREQUEST, data, count);
    struct message_removeresponse response;

    if (request)
    {

        response.status = remove(request->parent, request->id);

        return kernel_place(server.inode, source, MESSAGE_TYPE_REMOVERESPONSE, sizeof (struct message_removeresponse), &response);

    }

    return MESSAGE_FAILED;

}

static unsigned int onstatrequest(unsigned int source, unsigned int count, void *data)
{

    unsigned char buffer[MESSAGE_SIZE];
    struct message_statrequest *request = message_validate(MESSAGE_TYPE_STATREQUEST, data, count);
    struct message_statresponse *response = (struct message_statresponse *)buffer;

    if (request)
    {

        response->count = stat(request->id, (struct record *)(response + 1));

        return kernel_place(server.inode, source, MESSAGE_TYPE_STATRESPONSE, sizeof (struct message_statresponse) + response->count, response);

    }

    return MESSAGE_FAILED;

}

static unsigned int onwalkrequest(unsigned int source, unsigned int count, void *data)
{

    struct message_walkrequest *request = message_validate(MESSAGE_TYPE_WALKREQUEST, data, count);
    struct message_walkresponse response;

    if (request)
    {

        response.id = walk((request->parent) ? request->parent : ROOT, (char *)(request + 1), request->length);

        return kernel_place(server.inode, source, MESSAGE_TYPE_WALKRESPONSE, sizeof (struct message_walkresponse), &response);

    }

    return MESSAGE_FAILED;

}

static unsigned int onwriterequest(unsigned int source, unsigned int count, void *data)
{

    struct message_writerequest *request = message_validate(MESSAGE_TYPE_WRITEREQUEST, data, count);
    struct message_writeresponse response;

    if (request)
    {

        struct file *file = getdata(request->id);
        void *borrowed = page_borrow(source, request->page);

        response.count = (file && borrowed) ? writedata(file, borrowed, (request->count < PAGE_SIZE) ? request->count : PAGE_SIZE, request->offset) : 0;

        if (borrowed)
        {

            buffer_copy(borrowed, &response, sizeof (struct message_writeresponse));

            return page_answer(source, request->page, MESSAGE_TYPE_WRITERESPONSE, sizeof (struct message_writeresponse), server.inode);

        }

        return kernel_place(server.inode, source, MESSAGE_TYPE_WRITERESPONSE, sizeof (struct message_writeresponse), &response);

    }

    return MESSAGE_FAILED;

}

static unsigned int handle(unsigned int source, unsigned int event, unsigned int count, void *data)
{

    switch (event)
    {

    case MESSAGE_TYPE_CREATEREQUEST:
        return oncreaterequest(source, count, data);

    case MESSAGE_TYPE_MAPREQUEST:
        return onmaprequest(source, count, data);

    case MESSAGE_TYPE_MMAPREQUEST:
        return onmmaprequest(source, count, data);

    case MESSAGE_TYPE_MUNMAPREQUEST:
        return onmunmaprequest(source, count, data);

    case MESSAGE_TYPE_READREQUEST:
        return onreadrequest(source, count, data);

    case MESSAGE_TYPE_REMOVEREQUEST:
        return onremoverequest(source, count, data);

    case MESSAGE_TYPE_STATREQUEST:
        return onstatrequest(source, count, data);

    case MESSAGE_TYPE_WALKREQUEST:
        return onwalkrequest(source, count, data);

    case MESSAGE_TYPE_WRITEREQUEST:
        return onwriterequest(source, count, data);

    }

    return MESSAGE_FAILED;

}

static unsigned int operands_place(unsigned int target, unsigned int source, unsigned int event, unsigned int count, void *data)
{

    unsigned int status;

    spinlock_acquire(&spinlock);

    status = handle(source, event, count, data);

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

    paddress = (target == server.inode) ? findpage(getdata(id), 0) : 0;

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
        address = getaddress(file->first);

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
    sfile = getdata(source);

    if (tfile && sfile)
        done = copyfile(tfile, sfile, count, toffset, soffset);

    spinlock_release(&spinlock);

    return done;

}

struct memsrv_usage memsrv_getusage(void)
{

    struct memsrv_usage usage;
    unsigned int i;

    spinlock_acquire(&spinlock);

    usage.free = nfree;
    usage.total = nfree;

    for (i = 0; i < MEMSRV_FILES; i++)
    {

        if (files[i].used)
            usage.total += countpages(files[i].size);

    }

    spinlock_release(&spinlock);

    return usage;

}

void memsrv_untask(struct mmap_header *header)
{

    unsigned int i;

    if (!header)
        return;

    spinlock_acquire(&spinlock);

    for (i = 0; i < header->nentries; i++)
    {

        struct mmap_entry *entry = &header->entries[i];
        struct file *file = (entry->type == MMAP_TYPE_MEM) ? getused(entry->paddress) : 0;

        if (file && file->ntasks)
        {

            file->ntasks--;

            release(file);

        }

    }

    spinlock_release(&spinlock);

}

void memsrv_addmemory(unsigned long address, unsigned long size)
{

    unsigned long end = address + size;

    spinlock_acquire(&spinlock);

    if (address < base)
        address = base;

    if (end > getaddress(npages))
        end = getaddress(npages);

    if (!next && end > address)
    {

        unsigned long need = (unsigned long)npages * (sizeof (unsigned int) + 1);

        need = (need + MEMSRV_PAGESIZE - 1) & ~(unsigned long)(MEMSRV_PAGESIZE - 1);

        if (end - address > need)
        {

            next = (unsigned int *)address;
            freemap = (unsigned char *)(address + (unsigned long)npages * sizeof (unsigned int));
            address += need;

            buffer_clear(freemap, npages);

        }

    }

    if (next && end > address)
    {

        unsigned int page;

        markfree();

        for (page = (address - base) / MEMSRV_PAGESIZE; page < (end - base) / MEMSRV_PAGESIZE; page++)
            freemap[page] = 1;

        rebuildfree();

    }

    spinlock_release(&spinlock);

}

void memsrv_setup(unsigned long start, unsigned long end, void (*unmap)(unsigned long vaddress, unsigned int size))
{

    spinlock_init(&spinlock);
    resource_init(&server, 0, 0, operands_place);
    service_init(&service, "mem");
    service_register(&service, pool_attachnode(&server));

    base = start;
    npages = (end - start) / MEMSRV_PAGESIZE;
    next = 0;
    freemap = 0;
    freepages = NONE;
    nfree = 0;
    unmapcallback = unmap;

}
