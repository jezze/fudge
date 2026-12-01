#include <fudge.h>
#include <abi.h>
#include "kv.h"

#define INPUT_SIZE                      0x10000
#define NUM_NODES                       2048
#define NUM_DEPTH                       16
#define NUM_WIDGETS                     256
#define LABEL_SIZE                      256
#define VALUE_SIZE                      256
#define NODE_OBJECT                     1
#define NODE_ARRAY                      2
#define NODE_SCALAR                     3
#define NODE_NONE                       NUM_NODES

struct node
{

    unsigned int type;
    unsigned int parent;
    unsigned int index;
    unsigned int key;
    unsigned int keylength;
    unsigned int start;
    unsigned int length;
    unsigned int quoted;
    unsigned int next;

};

struct parser
{

    unsigned int pos;
    unsigned int failed;

};

struct page
{

    unsigned int wanted;
    unsigned int current;
    unsigned int used;

};

static char data[INPUT_SIZE];
static unsigned int datacount;
static struct node nodes[NUM_NODES];
static unsigned int nnodes;
static unsigned int loaded;
static char filepath[256];
static char out[MESSAGE_SIZE];
static unsigned int outcount;
static unsigned int wm;
static unsigned int page;

static char peek(struct parser *parser)
{

    return (parser->pos < datacount) ? data[parser->pos] : '\0';

}

static unsigned int isseparator(char c)
{

    return c == ' ' || c == '\t' || c == '\n' || c == ',';

}

static unsigned int isscalarend(char c)
{

    return isseparator(c) || c == '}' || c == ']' || c == '\0';

}

static void skipseparators(struct parser *parser)
{

    while (isseparator(peek(parser)))
        parser->pos++;

}

static unsigned int iskeyend(char c)
{

    return c == ':' || c == '"' || c == '{' || c == '[' || isscalarend(c);

}

static unsigned int parsevalue(struct parser *parser, unsigned int parent, unsigned int depth);

