MEMORY
{
    flash (rx)  : ORIGIN = 0x00000000, LENGTH = 64K
    ram   (rwx) : ORIGIN = 0x20000000, LENGTH = 20K
}
ENTRY(reset)
SECTIONS
{
    .text : { KEEP(*(.vectors)) *(.text*) *(.rodata*) . = ALIGN(4); } > flash

    /* 1. A table that grows from several files */
    .commands :
    {
        commands_begin = .;
        KEEP(*(.commands))
        commands_end = .;
    } > flash

    .data : { data_begin = .; *(.data*) . = ALIGN(4); data_end = .; } > ram AT > flash
    data_source = LOADADDR(.data);

    /* 2. Survives a reset: outside of .bss, so nobody clears it */
    .noinit (NOLOAD) : { *(.noinit) . = ALIGN(4); } > ram

    .bss (NOLOAD) : { bss_begin = .; *(.bss*) *(COMMON) . = ALIGN(4); bss_end = .; } > ram
    stack_top = ORIGIN(ram) + LENGTH(ram);
}
