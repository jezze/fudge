#include <fudge.h>
#include <kernel.h>
#include <cpu.h>
#include <arch.h>
#include <modules/pci/pci.h>
#include "i915.h"
#include "render.h"

static unsigned short layout[RENDER_LAYOUT_RENDER] = {
    RENDER_LAYOUT_SKIP | 1,
    RENDER_LAYOUT_LOADPOSTED | 13,
    0x244, 0x034, 0x030, 0x038, 0x03C, 0x168, 0x140, 0x110, 0x1C0, 0x1C4, 0x1C8, 0x180, 0x2B4,
    RENDER_LAYOUT_SKIP | 5,
    RENDER_LAYOUT_LOADPOSTED | 9,
    0x3A8, 0x28C, 0x288, 0x284, 0x280, 0x27C, 0x278, 0x274, 0x270,
    RENDER_LAYOUT_LOADPOSTED | 3,
    0x1B0, 0x5A8, 0x5AC,
    RENDER_LAYOUT_SKIP | 6,
    RENDER_LAYOUT_LOAD | 1,
    0x0C8,
    RENDER_LAYOUT_SKIP | 13,
    RENDER_LAYOUT_LOADPOSTED | 51,
    0x588, 0x588, 0x588, 0x588, 0x588, 0x588, 0x028, 0x09C, 0x0C0, 0x178, 0x17C, 0x358, 0x170, 0x150, 0x154, 0x158, 0x41C,
    0x600, 0x604, 0x608, 0x60C, 0x610, 0x614, 0x618, 0x61C, 0x620, 0x624, 0x628, 0x62C, 0x630, 0x634, 0x638, 0x63C,
    0x640, 0x644, 0x648, 0x64C, 0x650, 0x654, 0x658, 0x65C, 0x660, 0x664, 0x668, 0x66C, 0x670, 0x674, 0x678, 0x67C,
    0x068, 0x084
};
static unsigned int settings[RENDER_SETTINGS * 2] = {
    RENDER_L3ALLOC, RENDER_L3ALLOC_VALUE,
    RENDER_GTMODE, 0x04000400,
    RENDER_CHICKEN_CACHE, 0x00100010,
    RENDER_FFMODE2, RENDER_FFMODE2_TIMERS,
    RENDER_CHICKEN_SLICE1, 0x40004000,
    RENDER_CHICKEN_DEPTH, 0x20002000,
    RENDER_CHICKEN_SLICE3, 0x02000200,
    RENDER_CHICKEN_SLICE4, 0x00400040,
    RENDER_COUNT_VERTICES, 0,
    RENDER_COUNT_CLIPPER, 0,
    RENDER_COUNT_CLIPPED, 0,
    RENDER_COUNT_PIXELS, 0
};
/* from linux: hardware bugs to work around on every reset */
static unsigned int fixes[RENDER_FIXES * 2] = {
    RENDER_DEBUGMODE, 0x00020002,
    RENDER_CHICKEN_ROW2, 0x41004100,
    RENDER_CHICKEN_ROW4, 0x02000200,
    RENDER_SAMPLERMODE, 0x80008000,
    RENDER_POWERMESSAGES, 0x10801080,
    RENDER_PREEMPTMODE, 0x40004000
};
static unsigned long mmio;
static unsigned long window;
static unsigned int device;
static unsigned int skipped;
static unsigned int surface;
static unsigned int physical;
static unsigned int memory;
static unsigned int memoryend;
static unsigned int tables;
static unsigned int enabled;
static unsigned int sequence;
static unsigned int running;
static unsigned int busy;
static unsigned int clock;
static unsigned int clockcontrol;
static unsigned int screensize;
static struct buffer {unsigned int surface; unsigned int table;} buffers[RENDER_BUFFERS];
static unsigned int nbuffers;
static unsigned int front;
static unsigned int target;
static unsigned int resources[VIDEO_RESOURCES];

static unsigned int readreg(unsigned int offset)
{

    return *(volatile unsigned int *)(mmio + offset);

}

static void writereg(unsigned int offset, unsigned int value)
{

    *(volatile unsigned int *)(mmio + offset) = value;

}

static unsigned int readmem(unsigned int offset)
{

    return *(volatile unsigned int *)(window + offset);

}

