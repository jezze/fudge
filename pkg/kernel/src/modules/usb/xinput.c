#include <fudge.h>
#include <kernel.h>
#include <modules/driver.h>
#include <modules/gamepad.h>
#include "usb.h"

#define CLASS_VENDOR                    0xFF
#define SUBCLASS_XINPUT                 0x5D
#define PROTOCOL_GAMEPAD                0x01
#define REPORT_INPUT                    0x00
#define REPORTSIZE                      14
#define BUTTONS                         11
#define PADS                            4

struct pad
{

    struct base_driver driver;
    struct gamepad_interface gamepadinterface;

};

static struct pad pads[PADS];
/* A, B, X, Y, left and right shoulder, back, start, left and right stick, guide */
static unsigned char bits[BUTTONS] = {12, 13, 14, 15, 8, 9, 5, 4, 6, 7, 10};

static struct pad *getpad(unsigned int id)
{

    unsigned int i;

    for (i = 0; i < PADS; i++)
    {

        if (pads[i].driver.id == id)
            return &pads[i];

    }

    return 0;

}

static int getaxis(unsigned char *report, unsigned int offset)
{

    int value = report[offset] | (report[offset + 1] << 8);

    return (value > GAMEPAD_STICK_MAX) ? value - 0x10000 : value;

}

static void onreport(unsigned int id, void *data, unsigned int count)
{

    struct pad *pad = getpad(id);
    unsigned char *report = data;

    if (pad && count >= REPORTSIZE && report[0] == REPORT_INPUT)
    {

        struct gamepad_frame frame;
        unsigned int held = report[2] | (report[3] << 8);
        unsigned int i;

        frame.sticks[GAMEPAD_STICK_LEFT].x = getaxis(report, 6);
        frame.sticks[GAMEPAD_STICK_LEFT].y = -1 - getaxis(report, 8);
        frame.sticks[GAMEPAD_STICK_RIGHT].x = getaxis(report, 10);
        frame.sticks[GAMEPAD_STICK_RIGHT].y = -1 - getaxis(report, 12);
        frame.triggers[0] = report[4] * 0x0101;
        frame.triggers[1] = report[5] * 0x0101;
        frame.directions = held & 0x0F;
        frame.buttons = 0;

        for (i = 0; i < BUTTONS; i++)
            frame.buttons |= ((held >> bits[i]) & 1) << i;

        gamepad_notifyframe(&pad->gamepadinterface, &frame);

    }

}

static void driver_init(unsigned int id)
{

    gamepad_initinterface(&getpad(id)->gamepadinterface);

}

static unsigned int driver_match(unsigned int type, unsigned int id)
{

    return type == USB_BUS && usb_getclass(id) == CLASS_VENDOR && usb_getsubclass(id) == SUBCLASS_XINPUT && usb_getprotocol(id) == PROTOCOL_GAMEPAD;

}

static void driver_reset(unsigned int id)
{

}

static void driver_attach(unsigned int id)
{

    gamepad_registerinterface(&getpad(id)->gamepadinterface);
    usb_listen(id, onreport);

}

static void driver_detach(unsigned int id)
{

    usb_unlisten(id);
    gamepad_unregisterinterface(&getpad(id)->gamepadinterface);

}

void module_init(void)
{

    unsigned int i;

    for (i = 0; i < PADS; i++)
        base_initdriver(&pads[i].driver, "usbxinput", driver_init, driver_match, driver_reset, driver_attach, driver_detach);

}

void module_register(void)
{

    unsigned int i;

    for (i = 0; i < PADS; i++)
        base_registerdriver(&pads[i].driver);

}

void module_unregister(void)
{

    unsigned int i;

    for (i = 0; i < PADS; i++)
        base_unregisterdriver(&pads[i].driver);

}

