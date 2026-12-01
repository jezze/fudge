#include <fudge.h>
#include <abi.h>
#include "kv.h"

#define INPUT_SIZE                      0x10000
#define NUM_NODES                       2048
#define NUM_DEPTH                       16
#define NUM_WIDGETS                     256
#define LABEL_SIZE                      256
#define VALUE_SIZE                      256
#define INSERT_SIZE                     1024
#define ID_SIZE                         32
#define ACTION_SIZE                     64
#define PATH_SIZE                       256
#define ROW_COST                        7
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

struct document
{

    char data[INPUT_SIZE];
    unsigned int count;
    struct node nodes[NUM_NODES];
    unsigned int nnodes;

};

struct parser
{

    struct document *document;
    unsigned int pos;
    unsigned int failed;

};

struct text
{

    char *start;
    unsigned int length;

};

/* a value in the file, or the object its missing key goes into; field is the schema entry describing it */
struct target
{

    unsigned int node;
    unsigned int parent;
    unsigned int field;
    unsigned int enabled;

};

struct name
{

    char id[ID_SIZE];
    char action[ACTION_SIZE];

};

struct page
{

    unsigned int wanted;
    unsigned int current;
    unsigned int used;

};

static struct document file;
static struct document schema;
static unsigned int loaded;
static unsigned int hasschema;
static char filepath[PATH_SIZE];
static char schemapath[PATH_SIZE];
static char out[MESSAGE_SIZE];
static unsigned int outcount;
static unsigned int wm;
static unsigned int section;
static unsigned int page;
static unsigned int selected[NUM_NODES];
static struct target selecting;
static unsigned int isselecting;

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

    struct document *document = parser->document;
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

    struct document *document = parser->document;
    unsigned int id = document->nnodes;
    struct node *node;

    if (id >= NUM_NODES || depth >= NUM_DEPTH || isscalarend(peek(parser)))
    {

        parser->failed = 1;

        return NODE_NONE;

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
    node->next = document->nnodes;

    return id;

}

static unsigned int parse(struct document *document)
{

    struct parser parser;

    parser.document = document;
    parser.pos = 0;
    parser.failed = 0;
    document->nnodes = 0;

    skipseparators(&parser);
    parsevalue(&parser, NODE_NONE, 0);
    skipseparators(&parser);

    return !parser.failed && parser.pos == document->count;

}

