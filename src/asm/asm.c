#include <fudge.h>
#include <abi.h>
#include "num.h"
#include "line.h"
#include "core.h"
#include "x86.h"

#define PATHSIZE                        1024

struct file
{

    unsigned int target;
    unsigned int parent;
    unsigned int id;

};

static char inpath[PATHSIZE];
static char outpath[PATHSIZE];
static unsigned int paths;
static unsigned int source;
static struct file infile;
static struct file outfile;

unsigned int io_read(void *buffer, unsigned int count, unsigned int offset)
{

    return fs_read(infile.target, infile.id, buffer, count, offset);

}

unsigned int io_write(void *buffer, unsigned int count, unsigned int offset)
{

    return fs_write_all(outfile.target, outfile.id, buffer, count, offset);

}

void io_error(unsigned int line, char *message, char *text, unsigned int length)
{

    if (!text)
        text = "";

    if (line)
        channel_send_fmt(source, MESSAGE_TYPE_ERROR, "%s:%u: %s%w\n", inpath, &line, message, text, &length);
    else
        channel_send_fmt(source, MESSAGE_TYPE_ERROR, "%s: %s%w\n", inpath, message, text, &length);

}

static unsigned int isdirectory(unsigned int target, unsigned int id)
{

    struct record record;

    return fs_stat(target, id, &record) && record.type == RECORD_TYPE_DIRECTORY;

}

static struct file openfile(char *path)
{

    struct file file;

    file.target = fs_auth(path);
    file.parent = 0;
    file.id = (file.target) ? fs_walk(file.target, 0, path) : 0;

    if (file.id && isdirectory(file.target, file.id))
        file.id = 0;

    return file;

}

static struct file createfile(char *path)
{

    struct file file;
    char *name = path + fs_dirlength(path);

    file.target = fs_auth(path);
    file.parent = (file.target) ? fs_walkparent(file.target, path) : 0;
    file.id = (file.parent) ? fs_walk(file.target, file.parent, name) : 0;

    if (file.id && (isdirectory(file.target, file.id) || !fs_remove(file.target, file.parent, file.id)))
    {

        file.id = 0;

        return file;

    }

    file.id = (file.parent) ? fs_create(file.target, file.parent, name, cstring_length(name)) : 0;

    return file;

}

static struct arch *findarch(char *name)
{

    if (cstring_match(name, x86_arch32()->name))
        return x86_arch32();

    if (cstring_match(name, x86_arch64()->name))
        return x86_arch64();

    return 0;

}

static void onpath(struct message *message)
{

    if (!paths)
        buffer_write(inpath, PATHSIZE, message->data, cstring_length_zero(message->data), 0);
    else if (paths == 1)
        buffer_write(outpath, PATHSIZE, message->data, cstring_length_zero(message->data), 0);

    paths++;

}

static void onterm(struct message *message)
{

    struct arch *arch = findarch(option_getstring("arch"));

    source = message->source;

    if (paths != 2)
    {

        channel_send_fmt(source, MESSAGE_TYPE_ERROR, "Usage: asm [-arch x86|x86_64] <input> <output>\n");

        return;

    }

    if (!arch)
    {

        channel_send_fmt(source, MESSAGE_TYPE_ERROR, "Unsupported architecture: %s\n", option_getstring("arch"));

        return;

    }

    infile = openfile(inpath);

    if (!infile.id)
    {

        channel_send_fmt(source, MESSAGE_TYPE_ERROR, "File not found: %s\n", inpath);

        return;

    }

    outfile = createfile(outpath);

    if (!outfile.id)
    {

        channel_send_fmt(source, MESSAGE_TYPE_ERROR, "File could not be created: %s\n", outpath);

        return;

    }

    if (core_run(arch))
        fs_remove(outfile.target, outfile.parent, outfile.id);

}

void init(void)
{

    option_add("arch", "x86_64");
    channel_bind(MESSAGE_TYPE_PATH, onpath);
    channel_bind(MESSAGE_TYPE_TERM, onterm);

}

