#include <fudge.h>
#include <abi.h>

#define INPUT_SIZE                      0x10000
#define NUM_NODES                       2048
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
#define ROW_COST                        7
#define LINK_SIZE                       128
#define NUM_CHOSEN                      8
#define NUM_UNITS                       8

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

struct chosen
{

    unsigned int field;
    char name[DEVICE_SIZE];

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
    char data[INPUT_SIZE];
    struct mq_node nodes[NUM_NODES];
    struct mq_document document;
    unsigned int loaded;
    unsigned int changed;
    unsigned int selected[NUM_NODES];
    struct chosen chosen[NUM_CHOSEN];
    unsigned int nchosen;
    unsigned int scoped;
    unsigned int unapplied;
    char key[ID_SIZE];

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
static struct mq_document *file = &files[0].document;
static char schemadata[INPUT_SIZE];
static struct mq_node schemanodes[NUM_NODES];
static struct mq_document schema;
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
static unsigned int iscut;
static unsigned int newrecord = MQ_NONE;
static char newdevice[DEVICE_SIZE];
static struct mq_node replynodes[NUM_NODES];
static unsigned int units[NUM_UNITS];
static unsigned char dropped[NUM_NODES];
static char savedata[INPUT_SIZE];
static unsigned int nunits;

static void setdocument(struct mq_document *document, char *data, struct mq_node *nodes)
{

    document->data = data;
    document->count = 0;
    document->nodes = nodes;
    document->maxnodes = NUM_NODES;
    document->nnodes = 0;

}

static char *load(struct mq_document *document, char *path)
{

    unsigned int target = fs_auth(path);
    unsigned int id = (target) ? fs_walk(target, 0, path) : 0;

    document->count = 0;
    document->nnodes = 0;

    if (id)
    {

        document->count = fs_read_full(target, id, document->data, INPUT_SIZE, 0);

        if (document->count != INPUT_SIZE)
        {

            if (!mq_parse(document))
                return "File could not be parsed";

        }

        else
        {

            return "File is too large";

        }

    }

    else
    {

        return "Could not open file";

    }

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

        id = fs_create(target, parent, RECORD_TYPE_NORMAL, name, cstring_length(name));

        return id && fs_write(target, id, buffer, count, 0) == count;

    }

    return 0;

}

static unsigned int countchildren(struct mq_document *document, unsigned int parent)
{

    unsigned int count = 0;
    unsigned int child;

    for (child = parent + 1; child < document->nodes[parent].next; child = document->nodes[child].next)
        count++;

    return count;

}

static struct mq_text getattribute(unsigned int field, char *key)
{

    unsigned int id = mq_findchild(&schema, field, mq_maketext(key));

    return (mq_istyped(&schema, id, MQ_NODE_SCALAR)) ? mq_gettext(&schema, id) : mq_maketext("");

}

static unsigned int getlist(unsigned int field, char *key)
{

    unsigned int id = mq_findchild(&schema, field, mq_maketext(key));

    return (mq_istyped(&schema, id, MQ_NODE_ARRAY)) ? id : MQ_NONE;

}

static unsigned int istype(unsigned int field, char *type)
{

    struct mq_text value = getattribute(field, "type");

    return mq_matchtext((value.length) ? value : mq_maketext("text"), mq_maketext(type));

}

static struct mq_text lastsegment(struct mq_text path)
{

    unsigned int dot;

    for (dot = buffer_findbyte(path.start, path.length, '.'); dot < path.length; dot = buffer_findbyte(path.start, path.length, '.'))
    {

        path.start += dot + 1;
        path.length -= dot + 1;

    }

    return path;

}

static void resolve(struct target *target, unsigned int context, unsigned int field)
{

    struct mq_text path = getattribute(field, "path");

    target->node = context;
    target->parent = MQ_NONE;
    target->field = field;
    target->enabled = 1;
    target->create = MQ_NONE;
    target->device[0] = '\0';

    if (context == MQ_NONE && newrecord != MQ_NONE)
    {

        target->create = newrecord;

        cstring_write_fmt(target->device, DEVICE_SIZE, 0, "%s\\0", newdevice);

    }

    while (path.length && target->node != MQ_NONE)
    {

        struct mq_text key = path;

        key.length = buffer_findbyte(path.start, path.length, '.');
        target->parent = target->node;
        target->node = mq_findchild(file, target->parent, key);
        path.start += key.length;
        path.length -= key.length;

        if (path.length)
        {

            path.start++;
            path.length--;

        }

    }

    if (path.length)
        target->parent = MQ_NONE;

}

static unsigned int checkwhen(unsigned int context, struct mq_text when, unsigned int fields)
{

    struct mq_text key = when;

    key.length = buffer_findbyte(when.start, when.length, '=');

    if (key.length != when.length)
    {

        struct mq_text value;
        unsigned int node;

        value.start = when.start + key.length + 1;
        value.length = when.length - key.length - 1;
        node = mq_findchild(file, context, key);

        if (!mq_istyped(file, node, MQ_NODE_SCALAR))
        {

            if (fields != MQ_NONE)
            {

                unsigned int sibling;

                for (sibling = fields + 1; sibling < schema.nodes[fields].next; sibling = schema.nodes[sibling].next)
                {

                    if (mq_matchtext(getattribute(sibling, "path"), key))
                        return mq_matchtext(getattribute(sibling, "default"), value);

                }

            }

        }

        else
        {

            return mq_matchtext(mq_gettext(file, node), value);

        }

    }

    else
    {

        return 1;

    }

    return 0;

}

static unsigned int isenabled(unsigned int context, unsigned int field)
{

    return checkwhen(context, getattribute(field, "when"), schema.nodes[field].parent);

}

static unsigned int ishidden(unsigned int context, unsigned int field)
{

    struct mq_text hide = getattribute(field, "hide");

    return hide.length && checkwhen(context, hide, schema.nodes[field].parent);

}