static char *load(struct document *document, char *path)
{

    unsigned int target = fs_auth(path);
    unsigned int id = (target) ? fs_walk(target, 0, path) : 0;

    document->count = 0;
    document->nnodes = 0;

    if (!id)
        return "Could not open file";

    document->count = fs_read_full(target, id, document->data, INPUT_SIZE, 0);

    if (document->count == INPUT_SIZE)
        return "File is too large";

    if (!parse(document))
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

static struct text maketext(char *string)
{

    struct text text;

    text.start = string;
    text.length = cstring_length(string);

    return text;

}

static struct text gettext(struct document *document, unsigned int id)
{

    struct text text;
    struct node *node = &document->nodes[id];

    text.start = document->data + node->start + node->quoted;
    text.length = node->length - node->quoted * 2;

    return text;

}

static struct text getkey(struct document *document, unsigned int id)
{

    struct text text;

    text.start = document->data + document->nodes[id].key;
    text.length = document->nodes[id].keylength;

    return text;

}

static unsigned int matchtext(struct text a, struct text b)
{

    return a.length == b.length && buffer_match(a.start, b.start, a.length);

}

static unsigned int istyped(struct document *document, unsigned int id, unsigned int type)
{

    return id < document->nnodes && document->nodes[id].type == type;

}

static unsigned int findchild(struct document *document, unsigned int parent, struct text key)
{

    unsigned int child;

    if (!istyped(document, parent, NODE_OBJECT))
        return NODE_NONE;

    for (child = parent + 1; child < document->nodes[parent].next; child = document->nodes[child].next)
    {

        if (matchtext(getkey(document, child), key))
            return child;

    }

    return NODE_NONE;

}

static unsigned int countchildren(struct document *document, unsigned int parent)
{

    unsigned int count = 0;
    unsigned int child;

    for (child = parent + 1; child < document->nodes[parent].next; child = document->nodes[child].next)
        count++;

    return count;

}

static unsigned int getchild(struct document *document, unsigned int parent, unsigned int index)
{

    unsigned int child;

    for (child = parent + 1; child < document->nodes[parent].next; child = document->nodes[child].next)
    {

        if (!index--)
            return child;

    }

    return NODE_NONE;

}

static struct text getattribute(unsigned int field, char *key)
{

    unsigned int id = findchild(&schema, field, maketext(key));

    return (istyped(&schema, id, NODE_SCALAR)) ? gettext(&schema, id) : maketext("");

}

static unsigned int getlist(unsigned int field, char *key)
{

    unsigned int id = findchild(&schema, field, maketext(key));

    return (istyped(&schema, id, NODE_ARRAY)) ? id : NODE_NONE;

}

static unsigned int istype(unsigned int field, char *type)
{

    struct text value = getattribute(field, "type");

    return matchtext((value.length) ? value : maketext("text"), maketext(type));

}

static struct text lastsegment(struct text path)
{

    unsigned int dot;

    for (dot = buffer_findbyte(path.start, path.length, '.'); dot < path.length; dot = buffer_findbyte(path.start, path.length, '.'))
    {

        path.start += dot + 1;
        path.length -= dot + 1;

    }

    return path;

}

static struct target resolve(unsigned int context, unsigned int field)
{

    struct text path = getattribute(field, "path");
    struct target target;

    target.node = context;
    target.parent = NODE_NONE;
    target.field = field;
    target.enabled = 1;

    while (path.length && target.node != NODE_NONE)
    {

        struct text key = path;

        key.length = buffer_findbyte(path.start, path.length, '.');
        target.parent = target.node;
        target.node = findchild(&file, target.parent, key);
        path.start += key.length;
        path.length -= key.length;

        if (path.length)
        {

            path.start++;
            path.length--;

        }

    }

    if (path.length)
        target.parent = NODE_NONE;

    return target;

}

static unsigned int isenabled(unsigned int context, unsigned int field)
{

    struct text when = getattribute(field, "when");
    struct text key = when;
    struct text value;
    unsigned int node;

    key.length = buffer_findbyte(when.start, when.length, '=');

    if (key.length == when.length)
        return 1;

    value.start = when.start + key.length + 1;
    value.length = when.length - key.length - 1;
    node = findchild(&file, context, key);

    return istyped(&file, node, NODE_SCALAR) && matchtext(gettext(&file, node), value);

}

static unsigned int isvalid(char *value)
{

    unsigned int length = (value) ? cstring_length(value) : 0;

    return value && length <= VALUE_SIZE && buffer_findbyte(value, length, '"') == length;

}

static unsigned int needsquotes(char *value, unsigned int length)
{

    return !length || buffer_findbyte(value, 1, '{') == 0 || buffer_findbyte(value, 1, '[') == 0 || buffer_findbyte(value, length, ' ') < length || buffer_findbyte(value, length, '\t') < length || buffer_findbyte(value, length, '\n') < length || buffer_findbyte(value, length, ',') < length || buffer_findbyte(value, length, '}') < length || buffer_findbyte(value, length, ']') < length;

}

static unsigned int writevalue(char *buffer, unsigned int offset, char *value, unsigned int quoted)
{

    return cstring_write_fmt(buffer, INSERT_SIZE, offset, (quoted) ? "\"%s\"" : "%s", value);

}

static unsigned int splice(unsigned int offset, unsigned int removed, char *text, unsigned int length)
{

    static char copy[INPUT_SIZE];
    unsigned int count = 0;

    if (file.count - removed + length >= INPUT_SIZE)
        return 0;

    count += buffer_write(copy, INPUT_SIZE, file.data, offset, count);
    count += buffer_write(copy, INPUT_SIZE, text, length, count);
    count += buffer_write(copy, INPUT_SIZE, file.data + offset + removed, file.count - offset - removed, count);

    buffer_copy(file.data, copy, count);

    file.count = count;
    loaded = parse(&file);

    return loaded;

}

static unsigned int change(unsigned int id, char *value)
{

    char buffer[INSERT_SIZE];
    struct node *node;

    if (!isvalid(value) || !istyped(&file, id, NODE_SCALAR))
        return 0;

    node = &file.nodes[id];

    return splice(node->start, node->length, buffer, writevalue(buffer, 0, value, node->quoted || needsquotes(value, cstring_length(value))));

}

static unsigned int insert(unsigned int parent, struct text key, char *value)
{

    char buffer[INSERT_SIZE];
    struct node *node;
    unsigned int last = NODE_NONE;
    unsigned int child;
    unsigned int offset;
    unsigned int count = 0;

    if (!isvalid(value) || !key.length || key.length > LABEL_SIZE || !istyped(&file, parent, NODE_OBJECT))
        return 0;

    node = &file.nodes[parent];

    for (child = parent + 1; child < node->next; child = file.nodes[child].next)
        last = child;

    if (last == NODE_NONE)
    {

        offset = node->start + 1;
        count += cstring_write_fmt(buffer, INSERT_SIZE, count, " ");

    }

    else if (buffer_findbyte(file.data + node->start, node->length, '\n') < node->length)
    {

        unsigned int line = file.nodes[last].key;

        while (line && (file.data[line - 1] == ' ' || file.data[line - 1] == '\t'))
            line--;

        offset = file.nodes[last].start + file.nodes[last].length;
        count += cstring_write_fmt(buffer, INSERT_SIZE, count, "\n");
        count += buffer_write(buffer, INSERT_SIZE, file.data + line, file.nodes[last].key - line, count);

    }

    else
    {

        offset = file.nodes[last].start + file.nodes[last].length;
        count += cstring_write_fmt(buffer, INSERT_SIZE, count, " ");

    }

    count += cstring_write_fmt(buffer, INSERT_SIZE, count, "%w: ", key.start, &key.length);
    count += writevalue(buffer, count, value, needsquotes(value, cstring_length(value)));

    if (last == NODE_NONE)
        count += cstring_write_fmt(buffer, INSERT_SIZE, count, " ");

    return splice(offset, 0, buffer, count);

}

static unsigned int apply(struct target target, char *value)
{

    if (target.node != NODE_NONE)
        return change(target.node, value);

    return insert(target.parent, lastsegment(getattribute(target.field, "path")), value);

}

static unsigned int loadschema(void)
{

    if (load(&schema, schemapath))
        return 0;

    return istyped(&schema, findchild(&schema, 0, maketext("sections")), NODE_ARRAY);

}

static struct text getdirname(void)
{

    unsigned int end = fs_dirlength(filepath);
    unsigned int start = (end) ? end - 1 : 0;
    struct text name;

    while (start && filepath[start - 1] != '/' && filepath[start - 1] != ':')
        start--;

    name.start = filepath + start;
    name.length = (end && filepath[end - 1] == '/') ? end - 1 - start : 0;

    return name;

}

static unsigned int findschema(void)
{

    unsigned int count = cstring_length(filepath);
    unsigned int dir = fs_dirlength(filepath);
    struct text dirname = getdirname();

    if (cstring_length(option_getstring("schema")))
    {

        cstring_write_fmt(schemapath, PATH_SIZE, 0, "%s\\0", option_getstring("schema"));

        return loadschema();

    }

    if (count < 3 || !buffer_match(filepath + count - 3, ".mq", 3))
        return 0;

    cstring_write_fmt(schemapath, PATH_SIZE, 0, "%ss\\0", filepath);

    if (loadschema())
        return 1;

    if (!dirname.length)
        return 0;

    cstring_write_fmt(schemapath, PATH_SIZE, 0, "%w%w.mqs\\0", filepath, &dir, dirname.start, &dirname.length);

    return loadschema();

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

static unsigned int isfirst(struct page *page, unsigned int cost)
{

    return page->used == cost;

}

static struct name getname(struct target target)
{

    struct name name;

    if (target.node != NODE_NONE)
    {

        cstring_write_fmt(name.id, ID_SIZE, 0, "n%u\\0", &target.node);
        cstring_write_fmt(name.action, ACTION_SIZE, 0, "node=%u\\0", &target.node);

    }

    else
    {

        cstring_write_fmt(name.id, ID_SIZE, 0, "m%u-%u\\0", &target.parent, &target.field);
        cstring_write_fmt(name.action, ACTION_SIZE, 0, "parent=%u&field=%u\\0", &target.parent, &target.field);

    }

    return name;

}

static struct text getvalue(struct target target)
{

    struct text value;

    if (istyped(&file, target.node, NODE_SCALAR))
        value = gettext(&file, target.node);
    else
        value = getattribute(target.field, "default");

    if (value.length > VALUE_SIZE)
        value.length = VALUE_SIZE;

    return value;

}

static unsigned int iseditable(struct target target)
{

    if (!target.enabled)
        return 0;

    if (target.node == NODE_NONE)
        return target.parent != NODE_NONE;

    return istyped(&file, target.node, NODE_SCALAR) && gettext(&file, target.node).length <= VALUE_SIZE;

}

static void beginrow(char *id)
{

    reserve();

    outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "+ layout id \"%s-row\" in \"content\" flow \"horizontal-stretch\" spacing \"2\" padding \"1\"\n", id);

}

static void addlabel(char *id, struct text label)
{

    outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "+ panel id \"%s-label\" in \"%s-row\" flow \"stretch\" padding \"3\" span \"1\"\n+ text in \"%s-label\" valign \"middle\" label \"%w\"\n+ layout id \"%s-value\" in \"%s-row\" flow \"horizontal-stretch\" spacing \"2\" span \"2\"\n", id, id, id, label.start, &label.length, id, id);

}

