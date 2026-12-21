#include <fudge.h>
#include <abi.h>

#define STATE_SUM                       0
#define STATE_ADD                       1
#define STATE_SUB                       2
#define STATE_MUL                       3
#define STATE_DIV                       4
#define INTMAX                          ((int)(~0u >> 1))
#define INTMIN                          (-INTMAX - 1)

static unsigned int prevstate;
static int number;
static unsigned int typed;
static int accumulator;

static void refresh(unsigned int wm, int value)
{

    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= result label \"%i\"\n", &value);

}

static void clear(void)
{

    prevstate = STATE_SUM;
    number = 0;
    typed = 0;
    accumulator = 0;

}

static void fail(unsigned int wm)
{

    clear();
    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= result label \"Error\"\n");

}

static unsigned int invalid(unsigned int state, int a, int b)
{

    switch (state)
    {

    case STATE_ADD:
        return a > INTMAX - b;

    case STATE_SUB:
        return a < INTMIN + b;

    case STATE_MUL:
        return b && (a > INTMAX / b || a < INTMIN / b);

    case STATE_DIV:
        return !b;

    }

    return 0;

}

static void updatestate(unsigned int wm, int state)
{

    if (!invalid(prevstate, accumulator, number))
    {

        switch (prevstate)
        {

        case STATE_SUM:
            if (typed)
                accumulator = number;

            number = 0;

            break;

        case STATE_ADD:
            accumulator += number;
            number = 0;

            break;

        case STATE_SUB:
            accumulator -= number;
            number = 0;

            break;

        case STATE_MUL:
            accumulator *= number;
            number = 0;

            break;

        case STATE_DIV:
            accumulator /= number;
            number = 0;

            break;

        }

        prevstate = state;
        typed = 0;

        switch (state)
        {

        case STATE_SUM:
            refresh(wm, accumulator);

            break;

        }

    }

    else
    {

        fail(wm);

    }

}

static void reset(unsigned int wm)
{

    clear();
    refresh(wm, 0);

}

static void updatevalue(unsigned int wm, int value)
{

    if (number <= (INTMAX - value) / 10)
    {

        number *= 10;
        number += value;
        typed = 1;

        refresh(wm, number);

    }

    else
    {

        fail(wm);

    }

}

static void onmain(struct message *message)
{

    unsigned int wm = channel_lookup(config_getstring("wm-service"));

    if (wm)
    {

        char *alfi = "initrd:data/wutils/alfi/wcalc.alfi";

        channel_send(wm, MESSAGE_TYPE_WMRENDERFILE, cstring_length_zero(alfi), alfi);
        channel_hold();
        channel_send(wm, MESSAGE_TYPE_WMUNMAP, 0, 0);

    }

}

static void onwmevent(struct message *message)
{

    struct message_wmevent *event = message_validate(MESSAGE_TYPE_WMEVENT, message->data, message->length);

    if (event)
    {

        char *data = (char *)(event + 1);
        unsigned int length = buffer_findbyte(data, event->length - 1, '\n');
        struct line_value id = line_getvalue(data, length, "id");

        if (line_iskind(data, length, "num"))
            updatevalue(message->source, cstring_read_value(id.start, id.length, 10));
        else if (line_iskind(data, length, "sum"))
            updatestate(message->source, STATE_SUM);
        else if (line_iskind(data, length, "add"))
            updatestate(message->source, STATE_ADD);
        else if (line_iskind(data, length, "sub"))
            updatestate(message->source, STATE_SUB);
        else if (line_iskind(data, length, "mul"))
            updatestate(message->source, STATE_MUL);
        else if (line_iskind(data, length, "div"))
            updatestate(message->source, STATE_DIV);
        else if (line_iskind(data, length, "clear"))
            reset(message->source);

    }

}

static void onwmkeypress(struct message *message)
{

    struct message_wmkeypress *wmkeypress = message_validate(MESSAGE_TYPE_WMKEYPRESS, message->data, message->length);

    if (wmkeypress)
    {

        unsigned int c = (wmkeypress->length == 1) ? wmkeypress->unicode : 0;

        switch (c)
        {

        case '+':
            updatestate(message->source, STATE_ADD);

            break;

        case '-':
            updatestate(message->source, STATE_SUB);

            break;

        case '*':
            updatestate(message->source, STATE_MUL);

            break;

        case '/':
            updatestate(message->source, STATE_DIV);

            break;

        case 'c':
            reset(message->source);

            break;

        case '=':
        case '\n':
            updatestate(message->source, STATE_SUM);

            break;

        default:
            if (c >= '0' && c <= '9')
                updatevalue(message->source, c - '0');

            break;

        }

    }

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_WMEVENT, onwmevent);
    channel_bind(MESSAGE_TYPE_WMKEYPRESS, onwmkeypress);

}

