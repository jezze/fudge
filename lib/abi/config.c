#include <fudge.h>
#include "config.h"

static char datas[CONFIG_DOCUMENTS][CONFIG_DATASIZE];
static struct mq_node nodes[CONFIG_DOCUMENTS][CONFIG_NODES];
static struct mq_document documents[CONFIG_DOCUMENTS];
static unsigned int current;

unsigned int config_store(void *data, unsigned int count)
{

    unsigned int next = (current + 1) % CONFIG_DOCUMENTS;
    struct mq_document *document = &documents[next];

    if (count >= CONFIG_DATASIZE)
        return 0;

    document->data = datas[next];
    document->count = buffer_write(document->data, CONFIG_DATASIZE, data, count, 0);
    document->nodes = nodes[next];
    document->maxnodes = CONFIG_NODES;

    datas[next][count] = '\0';

    /* only an object is a config; the previous one stays until a new one is complete, so strings handed out from it last one more update */
    if (!mq_parse(document) || !mq_istyped(document, 0, MQ_NODE_OBJECT))
        return 0;

    mq_terminate(document);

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