static void addtext(char *parent, struct text text, char *weight)
{

    reserve();

    outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "+ text in \"%s\" valign \"middle\" weight \"%s\" span \"1\" label \"%w\"\n", parent, weight, text.start, &text.length);

}

static void addbox(char *parent, struct target target, char *event)
{

    struct name name = getname(target);
    struct text value = getvalue(target);

    reserve();

    outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "+ box id \"%s\" in \"%s\" mode \"%s\" padding \"3\" flow \"stretch\" span \"1\" onchange \"q=%s&%s&value=\"\n+ text in \"%s\" label \"%w\"\n", name.id, parent, (iseditable(target)) ? "edit" : "disabled", event, name.action, name.id, value.start, &value.length);

}

static void addswatch(char *parent, struct target target)
{

    struct name name = getname(target);
    struct text value = getvalue(target);

    reserve();

    outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "+ swatch id \"s%s\" in \"%s\" color \"%w\"\n", name.id, parent, value.start, &value.length);

}

static void addselect(char *parent, struct target target)
{

    struct name name = getname(target);

    outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "+ button in \"%s\" mode \"%s\" label \"Select\" onclick \"q=select&%s\"\n", parent, (iseditable(target)) ? "normal" : "disabled", name.action);

}

static struct text getchoicelabel(unsigned int options, struct text value)
{