static void parsechildren(struct parser *parser, unsigned int id, unsigned int depth, char end)
{

    unsigned int index = 0;

    parser->pos++;

    skipseparators(parser);

    while (!parser->failed && peek(parser) != end)
    {

        unsigned int key = parser->pos;
        unsigned int child;

        if (end == '}')
        {

            while (!iskeyend(peek(parser)))
                parser->pos++;

            if (peek(parser) != ':' || parser->pos == key)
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

        nodes[child].index = index++;

        if (end == '}')
        {

            nodes[child].key = key;
            nodes[child].keylength = buffer_findbyte(data + key, datacount - key, ':');

        }

        skipseparators(parser);

    }

    parser->pos++;

}

static void parsescalar(struct parser *parser, struct node *node)
{

    node->type = NODE_SCALAR;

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

    unsigned int id = nnodes;
    struct node *node;

    if (id >= NUM_NODES || depth >= NUM_DEPTH || isscalarend(peek(parser)))
    {

        parser->failed = 1;

        return NODE_NONE;

    }

    node = &nodes[id];
    node->parent = parent;
    node->index = 0;
    node->key = 0;
    node->keylength = 0;
    node->start = parser->pos;
    node->quoted = 0;
    nnodes++;

    if (peek(parser) == '{')
    {

        node->type = NODE_OBJECT;

        parsechildren(parser, id, depth, '}');

    }

    else if (peek(parser) == '[')
    {

        node->type = NODE_ARRAY;

        parsechildren(parser, id, depth, ']');

    }

    else
    {

        parsescalar(parser, node);

    }

    node->length = parser->pos - node->start;
    node->next = nnodes;

    return id;

}

static unsigned int parse(void)
{

    struct parser parser;

    parser.pos = 0;
    parser.failed = 0;
    nnodes = 0;

    skipseparators(&parser);
    parsevalue(&parser, NODE_NONE, 0);
    skipseparators(&parser);

    return !parser.failed && parser.pos == datacount;

}

static char *load(void)
{

    unsigned int target = fs_auth(filepath);
    unsigned int id = (target) ? fs_walk(target, 0, filepath) : 0;

    if (!id)
        return "Could not open file";

    datacount = fs_read_full(target, id, data, INPUT_SIZE, 0);

    if (datacount == INPUT_SIZE)
        return "File is too large";

    if (!parse())
        return "File could not be parsed";

    return 0;

}

static unsigned int savefile(char *path, char *buffer, unsigned int count)
{

    unsigned int target = fs_auth(path);
    unsigned int parent = (target) ? fs_walkparent(target, path) : 0;
    unsigned int id = (parent) ? fs_walk(target, 0, path) : 0;

    if (parent && (!id || fs_remove(target, parent, id)))
    {

        char *name = path + fs_dirlength(path);

        id = fs_create(target, parent, name, cstring_length(name));

        return id && fs_write_all(target, id, buffer, count, 0) == count;

    }

    return 0;

}

static unsigned int needsquotes(char *value, unsigned int length)
{

    return !length || buffer_findbyte(value, 1, '{') == 0 || buffer_findbyte(value, 1, '[') == 0 || buffer_findbyte(value, length, ' ') < length || buffer_findbyte(value, length, '\t') < length || buffer_findbyte(value, length, '\n') < length || buffer_findbyte(value, length, ',') < length || buffer_findbyte(value, length, '}') < length || buffer_findbyte(value, length, ']') < length;

}

/* only the bytes of one scalar change, so the rest of the file keeps its layout and node numbers */
static unsigned int change(unsigned int id, char *value)
{

    static char copy[INPUT_SIZE];
    unsigned int length = (value) ? cstring_length(value) : 0;
    struct node *node;
    unsigned int quoted;
    unsigned int count = 0;

    if (!value || id >= nnodes || nodes[id].type != NODE_SCALAR || buffer_findbyte(value, length, '"') < length)
        return 0;

    node = &nodes[id];
    quoted = node->quoted || needsquotes(value, length);

    if (datacount - node->length + length + 2 >= INPUT_SIZE)
        return 0;

    count += buffer_write(copy, INPUT_SIZE, data, node->start, count);

    if (quoted)
        count += buffer_write(copy, INPUT_SIZE, "\"", 1, count);

    count += buffer_write(copy, INPUT_SIZE, value, length, count);

    if (quoted)
        count += buffer_write(copy, INPUT_SIZE, "\"", 1, count);

    count += buffer_write(copy, INPUT_SIZE, data + node->start + node->length, datacount - node->start - node->length, count);

    buffer_copy(data, copy, count);

    datacount = count;
    loaded = parse();

    return loaded;

}

static void flush(void)
{

    if (outcount)
        channel_send(wm, MESSAGE_TYPE_DATA, outcount, out);

    outcount = 0;

}

static void reserve(void)
{

    if (outcount + 1024 > MESSAGE_SIZE)
        flush();

}

static unsigned int writelabel(char *label, unsigned int offset, unsigned int id)
{

    struct node *node = &nodes[id];

    if (node->parent == NODE_NONE)
        return offset;

    offset = writelabel(label, offset, node->parent);

    if (nodes[node->parent].type == NODE_OBJECT)
        return offset + cstring_write_fmt(label, LABEL_SIZE - 1, offset, (offset) ? ".%w" : "%w", data + node->key, &node->keylength);

    return offset + cstring_write_fmt(label, LABEL_SIZE - 1, offset, "[%u]", &node->index);

}

static void writetitle(char *label, unsigned int id)
{

    unsigned int count = writelabel(label, 0, id);

    cstring_write_fmt(label, LABEL_SIZE, count, (count) ? "\\0" : "Value\\0");

}

/* each line takes widgets from the page, a line that does not fit starts the next page */
static unsigned int take(struct page *page, unsigned int cost)
{

    if (page->used && page->used + cost > NUM_WIDGETS)
    {

        page->current++;
        page->used = 0;

    }

    page->used += cost;

    return page->current == page->wanted;

}

static void beginrow(unsigned int id, char *label)
{

    reserve();

    outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "+ layout id \"r%u\" in \"content\" flow \"horizontal-stretch\" spacing \"2\" padding \"1\"\n", &id);

    if (label)
        outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "+ panel id \"r%u-label\" in \"r%u\" flow \"stretch\" padding \"3\" span \"1\"\n+ text in \"r%u-label\" valign \"middle\" label \"%s\"\n", &id, &id, &id, label);

}

