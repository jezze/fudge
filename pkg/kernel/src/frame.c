#include <fudge.h>
#include "frame.h"

static unsigned long base;
static unsigned int nframes;
static unsigned int *next;
static unsigned char *freemap;
static unsigned int freehead;
static unsigned int nfree;

static void markfree(void)
{

    unsigned int frame;

    buffer_clear(freemap, nframes);

    for (frame = freehead; frame != FRAME_NONE; frame = next[frame])
        freemap[frame] = 1;

}

static void rebuildfree(void)
{

    unsigned int i;

    freehead = FRAME_NONE;
    nfree = 0;

    for (i = nframes; i > 0; i--)
    {

        if (freemap[i - 1])
        {

            next[i - 1] = freehead;
            freehead = i - 1;
            nfree++;

        }

    }

}

static unsigned int iscontiguous(unsigned int first, unsigned int count)
{

    unsigned int frame = first;
    unsigned int i;

    for (i = 1; i < count; i++)
    {

        if (next[frame] != frame + 1)
            return 0;

        frame = next[frame];

    }

    return 1;

}

static unsigned int findrun(unsigned int count)
{

    unsigned int run = 0;
    unsigned int i;

    for (i = 0; i < nframes; i++)
    {

        run = (freemap[i]) ? run + 1 : 0;

        if (run == count)
            return i + 1 - count;

    }

    return FRAME_NONE;

}

static void moverun(unsigned int start, unsigned int first, unsigned int count)
{

    unsigned int frame = first;
    unsigned int i;

    for (i = 0; i < count; i++)
    {

        buffer_copy((void *)frame_getaddress(start + i), (void *)frame_getaddress(frame), FRAME_SIZE);

        freemap[frame] = 1;
        freemap[start + i] = 0;
        frame = next[frame];

    }

    for (i = 0; i < count; i++)
        next[start + i] = (i + 1 < count) ? start + i + 1 : FRAME_NONE;

}

static unsigned long placetables(unsigned long start, unsigned long end)
{

    unsigned long size = (unsigned long)nframes * (sizeof (unsigned int) + 1);

    size = (size + FRAME_SIZE - 1) & ~(unsigned long)(FRAME_SIZE - 1);

    if (end > start && end - start > size)
    {

        next = (unsigned int *)start;
        freemap = (unsigned char *)(start + (unsigned long)nframes * sizeof (unsigned int));
        start += size;

    }

    return start;

}

unsigned long frame_getaddress(unsigned int frame)
{

    return base + (unsigned long)frame * FRAME_SIZE;

}

unsigned int frame_getfree(void)
{

    return nfree;

}

unsigned int frame_walk(unsigned int frame, unsigned int steps)
{

    while (steps--)
        frame = next[frame];

    return frame;

}

unsigned int frame_append(unsigned int last)
{

    unsigned int frame = freehead;

    if (frame != FRAME_NONE)
    {

        freehead = next[frame];
        next[frame] = FRAME_NONE;
        nfree--;

        if (last != FRAME_NONE)
            next[last] = frame;

        buffer_clear((void *)frame_getaddress(frame), FRAME_SIZE);

    }

    return frame;

}

void frame_release(unsigned int first, unsigned int last, unsigned int count)
{

    next[last] = freehead;
    freehead = first;
    nfree += count;

}

unsigned int frame_gather(unsigned int first, unsigned int count)
{

    unsigned int start = first;

    if (!iscontiguous(first, count))
    {

        markfree();

        start = findrun(count);

        if (start != FRAME_NONE)
        {

            moverun(start, first, count);
            rebuildfree();

        }

    }

    return start;

}

void frame_addmemory(unsigned long address, unsigned long size)
{

    unsigned long limit = frame_getaddress(nframes);
    unsigned long start = (address > base) ? address : base;
    unsigned long end = (address + size < limit) ? address + size : limit;

    if (!next)
        start = placetables(start, end);

    if (next && end > start)
    {

        unsigned int frame;

        markfree();

        for (frame = (start - base) / FRAME_SIZE; frame < (end - base) / FRAME_SIZE; frame++)
            freemap[frame] = 1;

        rebuildfree();

    }

}

void frame_setup(unsigned long start, unsigned long end)
{

    base = start;
    nframes = (end - start) / FRAME_SIZE;
    next = 0;
    freemap = 0;
    freehead = FRAME_NONE;
    nfree = 0;

}