static unsigned int isvalid(char *value)
{

    unsigned int length = (value) ? cstring_length(value) : 0;

    return value && length <= VALUE_SIZE && buffer_findbyte(value, length, '"') == length;

}

static unsigned int writevalue(char *buffer, unsigned int offset, char *value)
{

    return cstring_write_fmt(buffer, INSERT_SIZE, offset, "\"%s\"", value);

}

static unsigned int splice(unsigned int offset, unsigned int removed, char *text, unsigned int length)
{

    static char copy[INPUT_SIZE];
    unsigned int count = 0;

    if (file->count - removed + length < INPUT_SIZE)
    {

        count += buffer_write(copy, INPUT_SIZE, file->data, offset, count);
        count += buffer_write(copy, INPUT_SIZE, text, length, count);
        count += buffer_write(copy, INPUT_SIZE, file->data + offset + removed, file->count - offset - removed, count);

        buffer_copy(file->data, copy, count);

        file->count = count;
        config->loaded = mq_parse(file);

    }

    else
    {

        return 0;

    }

    return config->loaded;

}

static unsigned int change(unsigned int id, char *value)
{

    char buffer[INSERT_SIZE];
    struct mq_node *node;

    if (isvalid(value) && mq_istyped(file, id, MQ_NODE_SCALAR))
    {

        node = &file->nodes[id];

    }

    else
    {

        return 0;

    }

    return splice(node->start, node->length, buffer, writevalue(buffer, 0, value));

}

static unsigned int insert(unsigned int parent, struct mq_text key, char *value, unsigned int raw)
{

    char buffer[INSERT_SIZE];
    unsigned int last = MQ_NONE;
    unsigned int offset;
    unsigned int count = 0;

    if (isvalid(value) && key.length && key.length <= LABEL_SIZE)
    {

        if (mq_istyped(file, parent, MQ_NODE_OBJECT))
        {

            struct mq_node *node;
            unsigned int child;
            unsigned int multiline;

            node = &file->nodes[parent];
            multiline = buffer_findbyte(file->data + node->start, node->length, '\n') < node->length;

            for (child = parent + 1; child < node->next; child = file->nodes[child].next)
                last = child;

            if (last == MQ_NONE && multiline)
            {

                unsigned int line = node->start;

                while (line && (file->data[line - 1] == ' ' || file->data[line - 1] == '\t'))
                    line--;

                offset = node->start + 1;
                count += cstring_write_fmt(buffer, INSERT_SIZE, count, "\n");
                count += buffer_write(buffer, INSERT_SIZE, file->data + line, node->start - line, count);
                count += cstring_write_fmt(buffer, INSERT_SIZE, count, "  ");

            }

            else if (last == MQ_NONE)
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

            count += cstring_write_fmt(buffer, INSERT_SIZE, count, "%w ", key.start, &key.length);
            count += (raw) ? cstring_write_fmt(buffer, INSERT_SIZE, count, "%s", value) : writevalue(buffer, count, value);

            if (last == MQ_NONE && !multiline)
                count += cstring_write_fmt(buffer, INSERT_SIZE, count, " ");

        }

        else
        {

            return 0;

        }

    }

    else
    {

        return 0;

    }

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
    struct mq_node *node = &file->nodes[array];
    unsigned int last = MQ_NONE;
    unsigned int child;
    unsigned int count = 0;
    unsigned int offset;

    for (child = array + 1; child < node->next; child = file->nodes[child].next)
        last = child;

    if (last != MQ_NONE)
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

    return splice(offset, (last == MQ_NONE) ? node->length - 2 : 0, buffer, count);

}

static unsigned int createrecord(struct target *target, char *value)
{

    char element[INSERT_SIZE];
    struct target array;
    struct mq_text key = getattribute(target->create, "key");
    unsigned int fields = getlist(target->create, "fields");
    unsigned int count = 0;

    if (target->create != MQ_NONE)
    {

        if (isvalid(value) && isvalid(target->device) && key.length)
        {

            resolve(&array, 0, target->create);

            if (array.node == MQ_NONE)
            {

                if (!insert(array.parent, lastsegment(getattribute(target->create, "path")), "[]", 1))
                    return 0;

                resolve(&array, 0, target->create);

            }

            if (mq_istyped(file, array.node, MQ_NODE_ARRAY))
            {

                unsigned int field;

                count += cstring_write_fmt(element, INSERT_SIZE, count, "{ %w ", key.start, &key.length);
                count += writevalue(element, count, target->device);

                for (field = fields + 1; fields != MQ_NONE && field < schema.nodes[fields].next; field = schema.nodes[field].next)
                {

                    struct mq_text path = getattribute(field, "path");
                    struct mq_text fallback = getattribute(field, "default");
                    char text[VALUE_SIZE + 1];

                    if (field != target->field && (!fallback.length || fallback.length > VALUE_SIZE))
                        continue;

                    if (buffer_findbyte(path.start, path.length, '.') < path.length)
                        continue;

                    cstring_write_fmt(text, VALUE_SIZE + 1, 0, "%w\\0", fallback.start, &fallback.length);
                    count += cstring_write_fmt(element, INSERT_SIZE, count, " %w ", path.start, &path.length);
                    count += writevalue(element, count, (field == target->field) ? value : text);

                }

                count += cstring_write_fmt(element, INSERT_SIZE, count, " }");

            }

            else
            {

                return 0;

            }

        }

        else
        {

            return 0;

        }

    }

    else
    {

        return 0;

    }

    return append(array.node, element, count);

}

static unsigned int apply(struct target *target, char *value)
{

    if (target->node == MQ_NONE)
    {

        if (target->parent != MQ_NONE)
            return insert(target->parent, lastsegment(getattribute(target->field, "path")), value, 0);

    }

    else
    {

        return change(target->node, value);

    }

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

    return mq_istyped(&schema, mq_findchild(&schema, 0, mq_maketext("sections")), MQ_NODE_ARRAY);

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

    if (budget->used + cost <= NUM_WIDGETS)
    {

        budget->used += cost;

    }

    else
    {

        budget->full = 1;

        return 0;

    }

    return 1;

}

