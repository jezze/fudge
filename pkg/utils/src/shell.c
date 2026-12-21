#include <fudge.h>
#include <abi.h>

#define INPUTSIZE                       128
#define LINESIZE                        (INPUTSIZE * 2)
#define PROMPTSIZE                      (LINESIZE + 32)
#define LEVELS                          5

static char inputdata1[INPUTSIZE];
static struct ring input1;
static char inputdata2[INPUTSIZE];
static struct ring input2;
static char line[LINESIZE];
static unsigned int linecount;
static unsigned int sh;
static unsigned int newline = 1;
static unsigned int escaped;
static struct keys keys;
static unsigned int console;
static char *levels[LEVELS] = {"", "[CRIT] ", "[ERROR] ", "[WARN] ", "[INFO] "};

static void print(void *buffer, unsigned int count)
{

    channel_send(console, MESSAGE_TYPE_DATA, count, buffer);

}

static void printoutput(void *buffer, unsigned int count)
{

    if (count)
    {

        char *data = buffer;

        print(buffer, count);

        newline = (data[count - 1] == '\n');

    }

}

static void printprompt(char *clear, unsigned int length)
{

    char buffer[PROMPTSIZE];
    unsigned int count = buffer_write(buffer, PROMPTSIZE, clear, length, 0);
    unsigned int rest = ring_count(&input2);

    count += buffer_write(buffer, PROMPTSIZE, "$ ", 2, count);
    count += ring_readcopy(&input1, buffer + count, PROMPTSIZE - count);
    count += ring_readcopy(&input2, buffer + count, PROMPTSIZE - count);

    if (rest)
    {

        buffer[count++] = 0x1B;
        count += cstring_write_fmt(buffer, PROMPTSIZE, count, "[%uD", &rest);

    }

    print(buffer, count);

}

static void clearline(void)
{

    printprompt("\033[2K\033[0G", 8);

}

static void showprompt(void)
{

    if (!newline)
        print("\n", 1);

    newline = 1;

    clearline();

}

static void insertleft(unsigned int count, void *data)
{

    if (ring_write(&input1, data, count))
    {

        char buffer[INPUTSIZE * 2 + 16];
        unsigned int length = buffer_write(buffer, INPUTSIZE, data, count, 0);
        unsigned int rest = ring_readcopy(&input2, buffer + length, INPUTSIZE);

        if (rest)
        {

            length += rest;
            buffer[length++] = 0x1B;
            length += cstring_write_fmt(buffer, INPUTSIZE * 2 + 16, length, "[%uD", &rest);

        }

        print(buffer, length);

    }

}

static void moveleft(unsigned int steps)
{

    char buffer[INPUTSIZE];

    steps = ring_write_reverse(&input2, buffer, ring_read_reverse(&input1, buffer, steps));

    if (steps)
    {

        buffer[0] = 0x1B;

        print(buffer, cstring_write_fmt(buffer, INPUTSIZE, 1, "[%uD", &steps) + 1);

    }

}

static void moveright(unsigned int steps)
{

    char buffer[INPUTSIZE];

    steps = ring_write(&input1, buffer, ring_read(&input2, buffer, steps));

    if (steps)
    {

        buffer[0] = 0x1B;

        print(buffer, cstring_write_fmt(buffer, INPUTSIZE, 1, "[%uC", &steps) + 1);

    }

}

static void movestart(void)
{

    moveleft(ring_count(&input1));

}

static void moveend(void)
{

    moveright(ring_count(&input2));

}

static void deleteleft(unsigned int steps)
{

    if (ring_skip_reverse(&input1, steps))
        clearline();

}

static void sendconsole(void *data, unsigned int count)
{

    unsigned int offset;

    for (offset = 0; offset < count; offset += MESSAGE_CONSOLESIZE)
    {

        struct message_consoledata consoledata;

        consoledata.count = buffer_write(consoledata.data, MESSAGE_CONSOLESIZE, (char *)data + offset, count - offset, 0);

        channel_send(sh, MESSAGE_TYPE_CONSOLEDATA, sizeof (struct message_consoledata), &consoledata);

    }

}

