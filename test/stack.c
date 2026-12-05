#include <fudge.h>
#include <abi.h>

/* runs far past the old fixed 32 KiB stack and 2 MiB code region: deep recursion, one frame that skips many pages, and a large bss */
#define DEPTH                           4096
#define FRAMESIZE                       1024
#define BIGFRAMESIZE                    0x00010000
#define BSSSIZE                         0x00300000
#define BSSSTEP                         0x1000
#define FAILED                          0xFFFFFFFF

static unsigned char bss[BSSSIZE];

static unsigned int descend(unsigned int depth)
{

    unsigned char frame[FRAMESIZE];
    unsigned int sum;
    unsigned int i;

    for (i = 0; i < FRAMESIZE; i++)
        frame[i] = depth + i;

    sum = (depth) ? descend(depth - 1) : 0;

    for (i = 0; i < FRAMESIZE; i++)
    {

        if (frame[i] != (unsigned char)(depth + i))
            return FAILED;

    }

    return (sum == FAILED) ? FAILED : sum + depth;

}

static unsigned int skip(void)
{

    unsigned char frame[BIGFRAMESIZE];
    unsigned int i;

    frame[0] = 1;

    for (i = BIGFRAMESIZE; i > 1; i--)
        frame[i - 1] = i;

    for (i = 1; i < BIGFRAMESIZE; i++)
    {

        if (frame[i] != (unsigned char)(i + 1))
            return 0;

    }

    return frame[0];

}

static unsigned int fill(void)
{

    unsigned int i;

    for (i = 0; i < BSSSIZE; i += BSSSTEP)
    {

        if (bss[i])
            return 0;

        bss[i] = i / BSSSTEP + 1;

    }

    for (i = 0; i < BSSSIZE; i += BSSSTEP)
    {

        if (bss[i] != (unsigned char)(i / BSSSTEP + 1))
            return 0;

    }

    return 1;

}

static void onmain(struct message *message)
{

    unsigned int expected = DEPTH * (DEPTH + 1) / 2;
    unsigned int sum = descend(DEPTH);

    if (sum != expected)
        channel_send_fmt(message->source, MESSAGE_TYPE_ERROR, "recursion gave %u, expected %u\n", &sum, &expected);

    if (!skip())
        channel_send_fmt(message->source, MESSAGE_TYPE_ERROR, "large frame did not read back\n");

    if (!fill())
        channel_send_fmt(message->source, MESSAGE_TYPE_ERROR, "bss did not read back\n");

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

