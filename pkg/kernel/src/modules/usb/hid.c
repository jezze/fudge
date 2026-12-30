#include <fudge.h>
#include <kernel.h>
#include <modules/driver.h>
#include <modules/keyboard.h>
#include <modules/mouse.h>
#include <modules/gamepad.h>
#include "usb.h"

#define CLASS_HID                       0x03
#define SUBCLASS_BOOT                   0x01
#define PROTOCOL_KEYBOARD               0x01
#define PROTOCOL_MOUSE                  0x02
#define REQUEST_GETDESCRIPTOR           0x06
#define REQUEST_SETPROTOCOL             0x0B
#define DESCRIPTOR_REPORT               0x22
#define DESCRIPTORSIZE                  1024
#define HIDS                            8
#define USAGES                          32
#define REPORTIDS                       256
#define HATS                            8
#define HID_ITEM_SIZE                   0x03
#define HID_ITEM_TYPE                   0x0C
#define HID_ITEM_LONG                   0xFE
#define HID_MAIN_INPUT                  0x80
#define HID_MAIN_COLLECTION             0xA0
#define HID_MAIN_ENDCOLLECTION          0xC0
#define HID_GLOBAL_USAGEPAGE            0x04
#define HID_GLOBAL_LOGICALMIN           0x14
#define HID_GLOBAL_LOGICALMAX           0x24
#define HID_GLOBAL_REPORTSIZE           0x74
#define HID_GLOBAL_REPORTID             0x84
#define HID_GLOBAL_REPORTCOUNT          0x94
#define HID_LOCAL_USAGE                 0x08
#define HID_LOCAL_USAGEMIN              0x18
#define HID_LOCAL_USAGEMAX              0x28
#define HID_INPUT_CONSTANT              0x01
#define HID_INPUT_VARIABLE              0x02
#define HID_INPUT_RELATIVE              0x04
#define HID_COLLECTION_APPLICATION      0x01
#define HID_USAGE_POINTER               0x00010001
#define HID_USAGE_MOUSE                 0x00010002
#define HID_USAGE_JOYSTICK              0x00010004
#define HID_USAGE_GAMEPAD               0x00010005
#define HID_USAGE_X                     0x00010030
#define HID_USAGE_Y                     0x00010031
#define HID_USAGE_WHEEL                 0x00010038
#define HID_USAGE_HAT                   0x00010039
#define HID_USAGE_BUTTON1               0x00090001
#define EXTENDED                        0xE0
#define RELEASED                        0x80
#define KEYS                            21
#define KEYARRAYS                       2
#define NOVALUE                         0xFFFF
#define BOOTBUTTONS                     3
#define STEPMAX                         127
#define AXES                            6
#define AXIS_X                          0
#define AXIS_Y                          1
#define AXIS_Z                          2
#define AXIS_RX                         3
#define AXIS_RY                         4
#define AXIS_RZ                         5
#define UP                              (1 << GAMEPAD_UP)
#define DOWN                            (1 << GAMEPAD_DOWN)
#define LEFT                            (1 << GAMEPAD_LEFT)
#define RIGHT                           (1 << GAMEPAD_RIGHT)

struct field
{

    unsigned int found;
    unsigned int reportid;
    unsigned int offset;
    unsigned int size;
    unsigned int relative;
    int min;
    unsigned int range;

};

struct key
{

    unsigned int usage;
    unsigned char scancode;

};

struct keyarray
{

    struct field field;
    unsigned int count;
    unsigned short values[KEYS];

};

struct hidkeys
{

    unsigned int found;
    unsigned int held;
    struct field keys[KEYS];
    struct keyarray arrays[KEYARRAYS];

};

struct hidmouse
{

    unsigned int found;
    struct field x;
    struct field y;
    struct field wheel;
    struct field buttons[MOUSE_BUTTONS];

};

struct hidpad
{

    unsigned int found;
    unsigned int reportid;
    struct field axes[AXES];
    struct field hat;
    struct field buttons[GAMEPAD_BUTTONS];

};

struct layout
{

    unsigned int usesids;
    unsigned int boot;
    struct hidkeys keys;
    struct hidmouse mouse;
    struct hidpad pad;

};

struct hid
{

    struct base_driver driver;
    struct keyboard_interface keyboardinterface;
    struct mouse_interface mouseinterface;
    struct gamepad_interface gamepadinterface;
    struct layout layout;

};

