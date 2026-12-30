#include <fudge.h>
#include <kernel.h>
#include <cpu.h>
#include <arch.h>
#include <kernel/src/x86/udebug.h>
#include <binary.h>
#include <disk.h>
#include <mboot2/cpio.h>
#include <mboot2/elf.h>
#include <mboot2/mboot.h>

#define RAMDISK_BASE                    (ARCH_KERNEL_CODEBASE + KERNEL_CODESIZE)

static unsigned int isreachable(struct mboot_tag_module *module)
{

    return module->start >= ARCH_KERNEL_CODEBASE && module->end <= ARCH_KERNEL_STACKBASE;

}

static unsigned int findroom(unsigned long address, struct mboot_tag_module *module)
{

    struct mboot_info *info = (struct mboot_info *)address;
    struct mboot_tag *tag = (struct mboot_tag *)(info + 1);
    unsigned int size = module->end - module->start;
    unsigned int start = RAMDISK_BASE;

    if (address >= RAMDISK_BASE && address < ARCH_KERNEL_STACKBASE)
        start = ARCH_ALIGN(address + info->size, 0x1000);

    while (tag->type != MBOOT_TAG_END)
    {

        struct mboot_tag_module *other = (struct mboot_tag_module *)(tag + 1);

        if (tag->type == MBOOT_TAG_MODULE && other != module && other->start < start + size && other->end > start)
        {

            start = ARCH_ALIGN(other->end, 0x1000);
            tag = (struct mboot_tag *)(info + 1);

        }

        else
        {

            tag = (struct mboot_tag *)((unsigned char *)tag + ((tag->size + 7) & ~7));

        }

    }

    return (start < ARCH_KERNEL_STACKBASE && size <= ARCH_KERNEL_STACKBASE - start) ? start : 0;

}

static void movemodules(unsigned long address)
{

    struct mboot_tag *tag;

    for (tag = (struct mboot_tag *)(address + 8); tag->type != MBOOT_TAG_END; tag = (struct mboot_tag *)((unsigned char *)tag + ((tag->size + 7) & ~7)))
    {

        struct mboot_tag_module *module = (struct mboot_tag_module *)(tag + 1);

        if (tag->type == MBOOT_TAG_MODULE && !isreachable(module))
        {

            unsigned int size = module->end - module->start;
            unsigned int start = findroom(address, module);

            if (start)
            {

                buffer_copy((void *)(unsigned long)start, (void *)(unsigned long)module->start, size);

                module->start = start;
                module->end = start + size;

            }

        }

    }

}

