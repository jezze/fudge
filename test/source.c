#include <fudge.h>
#include <abi.h>

struct block
{

    unsigned char bytes[PAGE_SIZE];

};

static void onmain(struct message *message)
{

    unsigned int target = config_getdecimal("target");
    unsigned int total = config_getdecimal("bytes");
    unsigned int sent = 0;
    unsigned int announced = 0;

    while (sent < total)
    {

        struct block *block = page_address(call_pagealloc());
        unsigned int count = (total - sent < PAGE_SIZE) ? total - sent : PAGE_SIZE;
        unsigned int i;

        if (!block)
        {

            if (!announced++)
                channel_send(message->source, MESSAGE_TYPE_READY, 0, 0);

            block = page_alloc();

        }

        for (i = 0; i < count; i++)
            block->bytes[i] = sent + i;

        if (!sent && config_getdecimal("report"))
        {

            unsigned int address = (unsigned long)block;

            channel_send_fmt(message->source, MESSAGE_TYPE_DATA, "%u", &address);

        }

        if (!channel_give(target, MESSAGE_TYPE_DATA, count, block))
        {

            page_free(block);
            channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "source could not give at byte %u\n", &sent);

            return;

        }

        sent += count;

    }


}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

