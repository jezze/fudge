#include <fudge.h>
#include <abi.h>

#define INPUT_SIZE                      0x10000
#define NUM_NODES                       2048
#define NUM_DEPTH                       16
#define NUM_WIDGETS                     512
#define LABEL_SIZE                      256
#define VALUE_SIZE                      256
#define INSERT_SIZE                     1024
#define ID_SIZE                         64
#define PATH_SIZE                       256
#define NUM_FILES                       10
#define NUM_AREAS                       32
#define AREA_SIZE                       64
#define NUM_DEVICES                     8
#define DEVICE_SIZE                     32
#define LINES_SIZE                      0x8000
#define LINE_SIZE                       512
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
    unsigned int create;
    char device[DEVICE_SIZE];

};

struct records
{

    unsigned int count;
    unsigned int elements[NUM_DEVICES];
    char names[NUM_DEVICES][DEVICE_SIZE];

};

struct name
{

    char id[ID_SIZE];

};

struct budget
{

    unsigned int used;
    unsigned int full;

};

struct config
{

    char path[PATH_SIZE];
    char schemapath[PATH_SIZE];
    struct document document;
    unsigned int loaded;
    unsigned int changed;
    unsigned int selected[NUM_NODES];

};

struct batch
{

    char data[LINES_SIZE];
    unsigned int count;

};

struct arealabel
{

    char text[LABEL_SIZE];

};

struct opened
{

    unsigned int file;
    char *error;

};

struct area
{

    unsigned int file;
    unsigned int section;
    char label[AREA_SIZE];

};

static struct config files[NUM_FILES];
static unsigned int nfiles;
static struct config *config = &files[0];
static struct document *file = &files[0].document;
static struct document schema;
static unsigned int schemaowner = NUM_FILES;
static struct area areas[NUM_AREAS];
static unsigned int nareas;
static unsigned int area;
static char out[MESSAGE_SIZE];
static unsigned int outcount;
static unsigned int wm;
static unsigned int section;
static struct target selecting;
static unsigned int selectingfile;
static unsigned int isselecting;
static unsigned int isopening;
static char pending[LABEL_SIZE];
static unsigned int newrecord = NODE_NONE;
static char newdevice[DEVICE_SIZE];
static struct batch batch;
static struct document side;
static unsigned int sideelement = NODE_NONE;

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

