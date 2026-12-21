#include <fudge.h>
#include <abi.h>

#define ROWS                            512
#define CLIPBOARD_SIZE                  0x4000

static char path[256];
static char names[ROWS][RECORD_NAMESIZE + 2];
static unsigned char selected[ROWS];
static unsigned int rows;
static unsigned int listing;
static char clipboard[CLIPBOARD_SIZE];
static char pasted[CLIPBOARD_SIZE];
static unsigned int clipcount;
static unsigned int clipcut;
static unsigned int opener;
static unsigned int saver;
static char filename[256];
static char filepath[256];
static char newname[RECORD_NAMESIZE];
static unsigned int fileopen;

static unsigned int countselected(void)
{

    unsigned int count = 0;
    unsigned int i;

    for (i = 0; i < rows; i++)
        count += selected[i];

    return count;

}

static void setbuttons(unsigned int wm)
{

    unsigned int count = countselected();
    char *mode = (count) ? "normal" : "disabled";
    char *pastemode = (listing) ? "normal" : "disabled";

    if (!saver)
    {

        if (opener)
            channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= open mode \"%s\"\n", (count == 1) ? "normal" : "disabled");
        else
            channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= copy mode \"%s\"\n= cut mode \"%s\"\n= paste mode \"%s\"\n= delete mode \"%s\"\n", mode, mode, pastemode, mode);

    }

}

static void sendcontent(unsigned int wm)
{

    rows = 0;
    listing = 0;

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "@- files\n= notfound display \"none\"\n");
    setbuttons(wm);

}

static void listdirectory(unsigned int wm, unsigned int target, unsigned int id)
{

    unsigned char data[MESSAGE_SIZE];
    unsigned char d[MESSAGE_SIZE];
    unsigned int count;
    unsigned int offset = 0;
    unsigned int row = 0;
    unsigned int c = 0;

    sendcontent(wm);

    while ((count = fs_read(target, id, data, MESSAGE_SIZE, offset)))
    {

        unsigned int i;

        for (i = 0; i < count; i += sizeof (struct record))
        {

            struct record *record = (struct record *)(data + i);
            char name[RECORD_NAMESIZE + 2];

            cstring_write_fmt(name, RECORD_NAMESIZE + 2, 0, "%w%s\\0", record->name, &record->length, record->type == RECORD_TYPE_DIRECTORY ? "/" : "");

            if (c + 512 > MESSAGE_SIZE)
            {

                channel_send(wm, MESSAGE_TYPE_DATA, c, d);

                c = 0;

            }

            if (row < ROWS)
            {

                cstring_write_fmt(names[row], RECORD_NAMESIZE + 2, 0, "%s\\0", name);

                selected[row] = 0;

            }

            if (record->type == RECORD_TYPE_DIRECTORY)
                c += cstring_write_fmt(d, MESSAGE_SIZE, c, "@ files %u icon \"directory\" path \"%s\"\n", &row, name);
            else
                c += cstring_write_fmt(d, MESSAGE_SIZE, c, "@ files %u icon \"file\" path \"%s\" size \"%b\"\n", &row, name, &record->size);
            offset = record->offset;
            row++;

        }

    }

    if (c)
        channel_send(wm, MESSAGE_TYPE_DATA, c, d);

    rows = (row < ROWS) ? row : ROWS;
    listing = 1;

    setbuttons(wm);

}

static unsigned int getline(char *data, unsigned int count, unsigned int index, char *out, unsigned int size)
{

    char *line = buffer_tindex(data, count, '\n', index);

    if (line && line < data + count)
    {

        unsigned int length;

        length = buffer_findbyte(line, data + count - line, '\n');

        if (length >= size)
            length = size - 1;

        buffer_write(out, size, line, length, 0);

        out[length] = '\0';

        return 1;

    }

    return 0;

}