static void writemem(unsigned int offset, unsigned int value)
{

    *(volatile unsigned int *)(window + offset) = value;

}

static unsigned int waitreg(unsigned int offset, unsigned int mask, unsigned int value)
{

    unsigned int i;

    for (i = 0; i < RENDER_TIMEOUT; i++)
    {

        if ((readreg(offset) & mask) == value)
            return 1;

    }

    return 0;

}

static unsigned int waitmem(unsigned int offset, unsigned int value)
{

    unsigned int i;

    for (i = 0; i < RENDER_BUSYTIMEOUT; i++)
    {

        if (readmem(offset) == value)
            return 1;

    }

    return 0;

}

static void fail(char *step)
{

    debug_fmt(DEBUG_WARNING, __FILE__, __LINE__, "i915: 3D stopped at %s", step);

}

static void writetable(unsigned int table, unsigned int index, unsigned int address, unsigned int flags)
{

    writemem(table + index * 8, address | flags);
    writemem(table + index * 8 + 4, 0);

}

static volatile unsigned int *maptable(unsigned int offset, unsigned int size)
{

    unsigned long address = pci_getbar(device, 0) + I915_GSM + (offset / I915_PAGESIZE) * 8;
    unsigned long inpage = address & (I915_PAGESIZE - 1);
    unsigned long table = arch_mapdevice(address - inpage, size / I915_PAGESIZE * 8 + I915_PAGESIZE, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);

    return (table) ? (volatile unsigned int *)(table + inpage) : 0;

}

static unsigned int counttables(unsigned int size)
{

    return (size + I915_PAGESIZE * RENDER_TABLEENTRIES - 1) / (I915_PAGESIZE * RENDER_TABLEENTRIES);

}

static unsigned int writepages(unsigned int address, unsigned int size)
{

    unsigned int count = counttables(size);

    if (count <= RENDER_RESOURCETABLES && tables + count <= RENDER_TABLECOUNT)
    {

        unsigned int table = RENDER_TABLES + tables * I915_PAGESIZE;
        unsigned int i;

        for (i = 0; i < size; i += I915_PAGESIZE)
            writetable(table, i / I915_PAGESIZE, address + i, RENDER_PAGE_FLAGS);

        tables += count;

        return table;

    }

    return 0;

}

static void settables(unsigned int id, unsigned int table, unsigned int size)
{

    unsigned int i;

    for (i = 0; i < counttables(size); i++)
        writetable(RENDER_MIDDLE, id * RENDER_RESOURCETABLES + i, physical + table + i * I915_PAGESIZE, RENDER_TABLE_FLAGS);

}

static unsigned int mapresource(unsigned int id, unsigned int address, unsigned int size)
{

    unsigned int table = writepages(address, size);

    if (table)
        settables(id, table, size);

    return table;

}

static void mapsurface(volatile unsigned int *entries, unsigned int address, unsigned int size)
{

    unsigned int i;

    for (i = 0; i < size / I915_PAGESIZE; i++)
    {

        entries[i * 2 + 1] = 0;
        entries[i * 2] = (address + i * I915_PAGESIZE) | I915_PTE_PRESENT;

    }

    /* reading back makes sure the entries have landed */
    i = entries[0];

    writereg(I915_GFX_FLSH_CNTL, 1);

}

