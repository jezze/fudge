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
static struct node server;
static struct service service;
static struct spinlock spinlock;

static struct core *coreget(void)
{

    unsigned int id = apic_getid();

    return pool_getcore(id);

}

static unsigned int isidle(struct core *core)
{

    return core && core->state == CORE_STATE_ACTIVE && !core->itask && !core->fresh.count && !core->tasks.count;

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

static unsigned int findworn(void)
{

    unsigned int icore;

    for (icore = 0; icore < POOL_CORES; icore++)
    {

        struct core *core = pool_getcore(icore);
        struct task *task = pool_gettask(core->itask);

        if (core->state == CORE_STATE_ACTIVE && task && task->ticks >= SCHEDULE_FRESHTICKS && !core->fresh.count)
            return icore;

    }

    return POOL_CORES;

}

static unsigned int findnext(void)
{

    unsigned int i;

    for (i = 0; i < POOL_CORES; i++)
    {

        unsigned int icore = pool_pickcorefrom(&usedcores);

        if (icore == POOL_CORES)
            break;

        pool_placecore(icore, &usedcores);

        if (pool_getcore(icore)->state == CORE_STATE_ACTIVE)
            return icore;

    }

    return POOL_CORES;

}

static void corekick(unsigned int icore)
{

    apic_sendint(icore, APIC_REG_ICR_LEVEL_ASSERT | 0xFE);

}

static void coreassign(unsigned int itask)
{

    struct task *task = pool_gettask(itask);
    unsigned int near = task->near;
    struct core *core = coreget();
    unsigned int icore;

    task->near = 0;

    if (near && near == core->itask && core->state == CORE_STATE_ACTIVE)
    {

        pool_placetaskfirst(itask, &core->fresh);

        return;

    }

    icore = findidle();

    if (icore == POOL_CORES)
        icore = findworn();

    if (icore == POOL_CORES)
        icore = findnext();

    core = pool_getcore(icore);

    if (core)
    {

        pool_placetaskfirst(itask, &core->fresh);

        if (icore != apic_getid())
            corekick(icore);

    }

    else
    {

        struct core *self = coreget();

        pool_placetaskfirst(itask, &self->fresh);

    }

}

static unsigned int countactive(void)
{

    unsigned int count = 0;
    unsigned int icore;

    for (icore = 0; icore < POOL_CORES; icore++)
    {

        if (pool_getcore(icore)->state == CORE_STATE_ACTIVE)
            count++;

    }

    return count;

}

static unsigned int isolate(unsigned int icore)
{

    struct core *core = pool_getcore(icore);
    unsigned int status = MESSAGE_FAILED;

    spinlock_acquire(&spinlock);

    if (core && core->state == CORE_STATE_ACTIVE && countactive() > 1)
    {

        core->state = CORE_STATE_ISOLATED;
        status = MESSAGE_OK;

    }

    spinlock_release(&spinlock);

    if (status == MESSAGE_OK && icore != apic_getid())
        apic_sendint(icore, APIC_REG_ICR_LEVEL_ASSERT | 0xFE);

    return status;

}

static unsigned int restore(unsigned int icore)
{

    struct core *core = pool_getcore(icore);
    unsigned int status = MESSAGE_FAILED;

    spinlock_acquire(&spinlock);

    if (core && core->state == CORE_STATE_ISOLATED)
    {

        core->state = CORE_STATE_ACTIVE;
        status = MESSAGE_OK;

    }

    spinlock_release(&spinlock);

    return status;

}

static unsigned int place(unsigned int target, struct message *message)
{

    struct message_core *request = message_validate(message);

    if (request)
    {

        switch (message->type)
        {

        case MESSAGE_TYPE_COREISOLATE:
            return isolate(request->core);

        case MESSAGE_TYPE_CORERESTORE:
            return restore(request->core);

        }

    }

    return MESSAGE_FAILED;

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

        spinlock_init(&spinlock);
        node_init(&server, NODE_SERVER, 0, place);
        service_init(&service, "smp");
        list_init(&usedcores);
        apic_setup_bp();
        schedule_setcallback(coreget, coreassign, corekick);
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

void module_register(void)
{

    if (acpi_findheader("APIC", 0))
        service_register(&service, node_attach(&server));

}

void module_unregister(void)
{

    if (acpi_findheader("APIC", 0))
    {

        service_unregister(&service);
        node_detach(&server);

    }

}