struct parser
{

    unsigned int usagepage;
    unsigned int logicalmin;
    unsigned int logicalminsize;
    unsigned int logicalmax;
    unsigned int logicalmaxsize;
    unsigned int reportsize;
    unsigned int reportcount;
    unsigned int reportid;
    unsigned int usages[USAGES];
    unsigned int nusages;
    unsigned int usagemin;
    unsigned int usagemax;
    unsigned int depth;
    unsigned int application;
    unsigned int applicationdepth;
    unsigned int offsets[REPORTIDS];

};

static struct hid hids[HIDS];
static struct layout layout;
static struct parser parser;
static unsigned char descriptor[DESCRIPTORSIZE];
static unsigned char hats[HATS] = {UP, UP | RIGHT, RIGHT, DOWN | RIGHT, DOWN, DOWN | LEFT, LEFT, UP | LEFT};
static struct key keys[KEYS] = {
    {0x000C00B6, 0x10},
    {0x000C00B5, 0x19},
    {0x000C00E2, 0x20},
    {0x000C0192, 0x21},
    {0x000C00CD, 0x22},
    {0x000C00B7, 0x24},
    {0x000C00EA, 0x2E},
    {0x000C00E9, 0x30},
    {0x000C0223, 0x32},
    {0x00010081, 0x5E},
    {0x00010082, 0x5F},
    {0x00010083, 0x63},
    {0x000C0221, 0x65},
    {0x000C022A, 0x66},
    {0x000C0227, 0x67},
    {0x000C0226, 0x68},
    {0x000C0225, 0x69},
    {0x000C0224, 0x6A},
    {0x000C0194, 0x6B},
    {0x000C018A, 0x6C},
    {0x000C0183, 0x6D}
};

static struct hid *gethid(unsigned int id)
{

    unsigned int i;

    for (i = 0; i < HIDS; i++)
    {

        if (hids[i].driver.id == id)
            return &hids[i];

    }

    return 0;

}

static int getsigned(unsigned int value, unsigned int size)
{

    if (size && size < 32 && (value & (1u << (size - 1))))
        value |= ~0u << size;

    return (int)value;

}

static unsigned int getitem(unsigned int offset, unsigned int size)
{

    unsigned int value = 0;
    unsigned int i;

    for (i = 0; i < size; i++)
        value |= (unsigned int)descriptor[offset + i] << (i * 8);

    return value;

}

static unsigned int getusage(unsigned int index)
{

    if (parser.nusages)
        return parser.usages[(index < parser.nusages) ? index : parser.nusages - 1];

    return (index <= parser.usagemax - parser.usagemin) ? parser.usagemin + index : 0;

}

static void setfield(struct field *field, unsigned int offset, unsigned int flags)
{

    int min = getsigned(parser.logicalmin, parser.logicalminsize * 8);
    int max = (min < 0) ? getsigned(parser.logicalmax, parser.logicalmaxsize * 8) : (int)parser.logicalmax;

    if (!field->found && max > min)
    {

        field->found = 1;
        field->reportid = parser.reportid;
        field->offset = offset;
        field->size = parser.reportsize;
        field->relative = flags & HID_INPUT_RELATIVE;
        field->min = min;
        field->range = (unsigned int)max - (unsigned int)min;

    }

}

static void parsepad(unsigned int usage, unsigned int offset, unsigned int flags)
{

    struct hidpad *pad = &layout.pad;
    struct field *field = 0;

    if (usage >= HID_USAGE_X && usage < HID_USAGE_X + AXES)
        field = &pad->axes[usage - HID_USAGE_X];
    else if (usage == HID_USAGE_HAT)
        field = &pad->hat;
    else if (usage >= HID_USAGE_BUTTON1 && usage < HID_USAGE_BUTTON1 + GAMEPAD_BUTTONS)
        field = &pad->buttons[usage - HID_USAGE_BUTTON1];

    if (field && (!pad->found || pad->reportid == parser.reportid))
    {

        setfield(field, offset, flags);

        pad->found = 1;
        pad->reportid = parser.reportid;

    }

}

