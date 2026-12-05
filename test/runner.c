#include <fudge.h>
#include <abi.h>

#define TESTS                           21
#define PATHSIZE                        64
#define DEADLINE                        30000
#define GRACE                           5000
#define RESULT_OK                       0
#define RESULT_FAIL                     1
#define RESULT_HANG                     2

struct test
{

    char *name;
    char *known;

};

/* known: why the test is expected to fail, given as its TODO; a known test that passes is reported not ok so it gets taken off; tests that count the whole pool come before audio, which keeps pages while it plays, and tests that may leave tasks holding pages go last */
static struct test tests[TESTS] = {
    {"spawn", 0},
    {"control", 0},
    {"config", 0},
    {"pingpong", 0},
    {"flood", 0},
    {"window0", 0},
    {"deadlock", 0},
    {"abort", 0},
    {"stale", 0},
    {"files", 0},
    {"disks", 0},
    {"pages", 0},
    {"pipe", 0},
    {"cut", 0},
    {"pipes", 0},
    {"relay", 0},
    {"stress", 0},
    {"isolate", 0},
    {"stack", 0},
    {"audio", 0},
    {"expand", 0}
};

static unsigned int output;
static unsigned int timer;

static void arm(unsigned int id, unsigned int ms)
{

    struct message_timerrequest timerrequest;

    timerrequest.id = id;
    timerrequest.ms = ms;
    timerrequest.repeat = 0;

    if (timer)
        channel_send(timer, MESSAGE_TYPE_TIMERREQUEST, sizeof (struct message_timerrequest), &timerrequest);

}

static unsigned int expired(struct message *message, unsigned int id)
{

    struct message_timerexpire *timerexpire = message_validate(MESSAGE_TYPE_TIMEREXPIRE, message->data, message->length);

    return timer && message->source == timer && timerexpire && timerexpire->id == id;

}

/* runs sh, which waits on channel 1 and drops other mail there; the deadline is armed again afterwards */
static void dump(void)
{

    system_run(output, "mq -query .tasks -format \"# dump task {id} {state}\" sysinfo:tasks.mq");
    system_run(output, "mq -query . -format \"# dump pages free {free} of {count}\" sysinfo:pages.mq");
    system_run(output, "mq -query .mailboxes -format \"# dump mailbox {inode} task {itask} channel {ichannel} messages {nmessages}\" sysinfo:mailboxes.mq");

}

static void report(char *name, char *text, unsigned int count)
{

    unsigned int offset = 0;
    unsigned int length;
    unsigned int i;

    for (i = 0; (offset = buffer_eachbyte(text, count, '\n', offset)); i = offset)
    {

        length = offset - i - 1;

        channel_send_fmt(output, MESSAGE_TYPE_DATA, "# %s: %w\n", name, text + i, &length);

    }

    if (i < count)
    {

        length = count - i;

        channel_send_fmt(output, MESSAGE_TYPE_DATA, "# %s: %w\n", name, text + i, &length);

    }

}

static unsigned int run(unsigned int id, char *name)
{

    char path[PATHSIZE];
    unsigned int strikes = 0;
    unsigned int target;
    struct message *message;

    cstring_write_fmt(path, PATHSIZE, 0, "initrd:test/%s\\0", name);
    channel_send_fmt(output, MESSAGE_TYPE_DATA, "# running %s\n", name);

    target = fs_spawn(path);

    if (!target)
    {

        channel_send_fmt(output, MESSAGE_TYPE_DATA, "# %s: spawn failed\n", name);

        return RESULT_FAIL;

    }

    channel_send(target, MESSAGE_TYPE_MAIN, 0, 0);
    channel_send(target, MESSAGE_TYPE_TERM, 0, 0);
    arm(id, DEADLINE);

    while ((message = channel_poll(0, 0)))
    {

        struct message_status *status;
        struct message_error *error;

        if (message->type == MESSAGE_TYPE_TIMEREXPIRE && expired(message, id))
        {

            if (strikes++)
            {

                call_kill(target);
                channel_send_fmt(output, MESSAGE_TYPE_DATA, "# %s: did not abort, killed\n", name);

                return RESULT_HANG;

            }

            channel_send_fmt(output, MESSAGE_TYPE_DATA, "# %s: deadline passed, mailbox %u, aborting\n", name, &target);
            dump();
            call_kill(target);
            arm(id, GRACE);

            continue;

        }

        if (message->source != target)
            continue;

        switch (message->type)
        {

        case MESSAGE_TYPE_DATA:
            report(name, message->data, message->length);

            break;

        case MESSAGE_TYPE_ERROR:
            error = message_validate(MESSAGE_TYPE_ERROR, message->data, message->length);

            if (error)
                report(name, error->text, cstring_length(error->text));

            break;

        case MESSAGE_TYPE_STATUS:
            status = message_validate(MESSAGE_TYPE_STATUS, message->data, message->length);

            arm(id, 0);

            if (strikes)
                return RESULT_HANG;

            return (status && status->code == MESSAGE_STATUS_OK) ? RESULT_OK : RESULT_FAIL;

        }

    }

    return RESULT_FAIL;

}

static void onmain(struct message *message)
{

    unsigned int i;

    output = channel_lookup("console/0");
    timer = channel_lookup("timer/0");

    channel_send_fmt(output, MESSAGE_TYPE_DATA, "TAP version 13\n");

    if (!timer)
        channel_send_fmt(output, MESSAGE_TYPE_DATA, "# no timer/0, tests have no deadline\n");

    for (i = 0; i < TESTS; i++)
    {

        unsigned int number = i + 1;
        unsigned int result = run(number, tests[i].name);

        if (result == RESULT_OK)
        {

            if (tests[i].known)
            {

                channel_send_fmt(output, MESSAGE_TYPE_DATA, "not ok %u - %s\n", &number, tests[i].name);
                channel_send_fmt(output, MESSAGE_TYPE_DATA, "# %s passed, take it off the known list\n", tests[i].name);

            }

            else
            {

                channel_send_fmt(output, MESSAGE_TYPE_DATA, "ok %u - %s\n", &number, tests[i].name);

            }

        }

        else
        {

            if (tests[i].known)
                channel_send_fmt(output, MESSAGE_TYPE_DATA, "not ok %u - %s # TODO %s\n", &number, tests[i].name, tests[i].known);
            else
                channel_send_fmt(output, MESSAGE_TYPE_DATA, "not ok %u - %s\n", &number, tests[i].name);

            if (result == RESULT_HANG)
                channel_send_fmt(output, MESSAGE_TYPE_DATA, "# %s hung\n", tests[i].name);

        }

    }

    channel_send_fmt(output, MESSAGE_TYPE_DATA, "1..%u\n", &i);

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

