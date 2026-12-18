#include <fudge.h>
#include "channel.h"
#include "fs.h"
#include "config.h"

static char datas[CONFIG_DOCUMENTS][CONFIG_DATASIZE];
static struct mq_node nodes[CONFIG_DOCUMENTS][CONFIG_NODES];
static struct mq_document documents[CONFIG_DOCUMENTS];
static unsigned int current;
static char text[CONFIG_DATASIZE];
static unsigned int textcount;
static struct mq_node textnodes[CONFIG_NODES];
static struct mq_node updatenodes[CONFIG_NODES];
static char schemadata[CONFIG_DATASIZE];
static struct mq_node schemanodes[CONFIG_NODES];
static char saveddata[CONFIG_DATASIZE];

static unsigned int parse(struct mq_document *document, char *data, unsigned int count, struct mq_node *nodes)
{

    document->data = data;
    document->count = count;
    document->nodes = nodes;
    document->maxnodes = CONFIG_NODES;

    if (mq_parse(document) && mq_istyped(document, 0, MQ_NODE_OBJECT))
        return 1;

    document->nnodes = 0;

    return 0;

}

static unsigned int readpath(char *prefix, char *program, char *suffix, char *buffer)
{

    char path[CONFIG_PATHSIZE];
    unsigned int target;
    unsigned int id;

    cstring_write_fmt(path, CONFIG_PATHSIZE, 0, "%s%s%s\\0", prefix, program + fs_dirlength(program), suffix);

    target = fs_auth(path);
    id = (target) ? fs_walk(target, 0, path) : 0;

    return (id) ? fs_read_full(target, id, buffer, CONFIG_DATASIZE, 0) : 0;

}

static unsigned int readfile(char *program, char *suffix, char *buffer)
{

    unsigned int count = readpath("initrd:data/config/", program, suffix, buffer);

    return (count) ? count : readpath(CONFIG_ROOTPATH, program, suffix, buffer);

}

static unsigned int readstate(char *program, char *buffer)
{

    char path[CONFIG_PATHSIZE];

    cstring_write_fmt(path, CONFIG_PATHSIZE, 0, "%s%s.mq\\0", CONFIG_STATEPATH, program + fs_dirlength(program));

    return fs_read_path(path, buffer, CONFIG_DATASIZE);

}

static unsigned int writepair(char *out, unsigned int count, struct mq_document *document, unsigned int id)
{

    struct mq_text key = mq_getkey(document, id);
    struct mq_text value = mq_getraw(document, id);

    return cstring_write_fmt(out, CONFIG_DATASIZE, count, "    %w %w\n", key.start, &key.length, value.start, &value.length);

}

unsigned int config_store(void *data, unsigned int count)
{

    unsigned int next = (current + 1) % CONFIG_DOCUMENTS;
    char *out = datas[next];
    struct mq_document update;
    struct mq_document base;
    unsigned int total;
    unsigned int child;
    unsigned int i;

    if (!parse(&update, data, count, updatenodes))
        return 0;

    parse(&base, text, textcount, textnodes);

    total = cstring_write_fmt(out, CONFIG_DATASIZE, 0, "{\n");

    for (i = 0; (child = mq_getchild(&base, 0, i)) != MQ_NONE; i++)
    {

        unsigned int changed = mq_findchild(&update, 0, mq_getkey(&base, child));

        total += (changed != MQ_NONE) ? writepair(out, total, &update, changed) : writepair(out, total, &base, child);

    }

    for (i = 0; (child = mq_getchild(&update, 0, i)) != MQ_NONE; i++)
    {

        if (mq_findchild(&base, 0, mq_getkey(&update, child)) == MQ_NONE)
            total += writepair(out, total, &update, child);

    }

    total += cstring_write_fmt(out, CONFIG_DATASIZE, total, "}\n");

    if (total >= CONFIG_DATASIZE - 1 || !parse(&documents[next], out, total, nodes[next]))
        return 0;

    textcount = buffer_write(text, CONFIG_DATASIZE, out, total, 0);
    datas[next][total] = '\0';

    mq_terminate(&documents[next]);

    current = next;

    return 1;

}

char *config_getstring(char *path)
{

    struct mq_document *document = &documents[current];
    unsigned int id = mq_find(document, path);

    return (mq_istyped(document, id, MQ_NODE_SCALAR)) ? mq_gettext(document, id).start : "";

}

unsigned int config_getdecimal(char *path)
{

    char *value = config_getstring(path);

    return cstring_read_value(value, cstring_length(value), 10);

}

static unsigned int readschema(struct mq_document *schema, char *program)
{

    unsigned int count = readfile(program, ".mqs", schemadata);

    return count < CONFIG_DATASIZE && parse(schema, schemadata, count, schemanodes);

}

static struct mq_text getvalue(struct mq_document *schema, unsigned int parent, char *key)
{

    unsigned int id = mq_findchild(schema, parent, mq_maketext(key));

    return (mq_istyped(schema, id, MQ_NODE_SCALAR)) ? mq_gettext(schema, id) : mq_maketext("");

}

static struct mq_text getoption(struct mq_document *schema, unsigned int field)
{

    struct mq_text path = getvalue(schema, field, "path");

