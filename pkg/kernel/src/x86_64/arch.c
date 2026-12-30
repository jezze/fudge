#include <fudge.h>
#include <kernel.h>
#include <kernel/src/x86/udebug.h>
#include "cpu.h"
#include "gdt.h"
#include "idt.h"
#include "tss.h"
#include "isr.h"
#include "mmu.h"
#include <kernel/src/x86/pic.h>
#include "arch.h"

#define RAMRANGES                       64

struct ramrange
{

    unsigned long start;
    unsigned long end;

};

static struct ramrange ram[RAMRANGES];
static unsigned int nram;
static struct gdt_pointer *gdt = (struct gdt_pointer *)ARCH_GDT_BASE;
static struct idt_pointer *idt = (struct idt_pointer *)ARCH_IDT_BASE;
static struct tss_pointer *tss = (struct tss_pointer *)ARCH_TSS_BASE;
static struct gdt_descriptor gdtdescriptors[ARCH_GDT_DESCRIPTORS];
static struct idt_descriptor idtdescriptors[ARCH_IDT_DESCRIPTORS];
static struct tss_descriptor tssdescriptors[ARCH_TSS_DESCRIPTORS];
static struct cpu_general registers[POOL_TASKS];
static unsigned long flags[POOL_TASKS];
static unsigned char fpustates[POOL_TASKS * ARCH_FPUSTATESIZE + 16];

static unsigned long createtable(unsigned long directory, unsigned long mmap)
{

    struct mmap_header *header = (struct mmap_header *)mmap;
    unsigned int size = (directory == ARCH_MMU_KERNELBASE) ? ARCH_MMU_KERNELSIZE : ARCH_MMU_TASKSIZE;
    unsigned long taddress = directory + MMU_TABLESIZE + header->ntables * MMU_TABLESIZE;

    if (taddress + MMU_TABLESIZE > directory + size)
        return 0;

    buffer_clear((void *)taddress, MMU_TABLESIZE);

    header->ntables++;

    return taddress;

}

static unsigned int maptables(unsigned long directory, unsigned long mmap, unsigned long vaddress, unsigned int level, unsigned int flags)
{

    unsigned int i;

    for (i = MMU_LEVELS - 1; i >= level; i--)
    {

        if (!mmu_gettable(directory, vaddress, i))
        {

            unsigned long taddress = createtable(directory, mmap);

            if (!taddress)
                return 0;

            mmu_settable(directory, vaddress, i, taddress, MMU_TFLAG_PRESENT | MMU_TFLAG_WRITEABLE | MMU_TFLAG_USERMODE);

        }

    }

    return 1;

}

static unsigned int map(unsigned long directory, unsigned long mmap, unsigned long vaddress, unsigned long paddress, unsigned int flags)
{

    if (!maptables(directory, mmap, vaddress, 1, flags))
        return 0;

    mmu_setpage(directory, vaddress, paddress, mmu_pflags(flags));

    return 1;

}

static unsigned int maprange(unsigned long directory, unsigned long mmap, unsigned long vaddress, unsigned long paddress, unsigned int size, unsigned int flags)
{

    unsigned long offset = vaddress & (MMU_PAGESIZE - 1);
    unsigned int i;

    for (i = 0; i < offset + size; i += MMU_PAGESIZE)
    {

        if (!map(directory, mmap, vaddress - offset + i, paddress + i, flags))
            return 0;

    }

    return 1;

}

static unsigned int mapentry(unsigned long directory, unsigned long mmap, struct mmap_entry *entry)
{

    return maprange(directory, mmap, entry->vaddress, entry->paddress, entry->size, entry->flags);

}

static unsigned int maplarge(unsigned long directory, unsigned long mmap, unsigned long address, unsigned int flags)
{

    if (!maptables(directory, mmap, address, 2, flags))
        return 0;

    mmu_settable(directory, address, 1, address, mmu_tflags(flags) | MMU_TFLAG_LARGEPAGE);

    return 1;

}

