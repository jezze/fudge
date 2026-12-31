#include <fudge.h>
#include <kernel.h>
#include <cpu.h>
#include <gdt.h>
#include <idt.h>
#include <arch.h>
#include <modules/cpuid/cpuid.h>
#include <modules/msr/msr.h>
#include <modules/acpi/acpi.h>
#include <modules/apic/apic.h>

#define ROUTINES                        256
#define SHARED                          8
#define ISAIRQS                         16
#define PINS                            0x80
#define ISRSIZE                         16
#define VECTORBASE                      0x60
#define VECTORSYSCALL                   0x80
#define MSR_APIC                        0x1B
#define MSR_APIC_X2APIC                 (1 << 10)
#define MSR_APIC_ENABLE                 (1 << 11)
#define MSR_X2APIC                      0x800
#define MSR_X2APIC_ICR                  0x830
#define IOAPIC_ACTIVELOW                (1 << 13)
#define IOAPIC_LEVEL                    (1 << 15)
#define IOAPIC_MASK                     (1 << 16)
#define IOAPIC_VERSION                  0x01
#define MSIBASE                         0x80
#define MSIS                            16
#define LAPICS                          256
#define LIMIT_POLL                      100000

static struct {unsigned int detected;} lapics[LAPICS];
static struct {unsigned int detected; unsigned int address; unsigned int gsibase;} ioapics[256];
static struct gdt_pointer *gdt = (struct gdt_pointer *)ARCH_GDT_BASE;
static struct idt_pointer *idt = (struct idt_pointer *)ARCH_IDT_BASE;
static void (*routines[ROUTINES][SHARED])(unsigned int gsi);
static unsigned int overrides[PINS];
static unsigned int mmio;
static unsigned int x2apic;
static unsigned long ioapicbase;
static unsigned int redirections[PINS];
static unsigned int modes[PINS];
static struct spinlock spinlock;

static unsigned int getvector(unsigned int index)
{

    return (VECTORBASE + index < VECTORSYSCALL) ? VECTORBASE + index : VECTORBASE + index + 1;

}

static unsigned int hasroutines(unsigned int irq)
{

    unsigned int i;

    for (i = 0; i < SHARED; i++)
    {

        if (routines[irq][i])
            return 1;

    }

    return 0;

}

static void callroutines(unsigned int irq)
{

    unsigned int i;

    for (i = 0; i < SHARED; i++)
    {

        if (routines[irq][i])
            routines[irq][i](irq);

    }

}

static unsigned int addroutine(unsigned int irq, void (*routine)(unsigned int irq))
{

    unsigned int i;

    for (i = 0; i < SHARED; i++)
    {

        if (routines[irq][i] == routine)
            return 1;

    }

    for (i = 0; i < SHARED; i++)
    {

        if (!routines[irq][i])
        {

            routines[irq][i] = routine;

            return 1;

        }

    }

    return 0;

}

static void removeroutine(unsigned int irq, void (*routine)(unsigned int irq))
{

    unsigned int i;

    for (i = 0; i < SHARED; i++)
    {

        if (routines[irq][i] == routine)
            routines[irq][i] = 0;

    }

}

static unsigned int readio(unsigned long base, unsigned int offset)
{

    *(volatile unsigned int *)(base) = offset;

    return *(volatile unsigned int *)(base + 0x10);

}

static void writeio(unsigned long base, unsigned int offset, unsigned int value)
{

    *(volatile unsigned int *)(base) = offset;
    *(volatile unsigned int *)(base + 0x10) = value;

}

static void updatepin(unsigned int pin)
{

    unsigned int value = redirections[pin];

    if (overrides[pin] < PINS)
        value |= modes[overrides[pin]];

    if (!hasroutines(overrides[pin]))
        value |= IOAPIC_MASK;

    spinlock_acquire(&spinlock);
    writeio(ioapicbase, 0x10 + pin * 2, value);
    spinlock_release(&spinlock);

}

static void updateirq(unsigned int irq)
{

    unsigned int pin;

    for (pin = 0; pin < PINS; pin++)
    {

        if (redirections[pin] && overrides[pin] == irq)
            updatepin(pin);

    }

}

