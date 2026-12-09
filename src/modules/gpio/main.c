#include <fudge.h>
#include <kernel.h>
#include <cpu.h>
#include <arch.h>
#include <modules/acpi/acpi.h>
#include <modules/apic/apic.h>
#include <modules/pci/pci.h>
#include "gpio.h"

#define P2SB                            (0x80000000 | (0x1F << 11) | (1 << 8))
#define P2SB_HIDE                       0xE1
#define SBREG_PORTSIZE                  0x10000
#define VENDOR_INTEL                    0x8086
#define PADS                            8
#define STORM                           10000
#define CHIPS                           2
#define GROUPSTGLLP                     18
#define GROUPSTGLH                      19
#define PADBAR                          0x0C
#define DW0_TXDIS                       (1 << 8)
#define DW0_RXDIS                       (1 << 9)
#define DW0_PMODE                       (7 << 10)
#define DW0_ROUTES                      (0xF << 17)
#define DW0_RXINV                       (1 << 23)
#define DW0_RXEVCFG                     (3 << 25)

struct group
{

    unsigned int port;
    unsigned int first;
    unsigned int count;
    unsigned int reg;

};

struct chip
{

    char *name;
    unsigned short smbus;
    unsigned long sbreg;
    unsigned int irq;
    unsigned int padsize;
    unsigned int hostswown;
    unsigned int gpiis;
    unsigned int gpiie;
    struct group *groups;
    unsigned int ngroups;

};

struct interrupt
{

    struct gpio_pad pad;
    unsigned int (*routine)(void);

};

static struct group groupstgllp[GROUPSTGLLP] = {
    {0x6E, 0, 26, 0}, {0x6E, 26, 16, 1}, {0x6E, 42, 25, 2},
    {0x69, 0, 8, 0}, {0x69, 8, 9, 1},
    {0x6C, 0, 17, 0},
    {0x6D, 0, 8, 0}, {0x6D, 8, 24, 1}, {0x6D, 32, 21, 2}, {0x6D, 53, 24, 3}, {0x6D, 77, 27, 4},
    {0x6A, 0, 24, 0}, {0x6A, 24, 25, 1}, {0x6A, 49, 6, 2}, {0x6A, 55, 25, 3}, {0x6A, 80, 10, 4},
    {0x6B, 0, 15, 0}, {0x6B, 15, 91, 1}
};

static struct group groupstglh[GROUPSTGLH] = {
    {0x6E, 0, 25, 0}, {0x6E, 25, 20, 1}, {0x6E, 45, 24, 2}, {0x6E, 71, 8, 3},
    {0x6D, 0, 24, 0}, {0x6D, 26, 24, 1}, {0x6D, 50, 8, 2}, {0x6D, 58, 16, 3}, {0x6D, 75, 27, 4},
    {0x6C, 0, 13, 0},
    {0x6B, 0, 13, 0}, {0x6B, 13, 24, 1}, {0x6B, 0, 0, 2},
    {0x6A, 0, 24, 0}, {0x6A, 24, 10, 1}, {0x6A, 34, 12, 2},
    {0x69, 0, 15, 0}, {0x69, 15, 9, 1}, {0x69, 24, 14, 2}
};

static struct chip chips[CHIPS] = {
    {"Tiger Lake LP", 0xA0A3, 0xFD000000, 14, 16, 0xB0, 0x100, 0x120, groupstgllp, GROUPSTGLLP},
    {"Tiger Lake H", 0x43A3, 0, 14, 16, 0xC0, 0x100, 0x120, groupstglh, GROUPSTGLH}
};

static struct interrupt interrupts[PADS];
static struct chip *chip;
static unsigned long sbreg;
static unsigned int irq;
static unsigned int spurious;
static struct spinlock spinlock;

static unsigned int readpad(unsigned long address)
{

    return *(volatile unsigned int *)address;

}

static void writepad(unsigned long address, unsigned int value)
{

    *(volatile unsigned int *)address = value;

}

static unsigned int countinterrupts(void)
{

    unsigned int count = 0;
    unsigned int i;

    for (i = 0; i < PADS; i++)
    {

        if (interrupts[i].routine)
            count++;

    }

    return count;

}

static void stopinterrupt(struct interrupt *interrupt)
{

    unsigned long ie = interrupt->pad.community + chip->gpiie + interrupt->pad.reg * 4;

    writepad(ie, readpad(ie) & ~(1 << interrupt->pad.bit));

    interrupt->routine = 0;

}

static void handleirq(unsigned int irq)
{

    unsigned int found = 0;
    unsigned int i;

    for (i = 0; i < PADS; i++)
    {

        struct interrupt *interrupt = &interrupts[i];
        unsigned long is = interrupt->pad.community + chip->gpiis + interrupt->pad.reg * 4;
        unsigned long ie = interrupt->pad.community + chip->gpiie + interrupt->pad.reg * 4;

        if (!interrupt->routine)
            continue;

        if (readpad(is) & readpad(ie) & (1 << interrupt->pad.bit))
        {

            writepad(is, 1 << interrupt->pad.bit);

            found += interrupt->routine();

        }

    }

    spurious = (found) ? 0 : spurious + 1;

    if (spurious == STORM)
    {

        for (i = 0; i < PADS; i++)
        {

            if (interrupts[i].routine)
                stopinterrupt(&interrupts[i]);

        }

        apic_unsetroutine(irq, handleirq);
        debug_fmt(DEBUG_WARNING, __FILE__, __LINE__, "gpio: interrupt fires without results, turned off");

    }

}