static unsigned int findpath(struct document *document, unsigned int context, struct text path)
{

    while (path.length && context != NODE_NONE)
    {

        struct text key = path;

        key.length = buffer_findbyte(path.start, path.length, '.');
        context = findchild(document, context, key);
        path.start += key.length;
        path.length -= key.length;

        if (path.length)
        {

            path.start++;
            path.length--;

        }

    }

    return context;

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
    target.create = NODE_NONE;
    target.device[0] = '\0';

    if (context == NODE_NONE && newrecord != NODE_NONE)
    {

        target.create = newrecord;

        cstring_write_fmt(target.device, DEVICE_SIZE, 0, "%s\\0", newdevice);

    }

    while (path.length && target.node != NODE_NONE)
    {

        struct text key = path;

        key.length = buffer_findbyte(path.start, path.length, '.');
        target.parent = target.node;
        target.node = findchild(file, target.parent, key);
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

static unsigned int checkwhen(unsigned int context, struct text when, unsigned int fields)
{

    struct text key = when;
    struct text value;
    unsigned int node;
    unsigned int sibling;

    key.length = buffer_findbyte(when.start, when.length, '=');

    if (key.length == when.length)
        return 1;

    value.start = when.start + key.length + 1;
    value.length = when.length - key.length - 1;
    node = findchild(file, context, key);

    if (istyped(file, node, NODE_SCALAR))
        return matchtext(gettext(file, node), value);

    if (fields == NODE_NONE)
        return 0;

    for (sibling = fields + 1; sibling < schema.nodes[fields].next; sibling = schema.nodes[sibling].next)
    {

        if (matchtext(getattribute(sibling, "path"), key))
            return matchtext(getattribute(sibling, "default"), value);

    }

    return 0;

}

static unsigned int isenabled(unsigned int context, unsigned int field)
{

    return checkwhen(context, getattribute(field, "when"), schema.nodes[field].parent);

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

    if (file->count - removed + length >= INPUT_SIZE)
        return 0;

    count += buffer_write(copy, INPUT_SIZE, file->data, offset, count);
    count += buffer_write(copy, INPUT_SIZE, text, length, count);
    count += buffer_write(copy, INPUT_SIZE, file->data + offset + removed, file->count - offset - removed, count);

    buffer_copy(file->data, copy, count);

    file->count = count;
    config->loaded = parse(file);

    return config->loaded;

}

static unsigned int change(unsigned int id, char *value)
{

    char buffer[INSERT_SIZE];
    struct node *node;

    if (!isvalid(value) || !istyped(file, id, NODE_SCALAR))
        return 0;

    node = &file->nodes[id];

    return splice(node->start, node->length, buffer, writevalue(buffer, 0, value, node->quoted || needsquotes(value, cstring_length(value))));

}

static unsigned int insert(unsigned int parent, struct text key, char *value, unsigned int raw)
{

    char buffer[INSERT_SIZE];
    struct node *node;
    unsigned int last = NODE_NONE;
    unsigned int child;
    unsigned int offset;
    unsigned int multiline;
    unsigned int count = 0;

    if (!isvalid(value) || !key.length || key.length > LABEL_SIZE || !istyped(file, parent, NODE_OBJECT))
        return 0;

    node = &file->nodes[parent];
    multiline = buffer_findbyte(file->data + node->start, node->length, '\n') < node->length;

    for (child = parent + 1; child < node->next; child = file->nodes[child].next)
        last = child;

    if (last == NODE_NONE && multiline)
    {

        unsigned int line = node->start;

        while (line && (file->data[line - 1] == ' ' || file->data[line - 1] == '\t'))
            line--;

        offset = node->start + 1;
        count += cstring_write_fmt(buffer, INSERT_SIZE, count, "\n");
        count += buffer_write(buffer, INSERT_SIZE, file->data + line, node->start - line, count);
        count += cstring_write_fmt(buffer, INSERT_SIZE, count, "  ");

    }

    else if (last == NODE_NONE)
    {

        offset = node->start + 1;
        count += cstring_write_fmt(buffer, INSERT_SIZE, count, " ");

    }

    else if (multiline)
    {

        unsigned int line = file->nodes[last].key;

        while (line && (file->data[line - 1] == ' ' || file->data[line - 1] == '\t'))
            line--;

        offset = file->nodes[last].start + file->nodes[last].length;
        count += cstring_write_fmt(buffer, INSERT_SIZE, count, "\n");
        count += buffer_write(buffer, INSERT_SIZE, file->data + line, file->nodes[last].key - line, count);

    }

    else
    {

        offset = file->nodes[last].start + file->nodes[last].length;
        count += cstring_write_fmt(buffer, INSERT_SIZE, count, " ");

    }

    count += cstring_write_fmt(buffer, INSERT_SIZE, count, "%w: ", key.start, &key.length);
    count += writevalue(buffer, count, value, !raw && needsquotes(value, cstring_length(value)));

    if (last == NODE_NONE && !multiline)
        count += cstring_write_fmt(buffer, INSERT_SIZE, count, " ");

    return splice(offset, 0, buffer, count);

}

static unsigned int findline(unsigned int offset)
{

    unsigned int line = offset;

    while (line && file->data[line - 1] != '\n')
        line--;

    return line;

}

static unsigned int getindent(unsigned int line, unsigned int end)
{

    unsigned int indent = 0;

    while (line + indent < end && (file->data[line + indent] == ' ' || file->data[line + indent] == '\t'))
        indent++;

    return indent;

}

static unsigned int append(unsigned int array, char *element, unsigned int length)
{

    char buffer[INSERT_SIZE];
    struct node *node = &file->nodes[array];
    unsigned int last = NODE_NONE;
    unsigned int child;
    unsigned int count = 0;
    unsigned int offset;

    for (child = array + 1; child < node->next; child = file->nodes[child].next)
        last = child;

    if (last != NODE_NONE)
    {

        unsigned int line = findline(file->nodes[last].start);

        offset = file->nodes[last].start + file->nodes[last].length;

        if (buffer_findbyte(file->data + node->start, node->length, '\n') < node->length)
        {

            count += cstring_write_fmt(buffer, INSERT_SIZE, count, "\n");
            count += buffer_write(buffer, INSERT_SIZE, file->data + line, getindent(line, file->nodes[last].start), count);

        }

        else
        {

            count += cstring_write_fmt(buffer, INSERT_SIZE, count, " ");

        }

        count += buffer_write(buffer, INSERT_SIZE, element, length, count);

    }

    else
    {

        unsigned int line = findline(node->start);
        unsigned int indent = getindent(line, node->start);

        offset = node->start + 1;
        count += cstring_write_fmt(buffer, INSERT_SIZE, count, "\n");
        count += buffer_write(buffer, INSERT_SIZE, file->data + line, indent, count);
        count += cstring_write_fmt(buffer, INSERT_SIZE, count, "  ");
        count += buffer_write(buffer, INSERT_SIZE, element, length, count);
        count += cstring_write_fmt(buffer, INSERT_SIZE, count, "\n");
        count += buffer_write(buffer, INSERT_SIZE, file->data + line, indent, count);

    }

    return splice(offset, (last == NODE_NONE) ? node->length - 2 : 0, buffer, count);

}

static unsigned int createrecord(struct target target, char *value)
{

    char element[INSERT_SIZE];
    struct target array = resolve(0, target.create);
    struct text key = getattribute(target.create, "key");
    unsigned int fields = getlist(target.create, "fields");
    unsigned int count = 0;
    unsigned int field;

    if (target.create == NODE_NONE || !isvalid(value) || !isvalid(target.device) || !key.length)
        return 0;

    if (array.node == NODE_NONE)
    {

        if (!insert(array.parent, lastsegment(getattribute(target.create, "path")), "[]", 1))
            return 0;

        array = resolve(0, target.create);

    }

    if (!istyped(file, array.node, NODE_ARRAY))
        return 0;

    count += cstring_write_fmt(element, INSERT_SIZE, count, "{ %w: ", key.start, &key.length);
    count += writevalue(element, count, target.device, needsquotes(target.device, cstring_length(target.device)));

    for (field = fields + 1; fields != NODE_NONE && field < schema.nodes[fields].next; field = schema.nodes[field].next)
    {

        struct text path = getattribute(field, "path");
        struct text fallback = getattribute(field, "default");
        char text[VALUE_SIZE + 1];

        if (field != target.field && (!fallback.length || fallback.length > VALUE_SIZE))
            continue;

        if (buffer_findbyte(path.start, path.length, '.') < path.length)
            continue;

        cstring_write_fmt(text, VALUE_SIZE + 1, 0, "%w\\0", fallback.start, &fallback.length);
        count += cstring_write_fmt(element, INSERT_SIZE, count, " %w: ", path.start, &path.length);
        count += writevalue(element, count, (field == target.field) ? value : text, needsquotes((field == target.field) ? value : text, cstring_length((field == target.field) ? value : text)));

    }

    count += cstring_write_fmt(element, INSERT_SIZE, count, " }");

    if (!append(array.node, element, count))
        return 0;

    config->selected[target.create] = countchildren(file, resolve(0, target.create).node) - 1;

    return 1;

}

static unsigned int apply(struct target target, char *value)
{

    if (target.node != NODE_NONE)
        return change(target.node, value);

    if (target.parent != NODE_NONE)
        return insert(target.parent, lastsegment(getattribute(target.field, "path")), value, 0);

    return createrecord(target, value);

}

static unsigned int exists(char *path)
{

    unsigned int target = fs_auth(path);

    return target && fs_walk(target, 0, path);

}

static unsigned int loadschema(void)
{

    if (load(&schema, config->schemapath))
        return 0;

    return istyped(&schema, findchild(&schema, 0, maketext("sections")), NODE_ARRAY);

}

static void startempty(void)
{

    file->count = cstring_write_fmt(file->data, INPUT_SIZE, 0, "{\n}\n");

    parse(file);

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

static unsigned int take(struct budget *budget, unsigned int cost)
{

    if (budget->used + cost > NUM_WIDGETS)
    {

        budget->full = 1;

        return 0;

    }

    budget->used += cost;

    return 1;

}

static void writename(struct name *name, struct target target)
{

    if (target.node != NODE_NONE)
    {

        cstring_write_fmt(name->id, ID_SIZE, 0, "n%u\\0", &target.node);

    }

    else if (target.parent != NODE_NONE)
    {

        cstring_write_fmt(name->id, ID_SIZE, 0, "m%u-%u\\0", &target.parent, &target.field);

    }

    else
    {

        cstring_write_fmt(name->id, ID_SIZE, 0, "d%u-%u-%s\\0", &target.create, &target.field, target.device);

    }

}

static struct text getvalue(struct target target)
{

    struct text value;

    if (istyped(file, target.node, NODE_SCALAR))
        value = gettext(file, target.node);
    else
        value = getattribute(target.field, "default");

    if (!target.enabled && sideelement != NODE_NONE)
    {

        unsigned int node = findchild(&side, sideelement, lastsegment(getattribute(target.field, "path")));

        if (istyped(&side, node, NODE_SCALAR))
            value = gettext(&side, node);

    }

    if (value.length > VALUE_SIZE)
        value.length = VALUE_SIZE;

    return value;

}

static unsigned int iseditable(struct target target)
{

    if (!target.enabled)
        return 0;

    if (target.node == NODE_NONE)
        return target.parent != NODE_NONE || target.create != NODE_NONE;

    return istyped(file, target.node, NODE_SCALAR) && gettext(file, target.node).length <= VALUE_SIZE;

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

    struct name name;
    struct text value = getvalue(target);

    writename(&name, target);

    reserve();

    outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "+ box id \"%s\" in \"%s\" mode \"%s\" padding \"3\" flow \"stretch\" span \"1\" onchange \"%s\"\n+ text in \"%s\" label \"%w\"\n", name.id, parent, (iseditable(target)) ? "edit" : "disabled", event, name.id, value.start, &value.length);

}

static void addselect(char *parent, struct target target)
{

    struct name name;

    writename(&name, target);

    outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "+ button id \"b%s\" in \"%s\" mode \"%s\" label \"Select\" onclick \"select\"\n", name.id, parent, (iseditable(target)) ? "normal" : "disabled");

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

static struct text getrecorddevice(struct target *target)
{

    unsigned int element = (target->node != NODE_NONE) ? file->nodes[target->node].parent : target->parent;
    unsigned int fields = schema.nodes[target->field].parent;
    unsigned int node;

    if (target->create != NODE_NONE)
        return maketext(target->device);

    if (element == NODE_NONE || fields == NODE_NONE)
        return maketext("");

    node = findchild(file, element, getattribute(schema.nodes[fields].parent, "key"));

    return (istyped(file, node, NODE_SCALAR)) ? gettext(file, node) : maketext("");

}

static void addvideomodes(struct name *name, struct target *target)
{

    struct text device = getrecorddevice(target);
    struct message_videomodes videomodes;
    char channelname[DEVICE_SIZE];
    unsigned int channel;
    unsigned int i;

    if (!device.length || device.length >= DEVICE_SIZE)
        return;

    cstring_write_fmt(channelname, DEVICE_SIZE, 0, "%w\\0", device.start, &device.length);

    channel = channel_lookup(channelname);

    if (!channel || !channel_request(channel, MESSAGE_TYPE_VIDEOMODEREQUEST, 0, 0, MESSAGE_TYPE_VIDEOMODERESPONSE, sizeof (struct message_videomodes), &videomodes))
        return;

    for (i = 0; i < videomodes.count && i < MESSAGE_VIDEOMODES; i++)
    {

        struct message_videoconf *mode = &videomodes.modes[i];
        unsigned int bits = mode->bpp * 8;

        reserve();

        outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "@ c%s \"%ux%ux%u\" label \"%ux%ux%u\"\n", name->id, &mode->width, &mode->height, &bits, &mode->width, &mode->height, &bits);

    }

}

static void addcycle(char *parent, struct target target)
{

    unsigned int options = getlist(target.field, "options");
    struct name name;
    struct text label = getchoicelabel(options, getvalue(target));
    unsigned int option;

    writename(&name, target);

    reserve();

    outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "@- c%s\n+ cycle id \"c%s\" in \"%s\" mode \"%s\" span \"1\" data \"c%s\" onclick \"choose\" label \"%w\"\n", name.id, name.id, parent, (iseditable(target)) ? "normal" : "disabled", name.id, label.start, &label.length);

    for (option = options + 1; options != NODE_NONE && option < schema.nodes[options].next; option = schema.nodes[option].next)
    {

        struct text value = getattribute(option, "value");
        struct text text = getattribute(option, "label");

        reserve();

        outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "@ c%s \"%w\" label \"%w\"\n", name.id, value.start, &value.length, (text.length) ? text.start : value.start, (text.length) ? &text.length : &value.length);

    }

    if (matchtext(getattribute(target.field, "source"), maketext("videomodes")))
        addvideomodes(&name, &target);

}

