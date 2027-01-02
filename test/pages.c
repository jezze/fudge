#include <fudge.h>
#include <abi.h>

struct block
{

    unsigned char bytes[PAGE_SIZE];

};

#define ROW                             4

static unsigned int held[PAGE_TASKLIMIT];

static unsigned int allocall(void)
{

    unsigned int count = 0;

    while (count < PAGE_TASKLIMIT && (held[count] = call_pagealloc(1)))
        count++;

    return count;

}

static unsigned int checkrow(unsigned int target)
{

    unsigned int page = call_pagealloc(ROW);
    unsigned int freed = 0;
    unsigned int i;

    if (call_pagealloc(PAGE_TASKLIMIT - ROW + 1))
        return 0;

    /* too much for a page is refused, which frees it */
    for (i = 0; i < ROW; i++)
    {

        if (page && page_hand(page_address(page + i), 0) && call_place(0, target, MESSAGE_TYPE_DATA, PAGE_SIZE + 1, 0, page + i) != MESSAGE_OK)
            freed++;

    }

    return freed == ROW;

}

static unsigned int start(void)
{

    unsigned int peer = fs_spawn("initrd:test/peer");

    if (peer)
        channel_send(peer, MESSAGE_TYPE_MAIN, 0, 0);

    return peer;

}

static unsigned int giveaway(unsigned int peer, unsigned int first, unsigned int count)
{

    unsigned int given = 0;
    unsigned int i;

    if (!peer)
        return 0;

    for (i = first; i < count; i++)
    {

        if (call_place(0, peer, MESSAGE_TYPE_QUERYREQUEST, PAGE_SIZE, 0, held[i]) == MESSAGE_OK)
            given++;

    }

    channel_send(peer, MESSAGE_TYPE_TERM, 0, 0);

    return (channel_poll(peer, MESSAGE_TYPE_STATUS)) ? given : 0;

}

static void onmain(struct message *message)
{

    unsigned int first = start();
    unsigned int second = start();
    unsigned int count;
    unsigned int i;

    if (!first || !second)
        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "peer spawn failed\n");

    if (!checkrow(message->source))
        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "pages in a row could not be used\n");

    count = allocall();

    if (count != PAGE_TASKLIMIT)
        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "a task got %u pages before its limit\n", &count);

    for (i = 0; i < count; i++)
    {

        struct block *block = (struct block *)((unsigned long)PAGE_VBASE + (unsigned long)(held[i] - 1) * PAGE_SIZE);

        block->bytes[0] = i;
        block->bytes[PAGE_SIZE - 1] = i;

    }

    for (i = 0; i < count; i++)
    {

        struct block *block = (struct block *)((unsigned long)PAGE_VBASE + (unsigned long)(held[i] - 1) * PAGE_SIZE);

        if (block->bytes[0] != (unsigned char)i || block->bytes[PAGE_SIZE - 1] != (unsigned char)i)
            channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "page %u does not keep its bytes\n", &held[i]);

    }

    if (count && call_place(0, message->source, MESSAGE_TYPE_DATA, PAGE_SIZE + 1, 0, held[0]) == MESSAGE_OK)
        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "a count larger than a page was given\n");

    if (count && call_place(0, message->source, MESSAGE_TYPE_QUERYREQUEST, PAGE_SIZE, 0, held[0]) == MESSAGE_OK)
        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "a refused page was not freed\n");

    if (count && giveaway(first, 1, count) != count - 1)
        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "pages could not be given away\n");

    if (count > 1 && call_place(0, message->source, MESSAGE_TYPE_QUERYREQUEST, PAGE_SIZE, 0, held[1]) == MESSAGE_OK)
        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "a page was given twice\n");

    count = allocall();

    if (count != PAGE_TASKLIMIT)
        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "a task got %u pages after giving them away\n", &count);

    if (giveaway(second, 0, count) != count)
        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "pages could not be given away again\n");

    count = allocall();

    if (count != PAGE_TASKLIMIT)
        channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "a task got %u pages after giving them away again\n", &count);

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

