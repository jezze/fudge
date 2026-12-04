#include <fudge.h>
#include <kernel.h>
#include <cpu.h>
#include <arch.h>
#include <modules/acpi/acpi.h>
#include <modules/pic/pic.h>
#include <modules/apic/apic.h>
#include <modules/pit/pit.h>

#define SMP_BASE16                      0x00008000
#define SMP_BASE32                      0x00008200

extern void smp_begin16(void);
extern void smp_end16(void);
extern void smp_begin32(void);
extern void smp_end32(void);
extern void smp_directory(void);
extern void smp_stackbase(void);

static struct list usedcores;

static struct core *coreget(void)
{

    unsigned int id = apic_getid();

    return pool_getcore(id);

}

static unsigned int isidle(struct core *core)
{

    return core && core->state == CORE_STATE_ACTIVE && !core->itask && !core->tasks.count;

}

static unsigned int findidle(void)
{

    unsigned int self = apic_getid();
    unsigned int icore;

    if (isidle(pool_getcore(self)))
        return self;

    for (icore = 0; icore < POOL_CORES; icore++)
    {

        if (isidle(pool_getcore(icore)))
            return icore;

    }

    return POOL_CORES;

}

static void coreassign(unsigned int itask)
{

    unsigned int icore = findidle();
    struct core *core;

    /* a woken task goes to an idle core if there is one, otherwise the cores take turns */
    if (icore == POOL_CORES)
    {

        icore = pool_pickcorefrom(&usedcores);

        if (icore < POOL_CORES)
            pool_placecore(icore, &usedcores);

    }

    core = pool_getcore(icore);

    if (core)
    {

        pool_placetask(itask, &core->tasks);

        if (icore != apic_getid())
            apic_sendint(icore, APIC_REG_ICR_LEVEL_ASSERT | 0xFE);

    }

    else
    {

        struct core *self = coreget();

        pool_placetask(itask, &self->tasks);

    }

}

void module_init(void)
{

    if (acpi_findheader("APIC", 0))
    {

        unsigned int directory = ARCH_MMU_KERNELBASE;
        unsigned int stackbase = ARCH_KERNEL_STACKBASE + KERNEL_STACKSIZE;
        unsigned int icore;
        unsigned int i;

        icore = apic_getid();

        list_init(&usedcores);
        apic_setup_bp();
        kernel_setcallback(coreget, coreassign);
        arch_kmap(SMP_BASE16, SMP_BASE16, 0x00001000, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);
        buffer_copy((void *)SMP_BASE16, (void *)(unsigned long)smp_begin16, (unsigned long)smp_end16 - (unsigned long)smp_begin16);
        buffer_copy((void *)SMP_BASE32, (void *)(unsigned long)smp_begin32, (unsigned long)smp_end32 - (unsigned long)smp_begin32);
        buffer_copy((void *)(SMP_BASE32 + ((unsigned long)smp_directory - (unsigned long)smp_begin32)), &directory, sizeof (unsigned int));
        buffer_copy((void *)(SMP_BASE32 + ((unsigned long)smp_stackbase - (unsigned long)smp_begin32)), &stackbase, sizeof (unsigned int));
        pic_disable();
        apic_setupisrs();
        pool_placecore(icore, &usedcores);

        for (i = 0; i < POOL_CORES; i++)
        {

            if (apic_checklapic(i))
            {

                if (i != icore)
                {

                    pool_placecore(i, &usedcores);
                    apic_sendint(i, APIC_REG_ICR_TYPE_INIT | APIC_REG_ICR_LEVEL_ASSERT);
                    pit_wait(10);
                    apic_sendint(i, APIC_REG_ICR_TYPE_SIPI | APIC_REG_ICR_LEVEL_ASSERT | (SMP_BASE16 >> 12));
                    pit_wait(1);
                    apic_sendint(i, APIC_REG_ICR_TYPE_SIPI | APIC_REG_ICR_LEVEL_ASSERT | (SMP_BASE16 >> 12));

                }

            }

        }

    }

}