    unsigned int option;

    if (options != NODE_NONE)
    {

        for (option = options + 1; option < schema.nodes[options].next; option = schema.nodes[option].next)
        {

            if (matchtext(getattribute(option, "value"), value))
                return getattribute(option, "label");

        }

    }

    return (value.length) ? value : maketext("Not set");

}

static void addcycle(char *parent, struct target target)
{

    unsigned int options = getlist(target.field, "options");
    struct name name = getname(target);
    struct text label = getchoicelabel(options, getvalue(target));
    unsigned int option;

    reserve();

    outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "@- c%s\n+ cycle id \"c%s\" in \"%s\" mode \"%s\" span \"1\" data \"c%s\" onclick \"q=choose&%s&value={key}\" label \"%w\"\n", name.id, name.id, parent, (iseditable(target)) ? "normal" : "disabled", name.id, name.action, label.start, &label.length);

    if (options == NODE_NONE)
        return;

    for (option = options + 1; option < schema.nodes[options].next; option = schema.nodes[option].next)
    {

        struct text value = getattribute(option, "value");
        struct text text = getattribute(option, "label");

        reserve();

        outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "@ c%s \"%w\" label \"%w\"\n", name.id, value.start, &value.length, (text.length) ? text.start : value.start, (text.length) ? &text.length : &value.length);

    }

}

static void addcell(char *parent, struct target target, unsigned int enabled)
{

    target.enabled = enabled;

    if (istype(target.field, "choice"))
    {

        addcycle(parent, target);

    }

    else if (istype(target.field, "color"))
    {

        addswatch(parent, target);
        addbox(parent, target, "color");

    }

    else if (istype(target.field, "path"))
    {

        addbox(parent, target, "change");
        addselect(parent, target);

    }

    else if (istype(target.field, "label"))
    {

        addtext(parent, getvalue(target), "normal");

    }

    else
    {

        addbox(parent, target, "change");

    }

}

static void addchooser(char *id, struct text label, char *event, unsigned int field, unsigned int count, struct text current)
{

    beginrow(id);
    addlabel(id, label);

    outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "@- c%s\n+ cycle id \"c%s\" in \"%s-value\" mode \"%s\" span \"1\" data \"c%s\" onclick \"q=%s&field=%u&value={key}\" label \"%w\"\n", id, id, id, (count) ? "normal" : "disabled", id, event, &field, current.start, &current.length);

}

static void addchoice(char *id, unsigned int index, struct text label)
{

    reserve();

    outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "@ c%s \"%u\" label \"%w\"\n", id, &index, label.start, &label.length);

}

static void renderfields(struct page *page, unsigned int fields, unsigned int context);

static void rendervalue(struct page *page, unsigned int field, unsigned int context)
{

    if (take(page, ROW_COST))
    {

        struct target target = resolve(context, field);
        char id[ID_SIZE];
        char value[ID_SIZE];

        cstring_write_fmt(id, ID_SIZE, 0, "f%u\\0", &field);
        cstring_write_fmt(value, ID_SIZE, 0, "f%u-value\\0", &field);
        beginrow(id);
        addlabel(id, getattribute(field, "label"));
        addcell(value, target, isenabled(context, field));

    }

}