static unsigned int writeproperty(char *out, unsigned int size, unsigned int offset, char *id, char *label, char *widget, char *attributes)
{

    unsigned int count = 0;

    count += cstring_write_fmt(out, size, offset + count, "+ layout id \"file-%s-row\" in \"file-base\" flow \"horizontal-stretch\" spacing \"2\"\n", id);
    count += cstring_write_fmt(out, size, offset + count, "+ panel id \"file-%s-label\" in \"file-%s-row\" flow \"stretch\" padding \"3\" span \"1\"\n+ text in \"file-%s-label\" valign \"middle\" label \"%s\"\n", id, id, id, label);
    count += cstring_write_fmt(out, size, offset + count, "+ %s id \"file-%s-value\" in \"file-%s-row\" %spadding \"3\" flow \"stretch\" span \"2\"\n+ text id \"file-%s\" in \"file-%s-value\"\n", widget, id, id, attributes, id, id);

    return count;

}

static unsigned int canrename(void)
{

    unsigned int length = cstring_length(newname);
    unsigned int dirlength = fs_dirlength(filepath);
    char newpath[256];
    unsigned int target;

    if (length)
    {

        if (buffer_findbyte(newname, length, '/') >= length && buffer_findbyte(newname, length, ':') >= length && buffer_findbyte(newname, length, '"') >= length)
        {

            if (!cstring_match(newname, filepath + fs_dirlength(filepath)))
            {

                cstring_write_fmt(newpath, 256, 0, "%w%s\\0", filepath, &dirlength, newname);

                target = fs_auth(newpath);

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

    return target && !fs_walk(target, 0, newpath);

}

static void setrename(unsigned int wm)
{

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= file-rename mode \"%s\"\n", (canrename()) ? "normal" : "disabled");

}

static void updatefile(unsigned int wm, struct record *record)
{

    char *name = filepath + fs_dirlength(filepath);
    char labels[1024];
    unsigned int nlabels = system_feed(0, 0, labels, 1024, "plumb -mode list -data \"%s\"", filepath);
    char label[64];
    unsigned int i;

    cstring_write_fmt(newname, RECORD_NAMESIZE, 0, "%s\\0", name);
    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= file-window label \"%s\"\n= file-name label \"%s\"\n= file-path label \"%s\"\n", name, name, filepath);
    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= file-size label \"%b\"\n= file-id label \"%u\"\n@- actions\n", &record->size, &record->id);

    for (i = 0; getline(labels, nlabels, i, label, 64); i++)
        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "@ actions %u label \"%s\"\n", &i, label);

    setrename(wm);

}

static void closefile(unsigned int wm)
{

    if (fileopen)
        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "- file-window\n@- actions\n");

    fileopen = 0;

}

static void openfile(unsigned int wm, struct record *record)
{

    char dialog[MESSAGE_SIZE];
    unsigned int count = 0;

    closefile(wm);

    count += cstring_write_fmt(dialog, MESSAGE_SIZE, count, "+ window id \"file-window\" onclose \"closefile\"\n");
    count += cstring_write_fmt(dialog, MESSAGE_SIZE, count, "+ panel id \"file-base\" in \"file-window\" flow \"vertical-stretch\" padding \"2\" spacing \"2\" span \"1\"\n");
    count += writeproperty(dialog, MESSAGE_SIZE, count, "name", "Name", "box", "mode \"edit\" onchange \"newname\" onenter \"rename\" ");
    count += writeproperty(dialog, MESSAGE_SIZE, count, "path", "Path", "panel", "");
    count += writeproperty(dialog, MESSAGE_SIZE, count, "size", "Size", "panel", "");
    count += writeproperty(dialog, MESSAGE_SIZE, count, "id", "Id", "panel", "");
    count += cstring_write_fmt(dialog, MESSAGE_SIZE, count, "+ layout id \"file-space\" in \"file-base\" span \"1\"\n");
    count += cstring_write_fmt(dialog, MESSAGE_SIZE, count, "+ layout id \"file-bottom\" in \"file-base\" flow \"horizontal\" spacing \"2\"\n");
    count += cstring_write_fmt(dialog, MESSAGE_SIZE, count, "+ button id \"file-rename\" in \"file-bottom\" mode \"disabled\" label \"Rename\" onclick \"rename\"\n+ button in \"file-bottom\" label \"Delete\" onclick \"deletefile\"\n");
    count += cstring_write_fmt(dialog, MESSAGE_SIZE, count, "+ each id \"actions\" in \"file-bottom\" data \"actions\" flow \"horizontal\" spacing \"2\"\n+ button in \"actions\" label \"{label}\" onclick \"action\"\n");

    channel_send(wm, MESSAGE_TYPE_DATA, count, dialog);
    updatefile(wm, record);

    fileopen = 1;

}

