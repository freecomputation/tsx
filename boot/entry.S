/* SPDX-License-Identifier: AGPL-3.0-only */
.section .multiboot,"a"
.balign 8
header:
.long 0xe85250d6, 0, header_end-header
.long -(0xe85250d6 + (header_end-header))
.short 0, 0
.long 8
header_end:

.section .text.boot,"ax"
.code32
.global _start
_start:
    cli
    cld
    cmpl $0x36d76289, %eax
    jne halt32
    movl $stack_top, %esp
    movl $pdpt, %eax
    orl $3, %eax
    movl %eax, pml4
    /* Four directories cover the entire 32-bit physical address range. */
    movl $pd, %eax
    orl $3, %eax
    xorl %ecx, %ecx
2:  movl %eax, pdpt(,%ecx,8)
    addl $4096, %eax
    incl %ecx
    cmpl $4, %ecx
    jb 2b
    xorl %ecx, %ecx
    movl $0x83, %eax
3:  movl %eax, pd(,%ecx,8)
    addl $0x200000, %eax
    incl %ecx
    cmpl $2048, %ecx
    jb 3b
    movl $pml4, %eax
    movl %eax, %cr3
    movl %cr4, %eax
    orl $0x20, %eax
    movl %eax, %cr4
    movl $0xc0000080, %ecx
    rdmsr
    orl $0x100, %eax
    wrmsr
    lgdt gdt_ptr
    movl %cr0, %eax
    orl $0x80000001, %eax
    movl %eax, %cr0
    ljmp $0x08, $long_entry
halt32:
    hlt
    jmp halt32

.code64
long_entry:
    movw $0x10, %ax
    movw %ax, %ds
    movw %ax, %es
    movw %ax, %ss
    xorw %ax, %ax
    movw %ax, %fs
    movw %ax, %gs
    leaq stack_top(%rip), %rsp
    xorq %rbp, %rbp
    movl %ebx, %edi     /* Multiboot2 information physical address */
    call executive_main
1:  cli
    hlt
    jmp 1b

.section .rodata
.balign 8
gdt:
.quad 0, 0x00af9a000000ffff, 0x00cf92000000ffff
gdt_end:
gdt_ptr:
.word gdt_end-gdt-1
.long gdt

.section .bss
.balign 4096
pml4: .skip 4096
pdpt: .skip 4096
.global tsx_boot_pd
tsx_boot_pd:
pd:   .skip 16384
.balign 16
stack_bottom: .skip 16384
stack_top:
.section .note.GNU-stack,"",@progbits
