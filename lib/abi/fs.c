#include <fudge.h>
#include "call.h"
#include "channel.h"
#include "page.h"
#include "fs.h"

#define SPAWNNAMES                      64
#define SPAWNCHUNK                      (MESSAGE_SIZE - sizeof (struct message_writerequest))
#define SPAWNNAMESIZE                   32
#define FS_NAMESIZE                     32
#define FS_PATHSIZE                     1024

static char pwd[MESSAGE_PATHSIZE] = "initrd:";

unsigned int fs_auth(char *path)
{

    unsigned int length = cstring_length(path);
    unsigned int offset = buffer_eachbyte(path, length, ':', 0);

    if (offset > 0)
        length = offset - 1;

    if (length < FS_NAMESIZE)
    {

        char name[FS_NAMESIZE];

        buffer_write(name, FS_NAMESIZE, path, length, 0);

        name[length] = '\0';

        return channel_lookup(name);

    }

    return 0;

}

unsigned int fs_create(unsigned int target, unsigned int parent, unsigned int type, void *buffer, unsigned int count)
{

    struct {struct message_createrequest request; char name[RECORD_NAMESIZE];} message;
    struct message_createresponse response;

    if (count > RECORD_NAMESIZE)
    {

        channel_notify(0, MESSAGE_NOTIFY_ERROR, "Control message too long\n");

        return 0;

    }

    buffer_clear(&message, sizeof (message));
    buffer_copy(message.name, buffer, count);

    message.request.parent = parent;
    message.request.type = type;
    message.request.count = count;

    return (channel_request(target, MESSAGE_TYPE_CREATEREQUEST, sizeof (message), &message, MESSAGE_TYPE_CREATERESPONSE, sizeof (struct message_createresponse), &response)) ? response.id : 0;

}

static unsigned int canonical(char *out, unsigned int size, char *path)
{

    unsigned int length = cstring_length(path);
    unsigned int offset = buffer_eachbyte(path, length, ':', 0);
    unsigned int count = buffer_write(out, size - 1, path, offset, 0);
    unsigned int root = count;
    unsigned int directory = 0;

    while (offset < length)
    {

        char *cp = path + offset;
        unsigned int cl = buffer_findbyte(cp, length - offset, '/');

        directory = (cl < length - offset) || (cl == 1 && cp[0] == '.') || (cl == 2 && cp[0] == '.' && cp[1] == '.');

        if (cl == 2 && cp[0] == '.' && cp[1] == '.')
        {

            if (count > root)
                count--;

            while (count > root && out[count - 1] != '/')
                count--;

        }

        else if (cl && (cl != 1 || cp[0] != '.'))
        {

            count += buffer_write(out, size - 1, cp, cl, count);
            count += buffer_write(out, size - 1, "/", 1, count);

        }

        offset += cl + 1;

    }

    if (!directory && count > root && out[count - 1] == '/')
        count--;

    out[count] = '\0';

    return count;

}

unsigned int fs_absolute(char *out, unsigned int size, char *base, char *path)
{

    char full[FS_PATHSIZE];
    unsigned int service = buffer_eachbyte(base, cstring_length(base), ':', 0);

    if (buffer_eachbyte(path, cstring_length(path), ':', 0))
        cstring_write_fmt(full, FS_PATHSIZE, 0, "%s\\0", path);
    else if (path[0] == '/')
        cstring_write_fmt(full, FS_PATHSIZE, 0, "%w%s\\0", base, &service, path);
    else
        cstring_write_fmt(full, FS_PATHSIZE, 0, "%s%s\\0", base, path);

    return canonical(out, size, full);

}

char *fs_getpwd(void)
{

    return pwd;

}

unsigned int fs_setpwd(char *path)
{

    unsigned int length = cstring_length(path);

    if (length >= MESSAGE_PATHSIZE)
        return 0;

    buffer_write(pwd, MESSAGE_PATHSIZE, path, length + 1, 0);

    return 1;

}

unsigned int fs_sendpwd(unsigned int target, char *path)
{

    return channel_send(target, MESSAGE_TYPE_PWD, cstring_length_zero(path), path);

}