static void renamefile(unsigned int wm)
{

    unsigned int length = fs_dirlength(filepath);

    if (canrename())
    {

        char newpath[256];
        unsigned int target;
        unsigned int id;
        struct record record;

        cstring_write_fmt(newpath, 256, 0, "%w%s\\0", filepath, &length, newname);
        system_run(0, "mv \"%s\" \"%s\"", filepath, newpath);

        target = fs_auth(newpath);
        id = (target) ? fs_walk(target, 0, newpath) : 0;

        if (id && fs_stat(target, id, &record))
        {

            cstring_write_fmt(filepath, 256, 0, "%s\\0", newpath);
            updatefile(wm, &record);

        }

    }

}

static void deletefile(unsigned int wm)
{

    system_run(0, "rm \"%s\"", filepath);
    closefile(wm);

}

static void updatecontent(unsigned int wm)
{

    unsigned int target = fs_auth(path);
    unsigned int id = (target) ? fs_walk(target, 0, path) : 0;
    struct record record;

    if (!id)
    {

        sendcontent(wm);
        channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= notfound display \"block\"\n");

    }

    else if (fs_stat(target, id, &record) && record.type != RECORD_TYPE_DIRECTORY)
    {

        if (saver)
        {

            cstring_write_fmt(filename, 256, 0, "%s\\0", path + fs_dirlength(path));
            channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= name label \"%s\"\n", filename);

            path[fs_dirlength(path)] = '\0';

            updatecontent(wm);

        }

        else if (opener)
        {

            if (cstring_match(config_getstring("mode"), "plumb"))
                system_run(0, "plumb -data \"%s\"", path);
            else
                channel_sendpath(opener, path);

            channel_close();

        }

        else
        {

            cstring_write_fmt(filepath, 256, 0, "%s\\0", path);

            path[fs_dirlength(path)] = '\0';

            updatecontent(wm);
            openfile(wm, &record);

        }

    }

    else
    {

        unsigned int length = cstring_length(path);

        if (length && path[length - 1] != '/' && path[length - 1] != ':')
            cstring_write_fmt(path, 256, length, "/\\0");

        fs_setpwd(path);
        listdirectory(wm, target, id);

    }

}

static void changepath(unsigned int wm, char *relative)
{

    char full[256];

    fs_absolute(full, 256, path, relative);
    cstring_write_fmt(path, 256, 0, "%s\\0", full);
    updatecontent(wm);
    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= path label \"%s\"\n", path);

}

static void writeclipboard(char *data, unsigned int count)
{

    char *clippath = config_getstring("clipboard");
    char *name = clippath + fs_dirlength(clippath);
    unsigned int target = fs_auth(clippath);
    unsigned int parent = (target) ? fs_walkparent(target, clippath) : 0;

    if (parent)
    {

        unsigned int id;

        id = fs_walk(target, 0, clippath);

        if (!id || fs_remove(target, parent, id))
        {

            id = fs_create(target, parent, RECORD_TYPE_NORMAL, name, cstring_length(name));

            if (id && count)
                fs_write(target, id, data, count, 0);

        }

    }

}

static void clip(unsigned int cut)
{

    unsigned int i;

    clipcount = 0;
    clipcut = cut;

    for (i = 0; i < rows; i++)
    {

        if (!selected[i])
            continue;

        if (clipcount + cstring_length(path) + cstring_length(names[i]) + 1 > CLIPBOARD_SIZE)
            break;

        clipcount += cstring_write_fmt(clipboard, CLIPBOARD_SIZE, clipcount, "%s%s\n", path, names[i]);

    }

    writeclipboard(clipboard, clipcount);

}

