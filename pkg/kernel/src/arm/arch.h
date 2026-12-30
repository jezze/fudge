#define ARCH_VECTOR_BASE                0x00000000
#define ARCH_VECTOR_SIZE                0x00001000
#define ARCH_SCRATCHSIZE                5
#define ARCH_KERNEL_CODEBASE            0x00100000
#define ARCH_KERNEL_CODESIZE            (KERNEL_CODESIZE)
#define ARCH_KERNEL_STACKBASE           (ARCH_KERNEL_CODEBASE + ARCH_KERNEL_CODESIZE)
#define ARCH_KERNEL_STACKSIZE           (KERNEL_STACKSIZE)
#define ARCH_MMAP_BASE                  0x00800000
#define ARCH_MMAP_SIZE                  (MMAP_SIZE * POOL_TASKS)
#define ARCH_MMU_KERNELBASE             0x00A00000
#define ARCH_MMU_KERNELSIZE             0x200000
#define ARCH_MMU_TASKBASE               0x00C00000
#define ARCH_MMU_TASKSIZE               0x20000
#define ARCH_RAMDISK_BASE               0x01200000
#define ARCH_RAMDISK_SIZE               0x00E00000
#define ARCH_FRAMEBUFFER_BASE           0x02200000
#define ARCH_FRAMEBUFFER_SIZE           0x01E00000
#define ARCH_BOARD_BASE                 0x04000000
#define ARCH_BOARD_SIZE                 (BOARD_PAGES * PAGE_SIZE)
#define ARCH_PAGEPOOL_BASE              (ARCH_BOARD_BASE + ARCH_BOARD_SIZE)
#define ARCH_PAGEPOOL_SIZE              (PAGE_COUNT * PAGE_SIZE)
#define ARCH_LOWMEM_BASE                (ARCH_PAGEPOOL_BASE + ARCH_PAGEPOOL_SIZE)
#define ARCH_LOWMEM_SIZE                (0x04000000 - ARCH_BOARD_SIZE - ARCH_PAGEPOOL_SIZE)
#define ARCH_MEM_BASE                   0x0A000000
#define ARCH_MEM_SIZE                   0x04000000
#define ARCH_UART1_BASE                 0x17000000

unsigned int arch_getcounter(void);
void arch_kmap(unsigned int paddress, unsigned int vaddress, unsigned int size, unsigned int flags);
unsigned long arch_mapdevice(unsigned long paddress, unsigned int size, unsigned int flags);
void arch_setirq(void (*routine)(void));
void arch_resume(struct cpu_general *general, struct cpu_interrupt *interrupt);
void arch_leave(void);
void arch_setup1(void);
void arch_setup2(void);
void arch_runinit(unsigned int address);
