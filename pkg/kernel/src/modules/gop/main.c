#include <fudge.h>
#include <kernel.h>
#include <cpu.h>
#include <arch.h>
#include <modules/driver.h>
#include <modules/video.h>
#include <modules/pci/pci.h>

static struct base_driver driver;
static struct video_interface videointerface;
static struct arch_framebuffer *framebuffer = (struct arch_framebuffer *)ARCH_FIRMWARE_FRAMEBUFFER;

static unsigned int ownsframebuffer(unsigned int id)
{

    unsigned int i;

    for (i = 0; i < 6; i++)
    {

        if (pci_getbar(id, i) == framebuffer->address)
            return 1;

    }

    return 0;

}

static void driver_init(unsigned int id)
{

    video_initinterface(&videointerface, arch_mapdevice(framebuffer->address, framebuffer->pitch * framebuffer->height, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE | MMAP_FLAG_USERMODE | MMAP_FLAG_WRITETHROUGH), 0, 0);

    videointerface.state->width = framebuffer->width;
    videointerface.state->height = framebuffer->height;
    videointerface.state->bpp = framebuffer->bpp / 8;

}

static unsigned int driver_match(unsigned int type, unsigned int id)
{

    if (type != PCI_BUS || !framebuffer->address || (framebuffer->bpp != 24 && framebuffer->bpp != 32) || framebuffer->pitch != framebuffer->width * (framebuffer->bpp / 8))
        return 0;

    return pci_inb(id, PCI_CONFIG_CLASS) == PCI_CLASS_DISPLAY && ownsframebuffer(id);

}

static void driver_reset(unsigned int id)
{

}

static void driver_attach(unsigned int id)
{

    video_registerinterface(&videointerface);

}

static void driver_detach(unsigned int id)
{

    video_unregisterinterface(&videointerface);

}

void module_init(void)
{

    base_initdriver(&driver, "gop", driver_init, driver_match, driver_reset, driver_attach, driver_detach);

}

void module_register(void)
{

    base_registerdriver(&driver);

}

void module_unregister(void)
{

    base_unregisterdriver(&driver);

}

