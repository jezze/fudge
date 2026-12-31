#include <fudge.h>
#include <kernel.h>
#include <cpu.h>
#include <arch.h>
#include <modules/driver.h>
#include <modules/video.h>
#include <modules/platform/platform.h>
#include <modules/platform/icp/icp.h>

#define MAXWIDTH                        1024
#define MAXHEIGHT                       1024
#define BPP                             4
#define REG_TIMING0                     0x00
#define REG_TIMING1                     0x04
#define REG_TIMING2                     0x08
#define REG_UPBASE                      0x10
#define REG_CONTROL                     0x1C
#define REG_CONTROL_ENABLE              (1 << 0)
#define REG_CONTROL_BPP24               (5 << 1)
#define REG_CONTROL_TFT                 (1 << 5)
#define REG_CONTROL_BGR                 (1 << 8)
#define REG_CONTROL_POWER               (1 << 11)

static struct driver driver;
static struct video_interface videointerface;
static volatile unsigned int *regs;

static unsigned int videointerface_checkmode(unsigned int width, unsigned int height, unsigned int bpp)
{

    return bpp == BPP && width <= MAXWIDTH && height <= MAXHEIGHT && !(width % 16) && width * height * BPP <= ARCH_FRAMEBUFFER_SIZE;

}

static void videointerface_setmode(unsigned int width, unsigned int height, unsigned int bpp)
{

    if (width > MAXWIDTH)
    {

        height = height * MAXWIDTH / width;
        width = MAXWIDTH;

    }

    if (height > MAXHEIGHT)
    {

        width = width * MAXHEIGHT / height;
        height = MAXHEIGHT;

    }

    width &= ~15;

    if (width * height * BPP > ARCH_FRAMEBUFFER_SIZE)
        height = ARCH_FRAMEBUFFER_SIZE / (width * BPP);

    videointerface.state->width = width;
    videointerface.state->height = height;
    videointerface.state->bpp = BPP;

    regs[REG_CONTROL / 4] = 0;
    regs[REG_TIMING0 / 4] = ((width / 16) - 1) << 2;
    regs[REG_TIMING1 / 4] = height - 1;
    regs[REG_TIMING2 / 4] = (width - 1) << 16;
    regs[REG_UPBASE / 4] = ARCH_FRAMEBUFFER_BASE;
    regs[REG_CONTROL / 4] = REG_CONTROL_ENABLE | REG_CONTROL_BPP24 | REG_CONTROL_TFT | REG_CONTROL_BGR | REG_CONTROL_POWER;

}

static void videointerface_disable(void)
{

    regs[REG_CONTROL / 4] = REG_CONTROL_ENABLE | REG_CONTROL_BPP24 | REG_CONTROL_TFT | REG_CONTROL_BGR;
    regs[REG_CONTROL / 4] = 0;

}

static void init(unsigned int id)
{

    video_initinterface(&videointerface, arch_mapdevice(ARCH_FRAMEBUFFER_BASE, MAXWIDTH * MAXHEIGHT * BPP, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE | MMAP_FLAG_USERMODE | MMAP_FLAG_WRITETHROUGH), 0, videointerface_setmode);

    videointerface.checkmode = videointerface_checkmode;
    videointerface.disable = videointerface_disable;

}

static unsigned int match(unsigned int type, unsigned int id)
{

    return type == PLATFORM_BUS && id == ICP_LCD;

}

static void reset(unsigned int id)
{

    regs = (volatile unsigned int *)arch_mapdevice(platform_getbase(id), 0x1000, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);

}

static void attach(unsigned int id)
{

    video_registerinterface(&videointerface);

}

static void detach(unsigned int id)
{

    video_unregisterinterface(&videointerface);

}

void module_init(void)
{

    driver_init(&driver, "pl110", init, match, reset, attach, detach);

}

void module_register(void)
{

    driver_register(&driver);

}

void module_unregister(void)
{

    driver_unregister(&driver);

}

