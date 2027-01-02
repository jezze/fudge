#include <fudge.h>
#include <abi.h>
#include "num.h"
#include "line.h"
#include "core.h"
#include "aarch64.h"
#include "arm.h"
#include "m68k.h"
#include "riscv.h"
#include "x86.h"

#define ARCHS                           7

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
static struct arch *(*archs[ARCHS])(void) = {aarch64_arch, arm_arch, m68k_arch, riscv_arch32, riscv_arch64, x86_arch32, x86_arch64};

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
        channel_notify(source, MESSAGE_NOTIFY_ERROR, "%s:%u: %s%w\n", inpath.path, &line, message, text, &length);
    else
        channel_notify(source, MESSAGE_NOTIFY_ERROR, "%s: %s%w\n", inpath.path, message, text, &length);

}

static unsigned int isdirectory(unsigned int target, unsigned int id)
{

    struct record record;

    return fs_stat(target, id, &record) && record.type == RECORD_TYPE_DIRECTORY;

}

static void openfile(struct file *file, struct message_path *path)
{

    file->target = path->target;
    file->parent = 0;
    file->id = (path->id && !isdirectory(path->target, path->id)) ? path->id : 0;

}

static void createfile(struct file *file, struct message_path *path)
{

    char *name = path->path + fs_dirlength(path->path);

    file->target = path->target;
    file->parent = path->parent;
    file->id = path->id;

    if (file->id && (isdirectory(file->target, file->id) || !fs_remove(file->target, file->parent, file->id)))
        file->id = 0;
    else
        file->id = (file->parent) ? fs_create(file->target, file->parent, RECORD_TYPE_NORMAL, name, cstring_length(name)) : 0;

}

static unsigned int resolveoutput(struct message_path *path)
{

    if (fs_absolute(path->path, MESSAGE_PATHSIZE, fs_getpwd(), config_getstring("output")) < MESSAGE_PATHSIZE - 1)
    {

        path->target = fs_auth(path->path);
        path->parent = (path->target) ? fs_walkparent(path->target, path->path) : 0;
        path->id = (path->target) ? fs_walk(path->target, 0, path->path) : 0;

    }

    else
    {

        return 0;

    }

    return 1;

}

static struct arch *findarch(char *name)
{

    unsigned int i;

    for (i = 0; i < ARCHS; i++)
    {

        struct arch *arch = archs[i]();

        if (cstring_match(name, arch->name))
            return arch;

    }

    return 0;

}

static void onpath(struct message *message)
{

    struct message_path *path = message_validate(message);

    if (path)
    {

        if (!paths)
            buffer_copy(&inpath, path, sizeof (struct message_path));

        paths++;

    }

}

static void onterm(struct message *message)
{

    struct arch *arch = findarch(config_getstring("arch"));

    source = message->source;

    if (paths == 1 && cstring_length(config_getstring("output")))
    {

        if (arch)
        {

            openfile(&infile, &inpath);

            if (infile.id)
            {

                if (resolveoutput(&outpath))
                {

                    createfile(&outfile, &outpath);

                    if (outfile.id)
                    {

                        if (core_run(arch))
                            fs_remove(outfile.target, outfile.parent, outfile.id);

                    }

                    else
                    {

                        channel_notify(source, MESSAGE_NOTIFY_ERROR, "File could not be created: %s\n", outpath.path);

                    }

                }

                else
                {

                    channel_notify(source, MESSAGE_NOTIFY_ERROR, "Path too long: %s\n", config_getstring("output"));

                }

            }

            else
            {

                channel_notify(source, MESSAGE_NOTIFY_ERROR, "File not found: %s\n", inpath.path);

            }

        }

        else
        {

            channel_notify(source, MESSAGE_NOTIFY_ERROR, "Unsupported architecture: %s\n", config_getstring("arch"));

        }

    }

    else
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Usage: asm [-arch aarch64|arm|m68k|riscv32|riscv64|x86|x86_64] -output <file> <input>\n");

    }

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_PATH, onpath);
    channel_bind(MESSAGE_TYPE_TERM, onterm);

}