static unsigned int mapmemory(void)
{

    unsigned int first = readreg(I915_PLANE_SURF_1_A) & ~(I915_PAGESIZE - 1);
    struct arch_framebuffer *framebuffer = (struct arch_framebuffer *)ARCH_FIRMWARE_FRAMEBUFFER;
    unsigned int fbsize = (framebuffer->pitch * framebuffer->height + I915_SECONDALIGN - 1) & ~(I915_SECONDALIGN - 1);
    unsigned int base = pci_ind(device, I915_BDSM) & I915_BDSM_MASK;
    unsigned int gms = (pci_inw(device, I915_GMCH_CTRL) >> 8) & 0xFF;
    volatile unsigned int *entries = maptable(first, RENDER_SIZE);

    memoryend = base + ((gms < 0xF0) ? gms * 0x2000000 : (gms - 0xF0 + 1) * 0x400000) - I915_STOLENRESERVE;

    if (entries)
    {

        unsigned int low = entries[0] & ~(I915_PAGESIZE - 1);
        unsigned int high = entries[1];

        physical = low + fbsize + skipped;
        surface = first + fbsize + skipped;
        memory = physical + RENDER_SIZE;

        if (fbsize && base && !high && low >= base && memory <= memoryend)
        {

            window = arch_mapdevice(pci_getbar(device, 2) + surface, RENDER_SIZE, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);
            entries = maptable(surface, RENDER_SIZE);

            if (window && entries)
            {

                unsigned int i;

                mapsurface(entries, physical, RENDER_SIZE);

                for (i = 0; i < RENDER_SIZE; i += 4)
                    writemem(i, 0);

                tables = 0;

                writetable(RENDER_DIRECTORY, 0, physical + RENDER_UPPER, RENDER_TABLE_FLAGS);
                writetable(RENDER_UPPER, RENDER_UPPERENTRY, physical + RENDER_MIDDLE, RENDER_TABLE_FLAGS);

                screensize = fbsize;
                buffers[0].surface = first;
                buffers[0].table = mapresource(VIDEO_SCREEN, physical - fbsize - skipped, fbsize);
                nbuffers = 1;
                front = 0;
                target = 0;

                return buffers[0].table && mapresource(RENDER_COMMANDS, physical + RENDER_HEAP, RENDER_HEAPSIZE);

            }

        }

    }

    return 0;

}

static unsigned int reset(void)
{

    unsigned int status = 0;
    unsigned int i;

    writereg(RENDER_ENGINE_MIMODE, RENDER_MASKED(RENDER_ENGINE_MIMODESTOP));

    for (i = 0; i < RENDER_STOPTIMEOUT && !(readreg(RENDER_ENGINE_MIMODE) & RENDER_ENGINE_MIMODEIDLE); i++);

    writereg(RENDER_ENGINE_RESET, RENDER_MASKED(RENDER_ENGINE_RESETREQUEST));

    if (waitreg(RENDER_ENGINE_RESET, RENDER_ENGINE_RESETREADY, RENDER_ENGINE_RESETREADY))
    {

        status = 1;

        for (i = 0; i < RENDER_RESETS && status; i++)
        {

            writereg(RENDER_GDRST, RENDER_GDRST_RENDER);

            status = waitreg(RENDER_GDRST, RENDER_GDRST_RENDER, 0);

        }

    }

    writereg(RENDER_ENGINE_RESET, RENDER_ENGINE_RESETREQUEST << 16);

    return status;

}

static unsigned int getstate(unsigned int offset, unsigned int tail)
{

    switch (RENDER_ENGINE + offset)
    {

    case RENDER_ENGINE_CONTEXTCONTROL:
        return RENDER_MASKED(RENDER_CONTEXT_NORESTORE | RENDER_CONTEXT_NOSYNCSWITCH);

    case RENDER_ENGINE_TAIL:
        return tail;

    case RENDER_ENGINE_START:
        return surface + RENDER_RING;

    case RENDER_ENGINE_CONTROL:
        return RENDER_ENGINE_CONTROLVALID;

    case RENDER_ENGINE_DIRECTORYLOW:
        return physical + RENDER_DIRECTORY;

    case RENDER_ENGINE_POWER:
        return RENDER_ENGINE_POWERONESLICE;

    case RENDER_ENGINE_MIMODE:
        return RENDER_ENGINE_MIMODESTOP << 16;

    }

    return 0;

}

static void writecontext(unsigned int tail)
{

    unsigned int offset = RENDER_CONTEXTSTATE;
    unsigned int i;

    for (i = 0; i < RENDER_LAYOUT_ENTRIES; i++)
    {

        unsigned int count = layout[i] & RENDER_LAYOUT_COUNT;

        switch (layout[i] & RENDER_LAYOUT_TYPE)
        {

        case RENDER_LAYOUT_SKIP:
            for (; count; count--, offset += 4)
                writemem(offset, 0);

            break;

        case RENDER_LAYOUT_LOAD:
            writemem(offset, RENDER_CMD_LOADREGISTERS | RENDER_CMD_LOADENGINE | (count * 2 - 1));

            offset += 4;

            break;

        case RENDER_LAYOUT_LOADPOSTED:
            writemem(offset, RENDER_CMD_LOADREGISTERS | RENDER_CMD_LOADENGINE | RENDER_CMD_LOADPOSTED | (count * 2 - 1));

            offset += 4;

            break;

        default:
            writemem(offset, RENDER_ENGINE + layout[i]);
            writemem(offset + 4, getstate(layout[i], tail));

            offset += 8;

            break;

        }

    }

    writemem(offset + 4, RENDER_CMD_END);

}

