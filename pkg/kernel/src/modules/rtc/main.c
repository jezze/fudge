#include <fudge.h>
#include <kernel.h>
#include <modules/driver.h>
#include <modules/clock.h>
#include <modules/platform/platform.h>
#include <modules/platform/pc/pc.h>
#include <modules/pic/pic.h>
#include <modules/apic/apic.h>
#include <modules/io/io.h>

#define REG_COMMAND                     0x0000
#define REG_COMMAND_SECONDS             0x00
#define REG_COMMAND_MINUTES             0x02
#define REG_COMMAND_HOURS               0x04
#define REG_COMMAND_DAY                 0x07
#define REG_COMMAND_MONTH               0x08
#define REG_COMMAND_YEAR                0x09
#define REG_DATA                        0x0001

static struct base_driver driver;
static struct clock_interface clockinterface;
static unsigned short io;

static unsigned char convert(unsigned char num)
{

    return ((num & 0xF0) >> 1) + ((num & 0xF0) >> 3) + (num & 0x0F);

}

static unsigned char read(unsigned int type)
{

    io_outb(io + REG_COMMAND, type);

    return convert(io_inb(io + REG_DATA));

}

static void handleirq(unsigned int irq)
{

}

static void clockinterface_gettime(struct message_clockinfo *clockinfo)
{

    clockinfo->seconds = time_unixtime(2000 + read(REG_COMMAND_YEAR), read(REG_COMMAND_MONTH), read(REG_COMMAND_DAY), read(REG_COMMAND_HOURS), read(REG_COMMAND_MINUTES), read(REG_COMMAND_SECONDS));
    clockinfo->nanoseconds = 0;

}

static void driver_init(unsigned int id)
{

    clock_initinterface(&clockinterface, clockinterface_gettime);

}

static unsigned int driver_match(unsigned int type, unsigned int id)
{

    return type == PLATFORM_BUS && id == PC_RTC;

}

static void driver_reset(unsigned int id)
{

    io = platform_getbase(id);

}

static void driver_attach(unsigned int id)
{

    unsigned short irq = platform_getirq(id);

    clock_registerinterface(&clockinterface);
    pic_setroutine(irq, handleirq);
    apic_setroutine(irq, handleirq);

}

static void driver_detach(unsigned int id)
{

    unsigned short irq = platform_getirq(id);

    clock_unregisterinterface(&clockinterface);
    pic_unsetroutine(irq, handleirq);
    apic_unsetroutine(irq, handleirq);

}

void module_init(void)
{

    base_initdriver(&driver, "rtc", driver_init, driver_match, driver_reset, driver_attach, driver_detach);

}

void module_register(void)
{

    base_registerdriver(&driver);

}

void module_unregister(void)
{

    base_unregisterdriver(&driver);

}

