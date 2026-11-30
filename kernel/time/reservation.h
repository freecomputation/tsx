/* SPDX-License-Identifier: AGPL-3.0-only */
#ifndef TSX_RESERVATION_H
#define TSX_RESERVATION_H
#include <stdint.h>
#include <stdbool.h>
#define TSX_RESERVATIONS 32u
#define TSX_UTIL_SCALE 1000000u
#define TSX_UTIL_LIMIT 900000u
#define TSX_IDLE (-1)
#define TSX_CLOCK_END (-2)
struct tsx_reservation {
    uint32_t budget, period, remaining;
    uint64_t deadline, charged;
    bool runnable;
};
struct tsx_clock {
    uint64_t now;
    uint32_t utilization;
    unsigned count;
    struct tsx_reservation slots[TSX_RESERVATIONS];
};
void tsx_clock_init(struct tsx_clock *c);
int tsx_admit(struct tsx_clock *c, uint32_t budget, uint32_t period);
bool tsx_set_runnable(struct tsx_clock *c, unsigned slot, bool runnable);
int tsx_tick(struct tsx_clock *c);
#endif
