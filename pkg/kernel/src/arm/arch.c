#include <fudge.h>
#include <kernel.h>
#include "udebug.h"
#include "cpu.h"
#include "isr.h"
#include "mmu.h"
#include "arch.h"

static struct cpu_general registers[POOL_TASKS];
static struct cpu_interrupt interrupts[POOL_TASKS];
static unsigned int scratch[3][ARCH_SCRATCHSIZE];
static void (*irqroutine)(void);

static unsigned long createtable(unsigned long directory, unsigned long mmap)
{

    struct mmap_header *header = (struct mmap_header *)mmap;
    unsigned int size = (directory == ARCH_MMU_KERNELBASE) ? ARCH_MMU_KERNELSIZE : ARCH_MMU_TASKSIZE;
    unsigned long taddress = directory + MMU_PDSIZE + header->ntables * MMU_PTSIZE;

    if (taddress + MMU_PTSIZE > directory + size)
        return 0;

    buffer_clear((void *)taddress, MMU_PTSIZE);

    header->ntables++;

    return taddress;

}

static unsigned int maptables(unsigned long directory, unsigned long mmap, unsigned long vaddress, unsigned int flags)
{

    if (!mmu_gettable(directory, vaddress))
    {

        unsigned long taddress = createtable(directory, mmap);

        if (!taddress)
            return 0;

        mmu_settable(directory, vaddress, taddress, mmu_tflags(flags));

    }

    return 1;

}

