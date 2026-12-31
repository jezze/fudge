#include <fudge.h>
#include <kernel.h>
#include <cpu.h>
#include <arch.h>
#include <modules/driver.h>
#include <modules/timer.h>
#include <modules/platform/platform.h>
#include "../virt.h"

static struct driver driver;
static struct timer_interface timerinterface;

static void handleirq(unsigned int irq)
{

    cpu_settimer(cpu_gettimerfrequency() / 60);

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
    cpu_settimer(cpu_gettimerfrequency() / 60);
    platform_setroutine(platform_getirq(id), handleirq);

}

static void detach(unsigned int id)
{

    platform_unsetroutine(platform_getirq(id), handleirq);
    cpu_stoptimer();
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

