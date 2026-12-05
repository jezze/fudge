#include "buffer.h"
#include "cstring.h"
#include "mq.h"

struct parser
{

    struct mq_document *document;
    unsigned int pos;
    unsigned int failed;

};

static char peek(struct parser *parser)
{

    return (parser->pos < parser->document->count) ? parser->document->data[parser->pos] : '\0';

}

static unsigned int isseparator(char c)
{

    return c == ' ' || c == '\t' || c == '\n' || c == ',';

}

static unsigned int isscalarend(char c)
{

    return isseparator(c) || c == '}' || c == ']' || c == '\0';

}

static unsigned int iskeyend(char c)
{

    return c == ':' || c == '"' || c == '{' || c == '[' || isscalarend(c);

}

static void skipseparators(struct parser *parser)
{

    while (isseparator(peek(parser)))
        parser->pos++;

}

static unsigned int parsevalue(struct parser *parser, unsigned int parent, unsigned int depth);

static void parsechildren(struct parser *parser, unsigned int id, unsigned int depth, char end)
{

    struct mq_document *document = parser->document;
    unsigned int index = 0;

    parser->pos++;

    skipseparators(parser);

    while (!parser->failed && peek(parser) != end)
    {

        unsigned int key = parser->pos;
        unsigned int keylength = 0;
        unsigned int child;

        if (end == '}')
        {

            while (!iskeyend(peek(parser)))
                parser->pos++;

            keylength = parser->pos - key;

            if (peek(parser) != ':' || !keylength)
            {

                parser->failed = 1;

                return;

            }

            parser->pos++;

            skipseparators(parser);

        }

        child = parsevalue(parser, id, depth + 1);

        if (parser->failed)
            return;

        document->nodes[child].index = index++;
        document->nodes[child].key = key;
        document->nodes[child].keylength = keylength;

        skipseparators(parser);

    }

    parser->pos++;

}

static void parsescalar(struct parser *parser, struct mq_node *node)
{

    node->type = MQ_NODE_SCALAR;

    if (peek(parser) == '"')
    {

        node->quoted = 1;
        parser->pos++;

        while (peek(parser) != '"' && peek(parser) != '\0')
            parser->pos++;

        if (peek(parser) == '"')
            parser->pos++;
        else
            parser->failed = 1;

    }

    else
    {

        while (!isscalarend(peek(parser)) && peek(parser) != '"')
            parser->pos++;

        if (peek(parser) == '"')
            parser->failed = 1;

    }

}

static unsigned int parsevalue(struct parser *parser, unsigned int parent, unsigned int depth)
{

    struct mq_document *document = parser->document;
    unsigned int id = document->nnodes;
    struct mq_node *node;

    if (id >= document->maxnodes || depth >= MQ_DEPTH || isscalarend(peek(parser)))
    {

        parser->failed = 1;

        return MQ_NONE;

    }

    node = &document->nodes[id];
    node->parent = parent;
    node->index = 0;
    node->key = 0;
    node->keylength = 0;
    node->start = parser->pos;
    node->quoted = 0;
    document->nnodes++;

    if (peek(parser) == '{')
    {

        node->type = MQ_NODE_OBJECT;

        parsechildren(parser, id, depth, '}');

    }

    else if (peek(parser) == '[')
    {

        node->type = MQ_NODE_ARRAY;

        parsechildren(parser, id, depth, ']');

    }

    else
    {

        parsescalar(parser, node);

    }

    node->length = parser->pos - node->start;
    node->next = document->nnodes;

    return id;

}

static struct mq_text maketext(char *start, unsigned int length)
{

    struct mq_text text;

    text.start = start;
    text.length = length;

    return text;

}

static struct mq_text skip(struct mq_text text, unsigned int count)
{

    return maketext(text.start + count, text.length - count);

}

static unsigned int matchfilter(struct mq_document *document, unsigned int element, struct mq_text filter)
{

    unsigned int equal = buffer_findbyte(filter.start, filter.length, '=');
    unsigned int id = mq_findchild(document, element, maketext(filter.start, equal));

    return mq_istyped(document, id, MQ_NODE_SCALAR) && mq_matchtext(mq_gettext(document, id), skip(filter, equal + 1));

}

