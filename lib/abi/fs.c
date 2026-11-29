#include <fudge.h>
#include "call.h"
#include "channel.h"
#include "page.h"
#include "fs.h"

#define SPAWNNAMES                      64
#define SPAWNCHUNK                      (MESSAGE_SIZE - sizeof (struct message_writerequest))
#define SPAWNNAMESIZE                   32
#define FS_NAMESIZE                     32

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

unsigned int fs_create(unsigned int target, unsigned int parent, void *buffer, unsigned int count)
{

    struct {struct message_createrequest request; char name[RECORD_NAMESIZE];} message;
    struct message_createresponse response;

    if (count > RECORD_NAMESIZE)
        return channel_toolong();

    buffer_clear(&message, sizeof (message));
    buffer_copy(message.name, buffer, count);

    message.request.parent = parent;
    message.request.count = count;

    return (channel_request(target, MESSAGE_TYPE_CREATEREQUEST, sizeof (message), &message, MESSAGE_TYPE_CREATERESPONSE, sizeof (struct message_createresponse), &response)) ? response.id : 0;

}

unsigned int fs_canonical(char *out, unsigned int size, char *path)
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

unsigned int fs_absolute(char *out, unsigned int size, char *pwd, char *path)
{

    char full[1024];
    unsigned int service = buffer_eachbyte(pwd, cstring_length(pwd), ':', 0);

    if (buffer_eachbyte(path, cstring_length(path), ':', 0))
        cstring_write_fmt(full, 1024, 0, "%s\\0", path);
    else if (path[0] == '/')
        cstring_write_fmt(full, 1024, 0, "%w%s\\0", pwd, &service, path);
    else
        cstring_write_fmt(full, 1024, 0, "%s%s\\0", pwd, path);

    return fs_canonical(out, size, full);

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
    void *page = page_alloc();
    unsigned int total = 0;

    request.id = id;
    request.offset = offset;
    request.count = count;
    request.flags = 0;
    request.page = page_hand(page, target);

    /* the reader brings the page, so it counts against the reader and the reader sleeps for one at its limit; the service fills it and gives it back as the reply */
    if (request.page)
        total = channel_request(target, MESSAGE_TYPE_READREQUEST, sizeof (struct message_readrequest), &request, MESSAGE_TYPE_DATA, count, buffer);

    /* a page that came back as the reply is freed already; one that did not is still this task's unless a task took it */
    page_free(page);

    return total;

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

unsigned int fs_read_each(unsigned int source, char *path, void (*each)(unsigned int source, struct message *message))
{

    unsigned int target = fs_auth(path);
    unsigned int id = (target) ? fs_walk(target, 0, path) : 0;
    struct record record;
    struct message message;
    unsigned int offset = 0;
    unsigned int count;
    void *data;

    if (!target)
    {

        channel_send_fmt(source, MESSAGE_TYPE_ERROR, "Service not found: %s\n", path);

        return 0;

    }

    if (!id)
    {

        channel_send_fmt(source, MESSAGE_TYPE_ERROR, "Path not found: %s\n", path);

        return 0;

    }

    if (fs_stat(target, id, &record) && record.type == RECORD_TYPE_DIRECTORY)
    {

        channel_send_fmt(source, MESSAGE_TYPE_ERROR, "Not a file: %s\n", path);

        return 0;

    }

    data = page_alloc();

    /* each piece is handed over as data from the file, in a page of this task's that it may read but not keep */
    while ((count = fs_read(target, id, data, PAGE_SIZE, offset)))
    {

        message_init(&message, MESSAGE_TYPE_DATA, target, count, data);

        message.page = 0;
        offset += count;

        each(source, &message);

    }

    page_free(data);

    return 1;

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
    struct message_statresponse *response;

    request.id = id;
    response = message_validate(MESSAGE_TYPE_STATRESPONSE, data, channel_request(target, MESSAGE_TYPE_STATREQUEST, sizeof (struct message_statrequest), &request, MESSAGE_TYPE_STATRESPONSE, MESSAGE_SIZE, data));

    if (!response || response->count > sizeof (struct record))
        return 0;

    buffer_copy(record, response + 1, response->count);

    return response->count;

}

unsigned int fs_walk(unsigned int target, unsigned int parent, char *path)
{

    struct {struct message_walkrequest request; char path[MESSAGE_PATHSIZE];} message;
    struct message_walkresponse response;

    /* TODO: Handle this stuff better */
    path += buffer_eachbyte(path, cstring_length(path), ':', 0);

    if (cstring_length(path) > MESSAGE_PATHSIZE)
        return channel_toolong();

    buffer_clear(&message, sizeof (message));
    buffer_copy(message.path, path, cstring_length(path));

    message.request.parent = parent;
    message.request.length = cstring_length(path);

    return (channel_request(target, MESSAGE_TYPE_WALKREQUEST, sizeof (message), &message, MESSAGE_TYPE_WALKRESPONSE, sizeof (struct message_walkresponse), &response)) ? response.id : 0;

}

unsigned int fs_walkparent(unsigned int target, char *path)
{

    unsigned int length = fs_dirlength(path);

    if (length < 1024)
    {

        char directory[1024];

        buffer_write(directory, 1024, path, length, 0);

        directory[length] = '\0';

        return fs_walk(target, 0, directory);

    }

    return 0;

}

unsigned int fs_write(unsigned int target, unsigned int id, void *buffer, unsigned int count, unsigned int offset)
{

    /* the data goes in a page the request names; the writer keeps the page and frees it once answered */
    struct message_writerequest request;
    struct message_writeresponse response;
    void *page = page_alloc();
    unsigned int written = 0;

    request.id = id;
    request.offset = offset;
    request.count = (count < PAGE_SIZE) ? count : PAGE_SIZE;
    request.page = page_number(page);

    buffer_copy(page, buffer, request.count);

    if (channel_request(target, MESSAGE_TYPE_WRITEREQUEST, sizeof (struct message_writerequest), &request, MESSAGE_TYPE_WRITERESPONSE, sizeof (struct message_writeresponse), &response))
        written = response.count;

    page_free(page);

    return written;

}

unsigned int fs_write_all(unsigned int target, unsigned int id, void *buffer, unsigned int count, unsigned int offset)
{

    unsigned char *b = buffer;
    unsigned int c = 0;

    while (c < count)
    {

        unsigned int written = fs_write(target, id, b + c, count - c, offset + c);

        if (!written)
            break;

        c += written;

    }

    return c;

}

static unsigned int copyfile(unsigned int target, unsigned int id, unsigned int memtarget, unsigned int memid)
{

    char buffer[SPAWNCHUNK];
    unsigned int offset = 0;
    unsigned int count;

    while ((count = fs_read(target, id, buffer, SPAWNCHUNK, offset)))
    {

        if (fs_write_all(memtarget, memid, buffer, count, offset) != count)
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

        memid = fs_create(memtarget, memparent, name, cstring_length(name));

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

        if (id)
            return spawn(target, id);

    }

    return 0;

}

unsigned int fs_spawn_relative(char *path, char *parent)
{

    unsigned int target = fs_auth(parent);

    if (target)
    {

        unsigned int id = fs_walk(target, fs_walk(target, 0, parent), path);

        if (id)
            return spawn(target, id);

    }

    return 0;

}