static void writename(struct name *name, struct target *target)
{

    if (target->node != MQ_NONE)
    {

        cstring_write_fmt(name->id, ID_SIZE, 0, "n%u\\0", &target->node);

    }

    else if (target->parent != MQ_NONE)
    {

        cstring_write_fmt(name->id, ID_SIZE, 0, "m%u-%u\\0", &target->parent, &target->field);

    }

    else
    {

        cstring_write_fmt(name->id, ID_SIZE, 0, "d%u-%u-%s\\0", &target->create, &target->field, target->device);

    }

}

static struct mq_text getvalue(struct target *target)
{

    struct mq_text value;

    if (mq_istyped(file, target->node, MQ_NODE_SCALAR))
        value = mq_gettext(file, target->node);
    else
        value = getattribute(target->field, "default");

    if (value.length > VALUE_SIZE)
        value.length = VALUE_SIZE;

    return value;

}

static unsigned int iseditable(struct target *target)
{

    if (target->enabled)
    {

        if (target->node == MQ_NONE)
            return target->parent != MQ_NONE || target->create != MQ_NONE;

    }

    else
    {

        return 0;

    }

    return mq_istyped(file, target->node, MQ_NODE_SCALAR) && mq_gettext(file, target->node).length <= VALUE_SIZE;

}

static void beginrow(char *id)
{

    reserve();

    outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "+ layout id \"%s-row\" in \"content\" flow \"horizontal-stretch\" spacing \"2\" padding \"1\"\n", id);

}

static void addlabel(char *id, struct mq_text label)
{

    outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "+ panel id \"%s-label\" in \"%s-row\" flow \"stretch\" padding \"3\" span \"1\"\n+ text in \"%s-label\" valign \"middle\" label \"%w\"\n+ layout id \"%s-value\" in \"%s-row\" flow \"horizontal-stretch\" spacing \"2\" span \"2\"\n", id, id, id, label.start, &label.length, id, id);

}

static void addtext(char *parent, struct mq_text text, char *weight)
{

    reserve();

    outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "+ text in \"%s\" valign \"middle\" weight \"%s\" span \"1\" label \"%w\"\n", parent, weight, text.start, &text.length);

}

static void addbox(char *parent, struct target *target, char *event)
{

    struct name name;
    struct mq_text value = getvalue(target);

    writename(&name, target);

    reserve();

    outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "+ box id \"%s\" in \"%s\" mode \"%s\" padding \"3\" flow \"stretch\" span \"1\" onchange \"%s\"\n+ text in \"%s\" label \"%w\"\n", name.id, parent, (iseditable(target)) ? "edit" : "disabled", event, name.id, value.start, &value.length);

}

static void addselect(char *parent, struct target *target)
{

    struct name name;

    writename(&name, target);

    outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "+ button id \"b%s\" in \"%s\" mode \"%s\" label \"Select\" onclick \"select\"\n", name.id, parent, (iseditable(target)) ? "normal" : "disabled");

}

static struct mq_text getchoicelabel(unsigned int options, struct mq_text value)
{

    unsigned int option;

    if (options != MQ_NONE)
    {

        for (option = options + 1; option < schema.nodes[options].next; option = schema.nodes[option].next)
        {

            if (mq_matchtext(getattribute(option, "value"), value))
                return getattribute(option, "label");

        }

    }

    return (value.length) ? value : mq_maketext("Not set");

}

static struct mq_text getrecorddevice(struct target *target)
{

    unsigned int element = (target->node != MQ_NONE) ? file->nodes[target->node].parent : target->parent;
    unsigned int fields = schema.nodes[target->field].parent;
    unsigned int node;

    if (target->create == MQ_NONE)
    {

        if (element != MQ_NONE && fields != MQ_NONE)
        {

            node = mq_findchild(file, element, getattribute(schema.nodes[fields].parent, "key"));

        }

        else
        {

            return mq_maketext("");

        }

    }

    else
    {

        return mq_maketext(target->device);

    }

    return (mq_istyped(file, node, MQ_NODE_SCALAR)) ? mq_gettext(file, node) : mq_maketext("");

}

static void addvideomodes(struct name *name, struct target *target)
{

    struct mq_text device = getrecorddevice(target);

    if (device.length && device.length < DEVICE_SIZE)
    {

        struct message_videomodes videomodes;
        char channelname[DEVICE_SIZE];
        unsigned int channel;

        cstring_write_fmt(channelname, DEVICE_SIZE, 0, "%w\\0", device.start, &device.length);

        channel = channel_lookup(channelname);

        if (channel && channel_request(channel, MESSAGE_TYPE_VIDEOMODEREQUEST, 0, 0, MESSAGE_TYPE_VIDEOMODERESPONSE, sizeof (struct message_videomodes), &videomodes))
        {

            unsigned int i;

            for (i = 0; i < videomodes.count && i < MESSAGE_VIDEOMODES; i++)
            {

                struct message_videoconf *mode = &videomodes.modes[i];
                unsigned int bits = mode->bpp * 8;

                reserve();

                outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "@ c%s \"%ux%ux%u\" label \"%ux%ux%u\"\n", name->id, &mode->width, &mode->height, &bits, &mode->width, &mode->height, &bits);

            }

        }

    }

}