static void addcell(char *parent, struct target target, unsigned int enabled)
{

    target.enabled = enabled;

    if (istype(target.field, "choice"))
    {

        addcycle(parent, target);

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

static void addchooser(char *id, struct text label, char *event, unsigned int count, struct text current)
{

    beginrow(id);
    addlabel(id, label);

    outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "@- c%s\n+ cycle id \"c%s\" in \"%s-value\" mode \"%s\" span \"1\" data \"c%s\" onclick \"%s\" label \"%w\"\n", id, id, id, (count) ? "normal" : "disabled", id, event, current.start, &current.length);

}

static void addchoice(char *id, unsigned int index, struct text label)
{

    reserve();

    outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "@ c%s \"%u\" label \"%w\"\n", id, &index, label.start, &label.length);

}

static void renderfields(struct budget *budget, unsigned int fields, unsigned int context);

static void rendervalue(struct budget *budget, unsigned int field, unsigned int context)
{

    if (take(budget, ROW_COST))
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

static void rendermissing(struct budget *budget, unsigned int field)
{

    if (take(budget, 5))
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

    unsigned int node = findchild(file, element, key);
    struct text text = (istyped(file, node, NODE_SCALAR)) ? gettext(file, node) : maketext("");

    text.length = buffer_findbyte(text.start, text.length, '-');

    return text;

}

static unsigned int isnewprefix(unsigned int array, unsigned int element, struct text key)
{

    struct text prefix = getprefix(element, key);
    unsigned int other;

    for (other = array + 1; other < element; other = file->nodes[other].next)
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

    for (element = array + 1; element < file->nodes[array].next; element = file->nodes[element].next)
    {

        if (isnewprefix(array, element, key) && index++ == config->selected[field])
            return getprefix(element, key);

    }

    config->selected[field] = 0;

    return (array + 1 < file->nodes[array].next) ? getprefix(array + 1, key) : maketext("");

}

static void addgroup(unsigned int field, unsigned int array, struct text key, struct text group)
{

    struct text label = getattribute(field, "grouplabel");
    unsigned int index = 0;
    unsigned int element;
    char id[ID_SIZE];

    cstring_write_fmt(id, ID_SIZE, 0, "g%u\\0", &field);
    addchooser(id, (label.length) ? label : maketext("Group"), "group", 1, group);

    for (element = array + 1; element < file->nodes[array].next; element = file->nodes[element].next)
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

        if (istype(column, "path"))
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

static void rendertable(struct budget *budget, unsigned int field, unsigned int array)
{

    unsigned int columns = getlist(field, "columns");
    struct text key = getattribute(field, "group");
    struct text group;
    unsigned int cost;
    unsigned int element;

    if (columns == NODE_NONE || columns + 1 == schema.nodes[columns].next)
        return;

    cost = getcost(columns);
    group = (key.length) ? getgroup(field, array, key) : maketext("");

    if (take(budget, ROW_COST + cost))
        addtop(field, array, columns, group);

    for (element = array + 1; element < file->nodes[array].next; element = file->nodes[element].next)
    {

        if (key.length && !matchtext(getprefix(element, key), group))
            continue;

        if (take(budget, cost))
            addrow(element, columns);

    }

}

static struct text getrecordlabel(unsigned int element, struct text key)
{

    unsigned int node = findchild(file, element, key);

    return (istyped(file, node, NODE_SCALAR)) ? gettext(file, node) : maketext("?");

}

static void addrecord(struct records *records, unsigned int element, struct text name)
{

    unsigned int i;

    for (i = 0; i < records->count; i++)
    {

        if (matchtext(maketext(records->names[i]), name))
            return;

    }

    if (records->count < NUM_DEVICES && name.length < DEVICE_SIZE)
    {

        records->elements[records->count] = element;

        cstring_write_fmt(records->names[records->count], DEVICE_SIZE, 0, "%w\\0", name.start, &name.length);

        records->count++;

    }

}

static void findrecords(struct records *records, unsigned int field, unsigned int array)
{

    struct text key = getattribute(field, "key");
    struct text kind = getattribute(field, "discover");
    unsigned int i;

    records->count = 0;

    if (istyped(file, array, NODE_ARRAY))
    {

        unsigned int element;

        for (element = array + 1; element < file->nodes[array].next; element = file->nodes[element].next)
            addrecord(records, element, getrecordlabel(element, key));

    }

    for (i = 0; kind.length && i < NUM_DEVICES; i++)
    {

        char name[DEVICE_SIZE];

        cstring_write_fmt(name, DEVICE_SIZE, 0, "%w/%u\\0", kind.start, &kind.length, &i);

        if (channel_lookup(name))
            addrecord(records, NODE_NONE, maketext(name));

    }

}

static unsigned int writeplain(char *buffer, unsigned int size, unsigned int offset, struct text text)
{

    unsigned int count = 0;

    while (text.length)
    {

        unsigned int colon = buffer_findbyte(text.start, text.length, ':');
        unsigned int slash = buffer_findbyte(text.start, text.length, '/');
        unsigned int length = (colon < slash) ? colon : slash;

        count += buffer_write(buffer, size, text.start, length, offset + count);

        if (length == text.length)
            break;

        text.start += length + 1;
        text.length -= length + 1;

    }

    return count;

}

static void loadside(unsigned int field, unsigned int element, struct text name)
{

    unsigned int from = findchild(&schema, field, maketext("from"));
    struct text path = getattribute(from, "path");
    struct text key = getattribute(field, "key");
    char sidepath[PATH_SIZE];
    unsigned int count = 0;
    unsigned int array;
    unsigned int child;

    sideelement = NODE_NONE;

    if (!istyped(&schema, from, NODE_OBJECT) || !path.length || !checkwhen(element, getattribute(from, "when"), getlist(field, "fields")))
        return;

    while (path.length)
    {

        unsigned int open = buffer_findbyte(path.start, path.length, '{');
        unsigned int close;

        count += buffer_write(sidepath, PATH_SIZE - 1, path.start, open, count);

        if (open == path.length)
            break;

        close = open + buffer_findbyte(path.start + open, path.length - open, '}');
        count += writeplain(sidepath, PATH_SIZE - 1, count, name);

        if (close == path.length)
            break;

        path.start += close + 1;
        path.length -= close + 1;

    }

    sidepath[count] = '\0';

    if (load(&side, sidepath))
        return;

    array = findpath(&side, 0, getattribute(field, "path"));

    if (!istyped(&side, array, NODE_ARRAY))
        return;

    for (child = array + 1; child < side.nodes[array].next; child = side.nodes[child].next)
    {

        unsigned int node = findchild(&side, child, key);

        if (istyped(&side, node, NODE_SCALAR) && matchtext(gettext(&side, node), name))
        {

            sideelement = child;

            return;

        }

    }

}

static void renderrecords(struct budget *budget, unsigned int field, unsigned int array)
{

    struct records records;
    struct text label = getattribute(field, "label");
    unsigned int index;

    findrecords(&records, field, array);

    if (config->selected[field] >= records.count)
        config->selected[field] = 0;

    index = config->selected[field];

    if (take(budget, ROW_COST))
    {

        unsigned int i;
        char id[ID_SIZE];

        cstring_write_fmt(id, ID_SIZE, 0, "k%u\\0", &field);
        addchooser(id, (label.length) ? label : maketext("Device"), "record", records.count, (records.count) ? maketext(records.names[index]) : maketext("None found"));

        for (i = 0; i < records.count; i++)
            addchoice(id, i, maketext(records.names[i]));

    }

    if (!records.count)
        return;

    if (records.elements[index] == NODE_NONE)
    {

        newrecord = field;

        cstring_write_fmt(newdevice, DEVICE_SIZE, 0, "%s\\0", records.names[index]);

    }

    loadside(field, records.elements[index], maketext(records.names[index]));
    renderfields(budget, getlist(field, "fields"), records.elements[index]);

    newrecord = NODE_NONE;
    sideelement = NODE_NONE;

}

static void renderfield(struct budget *budget, unsigned int field, unsigned int context)
{

    if (istype(field, "table") || istype(field, "records"))
    {

        struct target target = resolve(context, field);

        if (istype(field, "records"))
            renderrecords(budget, field, target.node);
        else if (istyped(file, target.node, NODE_ARRAY))
            rendertable(budget, field, target.node);
        else
            rendermissing(budget, field);

    }

    else
    {

        rendervalue(budget, field, context);

    }

}

static void renderfields(struct budget *budget, unsigned int fields, unsigned int context)
{

    unsigned int field;

    if (fields == NODE_NONE)
        return;

    for (field = fields + 1; field < schema.nodes[fields].next; field = schema.nodes[field].next)
        renderfield(budget, field, context);

}

static unsigned int getsection(void)
{

    unsigned int sections = findchild(&schema, 0, maketext("sections"));

    if (section >= countchildren(&schema, sections))
        section = 0;

    return getchild(&schema, sections, section);

}

static void renderbody(struct budget *budget)
{

    if (nfiles && config->loaded)
        renderfields(budget, getlist(getsection(), "fields"), 0);

}

static void writearealabel(struct arealabel *label, unsigned int index)
{

    struct area *entry = &areas[index];
    char *name = files[entry->file].path + fs_dirlength(files[entry->file].path);
    unsigned int shared = 0;
    unsigned int i;

    for (i = 0; i < nareas; i++)
    {

        if (i != index && cstring_match(areas[i].label, entry->label))
            shared = 1;

    }

    if (shared)
        cstring_write_fmt(label->text, LABEL_SIZE, 0, "%s (%s)\\0", entry->label, name);
    else
        cstring_write_fmt(label->text, LABEL_SIZE, 0, "%s\\0", entry->label);

}

static unsigned int haschanges(void)
{

    unsigned int i;

    for (i = 0; i < nfiles; i++)
    {

        if (files[i].changed)
            return 1;

    }

    return 0;

}

static void render(char *status)
{

    struct budget budget;
    struct arealabel label;

    budget.used = 0;
    budget.full = 0;

    if (nareas)
        writearealabel(&label, area);
    else
        cstring_write_fmt(label.text, LABEL_SIZE, 0, "No file\\0");

    reserve();

    outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "= area label \"%s\"\n- content\n+ box id \"content\" in \"main\" flow \"vertical-stretch\" padding \"2\" overflow \"scroll\" span \"1\"\n", label.text);

    renderbody(&budget);
    reserve();

    if (nfiles)
        outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "= window label \"Settings (%s)\"\n", config->path + fs_dirlength(config->path));

    outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "= save mode \"%s\"\n= status label \"%s\"\n", (haschanges()) ? "normal" : "disabled", (budget.full && !status[0]) ? "List cut short, too many entries" : status);

    flush();

}

