#include <fudge.h>
#include <kernel.h>
#include <modules/driver.h>
#include <modules/mouse.h>
#include "usb.h"

#define CLASS_HID                       0x03
#define SUBCLASS_BOOT                   0x01
#define PROTOCOL_MOUSE                  0x02
#define REQUEST_SETIDLE                 0x0A
#define REQUEST_SETPROTOCOL             0x0B
#define MICE                            4

struct mouse
{

    struct base_driver driver;
    struct mouse_interface mouseinterface;

};

static struct mouse mice[MICE];

static struct mouse *getmouse(unsigned int id)
{

    unsigned int i;

    for (i = 0; i < MICE; i++)
    {

        if (mice[i].driver.id == id)
            return &mice[i];

    }

    return 0;

}

static void onreport(unsigned int id, void *data, unsigned int count)
{

    struct mouse *mouse = getmouse(id);

    if (mouse && count >= 3)
    {

        unsigned char *report = data;
        char relx = report[1];
        char rely = report[2];

        mouse_notifybuttons(&mouse->mouseinterface, report[0] & 0x07);

        if (relx || rely)
            mouse_notifymove(&mouse->mouseinterface, relx, rely);

        if (count > 3 && report[3])
            mouse_notifyscroll(&mouse->mouseinterface, -(char)report[3]);

    }

}

static void driver_init(unsigned int id)
{

    mouse_initinterface(&getmouse(id)->mouseinterface);

}

static unsigned int driver_match(unsigned int type, unsigned int id)
{

    return type == USB_BUS && usb_getclass(id) == CLASS_HID && usb_getsubclass(id) == SUBCLASS_BOOT && usb_getprotocol(id) == PROTOCOL_MOUSE;

}

static void driver_reset(unsigned int id)
{

    unsigned int interface = usb_getinterface(id);

    usb_control(id, USB_REQUEST_OUT | USB_REQUEST_CLASS | USB_REQUEST_INTERFACE, REQUEST_SETPROTOCOL, 0, interface, 0, 0);
    usb_control(id, USB_REQUEST_OUT | USB_REQUEST_CLASS | USB_REQUEST_INTERFACE, REQUEST_SETIDLE, 0, interface, 0, 0);

}

static void driver_attach(unsigned int id)
{

    mouse_registerinterface(&getmouse(id)->mouseinterface);
    usb_listen(id, onreport);

}

static void driver_detach(unsigned int id)
{

    usb_unlisten(id);
    mouse_unregisterinterface(&getmouse(id)->mouseinterface);

}

void module_init(void)
{

    unsigned int i;

    for (i = 0; i < MICE; i++)
        base_initdriver(&mice[i].driver, "usbmouse", driver_init, driver_match, driver_reset, driver_attach, driver_detach);

}

void module_register(void)
{

    unsigned int i;

    for (i = 0; i < MICE; i++)
        base_registerdriver(&mice[i].driver);

}

void module_unregister(void)
{

    unsigned int i;

    for (i = 0; i < MICE; i++)
        base_unregisterdriver(&mice[i].driver);

}