static void paste(void)
{

    char *clippath = config_getstring("clipboard");
    unsigned int target = fs_auth(clippath);
    unsigned int id = (target) ? fs_walk(target, 0, clippath) : 0;

    if (id)
    {

        unsigned int count;
        unsigned int cut;
        unsigned int start;
        unsigned int i;

        count = fs_read_full(target, id, pasted, CLIPBOARD_SIZE - 1, 0);

        cut = clipcut && count == clipcount && buffer_match(pasted, clipboard, count);
        pasted[count] = '\0';

        for (start = 0, i = 0; i <= count; i++)
        {

            if (i < count && pasted[i] != '\n')
                continue;

            pasted[i] = '\0';

            if (i > start && buffer_findbyte(pasted + start, i - start, '"') == i - start)
                system_run(0, "%s \"%s\" \"%s\"", (cut) ? "mv" : "cp", pasted + start, path);

            start = i + 1;

        }

        if (cut)
        {

            clipcut = 0;
            clipcount = 0;

            writeclipboard(0, 0);

        }

    }

}

static void delete(void)
{

    unsigned int i;

    for (i = 0; i < rows; i++)
    {

        if (selected[i])
            system_run(0, "rm \"%s%s\"", path, names[i]);

    }

}

static void savefile(void)
{

    unsigned int length = cstring_length(filename);

    if (length && buffer_findbyte(filename, length, '"') == length)
    {

        char full[256];

        fs_absolute(full, 256, path, filename);
        channel_sendpath(saver, full);
        channel_close();

    }

}

static void sendvolumes(unsigned int wm)
{

    unsigned int service = channel_lookup("namesrv");
    unsigned int root = (service) ? fs_walk(service, 0, "namesrv:") : 0;
    unsigned char data[MESSAGE_SIZE];
    unsigned char d[MESSAGE_SIZE];
    unsigned int count;
    unsigned int offset = 0;
    unsigned int c = 0;

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "@- volumes\n");

    while (root && (count = fs_read(service, root, data, MESSAGE_SIZE, offset)))
    {

        unsigned int i;

        for (i = 0; i < count; i += sizeof (struct record))
        {

            struct record *record = (struct record *)(data + i);
            char volume[RECORD_NAMESIZE + 2];
            unsigned int target;

            offset = record->offset;

            if (record->name[0] == '.')
                continue;

            cstring_write_fmt(volume, RECORD_NAMESIZE + 2, 0, "%w:\\0", record->name, &record->length);

            target = fs_auth(volume);

            if (!target || !fs_walk(target, 0, volume))
                continue;

            if (c + 512 > MESSAGE_SIZE)
            {

                channel_send(wm, MESSAGE_TYPE_DATA, c, d);

                c = 0;

            }

            c += cstring_write_fmt(d, MESSAGE_SIZE, c, "@ volumes %w\n", record->name, &record->length);

        }

    }

    if (c)
        channel_send(wm, MESSAGE_TYPE_DATA, c, d);

}

static void refreshcontent(unsigned int wm)
{

    unsigned int target = fs_auth(path);
    unsigned int id = (target) ? fs_walk(target, 0, path) : 0;
    struct record record;

    if (listing && !id)
        updatecontent(wm);
    else if (!listing && id && fs_stat(target, id, &record) && record.type == RECORD_TYPE_DIRECTORY)
        updatecontent(wm);

}

static void onmain(struct message *message)
{

    unsigned int wm = channel_lookup(config_getstring("wm-service"));
    unsigned int service = channel_lookup("namesrv");

    if (cstring_match(config_getstring("mode"), "select") || cstring_match(config_getstring("mode"), "plumb"))
        opener = message->source;

    if (cstring_match(config_getstring("mode"), "save"))
        saver = message->source;

    if (wm)
    {

        char *alfi = "initrd:data/wutils/alfi/wfile.alfi";

        channel_send(wm, MESSAGE_TYPE_WMRENDERFILE, cstring_length_zero(alfi), alfi);

        if (saver)
            channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= window label \"Save As\"\n= browse display \"none\"\n= saveas display \"block\"\n");
        else if (opener)
            channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= window label \"Open\"\n= browse display \"none\"\n= openas display \"block\"\n");

        channel_send(service, MESSAGE_TYPE_LINK, 0, 0);
        sendvolumes(wm);
        changepath(wm, config_getstring("path"));
        channel_hold();
        channel_send(service, MESSAGE_TYPE_UNLINK, 0, 0);
        channel_send(wm, MESSAGE_TYPE_WMUNMAP, 0, 0);

    }

}