static void rendermissing(struct page *page, unsigned int field)
{

    if (take(page, 5))
    {

        char id[ID_SIZE];
        char value[ID_SIZE];

        cstring_write_fmt(id, ID_SIZE, 0, "f%u\\0", &field);
        cstring_write_fmt(value, ID_SIZE, 0, "f%u-value\\0", &field);
        beginrow(id);
        addlabel(id, getattribute(field, "label"));
        addtext(value, maketext("Not found"), "normal");

    }

}

static struct text getprefix(unsigned int element, struct text key)
{

    unsigned int node = findchild(&file, element, key);
    struct text text = (istyped(&file, node, NODE_SCALAR)) ? gettext(&file, node) : maketext("");

    text.length = buffer_findbyte(text.start, text.length, '-');

    return text;

}

static unsigned int isnewprefix(unsigned int array, unsigned int element, struct text key)
{

    struct text prefix = getprefix(element, key);
    unsigned int other;

    for (other = array + 1; other < element; other = file.nodes[other].next)
    {

        if (matchtext(getprefix(other, key), prefix))
            return 0;

    }

    return 1;

}

static struct text getgroup(unsigned int field, unsigned int array, struct text key)
{

    unsigned int index = 0;
    unsigned int element;

    for (element = array + 1; element < file.nodes[array].next; element = file.nodes[element].next)
    {

        if (isnewprefix(array, element, key) && index++ == selected[field])
            return getprefix(element, key);

    }

    selected[field] = 0;

    return (array + 1 < file.nodes[array].next) ? getprefix(array + 1, key) : maketext("");

}

static void addgroup(unsigned int field, unsigned int array, struct text key, struct text group)
{

    struct text label = getattribute(field, "grouplabel");
    unsigned int index = 0;
    unsigned int element;
    char id[ID_SIZE];

    cstring_write_fmt(id, ID_SIZE, 0, "g%u\\0", &field);
    addchooser(id, (label.length) ? label : maketext("Group"), "group", field, 1, group);

    for (element = array + 1; element < file.nodes[array].next; element = file.nodes[element].next)
    {

        if (isnewprefix(array, element, key))
            addchoice(id, index++, getprefix(element, key));

    }

}

static void addheader(unsigned int field, unsigned int columns)
{

    unsigned int column;
    char id[ID_SIZE];
    char row[ID_SIZE];

    cstring_write_fmt(id, ID_SIZE, 0, "h%u\\0", &field);
    cstring_write_fmt(row, ID_SIZE, 0, "h%u-row\\0", &field);
    beginrow(id);

    for (column = columns + 1; column < schema.nodes[columns].next; column = schema.nodes[column].next)
        addtext(row, getattribute(column, "label"), "bold");

}

static unsigned int getcost(unsigned int columns)
{

    unsigned int cost = 1;
    unsigned int column;

    for (column = columns + 1; column < schema.nodes[columns].next; column = schema.nodes[column].next)
    {

        if (istype(column, "color") || istype(column, "path"))
            cost += 3;
        else if (istype(column, "choice") || istype(column, "label"))
            cost += 1;
        else
            cost += 2;

    }

    return cost;

}

static unsigned int hasheader(unsigned int columns)
{

    unsigned int column;

    for (column = columns + 1; column < schema.nodes[columns].next; column = schema.nodes[column].next)
    {

        if (getattribute(column, "label").length)
            return 1;

    }

    return 0;

}

static void addtop(unsigned int field, unsigned int array, unsigned int columns, struct text group)
{

    if (getattribute(field, "group").length)
        addgroup(field, array, getattribute(field, "group"), group);

    if (hasheader(columns) && !istype(columns + 1, "label"))
        addheader(field, columns);

}

static void addrow(unsigned int element, unsigned int columns)
{

    unsigned int column = columns + 1;
    char id[ID_SIZE];
    char cells[ID_SIZE];

    cstring_write_fmt(id, ID_SIZE, 0, "r%u\\0", &element);
    beginrow(id);

    if (istype(column, "label"))
    {

        addlabel(id, getvalue(resolve(element, column)));
        cstring_write_fmt(cells, ID_SIZE, 0, "r%u-value\\0", &element);

        column = schema.nodes[column].next;

    }

    else
    {

        cstring_write_fmt(cells, ID_SIZE, 0, "r%u-row\\0", &element);

    }

    for (; column < schema.nodes[columns].next; column = schema.nodes[column].next)
        addcell(cells, resolve(element, column), isenabled(element, column));

}