static unsigned int writering(unsigned int value)
{

    unsigned int commands[RENDER_RINGCOMMANDS];
    unsigned int i;

    commands[0] = RENDER_CMD_PIPE;
    commands[1] = RENDER_CMD_PIPEINVALIDATE | RENDER_CMD_PIPEGLOBAL;
    commands[2] = surface + RENDER_SCRATCH;
    commands[3] = 0;
    commands[4] = 0;
    commands[5] = 0;
    commands[6] = RENDER_CMD_LOADREGISTERS | (RENDER_SETTINGS * 2 - 1);

    for (i = 0; i < RENDER_SETTINGS * 2; i++)
        commands[7 + i] = settings[i];

    commands[7 + i] = 0;
    commands[8 + i] = RENDER_CMD_BATCH;
    commands[9 + i] = RENDER_COMMANDSADDRESS;
    commands[10 + i] = 0;
    commands[11 + i] = 0;
    commands[12 + i] = RENDER_CMD_PIPE;
    commands[13 + i] = RENDER_CMD_PIPEFLUSH;
    commands[14 + i] = surface + RENDER_RESULT;
    commands[15 + i] = 0;
    commands[16 + i] = value;
    commands[17 + i] = 0;

    for (i = 0; i < RENDER_RINGCOMMANDS; i++)
        writemem(RENDER_RING + i * 4, commands[i]);

    return RENDER_RINGCOMMANDS * 4;

}

static void start(void)
{

    unsigned int i;

    for (i = 0; i < RENDER_FIXES * 2; i += 2)
        writereg(fixes[i], fixes[i + 1]);

    writereg(RENDER_THREADMODE, readreg(RENDER_THREADMODE) | RENDER_THREADMODE_NOGATE);
    writereg(RENDER_CHICKEN_RATIO, readreg(RENDER_CHICKEN_RATIO) | RENDER_CHICKEN_RATIOOFF);
    writereg(RENDER_CLOCKGATE, readreg(RENDER_CLOCKGATE) & ~RENDER_CLOCKGATE_RENDER);

    for (i = 0; i < RENDER_MOCS_COUNT; i++)
        writereg(RENDER_MOCS + i * 4, RENDER_MOCS_UNCACHEDVALUE);

    for (i = 0; i < RENDER_L3MOCS_COUNT; i++)
        writereg(RENDER_L3MOCS + i * 4, RENDER_L3MOCS_UNCACHEDPAIR);

    writereg(RENDER_PAGETYPE + RENDER_PAGETYPE_UNCACHED * 4, 0);
    writereg(RENDER_ENGINE_CACHE, RENDER_ENGINE_CACHEMASK | (RENDER_MOCS_UNCACHED << 8) | (RENDER_MOCS_UNCACHED << 1));
    writereg(RENDER_ENGINE_IRQMASK, 0xFFFFFFFF);
    writereg(RENDER_ENGINE_MODE, RENDER_MASKED(RENDER_ENGINE_MODENOLEGACY));
    writereg(RENDER_ENGINE_MIMODE, RENDER_ENGINE_MIMODESTOP << 16);
    writereg(RENDER_ENGINE_STATUSPAGE, surface + RENDER_STATUS);
    readreg(RENDER_ENGINE_STATUSPAGE);
    writereg(RENDER_ENGINE_QUEUE + 8, 0);
    writereg(RENDER_ENGINE_QUEUE + 12, 0);
    writereg(RENDER_ENGINE_QUEUE + 0, (surface + RENDER_CONTEXT) | RENDER_DESCRIPTOR_VALID | RENDER_DESCRIPTOR_LEGACY64 | RENDER_DESCRIPTOR_PRIVILEGE);
    writereg(RENDER_ENGINE_QUEUE + 4, RENDER_DESCRIPTOR_ID);
    writereg(RENDER_ENGINE_QUEUECONTROL, RENDER_ENGINE_QUEUELOAD);

}

