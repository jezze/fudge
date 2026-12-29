#include <fudge.h>
#include <kernel.h>
#include <cpu.h>
#include <arch.h>
#include <modules/driver.h>
#include <modules/clock.h>
#include <modules/platform/platform.h>
#include <modules/platform/virt/virt.h>

#define REG_TIMELOW                     0x00
#define REG_TIMEHIGH                    0x04

static struct base_driver driver;
static struct clock_interface clockinterface;
static volatile unsigned int *rtc;

static void clockinterface_gettime(struct message_clockinfo *clockinfo)
{

    unsigned long low = rtc[REG_TIMELOW / 4];
    unsigned long high = rtc[REG_TIMEHIGH / 4];
    unsigned long remainder = 0;
    unsigned long seconds = 0;
    unsigned int i;

    for (i = 64; i > 0; i--)
    {

        remainder = (remainder << 1) | (((i > 32) ? high >> (i - 33) : low >> (i - 1)) & 1);
        seconds <<= 1;

        if (remainder >= 1000000000)
        {

            remainder -= 1000000000;
            seconds |= 1;

        }

    }

    clockinfo->seconds = seconds;
    clockinfo->nanoseconds = remainder;

}

static void driver_init(unsigned int id)
{

    clock_initinterface(&clockinterface, clockinterface_gettime);

}

static unsigned int driver_match(unsigned int type, unsigned int id)
{

    return type == PLATFORM_BUS && id == VIRT_RTC;

}

static void driver_reset(unsigned int id)
{

    rtc = (volatile unsigned int *)platform_getbase(id);

    arch_kmap(platform_getbase(id), platform_getbase(id), 0x1000, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);

}

static void driver_attach(unsigned int id)
{

    clock_registerinterface(&clockinterface);

}

static void driver_detach(unsigned int id)
{

    clock_unregisterinterface(&clockinterface);

}

void module_init(void)
{

    base_initdriver(&driver, "goldfish", driver_init, driver_match, driver_reset, driver_attach, driver_detach);

}

void module_register(void)
{

    base_registerdriver(&driver);

}

void module_unregister(void)
{

    base_unregisterdriver(&driver);

}

