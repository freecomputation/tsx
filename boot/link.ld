/* SPDX-License-Identifier: AGPL-3.0-only */
ENTRY(_start)
PHDRS {
    text PT_LOAD FLAGS(5);
    data PT_LOAD FLAGS(6);
}
SECTIONS {
    . = 1M;
    .multiboot : { KEEP(*(.multiboot)) } :text
    .text : { *(.text.boot) *(.text .text.*) } :text
    .rodata : { *(.rodata .rodata.*) } :text
    . = ALIGN(4096);
    .data : { *(.data .data.*) } :data
    .bss (NOLOAD) : { *(.bss .bss.*) *(COMMON) } :data
    _kernel_end = .;
    ASSERT(. <= 2M, "bootstrap exceeds identity mapping")
    /DISCARD/ : { *(.eh_frame*) *(.comment) *(.note*) }
}