static unsigned int mapmem(unsigned long directory, unsigned long vaddress, struct mmap_entry *entry)
{

    unsigned long paddress = memsrv_getpage(entry, vaddress);

    return paddress && map(directory, KERNEL_VMMAP, vaddress & ~(unsigned long)MMU_PAGEMASK, paddress, entry->flags);

}

static unsigned int copytable(unsigned long directory, unsigned long mmap, unsigned long vaddress)
{

    unsigned long table = mmu_gettable(ARCH_MMU_KERNELBASE, vaddress, 1);

    if (!(table & MMU_TFLAG_PRESENT) || (mmu_gettable(directory, vaddress, 1) & MMU_TFLAG_PRESENT))
        return 0;

    if (!maptables(directory, mmap, vaddress, 2, 0))
        return 0;

    mmu_settable(directory, vaddress, 1, table, table);

    return 1;

}

static void unmap(unsigned long vaddress, unsigned int size)
{

    unsigned long directory = cpu_getcr3();
    unsigned int i;

    for (i = 0; i < size; i += MMU_PAGESIZE)
        mmu_setpage(directory, vaddress + i, 0, 0);

    cpu_setcr3(directory);

}

static void *getfpustate(unsigned int itask)
{

    return (void *)((((unsigned long)fpustates + 15) & ~15UL) + itask * ARCH_FPUSTATESIZE);

}

static void resetfpustate(unsigned int itask)
{

    unsigned char *state = getfpustate(itask);

    buffer_clear(state, ARCH_FPUSTATESIZE);

    *(unsigned short *)(state + 0) = 0x037F;
    *(unsigned int *)(state + 24) = 0x1F80;

}

static void resettask(unsigned int itask)
{

    buffer_clear(&registers[itask], sizeof (struct cpu_general));
    resetfpustate(itask);

    flags[itask] = CPU_FLAGS_IF;

}

static unsigned int createtask(unsigned int iparent, unsigned long base, unsigned int id)
{

    unsigned int ntask = pool_alloctask();

    if (ntask)
    {

        unsigned long mmap = ARCH_MMAP_BASE + MMAP_SIZE * ntask;
        unsigned long directory = ARCH_MMU_TASKBASE + ARCH_MMU_TASKSIZE * ntask;
        struct mmap_header *header = (struct mmap_header *)mmap;
        unsigned int inode = kernel_loadtask(pool_gettask(ntask), base, id, mmap);

        if (inode)
        {

            unsigned long vaddress;

            buffer_clear((void *)directory, MMU_TABLESIZE);

            for (vaddress = 0; vaddress < ARCH_MMU_LIMIT; vaddress += MMU_PAGESIZE * MMU_ENTRIES)
                copytable(directory, mmap, vaddress);

            mapentry(directory, mmap, mmap_alloc(header, MMAP_TYPE_NORMAL, mmap, KERNEL_VMMAP, MMAP_SIZE, MMAP_FLAG_WRITEABLE));
            resettask(ntask);
            kernel_starttask(pool_gettask(ntask), pool_gettask(iparent));

            return inode;

        }

        pool_freetask(ntask);

    }

    return 0;

}

static unsigned int spawn(unsigned int itask, void *stack)
{

    struct {void *caller; unsigned int target; unsigned int id;} *args = stack;
    unsigned long base = memsrv_getbase(args->target, args->id);
    unsigned int inode = (base) ? createtask(itask, base, args->id) : 0;

    if (!inode)
        debug_fmt(DEBUG_ERROR, __FILE__, __LINE__, "spawn failed");

    return inode;

}

