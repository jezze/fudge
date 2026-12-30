#include <fudge.h>
#include <kernel.h>
#include <cpu.h>
#include <arch.h>
#include <modules/pci/pci.h>
#include "i915.h"
#include "render.h"

struct engine
{

    char *name;
    unsigned int registers;
    unsigned int class;
    unsigned int reset;
    unsigned int wake;
    unsigned int wakeack;
    unsigned int layoutcount;

};

static struct engine engines[RENDER_ENGINES] = {
    {"blitter", 0x22000, 3, RENDER_GDRST_BLITTER, RENDER_WAKE_BLITTER, RENDER_WAKE_BLITTERACK, RENDER_LAYOUT_BLITTER},
    {"render", 0x02000, 0, RENDER_GDRST_RENDER, RENDER_WAKE_RENDER, RENDER_WAKE_RENDERACK, RENDER_LAYOUT_RENDER}
};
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
static unsigned long mmio;
static unsigned long window;
static unsigned int surface;
static unsigned int physical;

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

    for (i = 0; i < RENDER_TIMEOUT; i++)
    {

        if (readmem(offset) == value)
            return 1;

    }

    return 0;

}

static void fail(struct engine *engine, char *step)
{

    debug_fmt(DEBUG_WARNING, __FILE__, __LINE__, "%s: FAILED at %s", engine->name, step);

}

static volatile unsigned int *maptable(unsigned int id, unsigned int offset)
{

    unsigned long address = pci_getbar(id, 0) + I915_GSM + (offset / I915_PAGESIZE) * 8;
    unsigned long inpage = address & (I915_PAGESIZE - 1);
    unsigned long table = arch_mapdevice(address - inpage, I915_PAGESIZE * 2, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);

    return (table) ? (volatile unsigned int *)(table + inpage) : 0;

}

static unsigned int mapmemory(unsigned int id)
{

    unsigned int first = readreg(I915_PLANE_SURF_1_A) & ~(I915_PAGESIZE - 1);
    struct arch_framebuffer *framebuffer = (struct arch_framebuffer *)ARCH_FIRMWARE_FRAMEBUFFER;
    unsigned int fbsize = (framebuffer->pitch * framebuffer->height + I915_SECONDALIGN - 1) & ~(I915_SECONDALIGN - 1);
    unsigned int base = pci_ind(id, I915_BDSM) & I915_BDSM_MASK;
    unsigned int gms = (pci_inw(id, I915_GMCH_CTRL) >> 8) & 0xFF;
    unsigned int end = base + ((gms < 0xF0) ? gms * 0x2000000 : (gms - 0xF0 + 1) * 0x400000) - I915_STOLENRESERVE;
    volatile unsigned int *entries = maptable(id, first);
    unsigned int start = 0;
    unsigned int low = 0;
    unsigned int high = 0;

    if (entries)
    {

        low = entries[0] & ~(I915_PAGESIZE - 1);
        high = entries[1];
        start = low + fbsize;

        /* same choice as allocatesecond in main.c, to stay clear of the second screen */
        if (start + I915_SECONDLARGE <= end)
            start += I915_SECONDLARGE;
        else if (start + I915_SECONDSMALL <= end)
            start += I915_SECONDSMALL;

    }

    if (fbsize && base && !high && low >= base && start + RENDER_SIZE <= end)
    {

        physical = start;
        surface = first + (start - low);
        window = arch_mapdevice(pci_getbar(id, 2) + surface, RENDER_SIZE, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);
        entries = maptable(id, surface);

        if (window && entries)
        {

            unsigned int i;

            for (i = 0; i < RENDER_SIZE / I915_PAGESIZE; i++)
            {

                entries[i * 2 + 1] = 0;
                entries[i * 2] = (physical + i * I915_PAGESIZE) | I915_PTE_PRESENT;

            }

            low = entries[i * 2 - 2];

            writereg(I915_GFX_FLSH_CNTL, 1);

            return 1;

        }

    }

    debug_fmt(DEBUG_WARNING, __FILE__, __LINE__, "no graphics memory: base %H8u end %H8u screen %H8u:%H8u size %H8u", &base, &end, &high, &low, &fbsize);

    return 0;

}

static unsigned int wake(struct engine *engine)
{

    writereg(engine->wake, RENDER_MASKED(RENDER_WAKE));

    return waitreg(engine->wakeack, RENDER_WAKE, RENDER_WAKE);

}

static void unwake(struct engine *engine)
{

    writereg(engine->wake, RENDER_WAKE << 16);

}