static void stopall(struct gpio_pad *pad)
{

    unsigned int i;

    for (i = 0; i < PADS; i++)
    {

        if (interrupts[i].routine && (!pad || interrupts[i].pad.dw0 == pad->dw0))
            stopinterrupt(&interrupts[i]);

    }

    if (!countinterrupts())
        apic_unsetroutine(irq, handleirq);

}

static unsigned long readp2sb(void)
{

    unsigned long sbreg;

    pci_outb(P2SB, P2SB_HIDE, 0);

    sbreg = pci_ind(P2SB, PCI_CONFIG_BAR0) & 0xFFFFFFF0;

    pci_outb(P2SB, P2SB_HIDE, 1);

    return (!sbreg || sbreg == 0xFFFFFFF0) ? chip->sbreg : sbreg;

}

static struct chip *findchip(void)
{

    unsigned int id = 0;

    while ((id = pci_next(id)))
    {

        unsigned short device = pci_inw(id, PCI_CONFIG_DEVICE);
        unsigned int i;

        if (pci_inw(id, PCI_CONFIG_VENDOR) != VENDOR_INTEL)
            continue;

        for (i = 0; i < CHIPS; i++)
        {

            if (device == chips[i].smbus)
                return &chips[i];

        }

    }

    return 0;

}

struct gpio_pad gpio_findpad(unsigned int group, unsigned int pad)
{

    struct gpio_pad gpiopad;
    struct group *g;
    unsigned long community;
    unsigned long dw0;
    unsigned int index;
    unsigned int padbar;
    unsigned int value;

    gpiopad.community = 0;
    gpiopad.dw0 = 0;
    gpiopad.reg = 0;
    gpiopad.bit = 0;

    if (!chip || group >= chip->ngroups || pad >= chip->groups[group].count)
        return gpiopad;

    g = &chip->groups[group];
    community = sbreg + (g->port << 16);
    index = g->first + pad;
    gpiopad.community = community;
    gpiopad.reg = g->reg + pad / 32;
    gpiopad.bit = pad % 32;

    arch_kmap(community, community, SBREG_PORTSIZE, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);

    padbar = readpad(community + PADBAR);

    if (!padbar || padbar >= SBREG_PORTSIZE - (index + 1) * chip->padsize)
        return gpiopad;

    dw0 = community + padbar + index * chip->padsize;
    value = readpad(dw0);

    if ((value & DW0_PMODE) || (value & DW0_RXDIS) || !(value & DW0_TXDIS))
        return gpiopad;

    gpiopad.dw0 = dw0;

    return gpiopad;

}

void gpio_maskinterrupt(struct gpio_pad *pad)
{

    unsigned long ie = pad->community + chip->gpiie + pad->reg * 4;

    spinlock_acquire(&spinlock);
    writepad(ie, readpad(ie) & ~(1 << pad->bit));
    spinlock_release(&spinlock);

}

void gpio_unmaskinterrupt(struct gpio_pad *pad)
{

    unsigned long is = pad->community + chip->gpiis + pad->reg * 4;
    unsigned long ie = pad->community + chip->gpiie + pad->reg * 4;

    spinlock_acquire(&spinlock);
    writepad(is, 1 << pad->bit);
    writepad(ie, readpad(ie) | (1 << pad->bit));
    spinlock_release(&spinlock);

}

unsigned int gpio_setinterrupt(struct gpio_pad *pad, unsigned int (*routine)(void))
{

    unsigned long is;
    unsigned long ie;
    unsigned long owner;
    unsigned int dw0;
    unsigned int i;

    if (!chip || !pad->dw0)
        return 0;

    is = pad->community + chip->gpiis + pad->reg * 4;
    ie = pad->community + chip->gpiie + pad->reg * 4;
    owner = pad->community + chip->hostswown + pad->reg * 4;
    dw0 = readpad(pad->dw0);

    for (i = 0; i < PADS; i++)
    {

        if (!interrupts[i].routine)
            break;

    }

    if (i == PADS)
        return 0;

    dw0 &= ~(DW0_ROUTES | DW0_RXEVCFG);
    dw0 |= DW0_RXINV;

    writepad(pad->dw0, dw0);
    writepad(owner, readpad(owner) | (1 << pad->bit));
    writepad(is, 1 << pad->bit);

    if (!apic_setlevel(irq, 1))
    {

        debug_fmt(DEBUG_WARNING, __FILE__, __LINE__, "gpio: no apic line for the GPIO interrupt");

        return 0;

    }

    if (!countinterrupts())
    {

        spurious = 0;

        apic_setroutine(irq, handleirq);

    }

    interrupts[i].pad.community = pad->community;
    interrupts[i].pad.dw0 = pad->dw0;
    interrupts[i].pad.reg = pad->reg;
    interrupts[i].pad.bit = pad->bit;
    interrupts[i].routine = routine;

    writepad(ie, readpad(ie) | (1 << pad->bit));

    return 1;

}

void gpio_unsetinterrupt(struct gpio_pad *pad)
{

    stopall(pad);

}

void module_init(void)
{

    unsigned int firmwaresbreg;
    unsigned int firmwareirq;

    chip = findchip();

    if (!chip)
        return;

    firmwaresbreg = acpi_readfield("SBRG").value;
    firmwareirq = acpi_readfield("SGIR").value;
    sbreg = (firmwaresbreg) ? firmwaresbreg : readp2sb();
    irq = (firmwareirq) ? firmwareirq : chip->irq;

    if (!sbreg)
    {

        debug_fmt(DEBUG_WARNING, __FILE__, __LINE__, "gpio: %s without a sideband base, no pads", chip->name);

        chip = 0;

        return;

    }

}

void module_unregister(void)
{

    stopall((void *)0);

}