static void schedule(struct cpu_general *general, struct cpu_interrupt *interrupt)
{

    struct core *core = schedule_getcore();

    if (core->itask)
    {

        struct task *task = pool_gettask(core->itask);

        buffer_copy(&registers[core->itask], general, sizeof (struct cpu_general));

        if (!(cpu_getcr0() & CPU_CR0_TS))
            cpu_fxsave(getfpustate(core->itask));

        flags[core->itask] = interrupt->rflags.value;
        task->thread.ip = interrupt->rip.value;
        task->thread.sp = interrupt->rsp.value;

    }

    schedule_switch(core, arch_getcounter());

    if (core->itask)
    {

        struct task *task = pool_gettask(core->itask);

        buffer_copy(general, &registers[core->itask], sizeof (struct cpu_general));
        cpu_setcr0(cpu_getcr0() | CPU_CR0_TS);

        interrupt->cs.value = gdt_getselector(gdt, ARCH_UCODE);
        interrupt->ss.value = gdt_getselector(gdt, ARCH_UDATA);
        interrupt->rflags.value = flags[core->itask] | CPU_FLAGS_IF;
        interrupt->rip.value = task->thread.ip;
        interrupt->rsp.value = task->thread.sp;

        cpu_setcr3(ARCH_MMU_TASKBASE + ARCH_MMU_TASKSIZE * core->itask);

    }

    else
    {

        interrupt->cs.value = gdt_getselector(gdt, ARCH_KCODE);
        interrupt->ss.value = gdt_getselector(gdt, ARCH_KDATA);
        interrupt->rip.value = (unsigned long)cpu_halt;
        interrupt->rsp.value = (unsigned long)(interrupt + 1);

        cpu_setcr3(ARCH_MMU_KERNELBASE);

    }

}

static void debugpagefault(unsigned long error)
{

    if (error & MMU_EFLAG_PRESENT)
        debug_fmt(DEBUG_NONE, __FILE__, __LINE__, "Page protection");
    else
        debug_fmt(DEBUG_NONE, __FILE__, __LINE__, "Non-present page");

    if (error & MMU_EFLAG_RW)
        debug_fmt(DEBUG_NONE, __FILE__, __LINE__, "Write access violation");
    else
        debug_fmt(DEBUG_NONE, __FILE__, __LINE__, "Read access violation");

    if (error & MMU_EFLAG_USER)
        debug_fmt(DEBUG_NONE, __FILE__, __LINE__, "Ring 3");
    else
        debug_fmt(DEBUG_NONE, __FILE__, __LINE__, "Ring 0");

    if (error & MMU_EFLAG_RESERVED)
        debug_fmt(DEBUG_NONE, __FILE__, __LINE__, "Reserved");

    if (error & MMU_EFLAG_INSTRUCTION)
        debug_fmt(DEBUG_NONE, __FILE__, __LINE__, "No-Execute");

    if (error & MMU_EFLAG_PROTECTIONKEY)
        debug_fmt(DEBUG_NONE, __FILE__, __LINE__, "Protection key");

    if (error & MMU_EFLAG_SHADOWSTACK)
        debug_fmt(DEBUG_NONE, __FILE__, __LINE__, "Shadow stack");

    if (error & MMU_EFLAG_SGX)
        debug_fmt(DEBUG_NONE, __FILE__, __LINE__, "SGX violation");

}

static void debugselector(unsigned long error)
{

    unsigned int external = (error & 0x01);
    unsigned int idt = ((error >> 1) & 0x01);
    unsigned int ti = ((error >> 2) & 0x01);
    unsigned int index = ((error >> 3) & 0x1FFF);

    if (external)
        debug_fmt(DEBUG_NONE, __FILE__, __LINE__, "External");
    else
        debug_fmt(DEBUG_NONE, __FILE__, __LINE__, "Internal");

    if (ti)
        debug_fmt(DEBUG_NONE, __FILE__, __LINE__, "LDT: %u", &index);
    else if (idt)
        debug_fmt(DEBUG_NONE, __FILE__, __LINE__, "IDT: %u", &index);
    else
        debug_fmt(DEBUG_NONE, __FILE__, __LINE__, "GDT: %u", &index);

}