static void parsemouse(unsigned int usage, unsigned int offset, unsigned int flags)
{

    struct hidmouse *mouse = &layout.mouse;

    if (usage == HID_USAGE_X)
        setfield(&mouse->x, offset, flags);
    else if (usage == HID_USAGE_Y)
        setfield(&mouse->y, offset, flags);
    else if (usage == HID_USAGE_WHEEL)
        setfield(&mouse->wheel, offset, flags);
    else if (usage >= HID_USAGE_BUTTON1 && usage < HID_USAGE_BUTTON1 + MOUSE_BUTTONS)
        setfield(&mouse->buttons[usage - HID_USAGE_BUTTON1], offset, flags);

    mouse->found = mouse->x.found && mouse->y.found;

}

static void parsekey(unsigned int usage, unsigned int offset, unsigned int flags)
{

    unsigned int i;

    for (i = 0; i < KEYS; i++)
    {

        if (keys[i].usage == usage)
        {

            setfield(&layout.keys.keys[i], offset, flags);

            layout.keys.found = 1;

        }

    }

}

/* each field of an array holds the number of a key that is down, find out which numbers the known keys have */
static void parsearray(unsigned int offset, unsigned int flags)
{

    struct keyarray *array = &layout.keys.arrays[0];
    unsigned int known = 0;
    unsigned int i;

    while (array < &layout.keys.arrays[KEYARRAYS] && array->field.found)
        array++;

    if (array < &layout.keys.arrays[KEYARRAYS])
    {

        for (i = 0; i < KEYS; i++)
        {

            unsigned int index = 0;

            array->values[i] = NOVALUE;

            if (!parser.nusages)
                index = keys[i].usage - parser.usagemin;

            while (index < parser.nusages && parser.usages[index] != keys[i].usage)
                index++;

            if (index < ((parser.nusages) ? parser.nusages : parser.usagemax - parser.usagemin + 1))
            {

                array->values[i] = index;
                known++;

            }

        }

        if (known)
        {

            setfield(&array->field, offset, flags);

            array->count = parser.reportcount;
            layout.keys.found = 1;

        }

    }

}

static void parseinput(unsigned int flags)
{

    unsigned int base = parser.offsets[parser.reportid];
    unsigned int i;

    parser.offsets[parser.reportid] += parser.reportsize * parser.reportcount;

    if (!(flags & HID_INPUT_CONSTANT) && !(flags & HID_INPUT_VARIABLE))
    {

        parsearray(base, flags);

    }

    else if (!(flags & HID_INPUT_CONSTANT))
    {

        for (i = 0; i < parser.reportcount; i++)
        {

            unsigned int usage = getusage(i);
            unsigned int offset = base + i * parser.reportsize;

            if (parser.application == HID_USAGE_JOYSTICK || parser.application == HID_USAGE_GAMEPAD)
                parsepad(usage, offset, flags);
            else if (parser.application == HID_USAGE_MOUSE || parser.application == HID_USAGE_POINTER)
                parsemouse(usage, offset, flags);
            else
                parsekey(usage, offset, flags);

        }

    }

}

static void parseitem(unsigned int type, unsigned int data, unsigned int size)
{

    unsigned int usage = (size == 4) ? data : (parser.usagepage << 16) | data;

    switch (type)
    {

    case HID_GLOBAL_USAGEPAGE:
        parser.usagepage = data;

        break;

    case HID_GLOBAL_LOGICALMIN:
        parser.logicalmin = data;
        parser.logicalminsize = size;

        break;

    case HID_GLOBAL_LOGICALMAX:
        parser.logicalmax = data;
        parser.logicalmaxsize = size;

        break;

    case HID_GLOBAL_REPORTSIZE:
        parser.reportsize = data;

        break;

    case HID_GLOBAL_REPORTCOUNT:
        parser.reportcount = data;

        break;

    case HID_GLOBAL_REPORTID:
        parser.reportid = data % REPORTIDS;
        layout.usesids = 1;

        break;

    case HID_LOCAL_USAGE:
        if (parser.nusages < USAGES)
            parser.usages[parser.nusages++] = usage;

        break;

    case HID_LOCAL_USAGEMIN:
        parser.usagemin = usage;

        break;

    case HID_LOCAL_USAGEMAX:
        parser.usagemax = usage;

        break;

    case HID_MAIN_INPUT:
        parseinput(data);

        break;

    case HID_MAIN_COLLECTION:
        parser.depth++;

        if (data == HID_COLLECTION_APPLICATION)
        {

            parser.application = getusage(0);
            parser.applicationdepth = parser.depth;

            if ((parser.application == HID_USAGE_MOUSE || parser.application == HID_USAGE_POINTER) && layout.mouse.found)
                parser.application = 0;

            if ((parser.application == HID_USAGE_JOYSTICK || parser.application == HID_USAGE_GAMEPAD) && layout.pad.found)
                parser.application = 0;

        }

        break;

    case HID_MAIN_ENDCOLLECTION:
        if (parser.depth == parser.applicationdepth)
            parser.application = 0;

        if (parser.depth)
            parser.depth--;

        break;

    }

}