void mboot_setup(unsigned long address, unsigned long magic)
{

    struct mboot_tag_module ramdisk;
    struct mboot_tag_module init;
    struct arch_framebuffer *firmware = (struct arch_framebuffer *)ARCH_FIRMWARE_FRAMEBUFFER;
    struct mboot_tag_framebuffer *framebuffer = 0;
    unsigned int efi = 0;
    unsigned int ramkb = 0;
    unsigned int mapped = 0;
    unsigned long pixels = 0;
    struct mboot_tag *tag;

    buffer_clear(&ramdisk, sizeof (struct mboot_tag_module));
    buffer_clear(&init, sizeof (struct mboot_tag_module));

    for (tag = (struct mboot_tag *)(address + 8); tag->type != MBOOT_TAG_END; tag = (struct mboot_tag *)((unsigned char *)tag + ((tag->size + 7) & ~7)))
    {

        if (tag->type == MBOOT_TAG_BASIC_MEMINFO)
        {

            struct mboot_tag_basicmeminfo *meminfo = (struct mboot_tag_basicmeminfo *)(tag + 1);

            if (ramkb < meminfo->upper + 1024)
                ramkb = meminfo->upper + 1024;

        }

        if (tag->type == MBOOT_TAG_MMAP)
        {

            struct mboot_tag_mmap *mmap = (struct mboot_tag_mmap *)(tag + 1);
            unsigned char *current;

            for (current = (unsigned char *)(mmap + 1); current + sizeof (struct mboot_mmap_entry) <= (unsigned char *)tag + tag->size; current += mmap->entrysize)
            {

                struct mboot_mmap_entry *entry = (struct mboot_mmap_entry *)current;

                if (entry->type == MBOOT_MMAP_AVAILABLE && !entry->address[1])
                {

                    unsigned int length = (entry->length[1] || entry->length[0] > 0xFFFFFFFF - entry->address[0]) ? 0xFFFFFFFF - entry->address[0] : entry->length[0];
                    unsigned int endkb = (entry->address[0] + length) / 1024;

                    if (ramkb < endkb)
                        ramkb = endkb;

                    arch_addram(entry->address[0], length);

                }

            }

            mapped = 1;

        }

    }

    if (!mapped && ramkb)
        arch_addram(0x00100000, (ramkb - 1024) * 1024UL);

    movemodules(address);
    arch_setup1(ramkb);

    for (tag = (struct mboot_tag *)(address + 8); tag->type != MBOOT_TAG_END; tag = (struct mboot_tag *)((unsigned char *)tag + ((tag->size + 7) & ~7)))
    {

        if (tag->type == MBOOT_TAG_MODULE)
        {

            struct mboot_tag_module *module = (struct mboot_tag_module *)(tag + 1);
            struct elf_header *eheader = (struct elf_header *)(unsigned long)module->start;
            struct cpio_header *cheader = (struct cpio_header *)(unsigned long)module->start;

            if (!isreachable(module))
            {

                debug_fmt(DEBUG_ERROR, __FILE__, __LINE__, "No room for boot module");

                continue;

            }

            arch_kmap(module->start, module->start, ((module->end - module->start) + 0xFFF) & ~0xFFF, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE);

            if (elf_validate(eheader))
                buffer_copy(&init, module, sizeof (struct mboot_tag_module));

            else if (cpio_validate(cheader))
                buffer_copy(&ramdisk, module, sizeof (struct mboot_tag_module));

        }

        if (tag->type == MBOOT_TAG_FRAMEBUFFER)
            framebuffer = (struct mboot_tag_framebuffer *)(tag + 1);

        if (tag->type == MBOOT_TAG_EFI32 || tag->type == MBOOT_TAG_EFI64)
            efi = 1;

        if (tag->type == MBOOT_TAG_ACPI_OLD)
        {

            if (!*(unsigned char *)ARCH_FIRMWARE_ACPI)
                buffer_copy((void *)ARCH_FIRMWARE_ACPI, tag + 1, tag->size - sizeof (struct mboot_tag));

        }

        if (tag->type == MBOOT_TAG_ACPI_NEW)
        {

            buffer_copy((void *)ARCH_FIRMWARE_ACPI, tag + 1, tag->size - sizeof (struct mboot_tag));

        }

    }

    if (efi && framebuffer && framebuffer->type == MBOOT_FRAMEBUFFER_TYPE_RGB && (sizeof (unsigned long) > 4 || !framebuffer->address[1]))
    {

        struct mboot_tag_framebuffer_rgb *rgb = (struct mboot_tag_framebuffer_rgb *)(framebuffer + 1);

        if (rgb->redposition == 16 && rgb->greenposition == 8 && rgb->blueposition == 0)
        {

            firmware->address = (((unsigned long)framebuffer->address[1] << 16) << 16) | framebuffer->address[0];
            firmware->width = framebuffer->width;
            firmware->height = framebuffer->height;
            firmware->pitch = framebuffer->pitch;
            firmware->bpp = framebuffer->bpp;

            pixels = arch_mapdevice(firmware->address, firmware->pitch * firmware->height, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE | MMAP_FLAG_USERMODE | MMAP_FLAG_WRITETHROUGH);

        }

    }

    elf_setup();
    arch_setup2();

    if (pixels && (firmware->bpp == 24 || firmware->bpp == 32))
        udebug_setframebuffer((void *)pixels, firmware->pitch, firmware->bpp / 8);

    if (ramdisk.start && init.start)
    {

        cpio_setup(ramdisk.start);
        arch_runinit(init.start);

    }

    else
    {

        debug_fmt(DEBUG_ERROR, __FILE__, __LINE__, "Ramdisk or init not found");

    }

}