static unsigned int findbracket(struct mq_document *document, unsigned int parent, struct mq_text inner)
{

    unsigned int child;

    if (buffer_findbyte(inner.start, inner.length, '=') == inner.length)
        return mq_getchild(document, parent, cstring_read_value(inner.start, inner.length, 10));

    if (!mq_istyped(document, parent, MQ_NODE_ARRAY))
        return MQ_NONE;

    for (child = parent + 1; child < document->nodes[parent].next; child = document->nodes[child].next)
    {

        if (matchfilter(document, child, inner))
            return child;

    }

    return MQ_NONE;

}

struct mq_text mq_maketext(char *string)
{

    return maketext(string, cstring_length(string));

}

struct mq_text mq_gettext(struct mq_document *document, unsigned int id)
{

    struct mq_node *node = &document->nodes[id];

    return maketext(document->data + node->start + node->quoted, node->length - node->quoted * 2);

}

struct mq_text mq_getraw(struct mq_document *document, unsigned int id)
{

    struct mq_node *node = &document->nodes[id];

    return maketext(document->data + node->start, node->length);

}

struct mq_text mq_getkey(struct mq_document *document, unsigned int id)
{

    struct mq_node *node = &document->nodes[id];

    return maketext(document->data + node->key, node->keylength);

}

unsigned int mq_matchtext(struct mq_text a, struct mq_text b)
{

    return a.length == b.length && buffer_match(a.start, b.start, a.length);

}

unsigned int mq_istyped(struct mq_document *document, unsigned int id, unsigned int type)
{

    return id < document->nnodes && document->nodes[id].type == type;

}

unsigned int mq_findchild(struct mq_document *document, unsigned int parent, struct mq_text key)
{

    unsigned int child;

    if (!mq_istyped(document, parent, MQ_NODE_OBJECT))
        return MQ_NONE;

    for (child = parent + 1; child < document->nodes[parent].next; child = document->nodes[child].next)
    {

        if (mq_matchtext(mq_getkey(document, child), key))
            return child;

    }

    return MQ_NONE;

}

unsigned int mq_getchild(struct mq_document *document, unsigned int parent, unsigned int index)
{

    unsigned int child;

    if (!mq_istyped(document, parent, MQ_NODE_OBJECT) && !mq_istyped(document, parent, MQ_NODE_ARRAY))
        return MQ_NONE;

    for (child = parent + 1; child < document->nodes[parent].next; child = document->nodes[child].next)
    {

        if (!index--)
            return child;

    }

    return MQ_NONE;

}

unsigned int mq_find(struct mq_document *document, char *path)
{

    struct mq_text rest = mq_maketext(path);
    unsigned int id = (document->nnodes) ? 0 : MQ_NONE;

    /* keys split by dots, [n] for the nth element, [key=value] for the first element that has it */
    while (rest.length && id != MQ_NONE)
    {

        if (buffer_match(rest.start, ".", 1))
        {

            rest = skip(rest, 1);

        }

        else if (buffer_match(rest.start, "[", 1))
        {

            unsigned int close = buffer_findbyte(rest.start, rest.length, ']');

            if (close == rest.length)
                return MQ_NONE;

            id = findbracket(document, id, maketext(rest.start + 1, close - 1));
            rest = skip(rest, close + 1);

        }

        else
        {

            unsigned int dot = buffer_findbyte(rest.start, rest.length, '.');
            unsigned int bracket = buffer_findbyte(rest.start, rest.length, '[');
            unsigned int length = (dot < bracket) ? dot : bracket;

            id = mq_findchild(document, id, maketext(rest.start, length));
            rest = skip(rest, length);

        }

    }

    return id;

}

unsigned int mq_parse(struct mq_document *document)
{

    struct parser parser;

    parser.document = document;
    parser.pos = 0;
    parser.failed = 0;
    document->nnodes = 0;

    skipseparators(&parser);
    parsevalue(&parser, MQ_NONE, 0);
    skipseparators(&parser);

    return !parser.failed && parser.pos == document->count;

}

void mq_terminate(struct mq_document *document)
{

    unsigned int i;

    /* every key and scalar ends in a zero after this, so their texts work as strings; the data is no longer a document */
    for (i = 0; i < document->nnodes; i++)
    {

        struct mq_node *node = &document->nodes[i];

        if (node->keylength)
            document->data[node->key + node->keylength] = '\0';

        if (node->type == MQ_NODE_SCALAR)
            document->data[node->start + node->length - node->quoted] = '\0';

    }

}