static void rendertable(struct page *page, unsigned int field, unsigned int array)
{

    unsigned int columns = getlist(field, "columns");
    struct text key = getattribute(field, "group");
    struct text group;
    unsigned int cost;
    unsigned int toppage;
    unsigned int element;

    if (columns == NODE_NONE || columns + 1 == schema.nodes[columns].next)
        return;

    cost = getcost(columns);
    group = (key.length) ? getgroup(field, array, key) : maketext("");

    if (take(page, ROW_COST + cost))
        addtop(field, array, columns, group);

    toppage = page->current;

    for (element = array + 1; element < file.nodes[array].next; element = file.nodes[element].next)
    {

        if (key.length && !matchtext(getprefix(element, key), group))
            continue;

        if (take(page, cost))
        {

            if (page->current != toppage && isfirst(page, cost))
                addtop(field, array, columns, group);

            addrow(element, columns);

        }

    }

}

static struct text getrecordlabel(unsigned int element, struct text key)
{

    unsigned int node = findchild(&file, element, key);

    return (istyped(&file, node, NODE_SCALAR)) ? gettext(&file, node) : maketext("?");

}

static void renderrecords(struct page *page, unsigned int field, unsigned int array)
{

    struct text key = getattribute(field, "key");
    struct text label = getattribute(field, "label");
    unsigned int count = countchildren(&file, array);
    unsigned int element;

    if (selected[field] >= count)
        selected[field] = 0;

    element = getchild(&file, array, selected[field]);

    if (take(page, ROW_COST))
    {

        unsigned int index;
        char id[ID_SIZE];

        cstring_write_fmt(id, ID_SIZE, 0, "k%u\\0", &field);
        addchooser(id, (label.length) ? label : maketext("Device"), "record", field, count, (count) ? getrecordlabel(element, key) : maketext("None found"));

        for (index = 0; index < count; index++)
            addchoice(id, index, getrecordlabel(getchild(&file, array, index), key));

    }

    if (count)
        renderfields(page, getlist(field, "fields"), element);

}

static void renderfield(struct page *page, unsigned int field, unsigned int context)
{

    if (istype(field, "table") || istype(field, "records"))
    {

        struct target target = resolve(context, field);

        if (!istyped(&file, target.node, NODE_ARRAY))
            rendermissing(page, field);
        else if (istype(field, "table"))
            rendertable(page, field, target.node);
        else
            renderrecords(page, field, target.node);

    }

    else
    {

        rendervalue(page, field, context);

    }

}

static void renderfields(struct page *page, unsigned int fields, unsigned int context)
{

    unsigned int field;

    if (fields == NODE_NONE)
        return;

    for (field = fields + 1; field < schema.nodes[fields].next; field = schema.nodes[field].next)
        renderfield(page, field, context);

}

static unsigned int getsection(void)
{

    unsigned int sections = findchild(&schema, 0, maketext("sections"));

    if (section >= countchildren(&schema, sections))
        section = 0;

    return getchild(&schema, sections, section);

}

static unsigned int writelabel(char *label, unsigned int offset, unsigned int id)
{

    struct node *node = &file.nodes[id];

    if (node->parent == NODE_NONE)
        return offset;

    offset = writelabel(label, offset, node->parent);

    if (file.nodes[node->parent].type == NODE_OBJECT)
        return offset + cstring_write_fmt(label, LABEL_SIZE - 1, offset, (offset) ? ".%w" : "%w", file.data + node->key, &node->keylength);

    return offset + cstring_write_fmt(label, LABEL_SIZE - 1, offset, "[%u]", &node->index);

}

static struct text writetitle(char *label, unsigned int id)
{

    unsigned int count = writelabel(label, 0, id);

    cstring_write_fmt(label, LABEL_SIZE, count, (count) ? "\\0" : "Value\\0");

    return maketext(label);

}

static struct target maketarget(unsigned int node)
{

    struct target target;

    target.node = node;
    target.parent = NODE_NONE;
    target.field = NODE_NONE;
    target.enabled = 1;

    return target;

}

static void renderplainfield(struct page *page, unsigned int id)
{

    if (take(page, ROW_COST))
    {

        char label[LABEL_SIZE];
        char row[ID_SIZE];
        char value[ID_SIZE];

        cstring_write_fmt(row, ID_SIZE, 0, "p%u\\0", &id);
        cstring_write_fmt(value, ID_SIZE, 0, "p%u-value\\0", &id);
        beginrow(row);
        addlabel(row, writetitle(label, id));
        addbox(value, maketarget(id), "change");

    }

}

static void renderplainempty(struct page *page, unsigned int id)
{

    if (take(page, 5))
    {

        char label[LABEL_SIZE];
        char row[ID_SIZE];
        char value[ID_SIZE];

        cstring_write_fmt(row, ID_SIZE, 0, "p%u\\0", &id);
        cstring_write_fmt(value, ID_SIZE, 0, "p%u-value\\0", &id);
        beginrow(row);
        addlabel(row, writetitle(label, id));
        addtext(value, maketext("Empty"), "normal");

    }

}