static void interrupt(void)
{

    sendconsole("\003", 1);

}

static void detach(void)
{

    sh = 0;

    showprompt();

}

static void submit(void)
{

    unsigned int i;

    print("\n", 1);

    linecount = ring_read(&input1, line, LINESIZE - 1);
    linecount += ring_read(&input2, line + linecount, LINESIZE - 1 - linecount);
    line[linecount++] = '\n';

    for (i = 0; i < linecount && (line[i] == ' ' || line[i] == '\n'); i++);

    if (i < linecount)
        sh = config_spawn("initrd:bin/sh");

    if (sh)
    {

        channel_send_fmt(sh, MESSAGE_TYPE_CONFIG, "{ export \"1\" }");
        channel_send(sh, MESSAGE_TYPE_MAIN, 0, 0);
        channel_send(sh, MESSAGE_TYPE_DATA, linecount, line);
        channel_send(sh, MESSAGE_TYPE_TERM, 0, 0);

    }

    else
    {

        if (i < linecount)
            print("Could not start sh\n", 19);

        showprompt();

    }

}

static void complete(void)
{

    char input[INPUTSIZE];
    char buffer[MESSAGE_SIZE];
    unsigned int count = system_feed(input, ring_readcopy(&input1, input, INPUTSIZE), buffer, MESSAGE_SIZE, "complete");
    unsigned int length = buffer_findbyte(buffer, count, '\n');

    ring_write(&input1, buffer, length);

    if (length + 1 < count)
    {

        print("\n", 1);
        print(buffer + length + 1, count - length - 1);

    }

}

static void onconsolebyte(unsigned char c)
{

    if (!sh)
    {

        switch (escaped)
        {

        case 1:
            escaped = (c == '[') ? 2 : 0;

            break;

        case 2:
            if (c >= 0x40 && c <= 0x7E)
            {

                switch (c)
                {

                case 'C':
                    moveright(1);

                    break;

                case 'D':
                    moveleft(1);

                    break;

                case 'F':
                    moveend();

                    break;

                case 'H':
                    movestart();

                    break;

                }

                escaped = 0;

            }

            break;

        default:
            switch (c)
            {

            case 0x01:
                movestart();

                break;

            case 0x02:
                moveleft(1);

                break;

            case 0x05:
                moveend();

                break;

            case 0x06:
                moveright(1);

                break;

            case 0x08:
            case 0x7F:
                deleteleft(1);

                break;

            case 0x09:
                complete();
                clearline();

                break;

            case 0x0A:
            case 0x0D:
                submit();

                break;

            case 0x0B:
                if (ring_skip(&input2, ring_count(&input2)))
                    clearline();

                break;

            case 0x0C:
                printprompt("\033[2J\033[H", 7);

                break;

            case 0x15:
                deleteleft(ring_count(&input1));

                break;

            case 0x1B:
                escaped = 1;

                break;

            default:
                if (c >= 0x20)
                    insertleft(1, &c);

                break;

            }

            break;

        }

    }

    else
    {

        switch (c)
        {

        case 0x03:
            interrupt();

            break;

        case 0x1A:
            detach();

            break;

        default:
            sendconsole(&c, 1);

            break;

        }

    }

}

static void onconsoledata(struct message *message)
{

    struct message_consoledata *consoledata = message_validate(MESSAGE_TYPE_CONSOLEDATA, message->data, message->length);
    unsigned int i;

    for (i = 0; consoledata && i < consoledata->count; i++)
        onconsolebyte(consoledata->data[i]);

}