static void sendareas(void)
{

    unsigned int index;

    reserve();

    outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "@- areas\n");

    for (index = 0; index < nareas; index++)
    {

        struct arealabel label;

        writearealabel(&label, index);

        reserve();

        outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "@ areas \"%u\" label \"%s\"\n", &index, label.text);

    }

}

static void setarea(unsigned int index)
{

    if (index >= nareas)
        index = 0;

    area = index;
    config = &files[areas[index].file];
    file = &config->document;
    section = areas[index].section;

    if (schemaowner != areas[index].file)
    {

        loadschema();

        schemaowner = areas[index].file;

    }

}

static unsigned int findarea(unsigned int index)
{

    unsigned int i;

    for (i = 0; i < nareas; i++)
    {

        if (areas[i].file == index)
            return i;

    }

    return 0;

}

static void addareas(unsigned int index)
{

    unsigned int sections = findchild(&schema, 0, maketext("sections"));
    unsigned int entry;
    unsigned int count = 0;

    for (entry = sections + 1; entry < schema.nodes[sections].next && nareas < NUM_AREAS; entry = schema.nodes[entry].next)
    {

        struct text label = getattribute(entry, "label");

        if (!label.length)
            label = maketext("Values");

        areas[nareas].file = index;
        areas[nareas].section = count++;

        cstring_write_fmt(areas[nareas].label, AREA_SIZE, 0, "%w\\0", label.start, &label.length);

        nareas++;

    }

}