static void addbox(unsigned int row, unsigned int id, unsigned int span)
{

    struct node *node = &nodes[id];
    unsigned int length = node->length - node->quoted * 2;
    char *mode = (length > VALUE_SIZE) ? "disabled" : "edit";

    if (length > VALUE_SIZE)
        length = VALUE_SIZE;

    reserve();

    outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "+ box id \"n%u\" in \"r%u\" mode \"%s\" padding \"3\" flow \"stretch\" span \"%u\" onchange \"q=change&node=%u&value=\"\n+ text in \"n%u\" label \"%w\"\n", &id, &row, mode, &span, &id, &id, data + node->start + node->quoted, &length);

}

static void renderfield(struct page *page, unsigned int id)
{

    if (take(page, 5))
    {

        char label[LABEL_SIZE];

        writetitle(label, id);
        beginrow(id, label);
        addbox(id, id, 2);

    }

}

static void renderempty(struct page *page, unsigned int id)
{

    if (take(page, 4))
    {

        char label[LABEL_SIZE];

        writetitle(label, id);
        beginrow(id, label);

        outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "+ text in \"r%u\" valign \"middle\" span \"2\" label \"Empty\"\n", &id);

    }

}

static unsigned int sameshape(unsigned int first, unsigned int element)
{

    unsigned int a = first + 1;
    unsigned int b = element + 1;

    if (nodes[element].type != NODE_OBJECT)
        return 0;

    while (a < nodes[first].next && b < nodes[element].next)
    {

        if (nodes[a].type != NODE_SCALAR || nodes[b].type != NODE_SCALAR || nodes[a].keylength != nodes[b].keylength || !buffer_match(data + nodes[a].key, data + nodes[b].key, nodes[a].keylength))
            return 0;

        a = nodes[a].next;
        b = nodes[b].next;

    }

    return a == nodes[first].next && b == nodes[element].next;

}

/* an array of flat objects that all have the same keys in the same order shows as a table */
static unsigned int istable(unsigned int id)
{

    unsigned int first = id + 1;
    unsigned int element;

    if (nodes[id].type != NODE_ARRAY || first == nodes[id].next || nodes[first].type != NODE_OBJECT || first + 1 == nodes[first].next)
        return 0;

    for (element = first; element < nodes[id].next; element = nodes[element].next)
    {

        if (!sameshape(first, element))
            return 0;

    }

    return 1;

}

static void addheader(unsigned int id)
{

    char label[LABEL_SIZE];
    unsigned int first = id + 1;
    unsigned int column;

    writetitle(label, id);
    reserve();

    outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "+ layout id \"t%u\" in \"content\" flow \"horizontal-stretch\" padding \"1\"\n+ text in \"t%u\" weight \"bold\" label \"%s\"\n+ layout id \"h%u\" in \"content\" flow \"horizontal-stretch\" spacing \"2\" padding \"1\"\n", &id, &id, label, &id);

    for (column = first + 1; column < nodes[first].next; column = nodes[column].next)
    {

        reserve();

        outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "+ text in \"h%u\" weight \"bold\" span \"1\" label \"%w\"\n", &id, data + nodes[column].key, &nodes[column].keylength);

    }

}

static void rendertable(struct page *page, unsigned int id)
{

    unsigned int first = id + 1;
    unsigned int columns = nodes[first].next - first - 1;
    unsigned int headerpage;
    unsigned int element;

    if (take(page, 4 + columns))
        addheader(id);

    headerpage = page->current;

    for (element = first; element < nodes[id].next; element = nodes[element].next)
    {

        if (take(page, 1 + 2 * columns))
        {

            unsigned int column;

            if (page->current != headerpage && page->used == 1 + 2 * columns)
                addheader(id);

            beginrow(element, 0);

            for (column = element + 1; column < nodes[element].next; column = nodes[column].next)
                addbox(element, column, 1);

        }

    }

}

static void rendernode(struct page *page, unsigned int id)
{

    unsigned int child;

    if (nodes[id].type == NODE_SCALAR)
    {

        renderfield(page, id);

        return;

    }

    if (nodes[id].next == id + 1)
    {

        renderempty(page, id);

        return;

    }

    if (istable(id))
    {

        rendertable(page, id);

        return;

    }

    for (child = id + 1; child < nodes[id].next; child = nodes[child].next)
        rendernode(page, child);

}