static void dump(void)
{

    unsigned int head = readreg(RENDER_ENGINE_HEAD);
    unsigned int tail = readreg(RENDER_ENGINE_TAIL);
    unsigned int ring = readreg(RENDER_ENGINE_START);
    unsigned int control = readreg(RENDER_ENGINE_CONTROL);
    unsigned int mode = readreg(RENDER_ENGINE_MODE);
    unsigned int active = readreg(RENDER_ENGINE_ACTIVE);
    unsigned int header = readreg(RENDER_ENGINE_HEADER);
    unsigned int error = readreg(RENDER_ENGINE_ERROR);
    unsigned int fault = readreg(RENDER_FAULT);
    unsigned int done = readreg(RENDER_ENGINE_DONE);
    unsigned int slicedone = readreg(RENDER_SLICEDONE);
    unsigned int faultlow = readreg(RENDER_FAULTLOW);
    unsigned int faulthigh = readreg(RENDER_FAULTHIGH);
    unsigned int low = readreg(RENDER_ENGINE_EXECSTATUS);
    unsigned int high = readreg(RENDER_ENGINE_EXECSTATUS + 4);

    debug_fmt(DEBUG_WARNING, __FILE__, __LINE__, "i915: 3D head %H8u tail %H8u ring %H8u control %H8u mode %H8u active %H8u header %H8u error %H8u fault %H8u at %H8u:%H8u exec %H8u:%H8u done %H8u %H8u", &head, &tail, &ring, &control, &mode, &active, &header, &error, &fault, &faulthigh, &faultlow, &high, &low, &done, &slicedone);

}

static void dumpcounts(void)
{

    unsigned int vertices = readreg(RENDER_COUNT_VERTICES);
    unsigned int clipper = readreg(RENDER_COUNT_CLIPPER);
    unsigned int clipped = readreg(RENDER_COUNT_CLIPPED);
    unsigned int pixels = readreg(RENDER_COUNT_PIXELS);
    unsigned int rowdone = readreg(RENDER_ROWDONE);
    unsigned int slicedone2 = readreg(RENDER_SLICEDONE2);
    unsigned int slicedone3 = readreg(RENDER_SLICEDONE3);

    debug_fmt(DEBUG_WARNING, __FILE__, __LINE__, "i915: 3D vertices %u triangles in %u out %u pixels %u row %H8u slice %H8u %H8u", &vertices, &clipper, &clipped, &pixels, &rowdone, &slicedone2, &slicedone3);

}

/* hidden screens to draw to, with what memory the resources left, without any it draws to the visible one */
static void addbuffers(void)
{

    unsigned int offset = (memory - physical + I915_SECONDALIGN - 1) & ~(I915_SECONDALIGN - 1);

    while (nbuffers < RENDER_BUFFERS && physical + offset + screensize <= memoryend)
    {

        volatile unsigned int *entries = maptable(surface + offset, screensize);
        unsigned int table = (entries) ? writepages(physical + offset, screensize) : 0;

        if (!table)
            break;

        mapsurface(entries, physical + offset, screensize);

        buffers[nbuffers].surface = surface + offset;
        buffers[nbuffers].table = table;
        offset += screensize;
        memory = physical + offset;
        nbuffers++;

    }

}

/* one that is neither shown nor about to be, or if there is none the number of buffers */
static unsigned int findbuffer(void)
{

    unsigned int live = readreg(I915_PLANE_SURFLIVE_1_A) & ~(I915_PAGESIZE - 1);
    unsigned int i;

    for (i = 0; i < nbuffers; i++)
    {

        if (nbuffers == 1 || (i != front && buffers[i].surface != live))
            break;

    }

    return i;

}

static void show(unsigned int buffer)
{

    if (front != buffer)
        writereg(I915_PLANE_SURF_1_A, buffers[buffer].surface);

    front = buffer;

}