void arch_addram(unsigned long address, unsigned long size)
{

    if (nram < RAMRANGES && size)
    {

        ram[nram].start = address;
        ram[nram].end = address + size;
        nram++;

    }

}

unsigned int arch_getcounter(void)
{

    return cpu_getcounter() >> ARCH_COUNTERSHIFT;

}

static unsigned int checkpages(unsigned long paddress, unsigned long vaddress, unsigned int size, unsigned int flags)
{

    unsigned long offset = vaddress & (MMU_PAGESIZE - 1);
    unsigned int i;

    for (i = 0; i < offset + size; i += MMU_PAGESIZE)
    {

        unsigned long page = vaddress - offset + i;
        unsigned long table = mmu_gettable(ARCH_MMU_KERNELBASE, page, 1);
        unsigned long entry = (table & MMU_TFLAG_PRESENT) && !(table & MMU_TFLAG_LARGEPAGE) ? mmu_getpage(ARCH_MMU_KERNELBASE, page) : 0;
        unsigned int high = page >> 32;
        unsigned int low = page;

        if (table & MMU_TFLAG_LARGEPAGE)
        {

            debug_fmt(DEBUG_ERROR, __FILE__, __LINE__, "kmap 0x%H8u%H8u is inside a large page, not mapped", &high, &low);

            return 0;

        }

        if ((entry & MMU_PFLAG_PRESENT) && ((entry & MMU_ADDRESSMASK) != ((paddress - offset + i) & MMU_ADDRESSMASK) || (entry & MMU_PAGEMASK & ~(MMU_PFLAG_ACCESSED | MMU_PFLAG_DIRTY)) != mmu_pflags(flags)))
            debug_fmt(DEBUG_WARNING, __FILE__, __LINE__, "kmap 0x%H8u%H8u is already mapped differently", &high, &low);

    }

    return 1;

}

void arch_kmap(unsigned long paddress, unsigned long vaddress, unsigned int size, unsigned int flags)
{

    if (checkpages(paddress, vaddress, size, flags))
        mapentry(ARCH_MMU_KERNELBASE, ARCH_MMAP_BASE, mmap_alloc((struct mmap_header *)ARCH_MMAP_BASE, MMAP_TYPE_NORMAL, paddress, vaddress, size, flags));

}

unsigned long arch_mapdevice(unsigned long paddress, unsigned int size, unsigned int flags)
{

    struct mmap_header *header = (struct mmap_header *)ARCH_MMAP_BASE;
    struct mmap_entry *entry = mmap_findphysical(header, KERNEL_VWINDOW, KERNEL_VWINDOWEND, paddress, size, flags);
    unsigned long vaddress = (entry) ? entry->vaddress : mmap_findgap(header, KERNEL_VWINDOW, KERNEL_VWINDOWEND, size);

    if (!entry && vaddress)
        arch_kmap(paddress, vaddress, size, flags);

    return vaddress;

}

unsigned short arch_resume(struct cpu_general *general, struct cpu_interrupt *interrupt)
{

    schedule(general, interrupt);

    return interrupt->ss.value;

}

static unsigned short fault(struct cpu_general *general, struct cpu_interrupt *interrupt)
{

    struct core *core = schedule_getcore();

    if (core->itask && interrupt->cs.value == gdt_getselector(gdt, ARCH_UCODE))
    {

        task_signal(pool_gettask(core->itask), TASK_SIGNAL_KILL);

        return arch_resume(general, interrupt);

    }

    debug_fmt(DEBUG_CRITICAL, __FILE__, __LINE__, "Kernel fault");

    for (;;);

}

void arch_leave(void)
{

    struct cpu_general general;
    struct cpu_interrupt interrupt;

    buffer_clear(&general, sizeof (struct cpu_general));
    buffer_clear(&interrupt, sizeof (struct cpu_interrupt));

    interrupt.rflags.value = cpu_getrflags() | CPU_FLAGS_IF;

    schedule(&general, &interrupt);
    cpu_leave(&general, &interrupt);

}

