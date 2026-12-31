#include <fudge.h>
#include <kernel.h>
#include <cpu.h>
#include <arch.h>
#include <modules/driver.h>
#include <modules/timer.h>
#include "../platform.h"
#include "amiga.h"

#define INTERVAL                        (709379 / 60)
#define REG_CIAA                        0x00BFE000
#define REG_TALO                        0x401
#define REG_TAHI                        0x501
#define REG_CRA                         0xE01
#define REG_CRA_START                   0x01
#define REG_CRA_LOAD                    0x10

static struct driver driver;
static struct timer_interface timerinterface;
static volatile unsigned char *cia = (volatile unsigned char *)REG_CIAA;

static void handleirq(unsigned int irq)
{

    timer_notifytick(&timerinterface);

}

static void init(unsigned int id)
{

    timer_initinterface(&timerinterface, 60);

}

static unsigned int match(unsigned int type, unsigned int id)
{

    return type == PLATFORM_BUS && id == AMIGA_TIMER;

}

static void reset(unsigned int id)
{

    arch_kmap(REG_CIAA, REG_CIAA, 0x1000, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);

}

static void attach(unsigned int id)
{

    timer_registerinterface(&timerinterface);

    cia[REG_CRA] = 0;
    cia[REG_TALO] = INTERVAL & 0xFF;
    cia[REG_TAHI] = INTERVAL >> 8;
    cia[REG_CRA] = REG_CRA_START | REG_CRA_LOAD;

    platform_setciaroutine(AMIGA_CIA_TA, handleirq);

}

static void detach(unsigned int id)
{

    cia[REG_CRA] = 0;

    platform_unsetciaroutine(AMIGA_CIA_TA, handleirq);
    timer_unregisterinterface(&timerinterface);

}

void module_init(void)
{

    driver_init(&driver, "amiga-timer", init, match, reset, attach, detach);

}

void module_register(void)
{

    driver_register(&driver);

}

void module_unregister(void)
{

    driver_unregister(&driver);

}

