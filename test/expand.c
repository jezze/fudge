#include <fudge.h>
#include <abi.h>

/* as pipe, but the stage doubles every byte and so takes extra pages from the pool; stage and sink start only once the source has emptied the pool, the worst case */
#define BYTES                           (PAGE_SIZE * PAGE_TASKLIMIT * 32 + 123)
#define DELAY                           20000
#define STAGES                          3

static char *names[STAGES] = {
    "source",
    "stage",
    "sink"
};

/* wired as sh would wire it: a stage's input is the one before it, and it passes TERM on to the next when it ends */
static void setoption(unsigned int target, char *key, unsigned int value)
{

    channel_send_fmt(target, MESSAGE_TYPE_CONFIG, "{ %s: \"%u\" }", key, &value);

}

static void start(unsigned int target, unsigned int prev, unsigned int next)
{

    struct message_pipe pipe;

    buffer_clear(&pipe, sizeof (struct message_pipe));

    pipe.prev = prev;

    if (next)
    {

        pipe.nterms = 1;
        pipe.terms[0].event = MESSAGE_TYPE_TERM;
        pipe.terms[0].to = MESSAGE_TYPE_TERM;
        pipe.terms[0].target = next;

    }

    channel_send(target, MESSAGE_TYPE_PIPE, sizeof (struct message_pipe), &pipe);
    channel_send(target, MESSAGE_TYPE_MAIN, 0, 0);

    if (!prev)
        channel_send(target, MESSAGE_TYPE_TERM, 0, 0);

}

static void onmain(struct message *message)
{

    unsigned int targets[STAGES];
    struct message *current;
    unsigned int bytes = BYTES;
    unsigned int delay = DELAY;
    unsigned int done = 0;
    unsigned int i;

    /* spawning waits on channel 1 and drops other mail there, so all are spawned before any starts */
    targets[0] = fs_spawn("initrd:test/source");
    targets[1] = fs_spawn("initrd:test/stage");
    targets[2] = fs_spawn("initrd:test/sink");

    for (i = 0; i < STAGES; i++)
    {

        if (!targets[i])
        {

            channel_send_fmt(message->source, MESSAGE_TYPE_ERROR, "%s spawn failed\n", names[i]);

            return;

        }

    }

    setoption(targets[0], "target", targets[1]);
    setoption(targets[0], "bytes", bytes);
    setoption(targets[1], "target", targets[2]);
    channel_send_fmt(targets[1], MESSAGE_TYPE_CONFIG, "{ mode: \"double\" }");
    channel_send_fmt(targets[2], MESSAGE_TYPE_CONFIG, "{ mode: \"double\" }");
    setoption(targets[2], "bytes", bytes);
    setoption(targets[2], "delay", delay);
    start(targets[0], 0, targets[1]);

    while (done < STAGES && (current = channel_poll(0, 0)))
    {

        struct message_status *status;

        for (i = 0; i < STAGES && targets[i] != current->source; i++);

        if (i == STAGES)
            continue;

        switch (current->type)
        {

        case MESSAGE_TYPE_ERROR:
            channel_send(message->source, MESSAGE_TYPE_ERROR, current->length, current->data);

            break;

        case MESSAGE_TYPE_READY:
            if (i == 0)
            {

                start(targets[2], targets[1], 0);
                start(targets[1], targets[0], targets[2]);

            }

            break;

        case MESSAGE_TYPE_STATUS:
            status = message_validate(MESSAGE_TYPE_STATUS, current->data, current->length);

            if (!status || status->code != MESSAGE_STATUS_OK)
                channel_send_fmt(message->source, MESSAGE_TYPE_ERROR, "%s did not exit cleanly\n", names[i]);

            done++;

            break;

        }

    }

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