unsigned short arch_zero(struct cpu_general *general, struct cpu_interrupt *interrupt)
{

    debug_fmt(DEBUG_ERROR, __FILE__, __LINE__, "#DE");

    return fault(general, interrupt);

}

unsigned short arch_debug(struct cpu_general *general, struct cpu_interrupt *interrupt)
{

    debug_fmt(DEBUG_INFO, __FILE__, __LINE__, "#DB");

    return arch_resume(general, interrupt);

}

unsigned short arch_nmi(struct cpu_general *general, struct cpu_interrupt *interrupt)
{

    debug_fmt(DEBUG_INFO, __FILE__, __LINE__, "Non-maskable interrupt");

    return arch_resume(general, interrupt);

}

unsigned short arch_breakpoint(struct cpu_general *general, struct cpu_interrupt *interrupt)
{

    debug_fmt(DEBUG_INFO, __FILE__, __LINE__, "#BP");

    return arch_resume(general, interrupt);

}

unsigned short arch_overflow(struct cpu_general *general, struct cpu_interrupt *interrupt)
{

    debug_fmt(DEBUG_INFO, __FILE__, __LINE__, "#OF");

    return fault(general, interrupt);

}

unsigned short arch_bound(struct cpu_general *general, struct cpu_interrupt *interrupt)
{

    debug_fmt(DEBUG_ERROR, __FILE__, __LINE__, "#BR");

    return fault(general, interrupt);

}

unsigned short arch_opcode(struct cpu_general *general, struct cpu_interrupt *interrupt)
{

    debug_fmt(DEBUG_ERROR, __FILE__, __LINE__, "#UD");

    return fault(general, interrupt);

}

unsigned short arch_device(struct cpu_general *general, struct cpu_interrupt *interrupt)
{

    struct core *core = schedule_getcore();

    if (core->itask && interrupt->cs.value == gdt_getselector(gdt, ARCH_UCODE))
    {

        cpu_setcr0(cpu_getcr0() & ~CPU_CR0_TS);
        cpu_fxrstor(getfpustate(core->itask));

        return interrupt->ss.value;

    }

    debug_fmt(DEBUG_ERROR, __FILE__, __LINE__, "#NM");

    return fault(general, interrupt);

}

unsigned short arch_doublefault(struct cpu_general *general, unsigned long zero, struct cpu_interrupt *interrupt)
{

    debug_fmt(DEBUG_ERROR, __FILE__, __LINE__, "#DF %u", &zero);

    return fault(general, interrupt);

}

unsigned short arch_tss(struct cpu_general *general, unsigned long error, struct cpu_interrupt *interrupt)
{

    debug_fmt(DEBUG_ERROR, __FILE__, __LINE__, "#TS %u", &error);
    debugselector(error);

    return fault(general, interrupt);

}

unsigned short arch_segment(struct cpu_general *general, unsigned long error, struct cpu_interrupt *interrupt)
{

    debug_fmt(DEBUG_ERROR, __FILE__, __LINE__, "#NP %u", &error);
    debugselector(error);

    return fault(general, interrupt);

}

unsigned short arch_stack(struct cpu_general *general, unsigned long error, struct cpu_interrupt *interrupt)
{

    debug_fmt(DEBUG_ERROR, __FILE__, __LINE__, "#SS %u", &error);
    debugselector(error);

    return fault(general, interrupt);

}

unsigned short arch_generalfault(struct cpu_general *general, unsigned long error, struct cpu_interrupt *interrupt)
{

    debug_fmt(DEBUG_ERROR, __FILE__, __LINE__, "#GP %u", &error);
    debugselector(error);

    return fault(general, interrupt);

}