void apic_setupisrs(void)
{

    struct acpi_madt *madt = (struct acpi_madt *)acpi_findheader("APIC", 0);

    if (madt)
    {

        unsigned long madttable = (unsigned long)madt + sizeof (struct acpi_madt);
        unsigned long madtend = (unsigned long)madt + madt->base.length;

        while (madttable < madtend)
        {

            struct acpi_madt_entry *entry = (struct acpi_madt_entry *)madttable;

            if (entry->type == 1)
            {

                struct acpi_madt_ioapic *ioapic = (struct acpi_madt_ioapic *)entry;

                if (ioapic->gsibase == 0)
                {

                    unsigned int pins;
                    unsigned int pin;

                    idt_setdescriptor(idt, 0x61, (void (*)(void))((unsigned long)apic_isr + ISRSIZE * 0x01), gdt_getselector(gdt, ARCH_KCODE), IDT_FLAG_PRESENT | IDT_FLAG_TYPEINT);
                    idt_setdescriptor(idt, 0x62, (void (*)(void))((unsigned long)apic_isr + ISRSIZE * 0x02), gdt_getselector(gdt, ARCH_KCODE), IDT_FLAG_PRESENT | IDT_FLAG_TYPEINT);
                    idt_setdescriptor(idt, 0x63, (void (*)(void))((unsigned long)apic_isr + ISRSIZE * 0x03), gdt_getselector(gdt, ARCH_KCODE), IDT_FLAG_PRESENT | IDT_FLAG_TYPEINT);
                    idt_setdescriptor(idt, 0x64, (void (*)(void))((unsigned long)apic_isr + ISRSIZE * 0x04), gdt_getselector(gdt, ARCH_KCODE), IDT_FLAG_PRESENT | IDT_FLAG_TYPEINT);
                    idt_setdescriptor(idt, 0x68, (void (*)(void))((unsigned long)apic_isr + ISRSIZE * 0x08), gdt_getselector(gdt, ARCH_KCODE), IDT_FLAG_PRESENT | IDT_FLAG_TYPEINT);
                    idt_setdescriptor(idt, 0x6A, (void (*)(void))((unsigned long)apic_isr + ISRSIZE * 0x0A), gdt_getselector(gdt, ARCH_KCODE), IDT_FLAG_PRESENT | IDT_FLAG_TYPEINT);
                    idt_setdescriptor(idt, 0x6B, (void (*)(void))((unsigned long)apic_isr + ISRSIZE * 0x0B), gdt_getselector(gdt, ARCH_KCODE), IDT_FLAG_PRESENT | IDT_FLAG_TYPEINT);
                    idt_setdescriptor(idt, 0x6C, (void (*)(void))((unsigned long)apic_isr + ISRSIZE * 0x0C), gdt_getselector(gdt, ARCH_KCODE), IDT_FLAG_PRESENT | IDT_FLAG_TYPEINT);
                    idt_setdescriptor(idt, 0x6E, (void (*)(void))((unsigned long)apic_isr + ISRSIZE * 0x0E), gdt_getselector(gdt, ARCH_KCODE), IDT_FLAG_PRESENT | IDT_FLAG_TYPEINT);
                    idt_setdescriptor(idt, 0x6F, (void (*)(void))((unsigned long)apic_isr + ISRSIZE * 0x0F), gdt_getselector(gdt, ARCH_KCODE), IDT_FLAG_PRESENT | IDT_FLAG_TYPEINT);
                    ioapicbase = ioapic->address;
                    redirections[0x01] = 0x61;
                    redirections[0x02] = 0x62;
                    redirections[0x03] = 0x63;
                    redirections[0x04] = 0x64;
                    redirections[0x08] = 0x68;
                    redirections[0x0A] = 0x6A | IOAPIC_LEVEL;
                    redirections[0x0B] = 0x6B | IOAPIC_LEVEL;
                    redirections[0x0C] = 0x6C;
                    redirections[0x0E] = 0x6E;
                    redirections[0x0F] = 0x6F;

                    pins = ((readio(ioapicbase, IOAPIC_VERSION) >> 16) & 0xFF) + 1;

                    if (pins > PINS)
                        pins = PINS;

                    for (pin = ISAIRQS; pin < pins; pin++)
                    {

                        idt_setdescriptor(idt, getvector(pin), (void (*)(void))((unsigned long)apic_isr + ISRSIZE * pin), gdt_getselector(gdt, ARCH_KCODE), IDT_FLAG_PRESENT | IDT_FLAG_TYPEINT);

                        redirections[pin] = getvector(pin) | IOAPIC_LEVEL | IOAPIC_ACTIVELOW;

                        writeio(ioapicbase, 0x11 + pin * 2, 0);

                    }

                    for (pin = 0; pin < PINS; pin++)
                    {

                        if (redirections[pin])
                            updatepin(pin);

                    }

                }

            }

            madttable += entry->length;

        }

    }

    idt_setdescriptor(idt, 0xFE, apic_test, gdt_getselector(gdt, ARCH_KCODE), IDT_FLAG_PRESENT | IDT_FLAG_TYPEINT);
    idt_setdescriptor(idt, 0xFF, apic_spurious, gdt_getselector(gdt, ARCH_KCODE), IDT_FLAG_PRESENT | IDT_FLAG_TYPEINT);

}

