#include <fudge.h>
#include "config.h"

static char datas[CONFIG_DOCUMENTS][CONFIG_DATASIZE];
static struct mq_node nodes[CONFIG_DOCUMENTS][CONFIG_NODES];
static struct mq_document documents[CONFIG_DOCUMENTS];
static unsigned int current;
static char text[CONFIG_DATASIZE];
static unsigned int textcount;
static struct mq_node textnodes[CONFIG_NODES];
static struct mq_node updatenodes[CONFIG_NODES];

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

static unsigned int writepair(char *out, unsigned int count, struct mq_document *document, unsigned int id)
{

    struct mq_text key = mq_getkey(document, id);
    struct mq_text value = mq_getraw(document, id);

    return cstring_write_fmt(out, CONFIG_DATASIZE, count, "    %w: %w\n", key.start, &key.length, value.start, &value.length);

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

    /* the keys of an update replace those it names and the rest are kept */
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

    /* the previous config stays until a new one is complete, so strings handed out from it last one more update */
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