static void addcycle(char *parent, struct target *target)
{

    unsigned int options = getlist(target->field, "options");
    struct name name;
    struct mq_text label = getchoicelabel(options, getvalue(target));
    unsigned int option;

    writename(&name, target);

    reserve();

    outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "@- c%s\n+ cycle id \"c%s\" in \"%s\" mode \"%s\" span \"1\" data \"c%s\" onclick \"choose\" label \"%w\"\n", name.id, name.id, parent, (iseditable(target)) ? "normal" : "disabled", name.id, label.start, &label.length);

    for (option = options + 1; options != MQ_NONE && option < schema.nodes[options].next; option = schema.nodes[option].next)
    {

        struct mq_text value = getattribute(option, "value");
        struct mq_text text = getattribute(option, "label");

        reserve();

        outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "@ c%s \"%w\" label \"%w\"\n", name.id, value.start, &value.length, (text.length) ? text.start : value.start, (text.length) ? &text.length : &value.length);

    }

    if (mq_matchtext(getattribute(target->field, "source"), mq_maketext("videomodes")))
        addvideomodes(&name, target);

}

static void addcell(char *parent, struct target *target, unsigned int enabled)
{

    target->enabled = enabled;

    if (istype(target->field, "choice"))
    {

        addcycle(parent, target);

    }

    else if (istype(target->field, "path"))
    {

        addbox(parent, target, "change");
        addselect(parent, target);

    }

    else if (istype(target->field, "label"))
    {

        addtext(parent, getvalue(target), "normal");

    }

    else
    {

        addbox(parent, target, "change");

    }

}

static void addchooser(char *id, struct mq_text label, char *event, unsigned int count, struct mq_text current)
{

    beginrow(id);
    addlabel(id, label);

    outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "@- c%s\n+ cycle id \"c%s\" in \"%s-value\" mode \"%s\" span \"1\" data \"c%s\" onclick \"%s\" label \"%w\"\n", id, id, id, (count) ? "normal" : "disabled", id, event, current.start, &current.length);

}

static void addchoice(char *id, unsigned int index, struct mq_text label)
{

    reserve();

    outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "@ c%s \"%u\" label \"%w\"\n", id, &index, label.start, &label.length);

}

static void renderfields(struct budget *budget, unsigned int fields, unsigned int context);

static void rendervalue(struct budget *budget, unsigned int field, unsigned int context)
{

    if (take(budget, ROW_COST))
    {

        struct target target;
        char id[ID_SIZE];
        char value[ID_SIZE];

        resolve(&target, context, field);
        cstring_write_fmt(id, ID_SIZE, 0, "f%u\\0", &field);
        cstring_write_fmt(value, ID_SIZE, 0, "f%u-value\\0", &field);
        beginrow(id);
        addlabel(id, getattribute(field, "label"));
        addcell(value, &target, isenabled(context, field));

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
        addtext(value, mq_maketext("Not found"), "normal");

    }

}

static struct mq_text getprefix(unsigned int element, struct mq_text key)
{

    unsigned int node = mq_findchild(file, element, key);
    struct mq_text text = (mq_istyped(file, node, MQ_NODE_SCALAR)) ? mq_gettext(file, node) : mq_maketext("");

    text.length = buffer_findbyte(text.start, text.length, '-');

    return text;

}

static unsigned int isnewprefix(unsigned int array, unsigned int element, struct mq_text key)
{

    struct mq_text prefix = getprefix(element, key);
    unsigned int other;

    for (other = array + 1; other < element; other = file->nodes[other].next)
    {

        if (mq_matchtext(getprefix(other, key), prefix))
            return 0;

    }

    return 1;

}

static struct mq_text getgroup(unsigned int field, unsigned int array, struct mq_text key)
{

    unsigned int index = 0;
    unsigned int element;

    for (element = array + 1; element < file->nodes[array].next; element = file->nodes[element].next)
    {

        if (isnewprefix(array, element, key) && index++ == config->selected[field])
            return getprefix(element, key);

    }

    config->selected[field] = 0;

    return (array + 1 < file->nodes[array].next) ? getprefix(array + 1, key) : mq_maketext("");

}

static void addgroup(unsigned int field, unsigned int array, struct mq_text key, struct mq_text group)
{

    struct mq_text label = getattribute(field, "grouplabel");
    unsigned int index = 0;
    unsigned int element;
    char id[ID_SIZE];

    cstring_write_fmt(id, ID_SIZE, 0, "g%u\\0", &field);
    addchooser(id, (label.length) ? label : mq_maketext("Group"), "group", 1, group);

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

static void addtop(unsigned int field, unsigned int array, unsigned int columns, struct mq_text group)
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

        struct target target;

        resolve(&target, element, column);
        addlabel(id, getvalue(&target));
        cstring_write_fmt(cells, ID_SIZE, 0, "r%u-value\\0", &element);

        column = schema.nodes[column].next;

    }

    else
    {

        cstring_write_fmt(cells, ID_SIZE, 0, "r%u-row\\0", &element);

    }

    for (; column < schema.nodes[columns].next; column = schema.nodes[column].next)
    {

        struct target target;

        resolve(&target, element, column);
        addcell(cells, &target, isenabled(element, column));

    }

}

static void rendertable(struct budget *budget, unsigned int field, unsigned int array)
{

    unsigned int columns = getlist(field, "columns");
    struct mq_text key = getattribute(field, "group");

    if (columns != MQ_NONE && columns + 1 != schema.nodes[columns].next)
    {

        struct mq_text group;
        unsigned int cost;
        unsigned int element;

        cost = getcost(columns);
        group = (key.length) ? getgroup(field, array, key) : mq_maketext("");

        if (take(budget, ROW_COST + cost))
            addtop(field, array, columns, group);

        for (element = array + 1; element < file->nodes[array].next; element = file->nodes[element].next)
        {

            if (key.length && !mq_matchtext(getprefix(element, key), group))
                continue;

            if (take(budget, cost))
                addrow(element, columns);

        }

    }

}

static unsigned int findslot(unsigned int field)
{

    unsigned int i;

    for (i = 0; i < config->nchosen; i++)
    {

        if (config->chosen[i].field == field)
            return i;

    }

    return config->nchosen;

}

