#include <fudge.h>
#include <kernel.h>
#include "udebug.h"
#include "cpu.h"
#include "trap.h"
#include "mmu.h"
#include "arch.h"

static struct cpu_general registers[POOL_TASKS];
static unsigned int flags[POOL_TASKS];
static void (*routines[ARCH_INTERRUPTS])(void);
static unsigned char fpustates[POOL_TASKS * ARCH_FPUSTATESIZE + 16];
static unsigned int fpuactive;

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

            mmu_settable(directory, vaddress, i, taddress, mmu_tflags(flags));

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

    if (maprange(directory, mmap, entry->vaddress, entry->paddress, entry->size, entry->flags))
    {

        cpu_flushtlb();

        return 1;

    }

    return 0;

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

static unsigned long getdirectory(void)
{

    return cpu_getttbr() & MMU_ADDRESSMASK;

}

static void setdirectory(unsigned long directory)
{

    if (getdirectory() != directory)
        cpu_setttbr(directory);

}

static void unmap(unsigned long vaddress, unsigned int size)
{

    unsigned long directory = getdirectory();
    unsigned int i;

    for (i = 0; i < size; i += MMU_PAGESIZE)
        mmu_setpage(directory, vaddress + i, 0, 0);

    cpu_flushtlb();

}

static void *getfpustate(unsigned int itask)
{

    return (void *)((((unsigned long)fpustates + 15) & ~15UL) + itask * ARCH_FPUSTATESIZE);

}

static void resettask(unsigned int itask)
{

    buffer_clear(&registers[itask], sizeof (struct cpu_general));
    buffer_clear(getfpustate(itask), ARCH_FPUSTATESIZE);

    flags[itask] = 0;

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

        if (fpuactive)
            cpu_savefpu(getfpustate(core->itask));

        flags[core->itask] = interrupt->status.value & CPU_STATUS_NZCV;
        task->thread.ip = interrupt->pc.value;
        task->thread.sp = interrupt->sp.value;

    }

    if (fpuactive)
    {

        cpu_disablefpu();

        fpuactive = 0;

    }

    schedule_switch(core, arch_getcounter());

    if (core->itask)
    {

        struct task *task = pool_gettask(core->itask);

        buffer_copy(general, &registers[core->itask], sizeof (struct cpu_general));

        interrupt->status.value = flags[core->itask] | CPU_STATUS_EL0;
        interrupt->pc.value = task->thread.ip;
        interrupt->sp.value = task->thread.sp;

        setdirectory(ARCH_MMU_TASKBASE + ARCH_MMU_TASKSIZE * core->itask);

    }

    else
    {

        interrupt->status.value = CPU_STATUS_EL1;
        interrupt->pc.value = (unsigned long)cpu_halt;
        interrupt->sp.value = trap_stack;

        setdirectory(ARCH_MMU_KERNELBASE);

    }

}

static void fault(struct cpu_general *general, struct cpu_interrupt *interrupt)
{

    struct core *core = schedule_getcore();

    if (core->itask && (interrupt->status.value & CPU_STATUS_MODEMASK) == CPU_STATUS_EL0)
    {

        task_signal(pool_gettask(core->itask), TASK_SIGNAL_KILL);
        arch_resume(general, interrupt);

        return;

    }

    debug_fmt(DEBUG_CRITICAL, __FILE__, __LINE__, "Kernel fault");

    for (;;);

}

static unsigned int pagefault(unsigned long vaddress)
{

    unsigned long directory = getdirectory();

    if (!(mmu_getpage(directory, vaddress) & MMU_PFLAG_PRESENT))
    {

        unsigned int found = 0;

        if (directory != ARCH_MMU_KERNELBASE)
        {

            struct mmap_entry *entry = mmap_find((struct mmap_header *)KERNEL_VMMAP, vaddress);

            if (entry)
                found = (entry->type == MMAP_TYPE_MEM) ? mapmem(directory, vaddress, entry) : mapentry(directory, KERNEL_VMMAP, entry);

        }

        if (!found)
            found = copytable(directory, KERNEL_VMMAP, vaddress);

        cpu_flushtlb();

        return found;

    }

    return 0;

}

static void debugaddress(char *name, unsigned long syndrome, unsigned long value, unsigned long pc)
{

    unsigned int syndromelow = syndrome;
    unsigned int high = value >> 32;
    unsigned int low = value;
    unsigned int pchigh = pc >> 32;
    unsigned int pclow = pc;

    debug_fmt(DEBUG_CRITICAL, __FILE__, __LINE__, "%s 0x%H8u 0x%H8u%H8u at 0x%H8u%H8u", name, &syndromelow, &high, &low, &pchigh, &pclow);

}

unsigned int arch_getcounter(void)
{

    return 0;

}