static void detect(void)
{

    struct acpi_madt *madt = (struct acpi_madt *)acpi_findheader("APIC", 0);

    if (madt)
    {

        unsigned long madttable = (unsigned long)madt + sizeof (struct acpi_madt);
        unsigned long madtend = (unsigned long)madt + madt->base.length;

        if (madt->flags & 0x01)
        {

        }

        while (madttable < madtend)
        {

            struct acpi_madt_entry *entry = (struct acpi_madt_entry *)madttable;

            if (entry->type == 0)
            {

                struct acpi_madt_lapic *lapic = (struct acpi_madt_lapic *)entry;

                if ((lapic->flags & 0x01) || (lapic->flags & 0x02))
                {

                    lapics[lapic->id].detected = 1;

                }

            }

            if (entry->type == 1)
            {

                struct acpi_madt_ioapic *ioapic = (struct acpi_madt_ioapic *)entry;

                ioapics[ioapic->id].detected = 1;
                ioapics[ioapic->id].address = ioapic->address;
                ioapics[ioapic->id].gsibase = ioapic->gsibase;

            }

            if (entry->type == 2)
            {

                struct acpi_madt_ioapic_iso *override = (struct acpi_madt_ioapic_iso *)entry;

                if (override->gsi < ISAIRQS)
                    overrides[override->gsi] = override->irq;

            }

            if (entry->type == 4)
            {

            }

            if (entry->type == 9)
            {

                struct acpi_madt_x2apic *lapic = (struct acpi_madt_x2apic *)entry;

                if (((lapic->flags & 0x01) || (lapic->flags & 0x02)) && lapic->id < LAPICS && (x2apic || lapic->id < 0xFF))
                    lapics[lapic->id].detected = 1;

            }

            madttable += entry->length;

        }

    }

}

static unsigned int apic_ind(unsigned long reg)
{

    if (x2apic)
    {

        struct msr_data data;

        msr_get(MSR_X2APIC + (reg >> 4), &data);

        return data.eax;

    }

    else
    {

        volatile unsigned int *address = (volatile unsigned int *)(mmio + reg);

        return *address;

    }

}

static void apic_outd(unsigned long reg, unsigned int value)
{

    if (x2apic)
    {

        struct msr_data data;

        data.eax = value;
        data.edx = 0;

        msr_set(MSR_X2APIC + (reg >> 4), &data);

    }

    else
    {

        volatile unsigned int *address = (volatile unsigned int *)(mmio + reg);

        *address = value;

    }

}

static void enablex2apic(void)
{

    struct msr_data data;

    msr_get(MSR_APIC, &data);

    if (data.eax & MSR_APIC_X2APIC)
        return;

    data.eax |= MSR_APIC_ENABLE;

    msr_set(MSR_APIC, &data);

    data.eax |= MSR_APIC_X2APIC;

    msr_set(MSR_APIC, &data);

}

static void setuplocal(unsigned int lint0, unsigned int lint1)
{

    unsigned int maxlvt;

    if (x2apic)
        enablex2apic();

    maxlvt = (apic_ind(APIC_REG_VERSION) >> 16) & 0xFF;

    apic_outd(APIC_REG_TPR, 0x00000000);

    if (!x2apic)
    {

        apic_outd(APIC_REG_LDR, 0x00000000);
        apic_outd(APIC_REG_DFR, 0xFFFFFFFF);

    }

    apic_outd(APIC_REG_SV, (1 << 8) | 0xFF);

    if (maxlvt >= 6)
        apic_outd(APIC_REG_LVTCMCI, 0x00010000);

    apic_outd(APIC_REG_LVTTIMER, 0x00010000);

    if (maxlvt >= 4)
        apic_outd(APIC_REG_LVTPERF, 0x00010000);

    apic_outd(APIC_REG_LVTLINT0, lint0);
    apic_outd(APIC_REG_LVTLINT1, lint1);
    apic_outd(APIC_REG_LVTERROR, 0x00010000);

}

