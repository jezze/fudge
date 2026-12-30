#include <fudge.h>
#include <kernel.h>
#include <modules/driver.h>
#include <modules/gamepad.h>
#include "usb.h"

#define CLASS_HID                       0x03
#define SUBCLASS_BOOT                   0x01
#define REQUEST_GETDESCRIPTOR           0x06
#define DESCRIPTOR_REPORT               0x22
#define DESCRIPTORSIZE                  1024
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
#define HID_USAGE_JOYSTICK              0x00010004
#define HID_USAGE_GAMEPAD               0x00010005
#define HID_USAGE_X                     0x00010030
#define HID_USAGE_HAT                   0x00010039
#define HID_USAGE_BUTTON1               0x00090001
#define PADS                            4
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
    unsigned int offset;
    unsigned int size;
    int min;
    unsigned int range;

};

struct hidpad
{

    unsigned int found;
    unsigned int usesids;
    unsigned int reportid;
    struct field axes[AXES];
    struct field hat;
    struct field buttons[GAMEPAD_BUTTONS];

};

struct pad
{

    struct base_driver driver;
    struct gamepad_interface gamepadinterface;
    struct hidpad hidpad;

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
    unsigned int paddepth;
    unsigned int offsets[REPORTIDS];

};

static struct pad pads[PADS];
static struct hidpad hidpad;
static struct parser parser;
static unsigned char descriptor[DESCRIPTORSIZE];
static unsigned char hats[HATS] = {UP, UP | RIGHT, RIGHT, DOWN | RIGHT, DOWN, DOWN | LEFT, LEFT, UP | LEFT};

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

static void setfield(struct field *field, unsigned int offset)
{

    int min = getsigned(parser.logicalmin, parser.logicalminsize * 8);
    int max = (min < 0) ? getsigned(parser.logicalmax, parser.logicalmaxsize * 8) : (int)parser.logicalmax;

    if (!field->found && max > min)
    {

        field->found = 1;
        field->offset = offset;
        field->size = parser.reportsize;
        field->min = min;
        field->range = (unsigned int)max - (unsigned int)min;

    }

}

static void parseinput(unsigned int flags)
{

    unsigned int base = parser.offsets[parser.reportid];
    unsigned int i;

    parser.offsets[parser.reportid] += parser.reportsize * parser.reportcount;

    if (parser.paddepth && !(flags & HID_INPUT_CONSTANT) && (flags & HID_INPUT_VARIABLE) && (!hidpad.found || hidpad.reportid == parser.reportid))
    {

        for (i = 0; i < parser.reportcount; i++)
        {

            unsigned int usage = getusage(i);
            unsigned int offset = base + i * parser.reportsize;

            if (usage >= HID_USAGE_X && usage < HID_USAGE_X + AXES)
                setfield(&hidpad.axes[usage - HID_USAGE_X], offset);
            else if (usage == HID_USAGE_HAT)
                setfield(&hidpad.hat, offset);
            else if (usage >= HID_USAGE_BUTTON1 && usage < HID_USAGE_BUTTON1 + GAMEPAD_BUTTONS)
                setfield(&hidpad.buttons[usage - HID_USAGE_BUTTON1], offset);
            else
                continue;

            hidpad.found = 1;
            hidpad.reportid = parser.reportid;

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
        hidpad.usesids = 1;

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

        if (!parser.paddepth && !hidpad.found && (getusage(0) == HID_USAGE_JOYSTICK || getusage(0) == HID_USAGE_GAMEPAD))
            parser.paddepth = parser.depth;

        break;

    case HID_MAIN_ENDCOLLECTION:
        if (parser.depth == parser.paddepth)
            parser.paddepth = 0;

        if (parser.depth)
            parser.depth--;

        break;

    }

}

static void parsedescriptor(unsigned int length)
{

    unsigned int offset = 0;

    buffer_clear(&parser, sizeof (struct parser));
    buffer_clear(&hidpad, sizeof (struct hidpad));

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

static void onreport(unsigned int id, void *data, unsigned int count)
{

    unsigned char *report = data;
    struct pad *pad = getpad(id);
    unsigned int start = (pad && pad->hidpad.usesids) ? 1 : 0;

    if (pad && count > start && (!start || report[0] == pad->hidpad.reportid))
    {

        struct gamepad_frame frame;
        struct hidpad *hidpad = &pad->hidpad;
        struct field *axes = hidpad->axes;
        unsigned int swapped = isswapped(axes);
        unsigned int i;

        report += start;
        count -= start;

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

        gamepad_notifyframe(&pad->gamepadinterface, &frame);

    }

}

static void driver_init(unsigned int id)
{

    struct pad *pad = getpad(id);

    gamepad_initinterface(&pad->gamepadinterface);
    buffer_copy(&pad->hidpad, &hidpad, sizeof (struct hidpad));

}

/* only the report descriptor tells a gamepad from other hid devices */
static unsigned int driver_match(unsigned int type, unsigned int id)
{

    if (type == USB_BUS && usb_getclass(id) == CLASS_HID && usb_getsubclass(id) != SUBCLASS_BOOT)
    {

        unsigned int length = usb_getreportlength(id);

        if (length > DESCRIPTORSIZE)
            length = DESCRIPTORSIZE;

        if (length && usb_control(id, USB_REQUEST_IN | USB_REQUEST_STANDARD | USB_REQUEST_INTERFACE, REQUEST_GETDESCRIPTOR, DESCRIPTOR_REPORT << 8, usb_getinterface(id), length, descriptor))
        {

            parsedescriptor(length);

            return hidpad.found;

        }

    }

    return 0;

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
        base_initdriver(&pads[i].driver, "usbgamepad", driver_init, driver_match, driver_reset, driver_attach, driver_detach);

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