static unsigned int map(unsigned long directory, unsigned long mmap, unsigned long vaddress, unsigned long paddress, unsigned int flags)
{

    if (!maptables(directory, mmap, vaddress, flags))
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

static unsigned int mapmem(unsigned long directory, unsigned long vaddress, struct mmap_entry *entry)
{

    unsigned long paddress = memsrv_getpage(entry, vaddress);

    return paddress && map(directory, KERNEL_VMMAP, vaddress & ~(unsigned long)MMU_PAGEMASK, paddress, entry->flags);

}

static unsigned int copytable(unsigned long directory, unsigned long vaddress)
{

    unsigned long table = mmu_gettable(ARCH_MMU_KERNELBASE, vaddress);

    if (!(table & MMU_TFLAG_PRESENT) || (mmu_gettable(directory, vaddress) & MMU_TFLAG_PRESENT))
        return 0;

    mmu_settable(directory, vaddress, table, table);

    return 1;

}

static void unmap(unsigned long vaddress, unsigned int size)
{

    unsigned long directory = cpu_getttbr();
    unsigned int i;

    for (i = 0; i < size; i += MMU_PAGESIZE)
        mmu_setpage(directory, vaddress + i, 0, 0);

    cpu_flushtlb();

}

static void resettask(unsigned int itask)
{

    buffer_clear(&registers[itask], sizeof (struct cpu_general));
    buffer_clear(&interrupts[itask], sizeof (struct cpu_interrupt));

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

            buffer_copy((void *)directory, (void *)ARCH_MMU_KERNELBASE, MMU_PDSIZE);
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

static void setdirectory(unsigned long directory)
{

    if (cpu_getttbr() != directory)
        cpu_setttbr(directory);

}

static void schedule(struct cpu_general *general, struct cpu_interrupt *interrupt)
{

    struct core *core = schedule_getcore();

    if (core->itask)
    {

        struct task *task = pool_gettask(core->itask);

        buffer_copy(&registers[core->itask], general, sizeof (struct cpu_general));

        interrupts[core->itask].cpsr.value = interrupt->cpsr.value;
        interrupts[core->itask].lr.value = interrupt->lr.value;
        task->thread.ip = interrupt->pc.value;
        task->thread.sp = interrupt->sp.value;

    }

    schedule_switch(core, arch_getcounter());

    if (core->itask)
    {

        struct task *task = pool_gettask(core->itask);

        buffer_copy(general, &registers[core->itask], sizeof (struct cpu_general));

        interrupt->cpsr.value = (interrupts[core->itask].cpsr.value & CPU_FLAGS_NZCVQ) | CPU_MODE_USR;
        interrupt->lr.value = interrupts[core->itask].lr.value;
        interrupt->pc.value = task->thread.ip;
        interrupt->sp.value = task->thread.sp;

        setdirectory(ARCH_MMU_TASKBASE + ARCH_MMU_TASKSIZE * core->itask);

    }

    else
    {

        interrupt->cpsr.value = CPU_MODE_SVC | CPU_FLAGS_F;
        interrupt->pc.value = (unsigned long)cpu_halt;

        setdirectory(ARCH_MMU_KERNELBASE);

    }

}

static void fault(struct cpu_general *general, struct cpu_interrupt *interrupt)
{

    struct core *core = schedule_getcore();

    if (core->itask && (interrupt->cpsr.value & CPU_MODE_MASK) == CPU_MODE_USR)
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

    unsigned long directory = cpu_getttbr();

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
            found = copytable(directory, vaddress);

        return found;

    }

    return 0;

}

unsigned int arch_getcounter(void)
{

    return 0;

}

void arch_kmap(unsigned int paddress, unsigned int vaddress, unsigned int size, unsigned int flags)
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

void arch_setirq(void (*routine)(void))
{

    irqroutine = routine;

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

void arch_undefined(struct cpu_general *general, struct cpu_interrupt *interrupt)
{

    debug_fmt(DEBUG_ERROR, __FILE__, __LINE__, "Undefined instruction at 0x%H8u", &interrupt->pc.value);
    fault(general, interrupt);

}

void arch_prefetchabort(struct cpu_general *general, struct cpu_interrupt *interrupt)
{

    if (!pagefault(interrupt->pc.value))
    {

        debug_fmt(DEBUG_CRITICAL, __FILE__, __LINE__, "Prefetch abort at 0x%H8u", &interrupt->pc.value);
        fault(general, interrupt);

    }

}

void arch_dataabort(struct cpu_general *general, struct cpu_interrupt *interrupt)
{

    unsigned int status = cpu_getfsr() & MMU_FSR_STATUS;
    unsigned int vaddress = cpu_getfar();

    if (!((status == MMU_FSR_SECTION || status == MMU_FSR_PAGE) && pagefault(vaddress)))
    {

        debug_fmt(DEBUG_CRITICAL, __FILE__, __LINE__, "Data abort %u 0x%H8u at 0x%H8u", &status, &vaddress, &interrupt->pc.value);
        fault(general, interrupt);

    }

}

void arch_irq(struct cpu_general *general, struct cpu_interrupt *interrupt)
{

    if (irqroutine)
        irqroutine();

    arch_resume(general, interrupt);

}

void arch_syscall(struct cpu_general *general, struct cpu_interrupt *interrupt)
{

    struct core *core = schedule_getcore();

    general->r0.value = abi_call(general->r12.value, core->itask, interrupt->sp.reference);

    arch_resume(general, interrupt);

}

static void setupmmap(void)
{

    mmap_initheader((struct mmap_header *)ARCH_MMAP_BASE);
    arch_kmap(ARCH_VECTOR_BASE, ARCH_VECTOR_BASE, ARCH_VECTOR_SIZE, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);
    arch_kmap(ARCH_KERNEL_CODEBASE, ARCH_KERNEL_CODEBASE, ARCH_KERNEL_CODESIZE, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);
    arch_kmap(ARCH_KERNEL_STACKBASE, ARCH_KERNEL_STACKBASE, ARCH_KERNEL_STACKSIZE, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);
    arch_kmap(ARCH_MMAP_BASE, ARCH_MMAP_BASE, ARCH_MMAP_SIZE, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);
    arch_kmap(ARCH_MMU_KERNELBASE, ARCH_MMU_KERNELBASE, ARCH_MMU_KERNELSIZE, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);
    arch_kmap(ARCH_MMU_TASKBASE, ARCH_MMU_TASKBASE, ARCH_MMU_TASKSIZE * POOL_TASKS, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);
    arch_kmap(ARCH_BOARD_BASE, ARCH_BOARD_BASE, ARCH_BOARD_SIZE, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);
    arch_kmap(ARCH_BOARD_BASE, BOARD_VBASE, ARCH_BOARD_SIZE, MMAP_FLAG_GLOBAL | MMAP_FLAG_USERMODE);
    arch_kmap(ARCH_PAGEPOOL_BASE, ARCH_PAGEPOOL_BASE, ARCH_PAGEPOOL_SIZE, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);
    arch_kmap(ARCH_LOWMEM_BASE, ARCH_LOWMEM_BASE, ARCH_LOWMEM_SIZE, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);
    arch_kmap(ARCH_MEM_BASE, ARCH_MEM_BASE, ARCH_MEM_SIZE, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);
    arch_kmap(ARCH_UART1_BASE, ARCH_UART1_BASE, 0x1000, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);

}

static void setupvectors(void)
{

    buffer_copy((void *)ARCH_VECTOR_BASE, isr_vectors, ISR_VECTORSIZE);
    cpu_setmodestack(CPU_MODE_IRQ, scratch[0]);
    cpu_setmodestack(CPU_MODE_ABT, scratch[1]);
    cpu_setmodestack(CPU_MODE_UND, scratch[2]);

    isr_stack = ARCH_KERNEL_STACKBASE + ARCH_KERNEL_STACKSIZE;

}

void arch_setup1(void)
{

    udebug_setup();
    buffer_clear((void *)ARCH_MMU_KERNELBASE, MMU_PDSIZE);
    setupmmap();
    schedule_setup();
    abi_setup();
    abi_setcallback(0x03, spawn);

}

void arch_setup2(void)
{

    cpu_setttbr(ARCH_MMU_KERNELBASE);
    mmu_enable();
    setupvectors();
    node_setup();
    link_setup();
    pool_setup();
    board_setup(ARCH_BOARD_BASE);
    page_setup(ARCH_PAGEPOOL_BASE);
    namesrv_setup();
    kernel_setup();
    memsrv_setup(ARCH_LOWMEM_BASE, ARCH_MEM_BASE + ARCH_MEM_SIZE, unmap);
    memsrv_addmemory(ARCH_LOWMEM_BASE, ARCH_LOWMEM_SIZE);
    memsrv_addmemory(ARCH_MEM_BASE, ARCH_MEM_SIZE);

}

void arch_runinit(unsigned int address)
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

