.code32

.set STACK_SIZE,                        0x4000
.set MBOOT_MAGIC,                       0xE85250D6
.set MBOOT_ARCH_I386,                   0
.set MBOOT_REQUIRED,                    0
.set MBOOT_OPTIONAL,                    1
.set MBOOT_TAG_END,                     0
.set MBOOT_TAG_CONSOLE,                 4
.set MBOOT_TAG_FRAMEBUFFER,             5
.set MBOOT_FRAMEBUFFER_WIDTH,           1024
.set MBOOT_FRAMEBUFFER_HEIGHT,          768
.set MBOOT_FRAMEBUFFER_DEPTH,           32
.set MBOOT_LENGTH,                      64
.set MBOOT_CHECKSUM,                    0x100000000 - (MBOOT_MAGIC + MBOOT_ARCH_I386 + MBOOT_LENGTH)

.section .text.boot

.align 8
.global _start
_start:
    jmp mboot_entry

.align 8
.int MBOOT_MAGIC
.int MBOOT_ARCH_I386
.int MBOOT_LENGTH
.int MBOOT_CHECKSUM

.align 8
.short MBOOT_TAG_CONSOLE
.short MBOOT_OPTIONAL
.int 12
.int 1

.align 8
.short MBOOT_TAG_FRAMEBUFFER
.short MBOOT_OPTIONAL
.int 20
.int MBOOT_FRAMEBUFFER_WIDTH
.int MBOOT_FRAMEBUFFER_HEIGHT
.int MBOOT_FRAMEBUFFER_DEPTH

.align 8
.short MBOOT_TAG_END
.short MBOOT_REQUIRED
.int 8

.align 8
mboot_entry:
    movl $(stack + STACK_SIZE), %esp
    pushl %eax
    pushl %ebx
    call mboot_setup
    hlt

.section .bss

stack:
.skip STACK_SIZE

