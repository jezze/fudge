#include <fudge.h>
#include <kernel.h>
#include <modules/driver.h>
#include <modules/timer.h>
#include <modules/pic/pic.h>
#include <modules/apic/apic.h>
#include <modules/io/io.h>
#include <modules/platform/platform.h>
#include <modules/platform/pc/pc.h>
#include "pit.h"

#define FREQUENCY                       1193182
#define REG_CHANNEL0                    0x0000
#define REG_CHANNEL1                    0x0001
#define REG_CHANNEL2                    0x0002
#define REG_COMMAND                     0x0003
#define REG_COMMAND_BINARY              0x00
#define REG_COMMAND_BCD                 0x01
#define REG_COMMAND_MODE0               0x00
#define REG_COMMAND_MODE1               0x02
#define REG_COMMAND_MODE2               0x04
#define REG_COMMAND_MODE3               0x06
#define REG_COMMAND_MODE4               0x08
#define REG_COMMAND_MODE5               0x0A
#define REG_COMMAND_LATCH               0x00
#define REG_COMMAND_LOW                 0x10
#define REG_COMMAND_HIGH                0x20
#define REG_COMMAND_BOTH                0x30
#define REG_COMMAND_CHANNEL0            0x00
#define REG_COMMAND_CHANNEL1            0x40
#define REG_COMMAND_CHANNEL2            0x80
#define REG_COMMAND_READBACK            0xC0
#define REG_COMMAND_READBACK_NOCOUNT    0x20
#define REG_COMMAND_READBACK_CHANNEL0   0x02
#define STATUS_OUTPUT                   (1 << 7)
#define LIMIT_POLL                      16000

static struct driver driver;
static struct timer_interface timerinterface;
static unsigned short io;
static unsigned short divisor;

static void setcount(unsigned int mode, unsigned int count)
{

    io_outb(io + REG_COMMAND, REG_COMMAND_CHANNEL0 | REG_COMMAND_BOTH | mode);
    io_outb(io + REG_CHANNEL0, count);
    io_outb(io + REG_CHANNEL0, count >> 8);

}

static unsigned int isdone(void)
{

    io_outb(io + REG_COMMAND, REG_COMMAND_READBACK | REG_COMMAND_READBACK_NOCOUNT | REG_COMMAND_READBACK_CHANNEL0);

    return io_inb(io + REG_CHANNEL0) & STATUS_OUTPUT;

}

void pit_wait(unsigned int ms)
{

    unsigned int i;

    setcount(REG_COMMAND_MODE0, ms * (FREQUENCY / 1000));

    for (i = 0; i < ms * LIMIT_POLL && !isdone(); i++);

    setcount(REG_COMMAND_MODE3, divisor);

}

static void handleirq(unsigned int irq)
{

    timer_notifytick(&timerinterface);

}

static void init(unsigned int id)
{

    divisor = FREQUENCY / 60;

    timer_initinterface(&timerinterface, 60);

}

static unsigned int match(unsigned int type, unsigned int id)
{

    return type == PLATFORM_BUS && id == PC_PIT;

}

static void reset(unsigned int id)
{

    io = platform_getbase(id);

    setcount(REG_COMMAND_MODE3, divisor);

}

static void attach(unsigned int id)
{

    unsigned short irq = platform_getirq(id);

    timer_registerinterface(&timerinterface);
    pic_setroutine(irq, handleirq);
    apic_setroutine(irq, handleirq);

}

static void detach(unsigned int id)
{

    unsigned short irq = platform_getirq(id);

    pic_unsetroutine(irq, handleirq);
    apic_unsetroutine(irq, handleirq);
    timer_unregisterinterface(&timerinterface);

}

void module_init(void)
{

    driver_init(&driver, "pit", init, match, reset, attach, detach);

}

void module_register(void)
{

    driver_register(&driver);

}

void module_unregister(void)
{

    driver_unregister(&driver);

}

