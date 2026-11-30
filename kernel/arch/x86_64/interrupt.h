/* SPDX-License-Identifier: AGPL-3.0-only */
#ifndef TSX_INTERRUPT_H
#define TSX_INTERRUPT_H
#include <stdint.h>
void tsx_interrupt_init(void);
uint64_t tsx_timer_ticks(void);
#endif