static struct opened openschema(char *path)
{

    unsigned int count = cstring_length(path);
    unsigned int length = count - 1;
    struct opened opened;
    unsigned int i;

    opened.file = NUM_FILES;
    opened.error = 0;

    if (count < 5 || !buffer_match(path + count - 4, ".mqs", 4))
    {

        opened.error = "Not a schema (.mqs) file";

        return opened;

    }

    for (i = 0; i < nfiles; i++)
    {

        if (cstring_match(files[i].schemapath, path))
        {

            opened.file = i;

            return opened;

        }

    }

    if (nfiles >= NUM_FILES)
    {

        opened.error = "Too many files open";

        return opened;

    }

    config = &files[nfiles];
    file = &config->document;
    config->changed = 0;
    config->loaded = 0;
    schemaowner = nfiles;

    cstring_write_fmt(config->schemapath, PATH_SIZE, 0, "%s\\0", path);
    cstring_write_fmt(config->path, PATH_SIZE, 0, "%w\\0", path, &length);
    buffer_clear(config->selected, sizeof (config->selected));

    if (!loadschema())
    {

        opened.error = "Schema could not be read";
        schemaowner = NUM_FILES;

        return opened;

    }

    if (exists(config->path))
        opened.error = load(file, config->path);
    else
        startempty();

