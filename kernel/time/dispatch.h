/* SPDX-License-Identifier: AGPL-3.0-only */
#ifndef TSX_DISPATCH_H
#define TSX_DISPATCH_H
#include <stdint.h>
#include <stdbool.h>
/* ABI shared with interrupt.S. Long-mode hardware frame follows the GPRs. */
struct tsx_irq_frame {
    uint64_t r15,r14,r13,r12,r11,r10,r9,r8,rdi,rsi,rbp,rdx,rcx,rbx,rax;
    uint64_t rip,cs,rflags,rsp,ss;
};
bool tsx_dispatch_start(void);
struct tsx_irq_frame *tsx_dispatch_tick(struct tsx_irq_frame *frame);
bool tsx_dispatch_done(void);
bool tsx_dispatch_valid(void);
uint64_t tsx_dispatch_count(unsigned slot);
#endif