static char *getchosen(unsigned int field)
{

    unsigned int i = findslot(field);

    return (i < config->nchosen) ? config->chosen[i].name : "";

}

static void setchosen(unsigned int field, struct line_value name)
{

    unsigned int i = findslot(field);

    if (name.length < DEVICE_SIZE && i != NUM_CHOSEN)
    {

        if (i == config->nchosen)
            config->nchosen++;

        config->chosen[i].field = field;

        cstring_write_fmt(config->chosen[i].name, DEVICE_SIZE, 0, "%w\\0", name.start, &name.length);

    }

}

static unsigned int findchosen(struct records *records, char *name)
{

    unsigned int i;

    for (i = 0; i < records->count; i++)
    {

        if (cstring_match(records->names[i], name))
            return i;

    }

    return 0;

}

static struct mq_text getrecordlabel(unsigned int element, struct mq_text key)
{

    unsigned int node = mq_findchild(file, element, key);

    return (mq_istyped(file, node, MQ_NODE_SCALAR)) ? mq_gettext(file, node) : mq_maketext("?");

}

static void addrecord(struct records *records, unsigned int element, struct mq_text name)
{

    unsigned int i;

    for (i = 0; i < records->count; i++)
    {

        if (mq_matchtext(mq_maketext(records->names[i]), name))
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

    struct mq_text key = getattribute(field, "key");
    struct mq_text kind = getattribute(field, "discover");
    unsigned int i;

    records->count = 0;

    if (mq_istyped(file, array, MQ_NODE_ARRAY))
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
            addrecord(records, MQ_NONE, mq_maketext(name));

    }

}

static void renderrecords(struct budget *budget, unsigned int field, unsigned int array)
{

    struct records records;
    struct mq_text label = getattribute(field, "label");
    unsigned int index;

    findrecords(&records, field, array);

    index = findchosen(&records, getchosen(field));

    if (take(budget, ROW_COST))
    {

        unsigned int i;
        char id[ID_SIZE];

        cstring_write_fmt(id, ID_SIZE, 0, "k%u\\0", &field);
        addchooser(id, (label.length) ? label : mq_maketext("Device"), "record", records.count, (records.count) ? mq_maketext(records.names[index]) : mq_maketext("None found"));

        for (i = 0; i < records.count; i++)
        {

            reserve();

            outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "@ c%s \"%s\" label \"%s\"\n", id, records.names[i], records.names[i]);

        }

    }

    if (records.count)
    {

        if (records.elements[index] == MQ_NONE)
        {

            newrecord = field;

            cstring_write_fmt(newdevice, DEVICE_SIZE, 0, "%s\\0", records.names[index]);

        }

        renderfields(budget, getlist(field, "fields"), records.elements[index]);

        newrecord = MQ_NONE;

    }

}

static void renderfield(struct budget *budget, unsigned int field, unsigned int context)
{

    if (istype(field, "table") || istype(field, "records"))
    {

        struct target target;

        resolve(&target, context, field);

        if (istype(field, "records"))
            renderrecords(budget, field, target.node);
        else if (mq_istyped(file, target.node, MQ_NODE_ARRAY))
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

    if (fields != MQ_NONE)
    {

        unsigned int field;

        for (field = fields + 1; field < schema.nodes[fields].next; field = schema.nodes[field].next)
        {

            if (!ishidden(context, field))
                renderfield(budget, field, context);

        }

    }

}

static unsigned int getsection(void)
{

    unsigned int sections = mq_findchild(&schema, 0, mq_maketext("sections"));

    if (section >= countchildren(&schema, sections))
        section = 0;

    return mq_getchild(&schema, sections, section);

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

static unsigned int canapply(struct config *entry)
{

    return entry->loaded && (!entry->scoped || config_getdecimal("instance"));

}

static unsigned int hasapply(void)
{

    unsigned int i;

    for (i = 0; i < nfiles; i++)
    {

        if (canapply(&files[i]) && files[i].unapplied)
            return 1;

    }

    return 0;

}

static void render(void)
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

    if (nfiles && config->loaded)
        renderfields(&budget, getlist(getsection(), "fields"), 0);

    reserve();

    if (nfiles)
        outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "= window label \"Settings (%s)\"\n", config->path + fs_dirlength(config->path));

    outcount += cstring_write_fmt(out, MESSAGE_SIZE, outcount, "= save mode \"%s\"\n= apply mode \"%s\"\n", (haschanges()) ? "normal" : "disabled", (hasapply()) ? "normal" : "disabled");

    flush();

    if (budget.full && !iscut)
        channel_notify(0, MESSAGE_NOTIFY_WARNING, "List cut short, too many entries\n");

    iscut = budget.full;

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

    unsigned int sections = mq_findchild(&schema, 0, mq_maketext("sections"));
    unsigned int entry;
    unsigned int count = 0;

    for (entry = sections + 1; entry < schema.nodes[sections].next && nareas < NUM_AREAS; entry = schema.nodes[entry].next)
    {

        struct mq_text label = getattribute(entry, "label");

        if (!label.length)
            label = mq_maketext("Values");

        areas[nareas].file = index;
        areas[nareas].section = count++;

        cstring_write_fmt(areas[nareas].label, AREA_SIZE, 0, "%w\\0", label.start, &label.length);

        nareas++;

    }

}

static void linkunit(struct mq_text name)
{

    if (name.length && name.length < DEVICE_SIZE)
    {

        char text[DEVICE_SIZE];
        unsigned int channel;

        cstring_write_fmt(text, DEVICE_SIZE, 0, "%w\\0", name.start, &name.length);

        channel = channel_lookup(text);

        if (channel)
        {

            unsigned int i;

            for (i = 0; i < nunits; i++)
            {

                if (units[i] == channel)
                    return;

            }

            if (nunits < NUM_UNITS && channel_send(channel, MESSAGE_TYPE_LINK, 0, 0))
                units[nunits++] = channel;

        }

    }

}

