/* SPDX-License-Identifier: AGPL-3.0-only */
ENTRY(_start)
PHDRS {
    text PT_LOAD FLAGS(5);
    data PT_LOAD FLAGS(6);
}
SECTIONS {
    . = 1M;
    _kernel_start = .;
    .multiboot : { KEEP(*(.multiboot)) } :text
    . = ALIGN(4096);
    _text_start = .;
    .text : { *(.text.boot) *(.text .text.*) } :text
    . = ALIGN(4096);
    _text_end = .;
    _rodata_start = .;
    .rodata : { *(.rodata .rodata.*) } :text
    . = ALIGN(4096);
    _rodata_end = .;
    .data : { *(.data .data.*) } :data
    .bss (NOLOAD) : { *(.bss .bss.*) *(COMMON) } :data
    _kernel_end = .;
    ASSERT(. <= 2M, "bootstrap exceeds identity mapping")
    /DISCARD/ : { *(.eh_frame*) *(.comment) *(.note*) }
}