static unsigned int countpages(void)
{

    struct page counter;

    counter.wanted = NUM_NODES;
    counter.current = 0;
    counter.used = 0;

    if (loaded)
        rendernode(&counter, 0);

    return counter.current + 1;

}

static void renderpage(char *status)
{

    unsigned int npages = countpages();
    unsigned int shown;
    struct page current;

    if (page >= npages)
        page = npages - 1;

    current.wanted = page;
    current.current = 0;
    current.used = 0;
    shown = page + 1;

    reserve();

    outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "- content\n+ box id \"content\" in \"main\" flow \"vertical-stretch\" padding \"2\" overflow \"scroll\" span \"1\"\n");

    if (loaded)
        rendernode(&current, 0);

    reserve();

    outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "= window label \"Config Editor (%s)\"\n= prev mode \"%s\"\n= next mode \"%s\"\n= page label \"%u / %u\"\n= status label \"%s\"\n", filepath + fs_dirlength(filepath), (page) ? "normal" : "disabled", (shown < npages) ? "normal" : "disabled", &shown, &npages, status);

    flush();

}

static void openfile(void)
{

    char *error = load();

    loaded = !error;
    page = 0;

    renderpage((error) ? error : "");
    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= save mode \"disabled\"\n");

}

static void choose(void)
{

    unsigned int target = fs_spawn("initrd:bin/wfile");

    if (target)
    {

        struct message_pipe pipe;

        channel_sendoption(target, "mode", "select");
        channel_sendoption(target, "wm-service", option_getstring("wm-service"));
        message_initpipe(&pipe);
        channel_send(target, MESSAGE_TYPE_MAIN, sizeof (struct message_pipe), &pipe);
        channel_send(target, MESSAGE_TYPE_TERM, 0, 0);

    }

}

static void onmain(struct message *message)
{

    wm = channel_lookup(option_getstring("wm-service"));

    if (wm)
    {

        char *alfi = "initrd:data/alfi/wmq.alfi";

        channel_send(wm, MESSAGE_TYPE_WMRENDERFILE, cstring_length_zero(alfi), alfi);

        if (filepath[0])
            openfile();

        channel_hold();
        channel_send(wm, MESSAGE_TYPE_WMUNMAP, 0, 0);

    }

}

static void onpath(struct message *message)
{

    cstring_write_fmt(filepath, 256, 0, "%s\\0", message->data);

    if (wm)
        openfile();

}

static void onwmevent(struct message *message)
{

    struct message_wmevent *event = message_validate(MESSAGE_TYPE_WMEVENT, message->data, message->length);

    if (event)
    {

        if (kv_match(event, "q=change"))
        {

            unsigned int id = kv_getvalue(event, "node=", 10);

            if (change(id, kv_getstring(event, "value=")))
                channel_send_fmt(message->source, MESSAGE_TYPE_DATA, "= save mode \"normal\"\n= status label \"\"\n");
            else if (loaded)
                channel_send_fmt(message->source, MESSAGE_TYPE_DATA, "= status label \"Value not accepted: no quotes allowed\"\n");
            else
                renderpage("Edit broke the file, not saving");

        }

        else if (kv_match(event, "q=save"))
        {

            if (loaded && savefile(filepath, data, datacount))
                channel_send_fmt(message->source, MESSAGE_TYPE_DATA, "= save mode \"disabled\"\n= status label \"Saved\"\n");
            else
                channel_send_fmt(message->source, MESSAGE_TYPE_DATA, "= status label \"Could not save\"\n");

        }

        else if (kv_match(event, "q=prev") && page)
        {

            page--;

            renderpage("");

        }

        else if (kv_match(event, "q=next"))
        {

            page++;

            renderpage("");

        }

        else if (kv_match(event, "q=open"))
        {

            choose();

        }

    }

}

void init(void)
{

    option_add("wm-service", "wm");
    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_PATH, onpath);
    channel_bind(MESSAGE_TYPE_WMEVENT, onwmevent);

}