unsigned short arch_pagefault(struct cpu_general *general, unsigned long error, struct cpu_interrupt *interrupt)
{

    unsigned long vaddress = cpu_getcr2();
    unsigned int found = 0;

    if (!(error & MMU_EFLAG_PRESENT))
    {

        unsigned long directory = cpu_getcr3();

        if (directory != ARCH_MMU_KERNELBASE)
        {

            struct mmap_entry *entry = mmap_find((struct mmap_header *)KERNEL_VMMAP, vaddress);

            if (entry)
                found = (entry->type == MMAP_TYPE_MEM) ? mapmem(directory, vaddress, entry) : mapentry(directory, KERNEL_VMMAP, entry);

        }

        if (!found)
            found = copytable(directory, KERNEL_VMMAP, vaddress);

    }

    if (!found)
    {

        unsigned int high = vaddress >> 32;
        unsigned int low = vaddress;

        debug_fmt(DEBUG_CRITICAL, __FILE__, __LINE__, "#PF %u 0x%H8u%H8u", &error, &high, &low);
        debugpagefault(error);

        return fault(general, interrupt);

    }

    return interrupt->ss.value;

}

unsigned short arch_syscall(struct cpu_general *general, struct cpu_interrupt *interrupt)
{

    struct core *core = schedule_getcore();

    general->rax.value = abi_call(general->rax.value, core->itask, interrupt->rsp.reference);

    return (schedule_continue(core)) ? interrupt->ss.value : arch_resume(general, interrupt);

}

static void configuregdt(void)
{

    gdt_init(gdt, ARCH_GDT_DESCRIPTORS, gdtdescriptors);
    gdt_setdescriptor(gdt, ARCH_KCODE, 0x00000000, 0xFFFFFFFF, GDT_ACCESS_PRESENT | GDT_ACCESS_ALWAYS1 | GDT_ACCESS_RW | GDT_ACCESS_EXECUTE, GDT_FLAG_GRANULARITY | GDT_FLAG_64BIT);
    gdt_setdescriptor(gdt, ARCH_KDATA, 0x00000000, 0xFFFFFFFF, GDT_ACCESS_PRESENT | GDT_ACCESS_ALWAYS1 | GDT_ACCESS_RW, GDT_FLAG_GRANULARITY | GDT_FLAG_32BIT);
    gdt_setdescriptor(gdt, ARCH_UCODE, 0x00000000, 0xFFFFFFFF, GDT_ACCESS_PRESENT | GDT_ACCESS_RING3 | GDT_ACCESS_ALWAYS1 | GDT_ACCESS_RW | GDT_ACCESS_EXECUTE, GDT_FLAG_GRANULARITY | GDT_FLAG_64BIT);
    gdt_setdescriptor(gdt, ARCH_UDATA, 0x00000000, 0xFFFFFFFF, GDT_ACCESS_PRESENT | GDT_ACCESS_RING3 | GDT_ACCESS_ALWAYS1 | GDT_ACCESS_RW, GDT_FLAG_GRANULARITY | GDT_FLAG_32BIT);
    cpu_setgdt(gdt, gdt_getselector(gdt, ARCH_KCODE), gdt_getselector(gdt, ARCH_KDATA));

}

