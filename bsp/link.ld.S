/* Linker script template, run through the C preprocessor with the target's target.h.
 * Layout: vector table at RAM_BASE (32 entries, 128 bytes), _start at RAM_BASE + 0x80
 * (Ibex reset PC = boot address + 0x80), then code, data, bss, stack at the top of RAM. */
#include "target.h"

OUTPUT_ARCH(riscv)
ENTRY(_start)

MEMORY
{
    RAM (rwx) : ORIGIN = RAM_BASE, LENGTH = RAM_SIZE
}

SECTIONS
{
    .text : {
        KEEP(*(.vectors))
        . = ORIGIN(RAM) + 0x80;
        KEEP(*(.text.start))
        *(.text .text.*)
    } > RAM
    .rodata : { *(.rodata .rodata.* .srodata .srodata.*) } > RAM
    .data : ALIGN(4) {
        __global_pointer$ = . + 0x800;
        *(.data .data.* .sdata .sdata.*)
    } > RAM
    .bss (NOLOAD) : ALIGN(4) {
        __bss_start = .;
        *(.bss .bss.* .sbss .sbss.* COMMON)
        . = ALIGN(4);
        __bss_end = .;
    } > RAM
    __stack_top = ORIGIN(RAM) + LENGTH(RAM);
    /DISCARD/ : { *(.comment) *(.riscv.attributes) }
}