static void parsedescriptor(unsigned int length)
{

    unsigned int offset = 0;

    buffer_clear(&parser, sizeof (struct parser));
    buffer_clear(&layout, sizeof (struct layout));

    while (offset < length)
    {

        unsigned int prefix = descriptor[offset];
        unsigned int size = ((prefix & HID_ITEM_SIZE) == HID_ITEM_SIZE) ? 4 : prefix & HID_ITEM_SIZE;

        if (prefix == HID_ITEM_LONG)
        {

            offset += 3 + ((offset + 1 < length) ? descriptor[offset + 1] : 0);

            continue;

        }

        if (offset + 1 + size > length)
            break;

        parseitem(prefix & ~HID_ITEM_SIZE, getitem(offset + 1, size), size);

        if (!(prefix & HID_ITEM_TYPE))
        {

            parser.nusages = 0;
            parser.usagemin = 0;
            parser.usagemax = 0;

        }

        offset += 1 + size;

    }

}

static void setbootfield(struct field *field, unsigned int offset, unsigned int size, int min)
{

    field->found = 1;
    field->offset = offset;
    field->size = size;
    field->relative = 1;
    field->min = min;
    field->range = (1 << size) - 1;

}

/* the simple report that a mouse can be asked for, where the wheel is often left out */
static void setbootmouse(void)
{

    struct hidmouse *mouse = &layout.mouse;
    unsigned int i;

    buffer_clear(&layout, sizeof (struct layout));

    for (i = 0; i < BOOTBUTTONS; i++)
        setbootfield(&mouse->buttons[i], i, 1, 0);

    setbootfield(&mouse->x, 8, 8, -128);
    setbootfield(&mouse->y, 16, 8, -128);
    setbootfield(&mouse->wheel, 24, 8, -128);

    mouse->found = 1;
    layout.boot = 1;

}

static unsigned int getvalue(unsigned char *report, unsigned int count, struct field *field)
{

    unsigned int value = 0;
    unsigned int i;

    for (i = 0; i < field->size && i < 32; i++)
    {

        unsigned int bit = field->offset + i;

        if ((bit >> 3) < count && (report[bit >> 3] & (1 << (bit & 7))))
            value |= 1u << i;

    }

    if (field->min < 0)
        value = getsigned(value, field->size);

    return value - (unsigned int)field->min;

}

static unsigned int scale(unsigned char *report, unsigned int count, struct field *field)
{

    unsigned int value = getvalue(report, count, field);
    unsigned int range = field->range;

    if (value > range)
        value = (value & 0x80000000) ? 0 : range;

    while (range > 0xFFFF)
    {

        value >>= 1;
        range >>= 1;

    }

    return value * 0xFFFF / range;

}

static int getaxis(unsigned char *report, unsigned int count, struct field *field)
{

    return (field->found) ? (int)scale(report, count, field) - 0x8000 : 0;

}

static unsigned int gettrigger(unsigned char *report, unsigned int count, struct field *field)
{

    return (field->found) ? scale(report, count, field) : 0;

}

/* the right stick is z and rz on some pads and rx and ry on others, the other pair is the triggers; the sticks come first in the report */
static unsigned int isswapped(struct field *axes)
{

    if (axes[AXIS_Z].found && axes[AXIS_RZ].found)
        return axes[AXIS_RX].found && axes[AXIS_RY].found && axes[AXIS_RX].offset < axes[AXIS_Z].offset;

    return 1;

}

static int getmotion(unsigned char *report, unsigned int count, struct field *field)
{

    return (field->found) ? (int)getvalue(report, count, field) + field->min : 0;

}

static int clampstep(int value)
{

    return (value > STEPMAX) ? STEPMAX : (value < -STEPMAX) ? -STEPMAX : value;

}

