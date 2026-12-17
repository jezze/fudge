#include <fudge.h>
#include <abi.h>

#define OUTPUTSIZE                      64

static void onmain(struct message *message)
{

    char output[OUTPUTSIZE];
    unsigned int count = system_feed(0, 0, output, OUTPUTSIZE, "initrd:test/crash | wc");

    channel_setstatus(MESSAGE_STATUS_OK);

    if (count != 6 || !buffer_match(output, "0\n0\n0\n", 6))
        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "wc did not finish after the crash\n");

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