    if (opened.error)
        return opened;

    config->loaded = 1;
    opened.file = nfiles++;

    addareas(opened.file);

    return opened;

}

static void addline(struct batch *batch, struct text text)
{

    if (batch->count + text.length + 1 >= LINES_SIZE)
        return;

    batch->count += buffer_write(batch->data, LINES_SIZE, text.start, text.length, batch->count);
    batch->count += buffer_write(batch->data, LINES_SIZE, "\n", 1, batch->count);

}

static void addkind(struct batch *batch, struct text kind, unsigned int context)
{

    char line[LINE_SIZE];
    struct text text;
    unsigned int count = 0;
    unsigned int child;

    if (!istyped(file, context, NODE_OBJECT))
        return;

    count += buffer_write(line, LINE_SIZE, kind.start, kind.length, count);

    for (child = context + 1; child < file->nodes[context].next; child = file->nodes[child].next)
    {

        if (istyped(file, child, NODE_SCALAR))
        {

            struct text key = getkey(file, child);
            struct text value = gettext(file, child);

            count += cstring_write_fmt(line, LINE_SIZE, count, " %w \"%w\"", key.start, &key.length, value.start, &value.length);

        }

    }

    text.start = line;
    text.length = count;

    addline(batch, text);

}

static void addfile(struct batch *batch)
{

    unsigned int list = findchild(&schema, 0, maketext("apply"));
    unsigned int entry;

    if (!istyped(&schema, list, NODE_ARRAY))
        return;

    for (entry = list + 1; entry < schema.nodes[list].next; entry = schema.nodes[entry].next)
    {

        struct text line = getattribute(entry, "line");
        struct text query = getattribute(entry, "query");
        struct text kind = getattribute(entry, "kind");

        if (line.length)
            addline(batch, line);

        if (!kind.length)
            continue;

        if (query.length)
        {

            unsigned int array = findpath(file, 0, query);
            unsigned int element;

            if (!istyped(file, array, NODE_ARRAY))
                continue;

            for (element = array + 1; element < file->nodes[array].next; element = file->nodes[element].next)
                addkind(batch, kind, element);

        }

        else
        {

            addkind(batch, kind, 0);

        }

    }

}

