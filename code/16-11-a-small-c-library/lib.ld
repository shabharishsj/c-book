/* As placement.ld from chapter 16-10, plus names for the heap. */
MEMORY
{
    flash (rx)  : ORIGIN = 0x00000000, LENGTH = 64K
    ram   (rwx) : ORIGIN = 0x20000000, LENGTH = 20K
}
ENTRY(reset)
SECTIONS
{
    .text : { KEEP(*(.vectors)) *(.text*) *(.rodata*) . = ALIGN(4); } > flash
    .data : { data_begin = .; *(.data*) . = ALIGN(4); data_end = .; } > ram AT > flash
    data_source = LOADADDR(.data);
    .bss (NOLOAD) : { bss_begin = .; *(.bss*) *(COMMON) . = ALIGN(4); bss_end = .; } > ram

    stack_top = ORIGIN(ram) + LENGTH(ram);
    heap_begin = ALIGN(bss_end, 8);
    heap_end = stack_top - 4K;
    end = heap_begin;
    ASSERT(heap_begin <= heap_end, "no room for the heap")
}