static void configureidt(void)
{

    unsigned short selector = gdt_getselector(gdt, ARCH_KCODE);

    idt_init(idt, ARCH_IDT_DESCRIPTORS, idtdescriptors);
    idt_setdescriptor(idt, 0x00, isr_zero, selector, IDT_FLAG_PRESENT | IDT_FLAG_TYPE64INT);
    idt_setdescriptor(idt, 0x01, isr_debug, selector, IDT_FLAG_PRESENT | IDT_FLAG_TYPE64INT);
    idt_setdescriptor(idt, 0x02, isr_nmi, selector, IDT_FLAG_PRESENT | IDT_FLAG_TYPE64INT);
    idt_setdescriptor(idt, 0x03, isr_breakpoint, selector, IDT_FLAG_PRESENT | IDT_FLAG_TYPE64INT | IDT_FLAG_RING3);
    idt_setdescriptor(idt, 0x04, isr_overflow, selector, IDT_FLAG_PRESENT | IDT_FLAG_TYPE64INT);
    idt_setdescriptor(idt, 0x05, isr_bound, selector, IDT_FLAG_PRESENT | IDT_FLAG_TYPE64INT);
    idt_setdescriptor(idt, 0x06, isr_opcode, selector, IDT_FLAG_PRESENT | IDT_FLAG_TYPE64INT);
    idt_setdescriptor(idt, 0x07, isr_device, selector, IDT_FLAG_PRESENT | IDT_FLAG_TYPE64INT);
    idt_setdescriptor(idt, 0x08, isr_doublefault, selector, IDT_FLAG_PRESENT | IDT_FLAG_TYPE64INT);
    idt_setdescriptor(idt, 0x0A, isr_tss, selector, IDT_FLAG_PRESENT | IDT_FLAG_TYPE64INT);
    idt_setdescriptor(idt, 0x0B, isr_segment, selector, IDT_FLAG_PRESENT | IDT_FLAG_TYPE64INT);
    idt_setdescriptor(idt, 0x0C, isr_stack, selector, IDT_FLAG_PRESENT | IDT_FLAG_TYPE64INT);
    idt_setdescriptor(idt, 0x0D, isr_generalfault, selector, IDT_FLAG_PRESENT | IDT_FLAG_TYPE64INT);
    idt_setdescriptor(idt, 0x0E, isr_pagefault, selector, IDT_FLAG_PRESENT | IDT_FLAG_TYPE64INT);
    idt_setdescriptor(idt, 0x80, isr_syscall, selector, IDT_FLAG_PRESENT | IDT_FLAG_TYPE64INT | IDT_FLAG_RING3);
    cpu_setidt(idt);

}

static void configuretss(void)
{

    unsigned int i;

    tss_init(tss, ARCH_TSS_DESCRIPTORS, tssdescriptors);

    for (i = 0; i < ARCH_TSS_DESCRIPTORS; i++)
    {

        tss_setdescriptor(tss, i, ARCH_KERNEL_STACKBASE + KERNEL_STACKSIZE + KERNEL_STACKSIZE * i);
        gdt_setdescriptor(gdt, ARCH_TSS + i * 2, (unsigned long)&tssdescriptors[i], sizeof (struct tss_descriptor) - 1, GDT_ACCESS_PRESENT | GDT_ACCESS_EXECUTE | GDT_ACCESS_ACCESSED, 0);

    }

    cpu_settss(gdt_getselector(gdt, ARCH_TSS));

}

static void setupmmap(void)
{

    mmap_initheader((struct mmap_header *)ARCH_MMAP_BASE);
    arch_kmap(ARCH_GDT_BASE, ARCH_GDT_BASE, 0x00001000, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);
    arch_kmap(ARCH_IDT_BASE, ARCH_IDT_BASE, 0x00001000, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);
    arch_kmap(ARCH_TSS_BASE, ARCH_TSS_BASE, 0x00001000, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);
    arch_kmap(0x000B8000, 0x000B8000, 0x00002000, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);
    arch_kmap(ARCH_KERNEL_CODEBASE, ARCH_KERNEL_CODEBASE, ARCH_KERNEL_CODESIZE, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);
    arch_kmap(ARCH_KERNEL_STACKBASE, ARCH_KERNEL_STACKBASE, ARCH_KERNEL_STACKSIZE, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);
    arch_kmap(ARCH_MMAP_BASE, ARCH_MMAP_BASE, ARCH_MMAP_SIZE, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);
    arch_kmap(ARCH_FIRMWARE_BASE, ARCH_FIRMWARE_BASE, ARCH_FIRMWARE_SIZE, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);
    arch_kmap(ARCH_MMU_KERNELBASE, ARCH_MMU_KERNELBASE, ARCH_MMU_KERNELSIZE, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);
    arch_kmap(ARCH_MMU_TASKBASE, ARCH_MMU_TASKBASE, ARCH_MMU_TASKSIZE * POOL_TASKS, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);
    arch_kmap(ARCH_BOARD_BASE, ARCH_BOARD_BASE, ARCH_BOARD_SIZE, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);
    arch_kmap(ARCH_BOARD_BASE, BOARD_VBASE, ARCH_BOARD_SIZE, MMAP_FLAG_GLOBAL | MMAP_FLAG_USERMODE);
    arch_kmap(ARCH_PAGEPOOL_BASE, ARCH_PAGEPOOL_BASE, ARCH_PAGEPOOL_SIZE, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);

}