static unsigned int sendlines(unsigned int target, struct batch *batch)
{

    unsigned int offset = 0;

    while (offset < batch->count)
    {

        unsigned int length = batch->count - offset;

        if (length > MESSAGE_SIZE)
        {

            length = MESSAGE_SIZE;

            while (length && batch->data[offset + length - 1] != '\n')
                length--;

            if (!length)
                return 0;

        }

        if (!channel_send(target, MESSAGE_TYPE_CONFIG, length, batch->data + offset))
            return 0;

        offset += length;

    }

    return 1;

}

static unsigned int senddocument(unsigned int target, unsigned int wrap)
{

    char *name = config->schemapath + fs_dirlength(config->schemapath);
    unsigned int namelength = cstring_length(name) - 4;
    char data[MESSAGE_SIZE];
    unsigned int count;

    if (!wrap)
        return channel_send(target, MESSAGE_TYPE_CONFIG, file->count, file->data);

    /* the config service passes it on to the tasks linked by this name */
    count = cstring_write_fmt(data, MESSAGE_SIZE, 0, "{\n%w: %w\n}\n", name, &namelength, file->data, &file->count);

    return count < MESSAGE_SIZE && channel_send(target, MESSAGE_TYPE_CONFIG, count, data);

}

/* opened for one window, the lines go to its task only; otherwise the config service passes them to every linked task */
static void publish(unsigned int source)
{

    unsigned int instance = option_getdecimal("instance");
    unsigned int target = (instance) ? instance : channel_lookup(option_getstring("config-service"));
    unsigned int failed = 0;
    unsigned int i;

    if (!target)
    {

        channel_send_fmt(source, MESSAGE_TYPE_DATA, "= status label \"Config service not found: %s\"\n", option_getstring("config-service"));

        return;

    }

    batch.count = 0;

    for (i = 0; i < nfiles; i++)
    {

        if (!files[i].loaded)
            continue;

        config = &files[i];
        file = &config->document;

        if (schemaowner != i)
        {

            loadschema();

            schemaowner = i;

        }

        /* a schema with defaults and nothing to apply as lines is for a task that keeps its config as a document */
        if (istyped(&schema, findchild(&schema, 0, maketext("defaults")), NODE_OBJECT) && findchild(&schema, 0, maketext("apply")) == NODE_NONE)
            failed += !senddocument(target, !instance);
        else
            addfile(&batch);

    }

    setarea(area);

    if (!sendlines(target, &batch) || failed)
        channel_send_fmt(source, MESSAGE_TYPE_DATA, "= status label \"Could not apply\"\n");

}

static void spawnselect(void)
{

    unsigned int target = fs_spawn("initrd:bin/wfile");

    if (target)
    {

        channel_sendoption(target, "mode", "select");
        channel_sendoption(target, "wm-service", option_getstring("wm-service"));
        channel_send(target, MESSAGE_TYPE_MAIN, 0, 0);
        channel_send(target, MESSAGE_TYPE_TERM, 0, 0);

    }

}

static unsigned int readpart(struct text *text)
{

    unsigned int dash = buffer_findbyte(text->start, text->length, '-');
    unsigned int skip = (dash < text->length) ? dash + 1 : dash;
    unsigned int value = cstring_read_value(text->start, dash, 10);

    text->start += skip;
    text->length -= skip;

    return value;

}

/* the target is named by the widget id written by writename, after a letter for the cycle or button around it */
static struct target gettarget(struct line_value id)
{

    struct target target;
    struct text name;

    target.node = NODE_NONE;
    target.parent = NODE_NONE;
    target.field = NODE_NONE;
    target.enabled = 1;
    target.create = NODE_NONE;
    target.device[0] = '\0';
    name.start = id.start;
    name.length = id.length;

    if (name.length > 1 && (buffer_match(name.start, "c", 1) || buffer_match(name.start, "b", 1)))
    {

        name.start++;
        name.length--;

    }

    if (name.length < 2)
        return target;

    name.start++;
    name.length--;

