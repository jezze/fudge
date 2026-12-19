#include <fudge.h>
#include <abi.h>
#include "num.h"
#include "line.h"
#include "core.h"
#include "x86.h"


struct file
{

    unsigned int target;
    unsigned int parent;
    unsigned int id;

};

static struct message_path inpath;
static struct message_path outpath;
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

    return fs_write(outfile.target, outfile.id, buffer, count, offset);

}

void io_error(unsigned int line, char *message, char *text, unsigned int length)
{

    if (!text)
        text = "";

    if (line)
        channel_notify(source, MESSAGE_NOTIFY_ERROR, "%s:%u: %s%w\n", inpath, &line, message, text, &length);
    else
        channel_notify(source, MESSAGE_NOTIFY_ERROR, "%s: %s%w\n", inpath, message, text, &length);

}

static unsigned int isdirectory(unsigned int target, unsigned int id)
{

    struct record record;

    return fs_stat(target, id, &record) && record.type == RECORD_TYPE_DIRECTORY;

}

static struct file openfile(struct message_path *path)
{

    struct file file;

    file.target = path->target;
    file.parent = 0;
    file.id = path->id;

    if (file.id && isdirectory(file.target, file.id))
        file.id = 0;

    return file;

}

static struct file createfile(struct message_path *path)
{

    struct file file;
    char *name = path->path + fs_dirlength(path->path);

    file.target = path->target;
    file.parent = path->parent;
    file.id = (file.parent) ? path->id : 0;

    if (file.id && (isdirectory(file.target, file.id) || !fs_remove(file.target, file.parent, file.id)))
    {

        file.id = 0;

        return file;

    }

    file.id = (file.parent) ? fs_create(file.target, file.parent, RECORD_TYPE_NORMAL, name, cstring_length(name)) : 0;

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

    struct message_path *path = message_validate(MESSAGE_TYPE_PATH, message->data, message->length);

    if (!path)
        return;

    if (!paths)
        buffer_copy(&inpath, path, sizeof (struct message_path));
    else if (paths == 1)
        buffer_copy(&outpath, path, sizeof (struct message_path));

    paths++;

}

static void onterm(struct message *message)
{

    struct arch *arch = findarch(config_getstring("arch"));

    source = message->source;

    if (paths != 2)
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Usage: asm [-arch x86|x86_64] <input> <output>\n");

        return;

    }

    if (!arch)
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Unsupported architecture: %s\n", config_getstring("arch"));

        return;

    }

    infile = openfile(&inpath);

    if (!infile.id)
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "File not found: %s\n", inpath.path);

        return;

    }

    outfile = createfile(&outpath);

    if (!outfile.id)
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "File could not be created: %s\n", outpath.path);

        return;

    }

    if (core_run(arch))
        fs_remove(outfile.target, outfile.parent, outfile.id);

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_PATH, onpath);
    channel_bind(MESSAGE_TYPE_TERM, onterm);

}