static unsigned int reset(struct engine *engine)
{

    unsigned int registers = engine->registers;
    unsigned int status = 0;
    unsigned int i;

    writereg(registers + RENDER_ENGINE_MIMODE, RENDER_MASKED(RENDER_ENGINE_MIMODESTOP));
    waitreg(registers + RENDER_ENGINE_MIMODE, RENDER_ENGINE_MIMODEIDLE, RENDER_ENGINE_MIMODEIDLE);
    writereg(registers + RENDER_ENGINE_RESET, RENDER_MASKED(RENDER_ENGINE_RESETREQUEST));

    if (waitreg(registers + RENDER_ENGINE_RESET, RENDER_ENGINE_RESETREADY, RENDER_ENGINE_RESETREADY))
    {

        status = 1;

        for (i = 0; i < RENDER_RESETS && status; i++)
        {

            writereg(RENDER_GDRST, engine->reset);

            status = waitreg(RENDER_GDRST, engine->reset, 0);

        }

    }

    writereg(registers + RENDER_ENGINE_RESET, RENDER_ENGINE_RESETREQUEST << 16);

    return status;

}

static unsigned int getstate(unsigned int block, unsigned int offset, unsigned int tail)
{

    switch (offset)
    {

    case RENDER_ENGINE_CONTEXTCONTROL:
        return RENDER_MASKED(RENDER_CONTEXT_NORESTORE | RENDER_CONTEXT_NOSYNCSWITCH);

    case RENDER_ENGINE_TAIL:
        return tail;

    case RENDER_ENGINE_START:
        return surface + block + RENDER_RING;

    case RENDER_ENGINE_CONTROL:
        return RENDER_ENGINE_CONTROLVALID;

    case RENDER_ENGINE_DIRECTORYLOW:
        return physical + block + RENDER_DIRECTORY;

    case RENDER_ENGINE_MIMODE:
        return RENDER_ENGINE_MIMODESTOP << 16;

    }

    return 0;

}

static void writecontext(struct engine *engine, unsigned int block, unsigned int tail)
{

    unsigned int offset = block + RENDER_CONTEXTSTATE;
    unsigned int i;

    for (i = 0; i < engine->layoutcount; i++)
    {

        unsigned int count = layout[i] & RENDER_LAYOUT_COUNT;

        switch (layout[i] & RENDER_LAYOUT_TYPE)
        {

        case RENDER_LAYOUT_SKIP:
            offset += count * 4;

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
            writemem(offset, engine->registers + layout[i]);
            writemem(offset + 4, getstate(block, layout[i], tail));

            offset += 8;

            break;

        }

    }

    if (engine->layoutcount == RENDER_LAYOUT_RENDER)
        offset += 4;

    writemem(offset, RENDER_CMD_END);

}

static unsigned int writering(struct engine *engine, unsigned int block, unsigned int value)
{

    unsigned int offset = block + RENDER_RING;

    writemem(offset + 0, RENDER_CMD_LOADREGISTERS | 1);
    writemem(offset + 4, engine->registers + RENDER_ENGINE_GENERAL0);
    writemem(offset + 8, value);
    writemem(offset + 12, RENDER_CMD_STORE);
    writemem(offset + 16, surface + block + RENDER_RESULT);
    writemem(offset + 20, 0);
    writemem(offset + 24, value);
    writemem(offset + 28, 0);

    return 32;

}

static void start(struct engine *engine, unsigned int block)
{

    unsigned int registers = engine->registers;

    writereg(RENDER_MOCS + RENDER_MOCS_UNCACHED * 4, RENDER_MOCS_UNCACHEDVALUE);
    writereg(registers + RENDER_ENGINE_CACHE, RENDER_ENGINE_CACHEMASK | (RENDER_MOCS_UNCACHED << 8) | (RENDER_MOCS_UNCACHED << 1));
    writereg(registers + RENDER_ENGINE_IRQMASK, 0xFFFFFFFF);
    writereg(registers + RENDER_ENGINE_MODE, RENDER_MASKED(RENDER_ENGINE_MODENOLEGACY));
    writereg(registers + RENDER_ENGINE_MIMODE, RENDER_ENGINE_MIMODESTOP << 16);
    writereg(registers + RENDER_ENGINE_STATUSPAGE, surface + block + RENDER_STATUS);
    readreg(registers + RENDER_ENGINE_STATUSPAGE);
    writereg(registers + RENDER_ENGINE_QUEUE + 8, 0);
    writereg(registers + RENDER_ENGINE_QUEUE + 12, 0);
    writereg(registers + RENDER_ENGINE_QUEUE + 0, (surface + block + RENDER_CONTEXT) | RENDER_DESCRIPTOR_VALID | RENDER_DESCRIPTOR_LEGACY64 | RENDER_DESCRIPTOR_PRIVILEGE);
    writereg(registers + RENDER_ENGINE_QUEUE + 4, (engine->class << RENDER_DESCRIPTOR_CLASS) | RENDER_DESCRIPTOR_ID);
    writereg(registers + RENDER_ENGINE_QUEUECONTROL, RENDER_ENGINE_QUEUELOAD);

}

