/* 1. Which memory is there? */
MEMORY
{
    flash (rx)  : ORIGIN = 0x00000000, LENGTH = 64K
    ram   (rwx) : ORIGIN = 0x20000000, LENGTH = 20K
}

ENTRY(reset)

/* 2. What goes where? */
SECTIONS
{
    .text :
    {
        KEEP(*(.vectors))
        *(.text*)
        *(.rodata*)
        . = ALIGN(4);
    } > flash

    .data :
    {
        data_begin = .;
        *(.data*)
        . = ALIGN(4);
        data_end = .;
    } > ram AT > flash

    data_source = LOADADDR(.data);

    .bss (NOLOAD) :
    {
        bss_begin = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        bss_end = .;
    } > ram

    stack_top = ORIGIN(ram) + LENGTH(ram);

    ASSERT(stack_top - bss_end >= 2K, "less than 2 KB left for the stack")
}
