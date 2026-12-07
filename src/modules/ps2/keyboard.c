#include <fudge.h>
#include <kernel.h>
#include <modules/driver.h>
#include <modules/keyboard.h>
#include <modules/pic/pic.h>
#include <modules/apic/apic.h>
#include "ps2.h"

#define COMMAND_SETLEDS                 0xED
#define REPLY_ACK                       0xFA
#define REPLY_RESEND                    0xFE
#define SCANCODE_PAUSE                  0xE1
#define SCANCODE_NUMLOCK                0x45
#define SCANCODE_CAPSLOCK               0x3A
#define SCANCODE_SCROLLLOCK             0x46
#define LED_SCROLLLOCK                  (1 << 0)
#define LED_NUMLOCK                     (1 << 1)
#define LED_CAPSLOCK                    (1 << 2)
#define LEDSTEP_IDLE                    0
#define LEDSTEP_COMMAND                 1
#define LEDSTEP_VALUE                   2

static struct base_driver driver;
static struct keyboard_interface keyboardinterface;
static unsigned int extended;
static unsigned int pause;
static unsigned char leds;
static unsigned char sentleds;
static unsigned char heldlocks;
static unsigned int ledstep;

static unsigned char getlock(unsigned char scancode)
{

    switch (scancode)
    {

    case SCANCODE_NUMLOCK:
        return LED_NUMLOCK;

    case SCANCODE_CAPSLOCK:
        return LED_CAPSLOCK;

    case SCANCODE_SCROLLLOCK:
        return LED_SCROLLLOCK;

    }

    return 0;

}

static void sendleds(void)
{

    ps2_setdata(PS2_KEYBOARD, COMMAND_SETLEDS);

    ledstep = LEDSTEP_COMMAND;

}

static void handlereply(unsigned char data)
{

    if (data == REPLY_ACK && ledstep == LEDSTEP_COMMAND)
    {

        sentleds = leds;

        ps2_setdata(PS2_KEYBOARD, sentleds);

        ledstep = LEDSTEP_VALUE;

    }

    else if (data == REPLY_ACK && ledstep == LEDSTEP_VALUE && leds != sentleds)
    {

        sendleds();

    }

    else
    {

        ledstep = LEDSTEP_IDLE;

    }

}

static void togglelock(unsigned char lock)
{

    if (heldlocks & lock)
        return;

    heldlocks |= lock;
    leds ^= lock;

    if (ledstep == LEDSTEP_IDLE)
        sendleds();

}

static void handleirq(unsigned int irq)
{

    unsigned char status;

    status = ps2_getstatus();

    if (!(status & 0x20))
    {

        unsigned char data;
        unsigned char lock;

        data = ps2_getdata();

        if (data == 0x00)
            return;

        if (data == 0xFF)
            return;

        if (data == REPLY_ACK || (data == REPLY_RESEND && ledstep != LEDSTEP_IDLE))
        {

            handlereply(data);

            return;

        }

        if (data == SCANCODE_PAUSE)
        {

            pause = 2;

            return;

        }

        if (pause)
        {

            pause--;

            return;

        }

        lock = extended ? 0 : getlock(data & 0x7F);

        if (data == 0xE0)
        {

            extended = 1;

            return;

        }

        if (data & 0x80)
        {

            if (extended)
            {

                keyboard_notifyrelease(&keyboardinterface, 0xE0);

                extended = 0;

            }

            keyboard_notifyrelease(&keyboardinterface, data);

            heldlocks &= ~lock;

        }

        else
        {

            if (extended)
            {

                keyboard_notifypress(&keyboardinterface, 0xE0);

                extended = 0;

            }

            keyboard_notifypress(&keyboardinterface, data);

            if (lock)
                togglelock(lock);

        }

    }

}

static void driver_init(unsigned int id)
{

    keyboard_initinterface(&keyboardinterface);

}

static unsigned int driver_match(unsigned int type, unsigned int id)
{

    return type == PS2_BUS && id == PS2_KEYBOARD;

}

static void driver_reset(unsigned int id)
{

    ps2_disable(id);
    ps2_reset(id);
    ps2_default(id);
    ps2_enable(id);
    ps2_enablescanning(id);
    ps2_enabletranslation(id);
    ps2_enableinterrupt(id);

    leds = 0;
    sentleds = 0;
    heldlocks = 0;
    ledstep = LEDSTEP_IDLE;

}

static void driver_attach(unsigned int id)
{

    unsigned short irq = ps2_getirq(id);

    keyboard_registerinterface(&keyboardinterface);
    pic_setroutine(irq, handleirq);
    apic_setroutine(irq, handleirq);

}

static void driver_detach(unsigned int id)
{

    unsigned short irq = ps2_getirq(id);

    keyboard_unregisterinterface(&keyboardinterface);
    pic_unsetroutine(irq, handleirq);
    apic_unsetroutine(irq, handleirq);

}

void module_init(void)
{

    base_initdriver(&driver, "ps2keyboard", driver_init, driver_match, driver_reset, driver_attach, driver_detach);

}

void module_register(void)
{

    base_registerdriver(&driver);

}

void module_unregister(void)
{

    base_unregisterdriver(&driver);

}