static unsigned int sameshape(unsigned int first, unsigned int element)
{

    unsigned int a = first + 1;
    unsigned int b = element + 1;

    if (file.nodes[element].type != NODE_OBJECT)
        return 0;

    while (a < file.nodes[first].next && b < file.nodes[element].next)
    {

        if (file.nodes[a].type != NODE_SCALAR || file.nodes[b].type != NODE_SCALAR || !matchtext(getkey(&file, a), getkey(&file, b)))
            return 0;

        a = file.nodes[a].next;
        b = file.nodes[b].next;

    }

    return a == file.nodes[first].next && b == file.nodes[element].next;

}

static unsigned int istable(unsigned int id)
{

    unsigned int first = id + 1;
    unsigned int element;

    if (file.nodes[id].type != NODE_ARRAY || first == file.nodes[id].next || file.nodes[first].type != NODE_OBJECT || first + 1 == file.nodes[first].next)
        return 0;

    for (element = first; element < file.nodes[id].next; element = file.nodes[element].next)
    {

        if (!sameshape(first, element))
            return 0;

    }

    return 1;

}

static void addplainheader(unsigned int id)
{

    char label[LABEL_SIZE];
    char row[ID_SIZE];
    unsigned int column;

    cstring_write_fmt(row, ID_SIZE, 0, "t%u\\0", &id);
    beginrow(row);
    cstring_write_fmt(row, ID_SIZE, 0, "t%u-row\\0", &id);
    addtext(row, writetitle(label, id), "bold");
    cstring_write_fmt(row, ID_SIZE, 0, "h%u\\0", &id);
    beginrow(row);
    cstring_write_fmt(row, ID_SIZE, 0, "h%u-row\\0", &id);

    for (column = id + 2; column < file.nodes[id + 1].next; column = file.nodes[column].next)
        addtext(row, getkey(&file, column), "bold");

}

static void renderplaintable(struct page *page, unsigned int id)
{

    unsigned int first = id + 1;
    unsigned int columns = countchildren(&file, first);
    unsigned int cost = 1 + 2 * columns;
    unsigned int toppage;
    unsigned int element;

    if (take(page, 4 + columns))
        addplainheader(id);

    toppage = page->current;

    for (element = first; element < file.nodes[id].next; element = file.nodes[element].next)
    {

        if (take(page, cost))
        {

            unsigned int column;
            char row[ID_SIZE];

            if (page->current != toppage && isfirst(page, cost))
                addplainheader(id);

            cstring_write_fmt(row, ID_SIZE, 0, "r%u\\0", &element);
            beginrow(row);
            cstring_write_fmt(row, ID_SIZE, 0, "r%u-row\\0", &element);

            for (column = element + 1; column < file.nodes[element].next; column = file.nodes[column].next)
                addbox(row, maketarget(column), "change");

        }

    }

}

static void renderplain(struct page *page, unsigned int id)
{

    unsigned int child;

    if (file.nodes[id].type == NODE_SCALAR)
    {

        renderplainfield(page, id);

        return;

    }

    if (file.nodes[id].next == id + 1)
    {

        renderplainempty(page, id);

        return;

    }

    if (istable(id))
    {

        renderplaintable(page, id);

        return;

    }

    for (child = id + 1; child < file.nodes[id].next; child = file.nodes[child].next)
        renderplain(page, child);

}

static void renderbody(struct page *page)
{

    if (!loaded)
        return;

    if (hasschema)
        renderfields(page, getlist(getsection(), "fields"), 0);
    else
        renderplain(page, 0);

}

static struct text getarealabel(void)
{

    struct text label = (hasschema) ? getattribute(getsection(), "label") : maketext("Values");

    return (label.length) ? label : maketext("Values");

}

static void render(char *status)
{

    struct page counter;
    struct page current;
    struct text area = getarealabel();
    unsigned int npages;
    unsigned int shown;

    counter.wanted = NUM_NODES;
    counter.current = 0;
    counter.used = 0;

    renderbody(&counter);

    npages = counter.current + 1;

    if (page >= npages)
        page = npages - 1;

    current.wanted = page;
    current.current = 0;
    current.used = 0;
    shown = page + 1;

    reserve();

    outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "= area label \"%w\"\n- content\n+ box id \"content\" in \"main\" flow \"vertical-stretch\" padding \"2\" overflow \"scroll\" span \"1\"\n", area.start, &area.length);

    renderbody(&current);
    reserve();

    outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "= window label \"Config Editor (%s)\"\n= prev mode \"%s\"\n= next mode \"%s\"\n= page label \"%u / %u\"\n= status label \"%s\"\n", filepath + fs_dirlength(filepath), (page) ? "normal" : "disabled", (shown < npages) ? "normal" : "disabled", &shown, &npages, status);

    flush();

}