unsigned int apic_checklapic(unsigned int id)
{

    return lapics[id].detected;

}

unsigned int apic_getid(void)
{

    return (x2apic) ? apic_ind(APIC_REG_ID) : apic_ind(APIC_REG_ID) >> 24;

}

unsigned short apic_interrupt(struct cpu_general *general, unsigned long index, struct cpu_interrupt *interrupt)
{

    unsigned int gsi = (index < PINS) ? overrides[index] : index;

    if (gsi < ROUTINES)
        callroutines(gsi);

    apic_outd(APIC_REG_EOI, 0);

    return arch_resume(general, interrupt);

}

unsigned short apic_interruptnone(struct cpu_general *general, struct cpu_interrupt *interrupt)
{

    apic_outd(APIC_REG_EOI, 0);

    return arch_resume(general, interrupt);

}

unsigned int apic_setlevel(unsigned int irq, unsigned int activelow)
{

    if (irq >= PINS)
        return 0;

    modes[irq] = IOAPIC_LEVEL | ((activelow) ? IOAPIC_ACTIVELOW : 0);

    updateirq(irq);

    return 1;

}

unsigned int apic_setroutine(unsigned int irq, void (*routine)(unsigned int irq))
{

    if (irq >= ROUTINES || !addroutine(irq, routine))
        return 0;

    updateirq(irq);

    return 1;

}

unsigned int apic_setmsiroutine(void (*routine)(unsigned int irq))
{

    if (mmio)
    {

        unsigned int irq;

        for (irq = MSIBASE; irq < MSIBASE + MSIS; irq++)
        {

            if (!hasroutines(irq))
            {

                idt_setdescriptor(idt, getvector(irq), (void (*)(void))((unsigned long)apic_isr + ISRSIZE * irq), gdt_getselector(gdt, ARCH_KCODE), IDT_FLAG_PRESENT | IDT_FLAG_TYPEINT);

                addroutine(irq, routine);

                return irq;

            }

        }

    }

    return 0;

}

unsigned int apic_getmsiaddress(void)
{

    return 0xFEE00000 | (apic_getid() << 12);

}

unsigned int apic_getmsidata(unsigned int irq)
{

    return getvector(irq);

}

unsigned int apic_unsetroutine(unsigned int irq, void (*routine)(unsigned int irq))
{

    if (irq >= ROUTINES)
        return 0;

    removeroutine(irq, routine);
    updateirq(irq);

    return 1;

}

void apic_setup_ap(void)
{

    setuplocal(0x00010000, 0x00010000);

}

void apic_setup_bp(void)
{

    setuplocal(0x00000700, 0x00000400);

}

void apic_sendint(unsigned int id, unsigned int value)
{

    if (x2apic)
    {

        struct msr_data data;

        data.eax = value;
        data.edx = id;

        msr_set(MSR_X2APIC_ICR, &data);

    }

    else
    {

        unsigned int i;

        apic_outd(APIC_REG_ICR1, id << 24);
        apic_outd(APIC_REG_ICR0, value);

        for (i = 0; i < LIMIT_POLL && (apic_ind(APIC_REG_ICR0) & APIC_REG_ICR_STATUS_PENDING); i++);

    }

}

void module_init(void)
{

    if (!cpuid_exist())
        return;

    if (msr_exist())
    {

        struct cpuid_data data;
        struct msr_data msrdata;
        unsigned int i;

        cpuid_getdata(CPUID_FEATURES0, &data);

        for (i = 0; i < PINS; i++)
            overrides[i] = i;

        if ((data.edx & CPUID_FEATURES01_APIC))
        {

            msr_get(MSR_APIC, &msrdata);

            mmio = (msrdata.eax & 0xFFFFF000);
            x2apic = (data.ecx & CPUID_FEATURES00_2XAPIC) || (msrdata.eax & MSR_APIC_X2APIC);

            if (x2apic)
                enablex2apic();

            arch_kmap(0xFEC00000, 0xFEC00000, 0x400000, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);
            detect();

        }

    }

}