static void readkeys(struct hid *hid, unsigned int reportid, unsigned char *report, unsigned int count)
{

    struct hidkeys *hidkeys = &hid->layout.keys;
    unsigned int i;

    for (i = 0; i < KEYS; i++)
    {

        struct field *field = &hidkeys->keys[i];
        unsigned int known = field->found && field->reportid == reportid;
        unsigned int down = known && getvalue(report, count, field);
        unsigned int k;

        for (k = 0; k < KEYARRAYS; k++)
        {

            struct keyarray *array = &hidkeys->arrays[k];
            struct field slot;
            unsigned int n;

            if (array->field.found && array->field.reportid == reportid && array->values[i] != NOVALUE)
            {

                known = 1;

                buffer_copy(&slot, &array->field, sizeof (struct field));

                for (n = 0; n < array->count; n++)
                {

                    if (getvalue(report, count, &slot) == array->values[i])
                        down = 1;

                    slot.offset += slot.size;

                }

            }

        }

        if (known && down != ((hidkeys->held >> i) & 1))
        {

            hidkeys->held ^= 1u << i;

            if (down)
            {

                keyboard_notifypress(&hid->keyboardinterface, EXTENDED);
                keyboard_notifypress(&hid->keyboardinterface, keys[i].scancode);

            }

            else
            {

                keyboard_notifyrelease(&hid->keyboardinterface, EXTENDED);
                keyboard_notifyrelease(&hid->keyboardinterface, keys[i].scancode | RELEASED);

            }

        }

    }

}

static void readmouse(struct hid *hid, unsigned int reportid, unsigned char *report, unsigned int count)
{

    struct hidmouse *hidmouse = &hid->layout.mouse;
    unsigned int buttons = 0;
    unsigned int known = 0;
    unsigned int i;

    for (i = 0; i < MOUSE_BUTTONS; i++)
    {

        struct field *field = &hidmouse->buttons[i];

        if (field->found && field->reportid == reportid)
        {

            known = 1;

            if (getvalue(report, count, field))
                buttons |= 1 << i;

        }

    }

    if (known)
        mouse_notifybuttons(&hid->mouseinterface, buttons);

    if (hidmouse->x.reportid == reportid && hidmouse->x.relative)
    {

        int relx = getmotion(report, count, &hidmouse->x);
        int rely = getmotion(report, count, &hidmouse->y);

        while (relx || rely)
        {

            int x = clampstep(relx);
            int y = clampstep(rely);

            mouse_notifymove(&hid->mouseinterface, x, y);

            relx -= x;
            rely -= y;

        }

    }

    else if (hidmouse->x.reportid == reportid)
    {

        mouse_notifyposition(&hid->mouseinterface, scale(report, count, &hidmouse->x), scale(report, count, &hidmouse->y));

    }

    if (hidmouse->wheel.found && hidmouse->wheel.reportid == reportid)
    {

        int relz = getmotion(report, count, &hidmouse->wheel);

        if (relz)
            mouse_notifyscroll(&hid->mouseinterface, -clampstep(relz));

    }

}

static void readpad(struct hid *hid, unsigned char *report, unsigned int count)
{

    struct hidpad *hidpad = &hid->layout.pad;
    struct gamepad_frame frame;
    struct field *axes = hidpad->axes;
    unsigned int swapped = isswapped(axes);
    unsigned int i;

    frame.sticks[GAMEPAD_STICK_LEFT].x = getaxis(report, count, &axes[AXIS_X]);
    frame.sticks[GAMEPAD_STICK_LEFT].y = getaxis(report, count, &axes[AXIS_Y]);
    frame.sticks[GAMEPAD_STICK_RIGHT].x = getaxis(report, count, &axes[(swapped) ? AXIS_RX : AXIS_Z]);
    frame.sticks[GAMEPAD_STICK_RIGHT].y = getaxis(report, count, &axes[(swapped) ? AXIS_RY : AXIS_RZ]);
    frame.triggers[0] = gettrigger(report, count, &axes[(swapped) ? AXIS_Z : AXIS_RX]);
    frame.triggers[1] = gettrigger(report, count, &axes[(swapped) ? AXIS_RZ : AXIS_RY]);
    frame.directions = 0;
    frame.buttons = 0;

    if (hidpad->hat.found)
    {

        unsigned int hat = getvalue(report, count, &hidpad->hat);

        if (hat < HATS && hat <= hidpad->hat.range)
            frame.directions = hats[hat];

    }

    for (i = 0; i < GAMEPAD_BUTTONS; i++)
    {

        if (hidpad->buttons[i].found && getvalue(report, count, &hidpad->buttons[i]))
            frame.buttons |= 1 << i;

    }

    gamepad_notifyframe(&hid->gamepadinterface, &frame);

}

