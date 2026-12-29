#include <fudge.h>
#include <kernel.h>
#include <modules/driver.h>
#include <modules/console.h>
#include <modules/video.h>
#include <modules/io/io.h>
#include <modules/pci/pci.h>
#include "registers.h"

#define VGA_COLORMAP_LIMIT              256

static struct base_driver driver;
static struct console_interface consoleinterface;
static struct video_interface videointerface;
static unsigned char *consoledata = (unsigned char *)0x000B8000;

static void print(char c)
{

    consoledata[consoleinterface.cursor * 2] = c;
    consoledata[consoleinterface.cursor * 2 + 1] = consoleinterface.color;

}

static void clearafter(unsigned int offset)
{

    unsigned int current = consoleinterface.cursor;
    unsigned int total = consoleinterface.width * consoleinterface.height;
    unsigned int i;

    console_cursorset(&consoleinterface, offset);

    for (i = offset; i < total; i++)
    {

        print(' ');
        console_cursorright(&consoleinterface, 1);

    }

    console_cursorset(&consoleinterface, current);

}

static void scrollup(unsigned int lines)
{

    buffer_copy(consoledata, consoledata + (consoleinterface.width * lines), consoleinterface.width * (consoleinterface.height - lines) * 2);

}

static void checkscroll(void)
{

    if (consoleinterface.cursor >= consoleinterface.width * consoleinterface.height)
    {

        scrollup(1);
        clearafter(consoleinterface.width * (consoleinterface.height - 1));
        console_cursorup(&consoleinterface, 1);

    }

}

static void handle(char c)
{

    switch (c)
    {

    case '\b':
        console_cursorleft(&consoleinterface, 1);

        break;

    case '\t':
        console_cursorright(&consoleinterface, consoleinterface.cursor + 8 - (consoleinterface.cursor % 8));

        break;

    case '\r':
        console_cursorhome(&consoleinterface);

        break;

    case '\n':
        console_cursordown(&consoleinterface, 1);

        break;

    default:
        print(c);
        console_cursorright(&consoleinterface, 1);

        break;

    }

}

static unsigned int consoleinterface_send(void *buffer, unsigned int count)
{

    unsigned char *b = buffer;
    unsigned int i;

    for (i = 0; i < count; i++)
    {

        handle(b[i]);
        checkscroll();

    }

    outcrt1(VGA_REG_CRTINDEX1_CRT0E, consoleinterface.cursor >> 8);
    outcrt1(VGA_REG_CRTINDEX1_CRT0F, consoleinterface.cursor);

    return count;

}

static unsigned int videointerface_setcmap(unsigned int count, void *buffer)
{

    unsigned char *b = buffer;
    unsigned int i;

    if (count > VGA_COLORMAP_LIMIT)
        count = VGA_COLORMAP_LIMIT;

    for (i = 0; i < count * 3; i += 3)
    {

        io_outb(VGA_REG_DACWINDEX, i / 3);
        io_outb(VGA_REG_DACDATA, b[i + 0]);
        io_outb(VGA_REG_DACDATA, b[i + 1]);
        io_outb(VGA_REG_DACDATA, b[i + 2]);

    }

    return count;

}

static void videointerface_setmode(unsigned int width, unsigned int height, unsigned int bpp)
{

    if (width == 80)
    {

        if (videointerface.state->width == 320)
            vga_restore();

        videointerface.state->width = 80;
        videointerface.state->height = 25;
        videointerface.state->bpp = 2;

        vga_settext();

    }

    else
    {

        if (videointerface.state->width == 80)
            vga_save();

        videointerface.state->width = 320;
        videointerface.state->height = 200;
        videointerface.state->bpp = 1;

        vga_setgraphic();

    }

}

static void videointerface_disable(void)
{

    io_inb(VGA_REG_FCCCTRL);
    io_outb(VGA_REG_ARINDEX, 0);

}

static void driver_init(unsigned int id)
{

    console_initinterface(&consoleinterface, consoleinterface_send);
    video_initinterface(&videointerface, 0x000B8000, videointerface_setcmap, videointerface_setmode);

    consoleinterface.width = 80;
    consoleinterface.height = 25;
    consoleinterface.color = 0x0F;
    videointerface.state->width = 80;
    videointerface.state->height = 25;
    videointerface.state->bpp = 2;
    videointerface.disable = videointerface_disable;

}

static unsigned int driver_match(unsigned int type, unsigned int id)
{

    return type == PCI_BUS && pci_inb(id, PCI_CONFIG_CLASS) == PCI_CLASS_DISPLAY && pci_inb(id, PCI_CONFIG_SUBCLASS) == PCI_CLASS_DISPLAY_VGA && pci_inb(id, PCI_CONFIG_INTERFACE) == 0x00;

}

static void driver_reset(unsigned int id)
{

}

static void driver_attach(unsigned int id)
{

    console_registerinterface(&consoleinterface);
    video_registerinterface(&videointerface);

}

static void driver_detach(unsigned int id)
{

    console_unregisterinterface(&consoleinterface);
    video_unregisterinterface(&videointerface);

}

void module_init(void)
{

    base_initdriver(&driver, "vga", driver_init, driver_match, driver_reset, driver_attach, driver_detach);

}

void module_register(void)
{

    base_registerdriver(&driver);

}

void module_unregister(void)
{

    base_unregisterdriver(&driver);

}