static void onchange(struct message *message)
{

    unsigned int wm = channel_lookup(config_getstring("wm-service"));

    if (wm && message->source == channel_lookup("namesrv"))
    {

        sendvolumes(wm);
        refreshcontent(wm);

    }

}

static void onwmevent(struct message *message)
{

    struct message_wmevent *event = message_validate(MESSAGE_TYPE_WMEVENT, message->data, message->length);

    if (event)
    {

        char *data = (char *)(event + 1);
        unsigned int count = event->length - 1;
        unsigned int length = buffer_findbyte(data, count, '\n');
        char *text = data + length + (length < count);
        struct line_value key = line_getvalue(data, length, "key");
        struct line_value value = line_getvalue(data, length, "value");
        unsigned int row = (key.length) ? cstring_read_value(key.start, key.length, 10) : rows;

        if (line_iskind(data, length, "copy"))
        {

            clip(0);
            setbuttons(message->source);

        }

        else if (line_iskind(data, length, "cut"))
        {

            clip(1);
            setbuttons(message->source);

        }

        else if (line_iskind(data, length, "paste"))
        {

            paste();
            updatecontent(message->source);

        }

        else if (line_iskind(data, length, "delete"))
        {

            delete();
            updatecontent(message->source);

        }

        else if (line_iskind(data, length, "open"))
        {

            unsigned int i;

            for (i = 0; i < rows && !selected[i]; i++);

            if (i < rows)
                changepath(message->source, names[i]);

        }

        else if (line_iskind(data, length, "name"))
        {

            cstring_write_fmt(filename, 256, 0, "%s\\0", text);

        }

        else if (line_iskind(data, length, "save"))
        {

            savefile();

        }

        else if (line_iskind(data, length, "mark"))
        {

            if (row < rows)
                selected[row] = cstring_read_value(value.start, value.length, 10);

        }

        else if (line_iskind(data, length, "select"))
        {

            setbuttons(message->source);

        }

        else if (line_iskind(data, length, "up"))
        {

            char parent[256];

            cstring_write_fmt(parent, 256, 0, "%s/../\\0", path);
            changepath(message->source, parent);

        }

        else if (line_iskind(data, length, "action"))
        {

            system_run(0, "plumb -index %u -data \"%s\"", &row, filepath);

        }

        else if (line_iskind(data, length, "closefile"))
        {

            closefile(message->source);

        }

        else if (line_iskind(data, length, "newname"))
        {

            if (cstring_length(text) < RECORD_NAMESIZE)
                cstring_write_fmt(newname, RECORD_NAMESIZE, 0, "%s\\0", text);
            else
                newname[0] = '\0';

            setrename(message->source);

        }

        else if (line_iskind(data, length, "rename"))
        {

            renamefile(message->source);
            updatecontent(message->source);

        }

        else if (line_iskind(data, length, "deletefile"))
        {

            deletefile(message->source);
            updatecontent(message->source);

        }

        else if (line_iskind(data, length, "volume") && key.length < 64)
        {

            char volume[64];

            cstring_write_fmt(volume, 64, 0, "%w:\\0", key.start, &key.length);
            changepath(message->source, volume);

        }

        else if (line_iskind(data, length, "relpath"))
        {

            if (row < rows)
                changepath(message->source, names[row]);

        }

        else if (line_iskind(data, length, "abspath"))
        {

            changepath(message->source, text);

        }

    }

}

static void onwmcopy(struct message *message)
{

    if (!opener && !saver && countselected())
    {

        clip(0);
        setbuttons(message->source);

    }

}

static void onwmcut(struct message *message)
{

    if (!opener && !saver && countselected())
    {

        clip(1);
        setbuttons(message->source);

    }

}

static void onwmpaste(struct message *message)
{

    if (!opener && !saver && listing)
    {

        paste();
        updatecontent(message->source);

    }

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_CHANGE, onchange);
    channel_bind(MESSAGE_TYPE_WMEVENT, onwmevent);
    channel_bind(MESSAGE_TYPE_WMCOPY, onwmcopy);
    channel_bind(MESSAGE_TYPE_WMCUT, onwmcut);
    channel_bind(MESSAGE_TYPE_WMPASTE, onwmpaste);

}

