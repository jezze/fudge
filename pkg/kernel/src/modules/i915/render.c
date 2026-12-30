#include <fudge.h>
#include <kernel.h>
#include <cpu.h>
#include <arch.h>
#include <modules/pci/pci.h>
#include "i915.h"
#include "render.h"

#define SHADER8WORDS                    28
#define SHADER16WORDS                   44
#define BATCHWORDS                      301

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

struct area
{

    unsigned int x;
    unsigned int y;
    unsigned int width;
    unsigned int height;
    unsigned int pitch;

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
/* from mesa: blends the colors of the three corners and writes the result, for 8 and 16 pixels at a time */
static unsigned int shader8[SHADER8WORDS] = {
    0x0003005B, 0x000402A0, 0x02020464, 0x03050424,
    0x0003005B, 0x010402A0, 0x020204E4, 0x030504A4,
    0x0003005B, 0x060402A0, 0x02020564, 0x03050524,
    0x0003005B, 0x070402A0, 0x020205E4, 0x030505A4,
    0x217F045B, 0x04020001,
    0x217C045B, 0x04020171,
    0x217D045B, 0x05020601,
    0x217E045B, 0x05020771,
    0x00030132, 0x00000004, 0x58007F0C, 0x00C47C1C
};
static unsigned int shader16[SHADER16WORDS] = {
    0x640C0061, 0x00100200,
    0x640D0061, 0x00100400,
    0x64000061, 0x00100300,
    0x64010061, 0x00100500,
    0x80000101, 0x00000000, 0x00000000, 0x00000000,
    0x0004005B, 0x020402A0, 0x02020664, 0x00050624,
    0x0004005B, 0x040402A0, 0x020206E4, 0x000506A4,
    0x0004005B, 0x080402A0, 0x02020764, 0x00050724,
    0x0004005B, 0x0A0402A0, 0x020207E4, 0x000507A4,
    0x80000401, 0x00000000, 0x00000000, 0x00000000,
    0x207E005B, 0x060C0201,
    0x2078045B, 0x060C0471,
    0x207A045B, 0x070C0801,
    0x207C045B, 0x070C0A71,
    0x00040132, 0x00000004, 0x50007E14, 0x00C47834
};
static unsigned int batch[BATCHWORDS] = {
    RENDER_CMD_SELECT3D,
    RENDER_CMD_BASEADDRESS, RENDER_3D_BASEZERO, 0, RENDER_MOCS_FIELD << 16, RENDER_3D_BASE, 0, RENDER_3D_BASE, 0, RENDER_3D_BASEZERO, 0, RENDER_3D_BASE, 0,
    RENDER_3D_SIZEALL, RENDER_3D_SIZEALL, RENDER_3D_SIZEALL, RENDER_3D_SIZEALL, RENDER_MOCS_FIELD << 4, 0, 0, RENDER_MOCS_FIELD << 4, 0, 0,
    RENDER_CMD_PIPE, 0x00100404, 0, 0, 0, 0,
    RENDER_3D_SLICEHASH, 0x00000002, 0, 0, 0, 0, 0x24491244, 0x49124491, 0x12449124, 0x44912449, 0x91244912, 0x24491244, 0x49124491, 0x12449124,
    RENDER_3D_MODE, 0x00200020,
    RENDER_3D_RECTANGLE, 0, 0xFFFFFFFF, 0,
    RENDER_3D_SAMPLEPATTERN, 0xC75A7599, 0xB3DBAD36, 0x2C42816E, 0x10EFF408, 0xF1BF173D, 0x53D97B95, 0xAE2AE662, 0x008844CC,
    RENDER_3D_LINES, 0, 0,
    RENDER_3D_CHROMAKEY, 0,
    RENDER_3D_DEPTHOPERATION, 0, 0, 0, 0,
    RENDER_3D_PUSHVERTEX, 0x00000006,
    RENDER_3D_PUSHHULL, 0x00060006,
    RENDER_3D_PUSHDOMAIN, 0x000C0006,
    RENDER_3D_PUSHGEOMETRY, 0x00120006,
    RENDER_3D_PUSHPIXEL, 0x00180008,
    RENDER_3D_VERTEXBUFFERS, 0x02004000 | (RENDER_MOCS_FIELD << 16) | (RENDER_VERTEXWORDS * 4), RENDER_HEAPADDRESS + RENDER_HEAP_VERTICES, 0, RENDER_VERTICES * RENDER_VERTEXWORDS * 4,
    RENDER_3D_VERTEXELEMENTS, 0x02000000, 0x22220000, 0x02000000, 0x11110000, 0x02000010, 0x11110000,
    RENDER_3D_VERTEXSTATISTICS | 1,
    RENDER_3D_SYSTEMVALUES, 0,
    RENDER_3D_SYSTEMVALUES2, 0, 0,
    RENDER_3D_INSTANCING, 0, 0,
    RENDER_3D_INSTANCING, 1, 0,
    RENDER_3D_INSTANCING, 2, 0,
    RENDER_3D_TOPOLOGY, RENDER_3D_TRIANGLES,
    RENDER_3D_URBVERTEX, 0x00801000, 0x0DF80DF8,
    RENDER_3D_URBHULL, 0x00801000, 0,
    RENDER_3D_URBDOMAIN, 0x00801000, 0,
    RENDER_3D_URBGEOMETRY, 0x00801000, 0,
    RENDER_3D_BLEND, RENDER_HEAP_BLEND | 1,
    RENDER_3D_PIXELBLEND, 0x40000000,
    RENDER_3D_COLORCALC, RENDER_HEAP_COLORCALC | 1,
    RENDER_3D_DEPTHSTENCIL, 0x00000043, 0, 0,
    RENDER_3D_DEPTHBOUNDS, 0, 0, RENDER_FLOAT_ONE,
    RENDER_3D_CONSTANTS, RENDER_MOCS_FIELD,
    RENDER_3D_MULTISAMPLE, 0,
    RENDER_3D_SAMPLEMASK, 1,
    RENDER_3D_VERTEXSHADER, 0, 0, 0, 0, 0, 0, 0, 0,
    RENDER_3D_HULLSHADER, 0, 0, 0, 0, 0, 0, 0, 0,
    RENDER_3D_TESSELLATE, 0, 0, 0, 0,
    RENDER_3D_DOMAINSHADER, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    RENDER_3D_STREAMOUT, 0, 0, 0, 0,
    RENDER_3D_GEOMETRYSHADER, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    RENDER_3D_CLIP, 0x00000400, 0x00000200, 0,
    RENDER_3D_SETUP, 0, 0, 0,
    RENDER_3D_RASTER, 0x00010000, 0, 0, 0,
    RENDER_3D_SETUPOUTPUT, 0x30400820, 0, 0, 0xFFFFFFFF, 0xFFFFFFFF,
    RENDER_3D_WINDOW, 0x80000800,
    RENDER_3D_PIXELSHADER, RENDER_HEAP_SHADER8, 0, 0x40040000, 0, 0, 0x1F800003, 0x00040006, RENDER_HEAP_SHADER8, 0, RENDER_HEAP_SHADER16, 0,
    RENDER_3D_PIXELEXTRA, 0x80000100,
    RENDER_3D_VIEWPORT, RENDER_HEAP_VIEWPORT,
    RENDER_3D_REPLICATION, 0, 0, 0, 0, 0,
    RENDER_CMD_PIPE, 0x00100000, 0, 0, 0, 0,
    RENDER_3D_BINDINGPOOL, RENDER_HEAPADDRESS | 0x800 | RENDER_MOCS_FIELD, 0, 0x00080000,
    RENDER_CMD_PIPE, 0x00100404, 0, 0, 0, 0,
    RENDER_3D_BINDINGSVERTEX, 0,
    RENDER_3D_BINDINGSHULL, 0,
    RENDER_3D_BINDINGSDOMAIN, 0,
    RENDER_3D_BINDINGSGEOMETRY, 0,
    RENDER_3D_BINDINGSPIXEL, RENDER_HEAP_BINDINGSFIELD,
    RENDER_3D_DEPTHBUFFER, 0x31000000 | (RENDER_AREASIZE * 4 - 1), RENDER_DEPTHADDRESS, 0, RENDER_AREAFIELD, RENDER_MOCS_FIELD, 0x04000000, RENDER_AREASIZE / 4,
    RENDER_3D_STENCILBUFFER, 0xE0000000, 0, 0, 0, RENDER_MOCS_FIELD, 0, 0,
    RENDER_3D_DEPTHHIERARCHY, RENDER_MOCS_FIELD << 25, 0, 0, 0,
    RENDER_3D_CLEARPARAMS, 0, 0,
    RENDER_CMD_PIPEPLAIN, RENDER_CMD_PIPEWRITE, RENDER_HEAPADDRESS + RENDER_HEAP_SCRATCH, 0, 0, 0,
    RENDER_3D_DRAW, RENDER_3D_TRIANGLES, RENDER_VERTICES, 0, 1, 0, 0,
    RENDER_CMD_PIPE, RENDER_CMD_PIPEWAIT, 0, 0, 0, 0,
    RENDER_CMD_BATCHEND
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
/* a cube seen in perspective, x and y in pixels and z in 1024ths from near to far */
static unsigned int corners[RENDER_CORNERS][3] = {
    {65, 284, 768},
    {221, 366, 530},
    {230, 161, 163},
    {37, 108, 539},
    {173, 207, 990},
    {309, 255, 850},
    {332, 91, 660},
    {170, 63, 855}
};
/* the hidden faces come last, so without a working depth buffer they cover the visible ones */
static unsigned int faces[RENDER_FACES][RENDER_FACECORNERS] = {
    {0, 1, 2, 3},
    {1, 5, 6, 2},
    {3, 2, 6, 7},
    {5, 4, 7, 6},
    {4, 0, 3, 7},
    {4, 5, 1, 0}
};
static unsigned int colors[RENDER_FACES] = {
    0x00E63333,
    0x003366E6,
    0x00F2F2F2,
    0x00E6991A,
    0x0033B34D,
    0x00E6E633
};
static unsigned int facevertices[RENDER_FACEVERTICES] = {0, 1, 2, 0, 2, 3};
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
static unsigned int surface;
static unsigned int physical;
static unsigned int screen;
static unsigned int screenphysical;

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

        screen = first;
        screenphysical = low;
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

    case RENDER_ENGINE_POWER:
        return RENDER_ENGINE_POWERONESLICE;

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

static unsigned int writering(unsigned int block, unsigned int count, unsigned int *commands)
{

    unsigned int i;

    for (i = 0; i < count; i++)
        writemem(block + RENDER_RING + i * 4, commands[i]);

    return count * 4;

}

static unsigned int writenumber(struct engine *engine, unsigned int block, unsigned int value)
{

    unsigned int commands[RENDER_NUMBERCOMMANDS];

    commands[0] = RENDER_CMD_LOADREGISTERS | 1;
    commands[1] = engine->registers + RENDER_ENGINE_GENERAL0;
    commands[2] = value;
    commands[3] = RENDER_CMD_STORE;
    commands[4] = surface + block + RENDER_RESULT;
    commands[5] = 0;
    commands[6] = value;
    commands[7] = 0;

    return writering(block, RENDER_NUMBERCOMMANDS, commands);

}

static unsigned int writefill(struct engine *engine, unsigned int block, struct area *area, unsigned int value)
{

    unsigned int commands[RENDER_FILLCOMMANDS];

    commands[0] = RENDER_CMD_FLUSH | RENDER_CMD_FLUSHTABLES;
    commands[1] = (surface + block + RENDER_SCRATCH) | RENDER_CMD_FLUSHGLOBAL;
    commands[2] = 0;
    commands[3] = 0;
    commands[4] = RENDER_CMD_LOADREGISTERS | 1;
    commands[5] = engine->registers + RENDER_ENGINE_BLITCACHE;
    commands[6] = (RENDER_MOCS_UNCACHED << 9) | (RENDER_MOCS_UNCACHED << 1);
    commands[7] = RENDER_CMD_FILL;
    commands[8] = RENDER_CMD_FILL32BIT | RENDER_CMD_FILLCOPY | area->pitch;
    commands[9] = (area->y << 16) | area->x;
    commands[10] = ((area->y + area->height) << 16) | (area->x + area->width);
    commands[11] = RENDER_SCREEN;
    commands[12] = 0;
    commands[13] = RENDER_COLOR;
    commands[14] = RENDER_CMD_FLUSH;
    commands[15] = (surface + block + RENDER_RESULT) | RENDER_CMD_FLUSHGLOBAL;
    commands[16] = 0;
    commands[17] = value;

    return writering(block, RENDER_FILLCOMMANDS, commands);

}

static void writetable(unsigned int table, unsigned int index, unsigned int address, unsigned int flags)
{

    writemem(table + index * 8, address | flags);
    writemem(table + index * 8 + 4, 0);

}

static void mapheap(unsigned int block)
{

    unsigned int i;

    writetable(block + RENDER_DIRECTORY, 0, physical + RENDER_TABLES, RENDER_TABLE_FLAGS);
    writetable(RENDER_TABLES_MIDDLE, RENDER_HEAPENTRY, physical + RENDER_TABLES_HEAP, RENDER_TABLE_FLAGS);

    for (i = 0; i < RENDER_HEAPPAGES; i++)
        writetable(RENDER_TABLES_HEAP, i, physical + RENDER_HEAP + i * I915_PAGESIZE, RENDER_PAGE_FLAGS);

    for (i = 0; i < RENDER_DEPTHPAGES; i++)
        writetable(RENDER_TABLES_HEAP, RENDER_DEPTHENTRY + i, physical + RENDER_DEPTH + i * I915_PAGESIZE, RENDER_PAGE_FLAGS);

}

static void writeheap(unsigned int offset, unsigned int count, unsigned int *words)
{

    unsigned int i;

    for (i = 0; i < count; i++)
        writemem(RENDER_HEAP + offset + i * 4, words[i]);

}

static unsigned int tofloat(unsigned int value)
{

    unsigned int exponent = 127 + 23;

    if (value)
    {

        while (!(value & 0x00800000))
        {

            value <<= 1;
            exponent--;

        }

        return (exponent << 23) | (value & 0x007FFFFF);

    }

    return 0;

}

static unsigned int tofraction(unsigned int value)
{

    return (value) ? tofloat(value) - RENDER_FLOAT_FRACTION : 0;

}

static void writevertex(unsigned int index, unsigned int corner, unsigned int color)
{

    unsigned int words[RENDER_VERTEXWORDS];

    words[0] = tofloat(corners[corner][0]);
    words[1] = tofloat(corners[corner][1]);
    words[2] = tofraction(corners[corner][2]);
    words[3] = RENDER_FLOAT_ONE;
    words[4] = tofraction(((color >> 16) & 0xFF) * 1024 / 255);
    words[5] = tofraction(((color >> 8) & 0xFF) * 1024 / 255);
    words[6] = tofraction((color & 0xFF) * 1024 / 255);
    words[7] = RENDER_FLOAT_ONE;

    writeheap(RENDER_HEAP_VERTICES + index * RENDER_VERTEXWORDS * 4, RENDER_VERTEXWORDS, words);

}

static void writevertices(void)
{

    unsigned int i;
    unsigned int j;

    for (i = 0; i < RENDER_FACES; i++)
    {

        for (j = 0; j < RENDER_FACEVERTICES; j++)
            writevertex(i * RENDER_FACEVERTICES + j, faces[i][facevertices[j]], colors[i]);

    }

}

static void writedepth(void)
{

    unsigned int i;

    for (i = 0; i < RENDER_DEPTHSIZE; i += 4)
        writemem(RENDER_DEPTH + i, RENDER_FLOAT_ONE);

}

static void writesurface(struct area *area)
{

    unsigned int words[16];

    buffer_clear(words, sizeof (words));

    words[0] = 0x23014000;
    words[1] = RENDER_MOCS_FIELD << 24;
    words[2] = ((area->height - 1) << 16) | (area->width - 1);
    words[3] = area->pitch - 1;
    words[5] = 0x00000100;
    words[7] = 0x09770000;
    words[8] = RENDER_SCREEN + area->y * area->pitch + area->x * 4;

    writeheap(RENDER_HEAP_SURFACE, 16, words);
    writemem(RENDER_HEAP + RENDER_HEAP_BINDINGS, RENDER_HEAP_SURFACE);

}

static void writestate(void)
{

    unsigned int i;

    for (i = 0; i < RENDER_BLENDTARGETS; i++)
        writemem(RENDER_HEAP + RENDER_HEAP_BLEND + 8 + i * 8, 0x0000000B);

    for (i = 0; i < RENDER_VIEWPORTS; i++)
        writemem(RENDER_HEAP + RENDER_HEAP_VIEWPORT + 4 + i * 8, RENDER_FLOAT_ONE);

    writeheap(RENDER_HEAP_SHADER8, SHADER8WORDS, shader8);
    writeheap(RENDER_HEAP_SHADER16, SHADER16WORDS, shader16);
    writeheap(RENDER_HEAP_BATCH, BATCHWORDS, batch);

}

static unsigned int writecube(unsigned int block, unsigned int value)
{

    unsigned int commands[RENDER_CUBECOMMANDS];
    unsigned int i;

    commands[0] = RENDER_CMD_PIPE;
    commands[1] = RENDER_CMD_PIPEINVALIDATE | RENDER_CMD_PIPEGLOBAL;
    commands[2] = surface + block + RENDER_SCRATCH;
    commands[3] = 0;
    commands[4] = 0;
    commands[5] = 0;
    commands[6] = RENDER_CMD_LOADREGISTERS | (RENDER_SETTINGS * 2 - 1);

    for (i = 0; i < RENDER_SETTINGS * 2; i++)
        commands[7 + i] = settings[i];

    commands[7 + i] = 0;
    commands[8 + i] = RENDER_CMD_BATCH;
    commands[9 + i] = RENDER_HEAPADDRESS + RENDER_HEAP_BATCH;
    commands[10 + i] = 0;
    commands[11 + i] = 0;
    commands[12 + i] = RENDER_CMD_PIPE;
    commands[13 + i] = RENDER_CMD_PIPEFLUSH;
    commands[14 + i] = surface + block + RENDER_RESULT;
    commands[15 + i] = 0;
    commands[16 + i] = value;
    commands[17 + i] = 0;

    return writering(block, RENDER_CUBECOMMANDS, commands);

}

static unsigned int mapscreen(unsigned int block, unsigned int size)
{

    unsigned int pages = (size + I915_PAGESIZE - 1) / I915_PAGESIZE;
    unsigned int i;

    if (pages <= RENDER_TABLES_LOWCOUNT * RENDER_TABLES_ENTRIES)
    {

        writetable(block + RENDER_DIRECTORY, 0, physical + RENDER_TABLES, RENDER_TABLE_FLAGS);
        writetable(RENDER_TABLES, RENDER_SCREEN_ENTRY, physical + RENDER_TABLES_MIDDLE, RENDER_TABLE_FLAGS);

        for (i = 0; i < RENDER_TABLES_LOWCOUNT; i++)
            writetable(RENDER_TABLES_MIDDLE, i, physical + RENDER_TABLES_LOW + i * I915_PAGESIZE, RENDER_TABLE_FLAGS);

        for (i = 0; i < pages; i++)
            writetable(RENDER_TABLES_LOW, i, screenphysical + i * I915_PAGESIZE, RENDER_PAGE_FLAGS);

        return 1;

    }

    return 0;

}

static void start(struct engine *engine, unsigned int block)
{

    unsigned int registers = engine->registers;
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
    unsigned int done = readreg(registers + RENDER_ENGINE_DONE);
    unsigned int slicedone = readreg(RENDER_SLICEDONE);
    unsigned int faultlow = readreg(RENDER_FAULTLOW);
    unsigned int faulthigh = readreg(RENDER_FAULTHIGH);
    unsigned int low = readreg(registers + RENDER_ENGINE_EXECSTATUS);
    unsigned int high = readreg(registers + RENDER_ENGINE_EXECSTATUS + 4);

    debug_fmt(DEBUG_WARNING, __FILE__, __LINE__, "%s: head %H8u tail %H8u ring %H8u control %H8u mode %H8u active %H8u header %H8u error %H8u fault %H8u at %H8u:%H8u exec %H8u:%H8u done %H8u %H8u", engine->name, &head, &tail, &ring, &control, &mode, &active, &header, &error, &fault, &faulthigh, &faultlow, &high, &low, &done, &slicedone);

}

static void dumpcounts(struct engine *engine)
{

    unsigned int vertices = readreg(RENDER_COUNT_VERTICES);
    unsigned int clipper = readreg(RENDER_COUNT_CLIPPER);
    unsigned int clipped = readreg(RENDER_COUNT_CLIPPED);
    unsigned int pixels = readreg(RENDER_COUNT_PIXELS);
    unsigned int rowdone = readreg(RENDER_ROWDONE);
    unsigned int slicedone2 = readreg(RENDER_SLICEDONE2);
    unsigned int slicedone3 = readreg(RENDER_SLICEDONE3);

    debug_fmt(DEBUG_WARNING, __FILE__, __LINE__, "%s: vertices %u triangles in %u out %u pixels %u row %H8u slice %H8u %H8u", engine->name, &vertices, &clipper, &clipped, &pixels, &rowdone, &slicedone2, &slicedone3);

}

static unsigned int check(struct engine *engine, unsigned int block, unsigned int value)
{

    unsigned int general;
    unsigned int memory;

    waitreg(engine->registers + RENDER_ENGINE_GENERAL0, 0xFFFFFFFF, value);
    waitmem(block + RENDER_RESULT, value);

    general = readreg(engine->registers + RENDER_ENGINE_GENERAL0);
    memory = readmem(block + RENDER_RESULT);

    if (general == value && memory == value)
        return 1;

    debug_fmt(DEBUG_WARNING, __FILE__, __LINE__, "%s: FAILED, wanted %H8u register %H8u memory %H8u", engine->name, &value, &general, &memory);

    return 0;

}

static unsigned int submit(struct engine *engine, unsigned int block, unsigned int tail)
{

    if (reset(engine))
    {

        writecontext(engine, block, tail);
        readmem(block + RENDER_RING);
        start(engine, block);

        return 1;

    }

    fail(engine, "reset");

    return 0;

}

static unsigned int test(struct engine *engine, unsigned int block)
{

    unsigned int value = RENDER_VALUE + engine->class;

    if (submit(engine, block, writenumber(engine, block, value)) && check(engine, block, value))
        return 1;

    dump(engine);

    return 0;

}

static unsigned int readpixel(unsigned int id, unsigned int pitch, unsigned int x, unsigned int y)
{

    unsigned int offset = screen + y * pitch + x * 4;
    unsigned int inpage = offset & (I915_PAGESIZE - 1);
    unsigned long address = arch_mapdevice(pci_getbar(id, 2) + offset - inpage, I915_PAGESIZE, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);

    return (address) ? *(volatile unsigned int *)(address + inpage) & RENDER_COLORMASK : 0;

}

static unsigned int fill(unsigned int id, struct engine *engine, unsigned int block, struct area *area)
{

    if (submit(engine, block, writefill(engine, block, area, RENDER_VALUE_FILL)))
    {

        unsigned int done = waitmem(block + RENDER_RESULT, RENDER_VALUE_FILL);
        unsigned int pixel = readpixel(id, area->pitch, area->x + area->width / 2, area->y + area->height / 2);
        unsigned int status = done && pixel == RENDER_COLOR;

        debug_fmt(DEBUG_WARNING, __FILE__, __LINE__, "%s: fill %s, %ux%u at %u,%u pitch %u, pixel %H8u, %s", engine->name, (status) ? "OK" : "FAILED", &area->width, &area->height, &area->x, &area->y, &area->pitch, &pixel, (done) ? "finished" : "never finished");

        if (status)
            return 1;

    }

    dump(engine);

    return 0;

}

static unsigned int isclose(unsigned int pixel, unsigned int color)
{

    unsigned int i;

    for (i = 0; i < 24; i += 8)
    {

        unsigned int difference = ((pixel >> i) & 0xFF) - ((color >> i) & 0xFF) + RENDER_COLORMARGIN;

        if (difference > RENDER_COLORMARGIN * 2)
            return 0;

    }

    return 1;

}

static unsigned int readface(unsigned int id, struct area *area, unsigned int face)
{

    unsigned int x = 0;
    unsigned int y = 0;
    unsigned int i;

    for (i = 0; i < RENDER_FACECORNERS; i++)
    {

        x += corners[faces[face][i]][0];
        y += corners[faces[face][i]][1];

    }

    return readpixel(id, area->pitch, area->x + x / RENDER_FACECORNERS, area->y + y / RENDER_FACECORNERS);

}

static void cube(unsigned int id, struct engine *engine, unsigned int block, struct area *area)
{

    writestate();
    writesurface(area);
    writevertices();
    writedepth();

    if (submit(engine, block, writecube(block, RENDER_VALUE_CUBE)))
    {

        unsigned int done = waitmem(block + RENDER_RESULT, RENDER_VALUE_CUBE);
        unsigned int pixels[RENDER_FACESVISIBLE];
        unsigned int status = done;
        unsigned int i;

        for (i = 0; i < RENDER_FACESVISIBLE; i++)
        {

            pixels[i] = readface(id, area, i);

            if (!isclose(pixels[i], colors[i]))
                status = 0;

        }

        debug_fmt(DEBUG_WARNING, __FILE__, __LINE__, "%s: cube %s, faces %H8u %H8u %H8u, %s", engine->name, (status) ? "OK" : "FAILED", &pixels[0], &pixels[1], &pixels[2], (done) ? "finished" : "never finished");

        if (!status)
        {

            dump(engine);
            dumpcounts(engine);

        }

    }

    else
    {

        dump(engine);

    }

}

static void draw(unsigned int id)
{

    unsigned int size = readreg(I915_PLANE_SIZE_1_A);
    unsigned int width = (size & 0xFFFF) + 1;
    unsigned int height = (size >> 16) + 1;
    struct area area;

    area.x = (width - RENDER_AREASIZE - RENDER_AREAMARGIN) & ~(RENDER_AREAALIGN - 1);
    area.y = height - RENDER_AREASIZE - RENDER_AREAMARGIN;
    area.width = RENDER_AREASIZE;
    area.height = RENDER_AREASIZE;
    area.pitch = (readreg(I915_PLANE_STRIDE_1_A) & RENDER_STRIDEMASK) * 64;

    if (width >= RENDER_AREASIZE + RENDER_AREAMARGIN && height >= RENDER_AREASIZE + RENDER_AREAMARGIN && mapscreen(0, area.pitch * height) && mapscreen(RENDER_BLOCKSIZE, area.pitch * height))
    {

        mapheap(RENDER_BLOCKSIZE);

        if (fill(id, &engines[0], 0, &area))
            cube(id, &engines[1], RENDER_BLOCKSIZE, &area);

    }

    else
    {

        fail(&engines[0], "screen size");

    }

}

/* log can lock up on a burst of 8 lines, so each step only runs when the ones before it worked */
static void testall(unsigned int id)
{

    unsigned int awake = 0;
    unsigned int i;

    for (i = 0; i < RENDER_ENGINES; i++)
    {

        if (wake(&engines[i]))
            awake++;
        else
            fail(&engines[i], "wake");

    }

    if (awake == RENDER_ENGINES)
    {

        for (i = 0; i < RENDER_SIZE; i += 4)
            writemem(i, 0);

        if (test(&engines[0], 0) && test(&engines[1], RENDER_BLOCKSIZE))
            draw(id);

    }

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

            pci_setmaster(RENDER_PCIID);
            testall(RENDER_PCIID);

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