static void linkfields(unsigned int fields)
{

    if (fields != MQ_NONE)
    {

        unsigned int field;

        for (field = fields + 1; field < schema.nodes[fields].next; field = schema.nodes[field].next)
        {

            if (istype(field, "records"))
                linkunit(getattribute(field, "discover"));

            linkfields(getlist(field, "fields"));

        }

    }

}

static void linkunits(void)
{

    unsigned int sections = mq_findchild(&schema, 0, mq_maketext("sections"));
    unsigned int entry;

    for (entry = sections + 1; entry < schema.nodes[sections].next; entry = schema.nodes[entry].next)
        linkfields(getlist(entry, "fields"));

}

static struct mq_text getname(struct config *entry)
{

    struct mq_text name;

    name.start = entry->schemapath + fs_dirlength(entry->schemapath);
    name.length = cstring_length(name.start) - 4;

    return name;

}

static void writekey(struct config *entry)
{

    struct mq_text name = getname(entry);
    unsigned int instance = config_getdecimal("instance");

    if (entry->scoped && instance)
        cstring_write_fmt(entry->key, ID_SIZE, 0, "%w-%u\\0", name.start, &name.length, &instance);
    else
        cstring_write_fmt(entry->key, ID_SIZE, 0, "%w\\0", name.start, &name.length);

}

static void follow(struct config *entry)
{

    unsigned int target = channel_lookup(config_getstring("config-service"));
    struct mq_text name = getname(entry);
    char names[LINK_SIZE];
    char query[LINK_SIZE];
    unsigned int count = cstring_write_fmt(names, LINK_SIZE, 0, "wsettings");
    unsigned int querycount = cstring_write_fmt(query, LINK_SIZE, 0, "%w", name.start, &name.length);

    if (target)
    {

        unsigned int i;

        for (i = 0; i < nfiles; i++)
            count += cstring_write_fmt(names, LINK_SIZE, count, " %s", files[i].key);

        if (!mq_matchtext(name, mq_maketext(entry->key)))
            querycount += cstring_write_fmt(query, LINK_SIZE, querycount, " %s", entry->key);

        channel_send(target, MESSAGE_TYPE_LINK, count, names);
        channel_send(target, MESSAGE_TYPE_QUERYREQUEST, querycount, query);

    }

}

static struct opened openschema(char *path)
{

    unsigned int count = cstring_length(path);
    unsigned int length = count - 1;
    struct opened opened;

    opened.file = NUM_FILES;
    opened.error = 0;

    if (count >= 5 && buffer_match(path + count - 4, ".mqs", 4))
    {

        unsigned int i;

        for (i = 0; i < nfiles; i++)
        {

            if (cstring_match(files[i].schemapath, path))
            {

                opened.file = i;

                return opened;

            }

        }

        if (nfiles < NUM_FILES)
        {

            config = &files[nfiles];
            file = &config->document;
            config->changed = 0;
            config->unapplied = 0;
            config->loaded = 0;
            schemaowner = nfiles;

            cstring_write_fmt(config->schemapath, PATH_SIZE, 0, "%s\\0", path);
            cstring_write_fmt(config->path, PATH_SIZE, 0, "%w\\0", path, &length);
            buffer_clear(config->selected, sizeof (config->selected));

            config->nchosen = 0;

            if (loadschema())
            {

                config->scoped = mq_matchtext(getattribute(0, "scope"), mq_maketext("instance"));

                writekey(config);

                if (!channel_lookup(config_getstring("config-service")) && exists(config->path))
                {

                    opened.error = load(file, config->path);

                }

                else
                {

                    file->count = cstring_write_fmt(file->data, INPUT_SIZE, 0, "{\n}\n");

                    mq_parse(file);

                }

                if (!opened.error)
                {

                    config->loaded = 1;
                    opened.file = nfiles++;

                    addareas(opened.file);
                    linkunits();
                    follow(config);

                }

            }

            else
            {

                opened.error = "Schema could not be read";
                schemaowner = NUM_FILES;

            }

        }

        else
        {

            opened.error = "Too many files open";

        }

    }

    else
    {

        opened.error = "Not a schema (.mqs) file";

    }

    return opened;

}

static unsigned int senddocument(unsigned int target)
{

    char data[MESSAGE_SIZE];
    unsigned int count = cstring_write_fmt(data, MESSAGE_SIZE, 0, "{\n%s %w\n}\n", config->key, file->data, &file->count);

    return count < MESSAGE_SIZE && channel_send(target, MESSAGE_TYPE_CONFIG, count, data);

}

static void publish(unsigned int source)
{

    unsigned int target = channel_lookup(config_getstring("config-service"));

    if (target)
    {

        unsigned int failed = 0;
        unsigned int i;

        for (i = 0; i < nfiles; i++)
        {

            if (!canapply(&files[i]) || !files[i].unapplied)
                continue;

            config = &files[i];
            file = &config->document;

            if (senddocument(target))
                config->unapplied = 0;
            else
                failed++;

        }

        setarea(area);
        channel_send_fmt(source, MESSAGE_TYPE_DATA, "= apply mode \"%s\"\n", (hasapply()) ? "normal" : "disabled");

        if (failed)
            channel_notify(0, MESSAGE_NOTIFY_ERROR, "Could not apply the settings\n");
        else
            channel_notify(0, MESSAGE_NOTIFY_INFO, "Applied\n");

    }

    else
    {

        channel_notify(0, MESSAGE_NOTIFY_ERROR, "Config service not found: %s\n", config_getstring("config-service"));

    }

}

static void spawnselect(void)
{

    unsigned int target = config_spawn("initrd:bin/wfile");

    if (target)
    {

        channel_send_fmt(target, MESSAGE_TYPE_CONFIG, "{ mode \"select\" wm-service \"%s\" }", config_getstring("wm-service"));
        channel_send(target, MESSAGE_TYPE_MAIN, 0, 0);
        channel_send(target, MESSAGE_TYPE_TERM, 0, 0);

    }

}