void arch_kmap(unsigned long paddress, unsigned long vaddress, unsigned int size, unsigned int flags)
{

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

void arch_setinterrupt(unsigned int index, void (*routine)(void))
{

    if (index < ARCH_INTERRUPTS)
        routines[index] = routine;

}

void arch_resume(struct cpu_general *general, struct cpu_interrupt *interrupt)
{

    schedule(general, interrupt);

}

void arch_leave(void)
{

    struct cpu_frame frame;

    buffer_clear(&frame, sizeof (struct cpu_frame));
    schedule(&frame.general, &frame.interrupt);
    cpu_leave(&frame);

}

static void handleinterrupt(unsigned int index, struct cpu_general *general, struct cpu_interrupt *interrupt)
{

    if (routines[index])
        routines[index]();

    arch_resume(general, interrupt);

}

static void handleabort(unsigned long syndrome, unsigned long address, struct cpu_general *general, struct cpu_interrupt *interrupt)
{

    if ((syndrome & CPU_FAULT_TRANSLATIONMASK) == CPU_FAULT_TRANSLATION && pagefault(address))
        return;

    debugaddress("Page fault", syndrome, address, interrupt->pc.value);
    fault(general, interrupt);

}

void arch_trap(struct cpu_general *general, struct cpu_interrupt *interrupt, unsigned int type, unsigned long syndrome, unsigned long address)
{

    switch (type)
    {

    case CPU_EXCEPTION_IRQ:
        handleinterrupt(CPU_INTERRUPT_IRQ, general, interrupt);

        return;

    case CPU_EXCEPTION_FIQ:
        handleinterrupt(CPU_INTERRUPT_FIQ, general, interrupt);

        return;

    case CPU_EXCEPTION_SYNC:
        break;

    default:
        debugaddress("Exception", syndrome, address, interrupt->pc.value);
        fault(general, interrupt);

        return;

    }

    switch ((syndrome >> 26) & 0x3F)
    {

    case CPU_CLASS_SVC:
        general->x0.value = abi_call(general->x8.value, schedule_getcore()->itask, interrupt->sp.reference);

        arch_resume(general, interrupt);

        break;

    case CPU_CLASS_FPU:
        if (schedule_getcore()->itask && (interrupt->status.value & CPU_STATUS_MODEMASK) == CPU_STATUS_EL0 && !fpuactive)
        {

            cpu_loadfpu(getfpustate(schedule_getcore()->itask));

            fpuactive = 1;

            break;

        }

        debugaddress("Exception", syndrome, address, interrupt->pc.value);
        fault(general, interrupt);

        break;

    case CPU_CLASS_FETCHLOWER:
    case CPU_CLASS_FETCH:
    case CPU_CLASS_DATALOWER:
    case CPU_CLASS_DATA:
        handleabort(syndrome, address, general, interrupt);

        break;

    default:
        debugaddress("Exception", syndrome, address, interrupt->pc.value);
        fault(general, interrupt);

        break;

    }

}

static void setupmmap(void)
{

    mmap_initheader((struct mmap_header *)ARCH_MMAP_BASE);
    arch_kmap(ARCH_KERNEL_CODEBASE, ARCH_KERNEL_CODEBASE, ARCH_KERNEL_CODESIZE, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);
    arch_kmap(ARCH_KERNEL_STACKBASE, ARCH_KERNEL_STACKBASE, ARCH_KERNEL_STACKSIZE, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);
    arch_kmap(ARCH_MMAP_BASE, ARCH_MMAP_BASE, ARCH_MMAP_SIZE, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);
    arch_kmap(ARCH_MMU_KERNELBASE, ARCH_MMU_KERNELBASE, ARCH_MMU_KERNELSIZE, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);
    arch_kmap(ARCH_MMU_TASKBASE, ARCH_MMU_TASKBASE, ARCH_MMU_TASKSIZE * POOL_TASKS, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);
    arch_kmap(ARCH_BOARD_BASE, ARCH_BOARD_BASE, ARCH_BOARD_SIZE, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);
    arch_kmap(ARCH_BOARD_BASE, BOARD_VBASE, ARCH_BOARD_SIZE, MMAP_FLAG_GLOBAL | MMAP_FLAG_USERMODE);
    arch_kmap(ARCH_PAGEPOOL_BASE, ARCH_PAGEPOOL_BASE, ARCH_PAGEPOOL_SIZE, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);
    arch_kmap(ARCH_MEM_BASE, ARCH_MEM_BASE, ARCH_MEM_SIZE, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);
    arch_kmap(ARCH_UART_BASE, ARCH_UART_BASE, 0x1000, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);

}

void arch_setup1(void)
{

    udebug_setup();
    buffer_clear((void *)ARCH_MMU_KERNELBASE, MMU_TABLESIZE);
    setupmmap();
    schedule_setup();
    abi_setup();
    abi_setcallback(0x03, spawn);

}

void arch_setup2(void)
{

    trap_stack = ARCH_KERNEL_STACKBASE + ARCH_KERNEL_STACKSIZE;

    cpu_setvector(trap_vector);
    cpu_enablemmu(ARCH_MMU_KERNELBASE);
    node_setup();
    link_setup();
    pool_setup();
    board_setup(ARCH_BOARD_BASE);
    page_setup(ARCH_PAGEPOOL_BASE);
    namesrv_setup();
    kernel_setup();
    memsrv_setup(ARCH_MEM_BASE, ARCH_MEM_BASE + ARCH_MEM_SIZE, unmap);
    memsrv_addmemory(ARCH_MEM_BASE, ARCH_MEM_SIZE);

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

