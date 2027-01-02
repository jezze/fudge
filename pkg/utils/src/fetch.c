#include <fudge.h>
#include <abi.h>
#include <bearssl.h>

#define HEADSIZE                        0x2000
#define PROGRESSSTEPS                   32
#define HEXSIZE                         (br_sha256_SIZE * 2)

static char head[HEADSIZE];
static unsigned int headcount;
static unsigned int headlength;
static br_sha256_context sum;
static unsigned int target;
static unsigned int parent;
static unsigned int id;
static unsigned int offset;
static unsigned int requester;
static unsigned int progressnext;

static unsigned int matchname(char *line, char *name)
{

    unsigned int i;

    for (i = 0; name[i]; i++)
    {

        char c = (line[i] >= 'A' && line[i] <= 'Z') ? line[i] + 'a' - 'A' : line[i];

        if (c != name[i])
            return 0;

    }

    return 1;

}

static char *findheader(char *name)
{

    unsigned int length = cstring_length(name);
    unsigned int i;

    for (i = 0; i + length < headlength; i++)
    {

        if (head[i] == '\n' && matchname(head + i + 1, name))
        {

            i += length + 1;

            while (head[i] == ' ' || head[i] == '\t')
                i++;

            return head + i;

        }

    }

    return 0;

}

static unsigned int findbody(void)
{

    unsigned int i;

    for (i = 4; i <= headcount; i++)
    {

        if (buffer_match(head + i - 4, "\r\n\r\n", 4))
            return i;

    }

    return 0;

}

static unsigned int hassize(unsigned int size)
{

    char *length = findheader("content-length:");

    if (cstring_length(config_getstring("size")) && size != config_getdecimal("size"))
        return 0;

    return !length || size == cstring_read_value(length, buffer_findbyte(length, head + headlength - length, '\r'), 10);

}

static unsigned int hashash(void)
{

    char *hash = config_getstring("sha256");
    unsigned char digest[br_sha256_SIZE];
    char hex[HEXSIZE];
    unsigned int i;

    br_sha256_out(&sum, digest);

    for (i = 0; i < br_sha256_SIZE; i++)
        cstring_write_value(hex, HEXSIZE, digest[i], 16, 2, i * 2);

    return !cstring_length(hash) || (cstring_length(hash) == HEXSIZE && buffer_match(hash, hex, HEXSIZE));

}

static char *createfile(char *path)
{

    char *name = path + fs_dirlength(path);

    target = fs_auth(path);
    parent = (target) ? fs_walkparent(target, path) : 0;
    id = (parent) ? fs_walk(target, 0, path) : 0;

    if (id && !fs_remove(target, parent, id))
        parent = 0;

    id = (parent && cstring_length(name)) ? fs_create(target, parent, RECORD_TYPE_NORMAL, name, cstring_length(name)) : 0;

    return (id) ? 0 : "file could not be created";

}

static void showprogress(void)
{

    unsigned int total = config_getdecimal("size");

    if (cstring_length(config_getstring("progress")) && (offset >= progressnext || offset == total))
    {

        channel_send_fmt(requester, MESSAGE_TYPE_DATA, "written count \"%u\" total \"%u\"\n", &offset, &total);

        progressnext = offset + total / PROGRESSSTEPS;

    }

}

static char *store(void *data, unsigned int count)
{

    unsigned int written = fs_write(target, id, data, count, offset);

    br_sha256_update(&sum, data, count);

    offset += written;

    showprogress();

    return (written == count) ? 0 : "file could not be written";

}

static char *readhead(char *path)
{

    if (headcount < 12 || !buffer_match(head, "HTTP/1.", 7))
        return "not an HTTP response";

    if (!buffer_match(head + 8, " 200", 4))
        return "not found or moved";

    if (findheader("transfer-encoding:"))
        return "encoding not supported";

    return createfile(path);

}

static char *receive(char *path, void *data, unsigned int count)
{

    char *failed = 0;

    if (headlength)
    {

        failed = store(data, count);

    }

    else
    {

        unsigned int before = headcount;

        headcount += buffer_write(head, HEADSIZE, data, count, headcount);
        headlength = findbody();

        if (headlength)
        {

            unsigned int used = headlength - before;

            failed = readhead(path);

            if (!failed && count > used)
                failed = store((char *)data + used, count - used);

        }

        else if (headcount == HEADSIZE)
        {

            failed = "headers too long";

        }

    }

    return failed;

}

static char *fetch(char *url, char *path)
{

    char *failed = "webc could not be started";
    unsigned int webc = config_spawn("initrd:bin/webc");

    if (webc)
    {

        struct message *message;

        failed = 0;

        channel_send_fmt(webc, MESSAGE_TYPE_CONFIG, "{ url \"%s\" }", url);
        channel_send(webc, MESSAGE_TYPE_MAIN, 0, 0);
        channel_send(webc, MESSAGE_TYPE_TERM, 0, 0);

        while (!failed && (message = channel_poll(webc, MESSAGE_TYPE_DATA)))
            failed = receive(path, message->data, message->length);

        if (failed)
            channel_send(webc, MESSAGE_TYPE_INTERRUPT, 0, 0);
        else if (!headlength)
            failed = "no response";
        else if (!hassize(offset))
            failed = "wrong size";
        else if (!hashash())
            failed = "wrong sha256";

        if (failed && id)
            fs_remove(target, parent, id);

    }

    return failed;

}

static void onmain(struct message *message)
{

    char *url = config_getstring("url");
    char *output = config_getstring("output");

    if (cstring_length(url) && cstring_length(output))
    {

        char path[MESSAGE_PATHSIZE];

        if (fs_absolute(path, MESSAGE_PATHSIZE, fs_getpwd(), output) < MESSAGE_PATHSIZE - 1)
        {

            char *failed;

            requester = message->source;
            failed = fetch(url, path);

            if (failed)
                channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Could not fetch %s (%s)\n", url, failed);

        }

        else
        {

            channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Path too long\n");

        }

    }

    else
    {

        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Usage: fetch -url <url> -output <path> [-size <bytes>] [-sha256 <hash>]\n");

    }

}

void init(void)
{

    br_sha256_init(&sum);
    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