static unsigned int readpart(struct mq_text *text)
{

    unsigned int dash = buffer_findbyte(text->start, text->length, '-');
    unsigned int skip = (dash < text->length) ? dash + 1 : dash;
    unsigned int value = cstring_read_value(text->start, dash, 10);

    text->start += skip;
    text->length -= skip;

    return value;

}

static void gettarget(struct target *target, struct line_value id)
{

    struct mq_text name;

    target->node = MQ_NONE;
    target->parent = MQ_NONE;
    target->field = MQ_NONE;
    target->enabled = 1;
    target->create = MQ_NONE;
    target->device[0] = '\0';
    name.start = id.start;
    name.length = id.length;

    if (name.length > 1 && (buffer_match(name.start, "c", 1) || buffer_match(name.start, "b", 1)))
    {

        name.start++;
        name.length--;

    }

    if (name.length >= 2)
    {

        name.start++;
        name.length--;

        if (buffer_match(name.start - 1, "n", 1))
        {

            target->node = readpart(&name);

        }

        else if (buffer_match(name.start - 1, "m", 1))
        {

            target->parent = readpart(&name);
            target->field = readpart(&name);

        }

        else if (buffer_match(name.start - 1, "d", 1))
        {

            target->create = readpart(&name);
            target->field = readpart(&name);

            if (name.length < DEVICE_SIZE)
                cstring_write_fmt(target->device, DEVICE_SIZE, 0, "%w\\0", name.start, &name.length);

        }

    }

}

static void focusinserted(struct target *target)
{

    if (target->parent != MQ_NONE)
    {

        unsigned int node;

        node = mq_findchild(file, target->parent, lastsegment(getattribute(target->field, "path")));

        if (node != MQ_NONE)
        {

            char id[ID_SIZE];

            cstring_write_fmt(id, ID_SIZE, 0, "n%u\\0", &node);
            channel_sendtext(wm, MESSAGE_TYPE_WMFOCUS, id);

        }

    }

}

static void edit(unsigned int source, struct target *target, char *value, unsigned int redraw)
{

    if (apply(target, value))
    {

        config->changed = 1;
        config->unapplied = 1;

        if (redraw || target->node == MQ_NONE)
            render();
        else
            channel_send_fmt(source, MESSAGE_TYPE_DATA, "= save mode \"normal\"\n= apply mode \"%s\"\n", (hasapply()) ? "normal" : "disabled");

        if (!redraw && target->node == MQ_NONE)
            focusinserted(target);

    }

    else if (config->loaded)
    {

        channel_notify(0, MESSAGE_NOTIFY_WARNING, "Value not accepted: no quotes allowed\n");

    }

    else
    {

        channel_notify(0, MESSAGE_NOTIFY_ERROR, "Edit broke the file, not saving\n");
        render();

    }

}

static void dropfields(unsigned int fields, unsigned int context)
{

    if (fields != MQ_NONE)
    {

        unsigned int field;

        for (field = fields + 1; field < schema.nodes[fields].next; field = schema.nodes[field].next)
        {

            struct target target;

            resolve(&target, context, field);

            if (istype(field, "records") && mq_istyped(file, target.node, MQ_NODE_ARRAY))
            {

                unsigned int element;

                for (element = target.node + 1; element < file->nodes[target.node].next; element = file->nodes[element].next)
                    dropfields(getlist(field, "fields"), element);

            }

            else if (getattribute(field, "when").length && !isenabled(context, field))
            {

                if (mq_istyped(file, target.node, MQ_NODE_SCALAR))
                    dropped[target.node] = 1;

            }

        }

    }

}

static unsigned int writesaved(void)
{

    unsigned int sections = mq_findchild(&schema, 0, mq_maketext("sections"));
    unsigned int cursor = 0;
    unsigned int count = 0;
    unsigned int entry;
    unsigned int id;

    buffer_clear(dropped, NUM_NODES);

    for (entry = sections + 1; sections != MQ_NONE && entry < schema.nodes[sections].next; entry = schema.nodes[entry].next)
        dropfields(getlist(entry, "fields"), 0);

    for (id = 0; id < file->nnodes; id++)
    {

        unsigned int start = file->nodes[id].key;

        if (!dropped[id])
            continue;

        while (start > cursor && (file->data[start - 1] == ' ' || file->data[start - 1] == '\t'))
            start--;

        if (start > cursor && file->data[start - 1] == '\n')
            start--;

        count += buffer_write(savedata, INPUT_SIZE, file->data + cursor, start - cursor, count);
        cursor = file->nodes[id].start + file->nodes[id].length;

    }

    count += buffer_write(savedata, INPUT_SIZE, file->data + cursor, file->count - cursor, count);

    return count;

}

static void save(unsigned int source)
{

    unsigned int failed = 0;
    unsigned int i;

    for (i = 0; i < nfiles; i++)
    {

        if (!files[i].changed)
            continue;

        config = &files[i];
        file = &config->document;
        schemaowner = (config->loaded && loadschema()) ? i : NUM_FILES;

        if (schemaowner == i && savefile(config->path, savedata, writesaved()))
            config->changed = 0;
        else
            failed++;

    }

    if (nareas)
        setarea(area);

    channel_send_fmt(source, MESSAGE_TYPE_DATA, "= save mode \"%s\"\n", (failed) ? "normal" : "disabled");

    if (failed)
        channel_notify(0, MESSAGE_NOTIFY_ERROR, "Could not save every file\n");
    else
        channel_notify(0, MESSAGE_NOTIFY_INFO, "Saved\n");

}