static unsigned long alignup(unsigned long address)
{

    return (address + MMU_LARGEPAGESIZE - 1) & ~(unsigned long)(MMU_LARGEPAGESIZE - 1);

}

static unsigned long aligndown(unsigned long address)
{

    return address & ~(unsigned long)(MMU_LARGEPAGESIZE - 1);

}

static void addmemory(unsigned long start, unsigned long end)
{

    unsigned int i;

    for (i = 0; i < nram; i++)
    {

        unsigned long low = alignup((ram[i].start > start) ? ram[i].start : start);
        unsigned long high = aligndown((ram[i].end < end) ? ram[i].end : end);
        unsigned long address;

        if (low >= high)
            continue;

        for (address = low; address < high; address += MMU_LARGEPAGESIZE)
        {

            if (!maplarge(ARCH_MMU_KERNELBASE, ARCH_MMAP_BASE, address, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE))
                return;

        }

        memsrv_addmemory(low, high - low);

    }

}

static void setupmem(void)
{

    unsigned long start = alignup(ARCH_FIXED);
    unsigned long end = aligndown(PAGE_VBASE);

    memsrv_setup(start, end, unmap);
    addmemory(start, ARCH_USER_BASE);
    addmemory(alignup(ARCH_END), end);

}

static void stop(char *message)
{

    debug_fmt(DEBUG_CRITICAL, __FILE__, __LINE__, "%s", message);
    cpu_halt();

}

void arch_setup1(unsigned int ramkb)
{

    unsigned int needkb = ARCH_END / 1024;

    udebug_setup();

    if (ARCH_FIXED > ARCH_USER_BASE)
        stop("The fixed part overlaps the user window");

    if (ARCH_END > PAGE_VBASE)
        stop("The chunk overlaps the task virtual addresses");

    if (ramkb && ramkb < needkb)
    {

        debug_fmt(DEBUG_CRITICAL, __FILE__, __LINE__, "Not enough memory: %uKB found, %uKB needed", &ramkb, &needkb);
        cpu_halt();

    }

    buffer_clear((void *)ARCH_MMU_KERNELBASE, MMU_TABLESIZE);
    buffer_clear((void *)ARCH_FIRMWARE_BASE, ARCH_FIRMWARE_SIZE);
    setupmmap();
    schedule_setup();
    abi_setup();
    abi_setcallback(0x03, spawn);

}

void arch_setup2(void)
{

    cpu_setcr3(ARCH_MMU_KERNELBASE);
    configuregdt();
    configureidt();
    configuretss();
    pic_init();
    node_setup();
    link_setup();
    pool_setup();
    board_setup(ARCH_BOARD_BASE);
    page_setup(ARCH_PAGEPOOL_BASE);
    namesrv_setup();
    kernel_setup();
    setupmem();

}

void arch_runinit(unsigned long address)
{

    struct core *core = schedule_getcore();
    unsigned int target = createtask(0, address, 0);

    if (core)
        core_register(core);

    if (target)
    {

        node_place(0, target, MESSAGE_TYPE_MAIN, 0, 0);
        arch_leave();

    }

    else
    {

        debug_fmt(DEBUG_ERROR, __FILE__, __LINE__, "spawn failed");

    }

}