    if (mq_findchild(schema, field, mq_maketext("fields")) != MQ_NONE || mq_findchild(schema, field, mq_maketext("columns")) != MQ_NONE || buffer_findbyte(path.start, path.length, '.') < path.length)
        return mq_maketext("");

    return path;

}

static unsigned int getfield(struct mq_document *schema, unsigned int index)
{

    unsigned int sections = mq_find(schema, "sections");
    unsigned int section;
    unsigned int i;

    for (i = 0; (section = mq_getchild(schema, sections, i)) != MQ_NONE; i++)
    {

        unsigned int fields = mq_findchild(schema, section, mq_maketext("fields"));
        unsigned int count = 0;

        while (mq_getchild(schema, fields, count) != MQ_NONE)
            count++;

        if (index < count)
            return mq_getchild(schema, fields, index);

        index -= count;

    }

    return MQ_NONE;

}

static struct mq_text getname(struct mq_document *schema, unsigned int index)
{

    unsigned int defaults = mq_find(schema, "defaults");
    unsigned int count = 0;
    unsigned int field;
    struct mq_text path;

    if (index == 0)
        return mq_maketext("help");

    if (index == 1)
        return mq_maketext("pwd");

    index -= 2;

    while (mq_getchild(schema, defaults, count) != MQ_NONE)
        count++;

    if (index < count)
        return mq_getkey(schema, mq_getchild(schema, defaults, index));

    field = getfield(schema, index - count);

    if (field == MQ_NONE)
    {

        path.start = 0;
        path.length = 0;

        return path;

    }

    path = getoption(schema, field);

    return (mq_findchild(schema, defaults, path) != MQ_NONE) ? mq_maketext("") : path;

}

unsigned int config_findoption(char *program, char *prefix, char *out, unsigned int size)
{

    struct mq_document schema;
    struct mq_text name;
    unsigned int length = cstring_length(prefix);
    unsigned int matches = 0;
    unsigned int count = 0;
    unsigned int i;

    readschema(&schema, program);

    for (i = 0; (name = getname(&schema, i)).start; i++)
    {

        if (name.length < length || !buffer_match(name.start, prefix, length))
            continue;

        if (name.length == length)
        {

            cstring_write_fmt(out, size, 0, "%w\\0", name.start, &name.length);

            return 1;

        }

        count += cstring_write_fmt(out, size - 1, count, (matches) ? ", %w" : "%w", name.start, &name.length);
        matches++;

    }

    cstring_write_fmt(out, size, count, "\\0");

    return matches;

}

unsigned int config_writeusage(char *program, char *out, unsigned int size)
{

    char *name = program + fs_dirlength(program);
    struct mq_document schema;
    unsigned int defaults;
    unsigned int header;
    unsigned int count;
    unsigned int option;
    unsigned int field;
    unsigned int i;

    if (!readschema(&schema, program))
        return cstring_write_fmt(out, size, 0, "No options for %s\n", name);

    header = cstring_write_fmt(out, size, 0, "Options for %s:\n", name);
    count = header;
    defaults = mq_find(&schema, "defaults");

    for (i = 0; (option = mq_getchild(&schema, defaults, i)) != MQ_NONE; i++)
    {

        struct mq_text key = mq_getkey(&schema, option);
        struct mq_text value = mq_getraw(&schema, option);

        count += cstring_write_fmt(out, size, count, "  -%w %w\n", key.start, &key.length, value.start, &value.length);

    }

    for (i = 0; (field = getfield(&schema, i)) != MQ_NONE; i++)
    {

        struct mq_text path = getoption(&schema, field);
        struct mq_text fallback = getvalue(&schema, field, "default");
        unsigned int options = mq_findchild(&schema, field, mq_maketext("options"));
        unsigned int j;

        if (!path.length || mq_findchild(&schema, defaults, path) != MQ_NONE)
            continue;

        count += cstring_write_fmt(out, size, count, "  -%w \"%w\"", path.start, &path.length, fallback.start, &fallback.length);

        for (j = 0; (option = mq_getchild(&schema, options, j)) != MQ_NONE; j++)
        {

            struct mq_text value = getvalue(&schema, option, "value");

            count += cstring_write_fmt(out, size, count, (j) ? ", %w" : " (%w", value.start, &value.length);

        }

        count += cstring_write_fmt(out, size, count, (j) ? ")\n" : "\n");

    }

    return (count > header) ? count : cstring_write_fmt(out, size, 0, "No options for %s\n", name);

}

unsigned int config_load(unsigned int target, char *program)
{

    struct mq_document schema;
    unsigned int count;
    unsigned int defaults;
    struct mq_text text;

    if (!readschema(&schema, program))
        return 0;

    defaults = mq_find(&schema, "defaults");

    if (!mq_istyped(&schema, defaults, MQ_NODE_OBJECT))
        return 0;

    text = mq_getraw(&schema, defaults);

    channel_send(target, MESSAGE_TYPE_CONFIG, text.length, text.start);

    count = readstate(program, saveddata);

    if (!count)
        count = readfile(program, ".mq", saveddata);

    if (count && count < CONFIG_DATASIZE)
        channel_send(target, MESSAGE_TYPE_CONFIG, count, saveddata);

    return 1;

}

unsigned int config_spawn(char *path)
{

    unsigned int target = fs_spawn(path);

    if (target)
        config_load(target, path);

    return target;

}

