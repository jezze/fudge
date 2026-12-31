#include <fudge.h>
#include <kernel.h>
#include <cpu.h>
#include <arch.h>
#include <modules/driver.h>
#include <modules/timer.h>
#include <modules/platform/platform.h>
#include "virt.h"

#define FREQUENCY                       10000000

static struct driver driver;
static struct timer_interface timerinterface;

static void handleirq(void)
{

    cpu_settimer(cpu_gettime() + FREQUENCY / 60);

    timer_notifytick(&timerinterface);

}

static void init(unsigned int id)
{

    timer_initinterface(&timerinterface, 60);

}

static unsigned int match(unsigned int type, unsigned int id)
{

    return type == PLATFORM_BUS && id == VIRT_TIMER;

}

static void reset(unsigned int id)
{

}

static void attach(unsigned int id)
{

    timer_registerinterface(&timerinterface);
    cpu_settimer(cpu_gettime() + FREQUENCY / 60);
    arch_setinterrupt(CPU_CAUSE_TIMER, handleirq);

}

static void detach(unsigned int id)
{

    arch_setinterrupt(CPU_CAUSE_TIMER, 0);
    timer_unregisterinterface(&timerinterface);

}

void module_init(void)
{

    driver_init(&driver, "virt-timer", init, match, reset, attach, detach);

}

void module_register(void)
{

    driver_register(&driver);

}

void module_unregister(void)
{

    driver_unregister(&driver);

}