unsigned int fs_requestpwd(unsigned int target, char *buffer, unsigned int size)
{

    struct message message;

    message_init(&message, MESSAGE_TYPE_PWD, target, channel_request(target, MESSAGE_TYPE_PWD, 0, 0, MESSAGE_TYPE_PWD, size, buffer), buffer);

    return (message_validate(&message, MESSAGE_TYPE_PWD)) ? message.length : 0;

}

unsigned int fs_dirlength(char *path)
{

    unsigned int length = 0;
    unsigned int i;

    for (i = 0; path[i]; i++)
    {

        if (path[i] == '/' || path[i] == ':')
            length = i + 1;

    }

    return length;

}

unsigned int fs_map(unsigned int target, unsigned int id)
{

    struct message_maprequest request;
    struct message_mapresponse response;

    request.id = id;

    return (channel_request(target, MESSAGE_TYPE_MAPREQUEST, sizeof (struct message_maprequest), &request, MESSAGE_TYPE_MAPRESPONSE, sizeof (struct message_mapresponse), &response)) ? response.address : 0;

}

void *fs_mmap(unsigned int target, unsigned int id, unsigned int size)
{

    struct message_mmaprequest request;
    struct message_mmapresponse response;

    request.id = id;
    request.size = size;

    return (channel_request(target, MESSAGE_TYPE_MMAPREQUEST, sizeof (struct message_mmaprequest), &request, MESSAGE_TYPE_MMAPRESPONSE, sizeof (struct message_mmapresponse), &response)) ? (void *)(unsigned long)response.address : 0;

}

unsigned int fs_munmap(unsigned int target, unsigned int id)
{

    struct message_munmaprequest request;
    struct message_munmapresponse response;

    request.id = id;

    return (channel_request(target, MESSAGE_TYPE_MUNMAPREQUEST, sizeof (struct message_munmaprequest), &request, MESSAGE_TYPE_MUNMAPRESPONSE, sizeof (struct message_munmapresponse), &response)) ? response.status : 0;

}

unsigned int fs_read(unsigned int target, unsigned int id, void *buffer, unsigned int count, unsigned int offset)
{

    struct message_readrequest request;

    request.id = id;
    request.offset = offset;
    request.count = count;
    request.flags = 0;
    request.page = page_hand(page_alloc(), target);

    return (request.page) ? channel_request(target, MESSAGE_TYPE_READREQUEST, sizeof (struct message_readrequest), &request, MESSAGE_TYPE_DATA, count, buffer) : 0;

}

unsigned int fs_read_full(unsigned int target, unsigned int id, void *buffer, unsigned int count, unsigned int offset)
{

    unsigned char *rbuffer = buffer;
    unsigned int rtotal = 0;
    unsigned int roffset;
    unsigned int rcount;

    for (roffset = offset; rtotal < count && (rcount = fs_read(target, id, rbuffer + rtotal, count - rtotal, roffset)); roffset += rcount)
        rtotal += rcount;

    return rtotal;

}

unsigned int fs_read_path(char *path, void *buffer, unsigned int count)
{

    unsigned int target = fs_auth(path);
    unsigned int id = (target) ? fs_walk(target, 0, path) : 0;

    return (id) ? fs_read_full(target, id, buffer, count, 0) : 0;

}

unsigned int fs_remove(unsigned int target, unsigned int parent, unsigned int id)
{

    struct message_removerequest request;
    struct message_removeresponse response;

    request.parent = parent;
    request.id = id;

    return (channel_request(target, MESSAGE_TYPE_REMOVEREQUEST, sizeof (struct message_removerequest), &request, MESSAGE_TYPE_REMOVERESPONSE, sizeof (struct message_removeresponse), &response)) ? response.status : 0;

}

unsigned int fs_stat(unsigned int target, unsigned int id, struct record *record)
{

    struct message_statrequest request;
    unsigned char data[MESSAGE_SIZE];
    struct message message;
    struct message_statresponse *response;

    request.id = id;

    message_init(&message, MESSAGE_TYPE_STATRESPONSE, target, channel_request(target, MESSAGE_TYPE_STATREQUEST, sizeof (struct message_statrequest), &request, MESSAGE_TYPE_STATRESPONSE, MESSAGE_SIZE, data), data);

    response = message_validate(&message, MESSAGE_TYPE_STATRESPONSE);

    if (!response || response->count > sizeof (struct record))
        return 0;

    buffer_copy(record, response + 1, response->count);

    return response->count;

}