static void onkeypress(struct message *message)
{

    struct message_keypress *keypress = message_validate(MESSAGE_TYPE_KEYPRESS, message->data, message->length);

    if (keypress)
    {

        unsigned int id = keys_getcode(&keys, keypress->scancode, keypress->locks);

        if (id)
        {

            if (!sh)
            {

                switch (id)
                {

                case KEYS_KEY_BACKSPACE:
                    deleteleft(1);

                    break;

                case KEYS_KEY_TAB:
                    complete();
                    clearline();

                    break;

                case KEYS_KEY_ENTER:
                    submit();

                    break;

                case KEYS_KEY_HOME:
                    movestart();

                    break;

                case KEYS_KEY_CURSORLEFT:
                    moveleft(1);

                    break;

                case KEYS_KEY_CURSORRIGHT:
                    moveright(1);

                    break;

                case KEYS_KEY_END:
                    moveend();

                    break;

                default:
                    insertleft(keys.code.length, keys.code.value);

                    break;

                }

            }

            else
            {

                if (keys.mod & KEYS_MOD_CTRL)
                {

                    switch (id)
                    {

                    case KEYS_KEY_C:
                        interrupt();

                        break;

                    case KEYS_KEY_Z:
                        detach();

                        break;

                    }

                }

                else
                {

                    sendconsole(keys.code.value, keys.code.length);

                }

            }

        }

    }

}

static void onkeyrelease(struct message *message)
{

    struct message_keyrelease *keyrelease = message_validate(MESSAGE_TYPE_KEYRELEASE, message->data, message->length);

    if (keyrelease)
    {

        keys_getcode(&keys, keyrelease->scancode, keyrelease->locks);

    }

}

static void ondata(struct message *message)
{

    if (message->source == sh)
        printoutput(message->data, message->length);

}

static void onstatus(struct message *message)
{

    if (message->source == sh)
    {

        struct message_status *status = message_validate(MESSAGE_TYPE_STATUS, message->data, message->length);

        sh = 0;

        if (!cstring_length(config_getstring("console-service")))
            fs_sendpwd(console, fs_getpwd());

        if (status && status->code == MESSAGE_STATUS_EXIT)
            channel_close();
        else
            showprompt();

    }

}

static void onnotify(struct message *message)
{

    struct message_notify *notify = message_validate(MESSAGE_TYPE_NOTIFY, message->data, message->length);

    if (notify)
    {

        print(levels[notify->level], cstring_length(levels[notify->level]));
        printoutput(notify->text, cstring_length(notify->text));

    }

}

static void onmain(struct message *message)
{

    char *consoleservice = config_getstring("console-service");
    char *keyboardservice = config_getstring("keyboard-service");
    unsigned int keyboard = (cstring_length(keyboardservice)) ? channel_lookup(keyboardservice) : 0;

    console = (cstring_length(consoleservice)) ? channel_lookup(consoleservice) : message->source;

    if (console)
        channel_send(console, MESSAGE_TYPE_LINK, 0, 0);

    if (keyboard)
        channel_send(keyboard, MESSAGE_TYPE_LINK, 0, 0);

    clearline();
    channel_hold();

    if (console)
        channel_send(console, MESSAGE_TYPE_UNLINK, 0, 0);

    if (keyboard)
        channel_send(keyboard, MESSAGE_TYPE_UNLINK, 0, 0);

}

void init(void)
{

    keys_init(&keys, KEYS_LAYOUT_QWERTY_US, (void *)0);
    ring_init(&input1, INPUTSIZE, inputdata1);
    ring_init(&input2, INPUTSIZE, inputdata2);
    channel_bind(MESSAGE_TYPE_CONSOLEDATA, onconsoledata);
    channel_bind(MESSAGE_TYPE_KEYPRESS, onkeypress);
    channel_bind(MESSAGE_TYPE_KEYRELEASE, onkeyrelease);
    channel_bind(MESSAGE_TYPE_DATA, ondata);
    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_NOTIFY, onnotify);
    channel_bind(MESSAGE_TYPE_STATUS, onstatus);

}