static void onreport(unsigned int id, void *data, unsigned int count)
{

    struct hid *hid = gethid(id);
    unsigned char *report = data;
    unsigned int start = (hid && hid->layout.usesids) ? 1 : 0;

    if (hid && count > start)
    {

        unsigned int reportid = (start) ? report[0] : 0;

        report += start;
        count -= start;

        if (hid->layout.keys.found)
            readkeys(hid, reportid, report, count);

        if (hid->layout.mouse.found)
            readmouse(hid, reportid, report, count);

        if (hid->layout.pad.found && hid->layout.pad.reportid == reportid)
            readpad(hid, report, count);

    }

}

static void driver_init(unsigned int id)
{

    struct hid *hid = gethid(id);

    buffer_copy(&hid->layout, &layout, sizeof (struct layout));

    if (hid->layout.keys.found)
        keyboard_initinterface(&hid->keyboardinterface);

    if (hid->layout.mouse.found)
        mouse_initinterface(&hid->mouseinterface);

    if (hid->layout.pad.found)
        gamepad_initinterface(&hid->gamepadinterface);

}

/* the report descriptor tells what a device is, and one can be several things; a boot keyboard is for the keyboard driver */
static unsigned int driver_match(unsigned int type, unsigned int id)
{

    if (type == USB_BUS && usb_getclass(id) == CLASS_HID)
    {

        unsigned int boot = (usb_getsubclass(id) == SUBCLASS_BOOT) ? usb_getprotocol(id) : 0;
        unsigned int length = usb_getreportlength(id);

        if (boot != PROTOCOL_KEYBOARD)
        {

            if (length > DESCRIPTORSIZE)
                length = DESCRIPTORSIZE;

            if (length && !usb_control(id, USB_REQUEST_IN | USB_REQUEST_STANDARD | USB_REQUEST_INTERFACE, REQUEST_GETDESCRIPTOR, DESCRIPTOR_REPORT << 8, usb_getinterface(id), length, descriptor))
                length = 0;

            parsedescriptor(length);

            if (boot == PROTOCOL_MOUSE && !layout.mouse.found)
                setbootmouse();

            return layout.keys.found || layout.mouse.found || layout.pad.found;

        }

    }

    return 0;

}

static void driver_reset(unsigned int id)
{

    if (gethid(id)->layout.boot)
        usb_control(id, USB_REQUEST_OUT | USB_REQUEST_CLASS | USB_REQUEST_INTERFACE, REQUEST_SETPROTOCOL, 0, usb_getinterface(id), 0, 0);

}

static void driver_attach(unsigned int id)
{

    struct hid *hid = gethid(id);

    if (hid->layout.keys.found)
        keyboard_registerinterface(&hid->keyboardinterface);

    if (hid->layout.mouse.found)
        mouse_registerinterface(&hid->mouseinterface);

    if (hid->layout.pad.found)
        gamepad_registerinterface(&hid->gamepadinterface);

    usb_listen(id, onreport);

}

static void driver_detach(unsigned int id)
{

    struct hid *hid = gethid(id);

    usb_unlisten(id);

    if (hid->layout.keys.found)
        keyboard_unregisterinterface(&hid->keyboardinterface);

    if (hid->layout.mouse.found)
        mouse_unregisterinterface(&hid->mouseinterface);

    if (hid->layout.pad.found)
        gamepad_unregisterinterface(&hid->gamepadinterface);

}

void module_init(void)
{

    unsigned int i;

    for (i = 0; i < HIDS; i++)
        base_initdriver(&hids[i].driver, "usbhid", driver_init, driver_match, driver_reset, driver_attach, driver_detach);

}

void module_register(void)
{

    unsigned int i;

    for (i = 0; i < HIDS; i++)
        base_registerdriver(&hids[i].driver);

}

void module_unregister(void)
{

    unsigned int i;

    for (i = 0; i < HIDS; i++)
        base_unregisterdriver(&hids[i].driver);

}