static void onmain(struct message *message)
{

    wm = channel_lookup(config_getstring("wm-service"));

    if (wm)
    {

        char *alfi = "initrd:data/wutils/alfi/wsettings.alfi";
        unsigned int target;
        unsigned int i;

        channel_send(wm, MESSAGE_TYPE_WMRENDERFILE, cstring_length_zero(alfi), alfi);

        if (nareas)
            setarea(0);

        sendareas();
        render();

        if (pending[0])
            channel_notify(0, MESSAGE_NOTIFY_ERROR, "%s\n", pending);

        pending[0] = '\0';

        channel_hold();
        channel_send(wm, MESSAGE_TYPE_WMUNMAP, 0, 0);

        for (i = 0; i < nunits; i++)
            channel_send(units[i], MESSAGE_TYPE_UNLINK, 0, 0);

        target = channel_lookup(config_getstring("config-service"));

        if (target)
            channel_send(target, MESSAGE_TYPE_UNLINK, 0, 0);

    }

}

static unsigned int findfile(struct mq_text name)
{

    unsigned int i;

    for (i = 0; i < nfiles; i++)
    {

        if (mq_matchtext(getname(&files[i]), name) || mq_matchtext(mq_maketext(files[i].key), name))
            return i;

    }

    return nfiles;

}

static void onconfig(struct message *message)
{

    if (message->source && message->source == channel_lookup(config_getstring("config-service")))
    {

        struct mq_document reply;

        setdocument(&reply, message->data, replynodes);

        reply.count = message->length;

        if (mq_parse(&reply) && mq_istyped(&reply, 0, MQ_NODE_OBJECT))
        {

            unsigned int child;
            unsigned int i;

            for (i = 0; (child = mq_getchild(&reply, 0, i)) != MQ_NONE; i++)
            {

                unsigned int index = findfile(mq_getkey(&reply, child));
                struct mq_text text = mq_getraw(&reply, child);

                if (index == nfiles || !mq_istyped(&reply, child, MQ_NODE_OBJECT) || text.length >= INPUT_SIZE)
                    continue;

                buffer_copy(files[index].data, text.start, text.length);

                files[index].document.count = text.length;
                files[index].loaded = mq_parse(&files[index].document);
                files[index].unapplied = 0;

            }

            if (nfiles && !config->loaded)
                channel_notify(0, MESSAGE_NOTIFY_ERROR, "Edit broke the file, not saving\n");

            if (wm)
                render();

        }

    }

}

static void onchange(struct message *message)
{

    unsigned int target = channel_lookup(config_getstring("config-service"));

    if (target && message->source == target)
        channel_send(target, MESSAGE_TYPE_QUERYREQUEST, message->length, message->data);
    else if (wm)
        render();

}

static void onpath(struct message *message)
{

    struct message_path *path = message_validate(MESSAGE_TYPE_PATH, message->data, message->length);

    if (path)
    {

        if (!isselecting)
        {

            struct opened opened;

            opened = openschema(path->path);

            if (opened.error && wm)
                channel_notify(0, MESSAGE_NOTIFY_ERROR, "%s: %s\n", opened.error, path->path);
            else if (opened.error && !pending[0])
                cstring_write_fmt(pending, LABEL_SIZE, 0, "%s: %s\\0", opened.error, path->path);

            if (wm)
            {

                if (opened.file < nfiles)
                {

                    setarea((isopening) ? findarea(opened.file) : area);
                    sendareas();
                    render();

                }

                else
                {

                    if (nareas)
                        setarea(area);

                    render();

                }

                isopening = 0;

            }

        }

        else
        {

            isselecting = 0;

            if (nfiles && selectingfile == areas[area].file)
                edit(wm, &selecting, path->path, 1);

        }

    }

}

static void handleevent(unsigned int source, char *data, unsigned int count)
{

    unsigned int length = buffer_findbyte(data, count, '\n');
    char *text = data + length + (length < count);
    struct line_value id = line_getvalue(data, length, "id");
    struct line_value key = line_getvalue(data, length, "key");

    if (!line_iskind(data, length, "open"))
    {

        if (nfiles)
        {

            if (line_iskind(data, length, "change"))
            {

                struct target target;

                gettarget(&target, id);
                edit(source, &target, text, 0);

            }

            else if (line_iskind(data, length, "choose"))
            {

                char value[VALUE_SIZE + 1];

                if (key.length <= VALUE_SIZE)
                {

                    struct target target;

                    gettarget(&target, id);
                    cstring_write_fmt(value, VALUE_SIZE + 1, 0, "%w\\0", key.start, &key.length);
                    edit(source, &target, value, 1);

                }

            }

            else if (line_iskind(data, length, "record"))
            {

                unsigned int field = (id.length > 2) ? cstring_read_value(id.start + 2, id.length - 2, 10) : NUM_NODES;

                if (field < NUM_NODES)
                    setchosen(field, key);

                render();

            }

            else if (line_iskind(data, length, "group"))
            {

                unsigned int field = (id.length > 2) ? cstring_read_value(id.start + 2, id.length - 2, 10) : NUM_NODES;

                if (field < NUM_NODES)
                    config->selected[field] = cstring_read_value(key.start, key.length, 10);

                render();

            }

            else if (line_iskind(data, length, "area"))
            {

                setarea(cstring_read_value(key.start, key.length, 10));
                render();

            }

            else if (line_iskind(data, length, "select"))
            {

                gettarget(&selecting, id);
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

    }

    else
    {

        isselecting = 0;
        isopening = 1;

        spawnselect();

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

    unsigned int i;

    for (i = 0; i < NUM_FILES; i++)
        setdocument(&files[i].document, files[i].data, files[i].nodes);

    setdocument(&schema, schemadata, schemanodes);

    channel_bind(MESSAGE_TYPE_CHANGE, onchange);
    channel_bind(MESSAGE_TYPE_CONFIG, onconfig);
    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_PATH, onpath);
    channel_bind(MESSAGE_TYPE_WMEVENT, onwmevent);

}