static void sendareas(void)
{

    unsigned int sections = findchild(&schema, 0, maketext("sections"));

    reserve();

    outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "@- areas\n");

    if (hasschema && loaded)
    {

        unsigned int entry;
        unsigned int index = 0;

        for (entry = sections + 1; entry < schema.nodes[sections].next; entry = schema.nodes[entry].next)
        {

            struct text label = getattribute(entry, "label");

            reserve();

            outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "@ areas \"%u\" label \"%w\"\n", &index, label.start, &label.length);

            index++;

        }

    }

    else
    {

        outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "@ areas \"0\" label \"Values\"\n");

    }

}

static void openfile(void)
{

    char *error = load(&file, filepath);

    loaded = !error;
    section = 0;
    page = 0;
    isselecting = 0;

    buffer_clear(selected, sizeof (selected));
    hasschema = findschema();
    sendareas();
    render((error) ? error : "");
    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= save mode \"disabled\"\n");

}

static void spawnselect(void)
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

static struct target gettarget(struct message_wmevent *event)
{

    struct target target;

    target.node = (kv_match(event, "node=")) ? kv_getvalue(event, "node=", 10) : NODE_NONE;
    target.parent = (kv_match(event, "parent=")) ? kv_getvalue(event, "parent=", 10) : NODE_NONE;
    target.field = (kv_match(event, "field=")) ? kv_getvalue(event, "field=", 10) : NODE_NONE;
    target.enabled = 1;

    return target;

}

static void edit(unsigned int source, struct target target, char *value, unsigned int redraw)
{

    if (apply(target, value))
    {

        if (redraw || target.node == NODE_NONE)
            render("");
        else
            channel_send_fmt(source, MESSAGE_TYPE_DATA, "= status label \"\"\n");

        channel_send_fmt(source, MESSAGE_TYPE_DATA, "= save mode \"normal\"\n");

    }

    else if (loaded)
    {

        channel_send_fmt(source, MESSAGE_TYPE_DATA, "= status label \"Value not accepted: no quotes allowed\"\n");

    }

    else
    {

        render("Edit broke the file, not saving");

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

    if (isselecting)
    {

        isselecting = 0;

        edit(wm, selecting, message->data, 1);

        return;

    }

    cstring_write_fmt(filepath, PATH_SIZE, 0, "%s\\0", message->data);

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

            edit(message->source, gettarget(event), kv_getstring(event, "value="), 0);

        }

        else if (kv_match(event, "q=color"))
        {

            struct target target = gettarget(event);
            struct name name = getname(target);
            char *value = kv_getstring(event, "value=");

            edit(message->source, target, value, 0);

            if (target.node != NODE_NONE && isvalid(value))
                channel_send_fmt(message->source, MESSAGE_TYPE_DATA, "= s%s color \"%s\"\n", name.id, value);

        }

        else if (kv_match(event, "q=choose"))
        {

            edit(message->source, gettarget(event), kv_getstring(event, "value="), 1);

        }

        else if (kv_match(event, "q=record") || kv_match(event, "q=group"))
        {

            unsigned int field = kv_getvalue(event, "field=", 10);

            if (field < NUM_NODES)
                selected[field] = kv_getvalue(event, "value=", 10);

            page = 0;

            render("");

        }

        else if (kv_match(event, "q=area"))
        {

            section = kv_getvalue(event, "value=", 10);
            page = 0;

            render("");

        }

        else if (kv_match(event, "q=select"))
        {

            selecting = gettarget(event);
            isselecting = 1;

            spawnselect();

        }

        else if (kv_match(event, "q=save"))
        {

            if (loaded && savefile(filepath, file.data, file.count))
                channel_send_fmt(message->source, MESSAGE_TYPE_DATA, "= save mode \"disabled\"\n= status label \"Saved\"\n");
            else
                channel_send_fmt(message->source, MESSAGE_TYPE_DATA, "= status label \"Could not save\"\n");

        }

        else if (kv_match(event, "q=prev") && page)
        {

            page--;

            render("");

        }

        else if (kv_match(event, "q=next"))
        {

            page++;

            render("");

        }

        else if (kv_match(event, "q=open"))
        {

            isselecting = 0;

            spawnselect();

        }

    }

}

void init(void)
{

    option_add("wm-service", "wm");
    option_add("schema", "");
    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_PATH, onpath);
    channel_bind(MESSAGE_TYPE_WMEVENT, onwmevent);

}

