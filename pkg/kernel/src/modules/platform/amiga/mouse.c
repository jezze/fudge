#include <fudge.h>
#include <kernel.h>
#include <cpu.h>
#include <arch.h>
#include <modules/driver.h>
#include <modules/mouse.h>
#include "../platform.h"
#include "amiga.h"

#define REG_CUSTOM                      0x00DFF000
#define REG_JOY0DAT                     0x00A
#define REG_POTGOR                      0x016
#define REG_POTGOR_RIGHT                0x0400
#define REG_POTGOR_MIDDLE               0x0100
#define REG_POTGO                       0x034
#define REG_POTGO_OUTPUT                0xFF00
#define REG_CIAA                        0x00BFE000
#define REG_PRA                         0x001
#define REG_PRA_LEFT                    0x40

static struct driver driver;
static struct mouse_interface mouseinterface;
static volatile unsigned short *custom = (volatile unsigned short *)REG_CUSTOM;
static volatile unsigned char *cia = (volatile unsigned char *)REG_CIAA;
static unsigned short position;

static void handleirq(unsigned int irq)
{

    unsigned short current = custom[REG_JOY0DAT / 2];
    char relx = (char)((current & 0xFF) - (position & 0xFF));
    char rely = (char)((current >> 8) - (position >> 8));
    unsigned int potgor = custom[REG_POTGOR / 2];
    unsigned int buttons = 0;

    position = current;

    if (relx || rely)
        mouse_notifymove(&mouseinterface, relx, rely);

    if (!(cia[REG_PRA] & REG_PRA_LEFT))
        buttons |= 1;

    if (!(potgor & REG_POTGOR_RIGHT))
        buttons |= 2;

    if (!(potgor & REG_POTGOR_MIDDLE))
        buttons |= 4;

    mouse_notifybuttons(&mouseinterface, buttons);

}

static void init(unsigned int id)
{

    mouse_initinterface(&mouseinterface);

}

static unsigned int match(unsigned int type, unsigned int id)
{

    return type == PLATFORM_BUS && id == AMIGA_MOUSE;

}

static void reset(unsigned int id)
{

}

static void attach(unsigned int id)
{

    custom[REG_POTGO / 2] = REG_POTGO_OUTPUT;
    position = custom[REG_JOY0DAT / 2];

    mouse_registerinterface(&mouseinterface);
    platform_setroutine(AMIGA_IRQ_VERTB, handleirq);

}

static void detach(unsigned int id)
{

    platform_unsetroutine(AMIGA_IRQ_VERTB, handleirq);
    mouse_unregisterinterface(&mouseinterface);

}

void module_init(void)
{

    driver_init(&driver, "amiga-mouse", init, match, reset, attach, detach);

}

void module_register(void)
{

    driver_register(&driver);

}

void module_unregister(void)
{

    driver_unregister(&driver);

}