static void dump(struct engine *engine)
{

    unsigned int registers = engine->registers;
    unsigned int head = readreg(registers + RENDER_ENGINE_HEAD);
    unsigned int tail = readreg(registers + RENDER_ENGINE_TAIL);
    unsigned int ring = readreg(registers + RENDER_ENGINE_START);
    unsigned int control = readreg(registers + RENDER_ENGINE_CONTROL);
    unsigned int mode = readreg(registers + RENDER_ENGINE_MODE);
    unsigned int active = readreg(registers + RENDER_ENGINE_ACTIVE);
    unsigned int header = readreg(registers + RENDER_ENGINE_HEADER);
    unsigned int error = readreg(registers + RENDER_ENGINE_ERROR);
    unsigned int fault = readreg(RENDER_FAULT);
    unsigned int low = readreg(registers + RENDER_ENGINE_EXECSTATUS);
    unsigned int high = readreg(registers + RENDER_ENGINE_EXECSTATUS + 4);

    debug_fmt(DEBUG_WARNING, __FILE__, __LINE__, "%s: head %H8u tail %H8u ring %H8u control %H8u mode %H8u active %H8u header %H8u error %H8u fault %H8u exec %H8u:%H8u", engine->name, &head, &tail, &ring, &control, &mode, &active, &header, &error, &fault, &high, &low);

}

static unsigned int check(struct engine *engine, unsigned int block, unsigned int value, unsigned int before, unsigned int after)
{

    unsigned int general;
    unsigned int memory;

    waitreg(engine->registers + RENDER_ENGINE_GENERAL0, 0xFFFFFFFF, value);
    waitmem(block + RENDER_RESULT, value);

    general = readreg(engine->registers + RENDER_ENGINE_GENERAL0);
    memory = readmem(block + RENDER_RESULT);

    debug_fmt(DEBUG_WARNING, __FILE__, __LINE__, "%s: %s, wanted %H8u register %H8u memory %H8u clock %H8u-%H8u", engine->name, (general == value && memory == value) ? "OK" : "FAILED", &value, &general, &memory, &before, &after);

    return general == value && memory == value;

}

static void test(struct engine *engine, unsigned int block)
{

    unsigned int value = RENDER_VALUE + engine->class;
    unsigned int before = readreg(engine->registers + RENDER_ENGINE_TIMESTAMP);
    unsigned int after = before;
    unsigned int i;

    for (i = 0; i < RENDER_TIMEOUT && after == before; i++)
        after = readreg(engine->registers + RENDER_ENGINE_TIMESTAMP);

    if (reset(engine))
    {

        writecontext(engine, block, writering(engine, block, value));
        readmem(block + RENDER_RING);
        start(engine, block);

        if (!check(engine, block, value, before, after))
            dump(engine);

    }

    else
    {

        fail(engine, "reset");
        dump(engine);

    }

}

static void testall(void)
{

    unsigned int awake = 1;
    unsigned int i;

    for (i = 0; i < RENDER_ENGINES; i++)
    {

        if (!wake(&engines[i]))
        {

            fail(&engines[i], "wake");

            awake = 0;

        }

    }

    for (i = 0; i < RENDER_ENGINES && awake; i++)
        test(&engines[i], i * RENDER_BLOCKSIZE);

    for (i = 0; i < RENDER_ENGINES; i++)
        unwake(&engines[i]);

}

void module_init(void)
{

    unsigned int device = pci_ind(RENDER_PCIID, PCI_CONFIG_VENDOR);

    if ((device & 0xFFFF) == I915_VENDOR && ((device >> 16) & RENDER_DEVICEMASK) == RENDER_DEVICE)
    {

        mmio = arch_mapdevice(pci_getbar(RENDER_PCIID, 0), I915_MMIOSIZE, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);

        if (mmio && mapmemory(RENDER_PCIID))
        {

            unsigned int i;

            pci_setmaster(RENDER_PCIID);

            for (i = 0; i < RENDER_SIZE; i += 4)
                writemem(i, 0);

            testall();

        }

        if (!mmio)
            debug_fmt(DEBUG_WARNING, __FILE__, __LINE__, "graphics registers out of reach");

    }

    else
    {

        debug_fmt(DEBUG_WARNING, __FILE__, __LINE__, "no Tiger Lake graphics, found %H8u", &device);

    }

}

void module_register(void)
{

}

void module_unregister(void)
{

}

