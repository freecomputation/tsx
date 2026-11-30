/* SPDX-License-Identifier: AGPL-3.0-only */
.section .text,"ax"
.code64
.extern tsx_exception
.extern tsx_timer_irq
.macro EXCEPTION n has_error=0
.global isr_\n
isr_\n:
.if \has_error == 0
    pushq $0
.endif
    pushq $\n
    jmp exception_common
.endm
EXCEPTION 0, 0
EXCEPTION 1, 0
EXCEPTION 2, 0
EXCEPTION 3, 0
EXCEPTION 4, 0
EXCEPTION 5, 0
EXCEPTION 6, 0
EXCEPTION 7, 0
EXCEPTION 8, 1
EXCEPTION 9, 0
EXCEPTION 10, 1
EXCEPTION 11, 1
EXCEPTION 12, 1
EXCEPTION 13, 1
EXCEPTION 14, 1
EXCEPTION 15, 0
EXCEPTION 16, 0
EXCEPTION 17, 1
EXCEPTION 18, 0
EXCEPTION 19, 0
EXCEPTION 20, 0
EXCEPTION 21, 1
EXCEPTION 22, 0
EXCEPTION 23, 0
EXCEPTION 24, 0
EXCEPTION 25, 0
EXCEPTION 26, 0
EXCEPTION 27, 0
EXCEPTION 28, 0
EXCEPTION 29, 1
EXCEPTION 30, 1
EXCEPTION 31, 0
.global isr_unexpected
isr_unexpected:
    pushq $0
    pushq $255
exception_common:
    cli
    cld
    movq 0(%rsp), %rdi
    movq 8(%rsp), %rsi
    movq 16(%rsp), %rdx
    andq $-16, %rsp
    call tsx_exception
1:  hlt
    jmp 1b

.global isr_timer
isr_timer:
    cld
    pushq %rax
    pushq %rbx
    pushq %rcx
    pushq %rdx
    pushq %rbp
    pushq %rsi
    pushq %rdi
    pushq %r8
    pushq %r9
    pushq %r10
    pushq %r11
    pushq %r12
    pushq %r13
    pushq %r14
    pushq %r15
    movq %rsp, %rdi
    andq $-16, %rsp
    call tsx_timer_irq
    movq %rax, %rsp
    popq %r15
    popq %r14
    popq %r13
    popq %r12
    popq %r11
    popq %r10
    popq %r9
    popq %r8
    popq %rdi
    popq %rsi
    popq %rbp
    popq %rdx
    popq %rcx
    popq %rbx
    popq %rax
    iretq

.section .rodata
.balign 8
.global tsx_exception_table
tsx_exception_table:
.quad isr_0
.quad isr_1
.quad isr_2
.quad isr_3
.quad isr_4
.quad isr_5
.quad isr_6
.quad isr_7
.quad isr_8
.quad isr_9
.quad isr_10
.quad isr_11
.quad isr_12
.quad isr_13
.quad isr_14
.quad isr_15
.quad isr_16
.quad isr_17
.quad isr_18
.quad isr_19
.quad isr_20
.quad isr_21
.quad isr_22
.quad isr_23
.quad isr_24
.quad isr_25
.quad isr_26
.quad isr_27
.quad isr_28
.quad isr_29
.quad isr_30
.quad isr_31
.section .note.GNU-stack,"",@progbits