    if (buffer_match(name.start - 1, "n", 1))
    {

        target.node = readpart(&name);

    }

    else if (buffer_match(name.start - 1, "m", 1))
    {

        target.parent = readpart(&name);
        target.field = readpart(&name);

    }

    else if (buffer_match(name.start - 1, "d", 1))
    {

        target.create = readpart(&name);
        target.field = readpart(&name);

        if (name.length < DEVICE_SIZE)
            cstring_write_fmt(target.device, DEVICE_SIZE, 0, "%w\\0", name.start, &name.length);

    }

    return target;

}

static void edit(unsigned int source, struct target target, char *value, unsigned int redraw)
{

    if (apply(target, value))
    {

        config->changed = 1;

        if (redraw || target.node == NODE_NONE)
            render("");
        else
            channel_send_fmt(source, MESSAGE_TYPE_DATA, "= save mode \"normal\"\n= status label \"\"\n");

    }

    else if (config->loaded)
    {

        channel_send_fmt(source, MESSAGE_TYPE_DATA, "= status label \"Value not accepted: no quotes allowed\"\n");

    }

    else
    {

        render("Edit broke the file, not saving");

    }

}

static void save(unsigned int source)
{

    unsigned int failed = 0;
    unsigned int i;

    for (i = 0; i < nfiles; i++)
    {

        if (!files[i].changed)
            continue;

        if (files[i].loaded && savefile(files[i].path, files[i].document.data, files[i].document.count))
            files[i].changed = 0;
        else
            failed++;

    }

    channel_send_fmt(source, MESSAGE_TYPE_DATA, "= save mode \"%s\"\n= status label \"%s\"\n", (failed) ? "normal" : "disabled", (failed) ? "Could not save every file" : "Saved");

}

static void onmain(struct message *message)
{

    wm = channel_lookup(option_getstring("wm-service"));

    if (wm)
    {

        char *alfi = "initrd:data/alfi/wsettings.alfi";

        channel_send(wm, MESSAGE_TYPE_WMRENDERFILE, cstring_length_zero(alfi), alfi);

        if (nareas)
            setarea(0);

        sendareas();
        render((pending[0] || nfiles) ? pending : "Open a schema (.mqs) file");

        pending[0] = '\0';

        channel_hold();
        channel_send(wm, MESSAGE_TYPE_WMUNMAP, 0, 0);

    }

}

static void onpath(struct message *message)
{

    struct opened opened;

    if (isselecting)
    {

        isselecting = 0;

        if (nfiles && selectingfile == areas[area].file)
            edit(wm, selecting, message->data, 1);

        return;

    }

    opened = openschema(message->data);

    if (opened.error && !pending[0])
        cstring_write_fmt(pending, LABEL_SIZE, 0, "%s: %s\\0", opened.error, message->data);

    if (!wm)
        return;

    if (opened.file < nfiles)
    {

        setarea((isopening) ? findarea(opened.file) : area);
        sendareas();
        render((opened.error) ? pending : "");

    }

    else
    {

        if (nareas)
            setarea(area);

        render(pending);

    }

    pending[0] = '\0';
    isopening = 0;

}

static void handleevent(unsigned int source, char *data, unsigned int count)
{

    unsigned int length = buffer_findbyte(data, count, '\n');
    char *text = data + length + (length < count);
    struct line_value id = line_getvalue(data, length, "id");
    struct line_value key = line_getvalue(data, length, "key");

    if (line_iskind(data, length, "open"))
    {

        isselecting = 0;
        isopening = 1;

        spawnselect();

        return;

    }

    if (!nfiles)
        return;

    if (line_iskind(data, length, "change"))
    {

        edit(source, gettarget(id), text, 0);

    }

    else if (line_iskind(data, length, "choose"))
    {

        char value[VALUE_SIZE + 1];

        if (key.length <= VALUE_SIZE)
        {

            cstring_write_fmt(value, VALUE_SIZE + 1, 0, "%w\\0", key.start, &key.length);
            edit(source, gettarget(id), value, 1);

        }

    }

    else if (line_iskind(data, length, "record") || line_iskind(data, length, "group"))
    {

        unsigned int field = (id.length > 2) ? cstring_read_value(id.start + 2, id.length - 2, 10) : NUM_NODES;

        if (field < NUM_NODES)
            config->selected[field] = cstring_read_value(key.start, key.length, 10);

        render("");

    }

    else if (line_iskind(data, length, "area"))
    {

        setarea(cstring_read_value(key.start, key.length, 10));
        render("");

    }

    else if (line_iskind(data, length, "select"))
    {

        selecting = gettarget(id);
        selectingfile = areas[area].file;
        isselecting = 1;

        spawnselect();

    }

    else if (line_iskind(data, length, "save"))
    {

        save(source);

    }

    else if (line_iskind(data, length, "apply"))
    {

        publish(source);

    }

}

static void onwmevent(struct message *message)
{

    struct message_wmevent *event = message_validate(MESSAGE_TYPE_WMEVENT, message->data, message->length);

    if (event)
        handleevent(message->source, (char *)(event + 1), event->length - 1);

}

void init(void)
{

    option_add("wm-service", "wm");
    option_add("config-service", "config");
    option_add("instance", "");
    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_PATH, onpath);
    channel_bind(MESSAGE_TYPE_WMEVENT, onwmevent);

}

