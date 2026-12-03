#include <fudge.h>
#include <kernel.h>
#include <cpu.h>
#include <arch.h>
#include <kernel/x86/udebug.h>
#include <binary.h>
#include <disk.h>
#include <mboot2/cpio.h>
#include <mboot2/elf.h>
#include <mboot2/mboot.h>

void mboot_setup(unsigned long address, unsigned long magic)
{

    struct mboot_tag_module ramdisk;
    struct mboot_tag_module init;
    struct arch_framebuffer *firmware = (struct arch_framebuffer *)ARCH_FIRMWARE_FRAMEBUFFER;
    struct mboot_tag_framebuffer *framebuffer = 0;
    unsigned int efi = 0;
    unsigned int ramkb = 0;
    unsigned int mapped = 0;
    struct mboot_tag *tag;

    buffer_clear(&ramdisk, sizeof (struct mboot_tag_module));
    buffer_clear(&init, sizeof (struct mboot_tag_module));

    for (tag = (struct mboot_tag *)(address + 8); tag->type != MBOOT_TAG_END; tag = (struct mboot_tag *)((unsigned char *)tag + ((tag->size + 7) & ~7)))
    {

        if (tag->type == MBOOT_TAG_BASIC_MEMINFO)
        {

            struct mboot_tag_basicmeminfo *meminfo = (struct mboot_tag_basicmeminfo *)(tag + 1);

            ramkb = meminfo->upper + 1024;

        }

        if (tag->type == MBOOT_TAG_MMAP)
        {

            struct mboot_tag_mmap *mmap = (struct mboot_tag_mmap *)(tag + 1);
            unsigned char *current;

            for (current = (unsigned char *)(mmap + 1); current + sizeof (struct mboot_mmap_entry) <= (unsigned char *)tag + tag->size; current += mmap->entrysize)
            {

                struct mboot_mmap_entry *entry = (struct mboot_mmap_entry *)current;

                /* only memory below 4GB is used, as everything is mapped where it is */
                if (entry->type == MBOOT_MMAP_AVAILABLE && !entry->address[1])
                    arch_addram(entry->address[0], (entry->length[1] || entry->length[0] > 0xFFFFFFFF - entry->address[0]) ? 0xFFFFFFFF - entry->address[0] : entry->length[0]);

            }

            mapped = 1;

        }

    }

    if (!mapped && ramkb)
        arch_addram(0x00100000, (ramkb - 1024) * 1024UL);

    arch_setup1(ramkb);

    for (tag = (struct mboot_tag *)(address + 8); tag->type != MBOOT_TAG_END; tag = (struct mboot_tag *)((unsigned char *)tag + ((tag->size + 7) & ~7)))
    {

        if (tag->type == MBOOT_TAG_MODULE)
        {

            struct mboot_tag_module *module = (struct mboot_tag_module *)(tag + 1);
            struct elf_header *eheader = (struct elf_header *)(unsigned long)module->start;
            struct cpio_header *cheader = (struct cpio_header *)(unsigned long)module->start;

            if (module->end > ARCH_KERNEL_STACKBASE)
            {

                debug_fmt(DEBUG_ERROR, __FILE__, __LINE__, "Boot module overlaps kernel stacks");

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

            arch_kmap(firmware->address, 0xA0000000, firmware->pitch * firmware->height, MMAP_FLAG_GLOBAL | MMAP_FLAG_WRITEABLE | MMAP_FLAG_USERMODE | MMAP_FLAG_WRITETHROUGH);

        }

    }

    elf_setup();
    arch_setup2();

    if (firmware->bpp == 24 || firmware->bpp == 32)
        udebug_setframebuffer((void *)0xA0000000, firmware->pitch, firmware->bpp / 8);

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