unsigned int fs_walk(unsigned int target, unsigned int parent, char *path)
{

    struct {struct message_walkrequest request; char path[MESSAGE_PATHSIZE];} message;
    struct message_walkresponse response;
    char *name = path + buffer_eachbyte(path, cstring_length(path), ':', 0);
    unsigned int length = cstring_length(name);

    if (length > MESSAGE_PATHSIZE)
    {

        channel_notify(0, MESSAGE_NOTIFY_ERROR, "Control message too long\n");

        return 0;

    }

    buffer_clear(&message, sizeof (message));
    buffer_copy(message.path, name, length);

    message.request.parent = parent;
    message.request.length = length;

    return (channel_request(target, MESSAGE_TYPE_WALKREQUEST, sizeof (message), &message, MESSAGE_TYPE_WALKRESPONSE, sizeof (struct message_walkresponse), &response)) ? response.id : 0;

}

unsigned int fs_walkparent(unsigned int target, char *path)
{

    unsigned int length = fs_dirlength(path);

    if (length < FS_PATHSIZE)
    {

        char directory[FS_PATHSIZE];

        buffer_write(directory, FS_PATHSIZE, path, length, 0);

        directory[length] = '\0';

        return fs_walk(target, 0, directory);

    }

    return 0;

}

unsigned int fs_write(unsigned int target, unsigned int id, void *buffer, unsigned int count, unsigned int offset)
{

    unsigned char *wbuffer = buffer;
    struct message_writerequest request;
    struct message_writeresponse response;
    unsigned int total = 0;

    request.id = id;

    while (total < count)
    {

        void *page = page_alloc();

        request.offset = offset + total;
        request.count = (count - total < PAGE_SIZE) ? count - total : PAGE_SIZE;

        buffer_copy(page, wbuffer + total, request.count);

        request.page = page_hand(page, target);

        if (!request.page || !channel_request(target, MESSAGE_TYPE_WRITEREQUEST, sizeof (struct message_writerequest), &request, MESSAGE_TYPE_WRITERESPONSE, sizeof (struct message_writeresponse), &response) || !response.count)
            break;

        total += response.count;

    }

    return total;

}

static unsigned int copyfile(unsigned int target, unsigned int id, unsigned int memtarget, unsigned int memid)
{

    char buffer[SPAWNCHUNK];
    unsigned int offset = 0;
    unsigned int count;

    while ((count = fs_read(target, id, buffer, SPAWNCHUNK, offset)))
    {

        if (fs_write(memtarget, memid, buffer, count, offset) != count)
            return 0;

        offset += count;

    }

    return offset;

}

static unsigned int spawn(unsigned int target, unsigned int id)
{

    unsigned int memtarget = fs_auth("mem:");
    unsigned int memparent = (memtarget) ? fs_walk(memtarget, 0, "mem:") : 0;
    unsigned int memid = 0;
    unsigned int inode = 0;
    unsigned int i;

    for (i = 0; i < SPAWNNAMES && memparent && !memid; i++)
    {

        char name[SPAWNNAMESIZE];

        cstring_write_fmt(name, SPAWNNAMESIZE, 0, "spawn%u\\0", &i);

        memid = fs_create(memtarget, memparent, RECORD_TYPE_NORMAL, name, cstring_length(name));

    }

    if (memid)
    {

        if (copyfile(target, id, memtarget, memid))
            inode = call_spawn(memtarget, memid);

        fs_remove(memtarget, memparent, memid);

    }

    return inode;

}

unsigned int fs_spawn(char *path)
{

    unsigned int target = fs_auth(path);

    if (target)
    {

        unsigned int id = fs_walk(target, 0, path);
        unsigned int task = (id) ? spawn(target, id) : 0;

        if (task)
            fs_sendpwd(task, pwd);

        return task;

    }

    return 0;

}

unsigned int fs_spawn_command(char *name)
{

    char path[FS_PATHSIZE];
    unsigned int target;

    cstring_write_fmt(path, FS_PATHSIZE, 0, "initrd:bin/%s\\0", name);

    target = fs_spawn(path);

    if (!target)
    {

        cstring_write_fmt(path, FS_PATHSIZE, 0, "root:bin/%s\\0", name);

        target = fs_spawn(path);

    }

    return (target) ? target : fs_spawn(name);

}