static void raiseclock(void)
{

    unsigned int max = readreg(RENDER_CLOCKLIMITS) & RENDER_CLOCKLIMITS_MAX;

    clock = readreg(RENDER_CLOCK);
    clockcontrol = readreg(RENDER_CLOCKCONTROL);

    if (max)
    {

        writereg(RENDER_CLOCKCONTROL, RENDER_CLOCKCONTROL_ENABLE);
        writereg(RENDER_CLOCK, (max * RENDER_CLOCKLIMITS_SCALE) << RENDER_CLOCK_SHIFT);

    }

}

static void restoreclock(void)
{

    writereg(RENDER_CLOCK, clock);
    writereg(RENDER_CLOCKCONTROL, clockcontrol);

}

static unsigned int enable(void)
{

    if (mapmemory())
    {

        writereg(RENDER_WAKE_RENDER, RENDER_MASKED(RENDER_WAKE));
        writereg(RENDER_WAKE_GT, RENDER_MASKED(RENDER_WAKE));

        if (waitreg(RENDER_WAKE_RENDERACK, RENDER_WAKE, RENDER_WAKE) && waitreg(RENDER_WAKE_GTACK, RENDER_WAKE, RENDER_WAKE))
        {

            raiseclock();

            return 1;

        }

        writereg(RENDER_WAKE_RENDER, RENDER_WAKE << 16);
        writereg(RENDER_WAKE_GT, RENDER_WAKE << 16);
        fail("wake");

    }

    else
    {

        fail("graphics memory");

    }

    return 0;

}

unsigned int render_createresource(struct message_videoresource *videoresource)
{

    unsigned int id = videoresource->id;
    unsigned int pitch = (videoresource->width * 4 + RENDER_TILEWIDTH - 1) & ~(RENDER_TILEWIDTH - 1);
    unsigned int height = (videoresource->height + RENDER_TILEHEIGHT - 1) & ~(RENDER_TILEHEIGHT - 1);
    unsigned int size = pitch * height;

    if (!enabled)
        enabled = enable();

    if (enabled && id > VIDEO_SCREEN && id < VIDEO_RESOURCES && !resources[id] && size && size <= memoryend - memory && mapresource(id, memory, size))
    {

        memory += size;
        resources[id] = 1;

        return 1;

    }

    if (enabled)
        fail("resource memory");

    return 0;

}

/* interrupts are off in here, so this starts a frame but never waits for it to finish */
unsigned int render_submit(unsigned int count, void *data)
{

    if (enabled && count && count <= RENDER_HEAPSIZE)
    {

        if (running && waitmem(RENDER_RESULT, sequence))
        {

            running = 0;

            show(target);

        }

        if (!running)
        {

            unsigned int *words = data;
            unsigned int draws = 0;
            unsigned int i;

            for (i = 0; i < count / 4; i++)
            {

                writemem(RENDER_HEAP + i * 4, words[i]);

                if (words[i] == RENDER_CMD_DRAW)
                    draws++;

            }

            if (draws)
            {

                unsigned int buffer;

                addbuffers();

                buffer = findbuffer();

                if (buffer == nbuffers)
                    return 0;

                target = buffer;

                settables(VIDEO_SCREEN, buffers[target].table, screensize);

            }

            sequence++;

            if (reset())
            {

                writecontext(writering(sequence));
                readmem(RENDER_RING);
                start();

                running = 1;
                busy = 0;

                return 1;

            }

            fail("reset");
            render_disable();

        }

        else if (++busy == RENDER_BUSYFRAMES)
        {

            /* stays off until the next mode change, so a broken frame is logged once */
            dump();
            dumpcounts();
            render_disable();

        }

    }

    return 0;

}

void render_disable(void)
{

    unsigned int i;

    if (enabled)
    {

        if (running)
            reset();

        show(0);
        restoreclock();
        writereg(RENDER_WAKE_RENDER, RENDER_WAKE << 16);
        writereg(RENDER_WAKE_GT, RENDER_WAKE << 16);

    }

    for (i = 0; i < VIDEO_RESOURCES; i++)
        resources[i] = 0;

    enabled = 0;
    running = 0;
    busy = 0;

}

void render_init(unsigned int id, unsigned long address, unsigned int skip)
{

    device = id;
    mmio = address;
    skipped = skip;

}

