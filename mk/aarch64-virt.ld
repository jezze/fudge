ENTRY (_start)

SECTIONS
{

    . = 0x40200000;

    .text : ALIGN(4096)
    {
        *init.o(.text)
        *(.text)
    }

    .data : ALIGN(4096)
    {
        *(.data)
        *(.rodata*)
        *(.bss)
        *(COMMON)
    }

}
