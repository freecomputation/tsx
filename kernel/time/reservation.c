/* SPDX-License-Identifier: AGPL-3.0-only */
#include "reservation.h"

void tsx_clock_init(struct tsx_clock *c) {
    c->now = 0;
    c->count = 0;
    c->utilization = 0;
    for (unsigned i = 0; i < TSX_RESERVATIONS; ++i) {
        struct tsx_reservation *r = &c->slots[i];
        r->budget = r->period = r->remaining = 0;
        r->deadline = r->charged = 0;
        r->runnable = false;
    }
}

/* Static admission, rounded upward to avoid optimistic utilization. */
int tsx_admit(struct tsx_clock *c, uint32_t budget, uint32_t period) {
    if (c->now || !period || !budget || budget > period ||
        c->count >= TSX_RESERVATIONS)
        return -1;
    uint64_t scaled = ((uint64_t)budget * TSX_UTIL_SCALE + period - 1u) / period;
    if (scaled > TSX_UTIL_LIMIT - c->utilization)
        return -1;
    unsigned slot = c->count++;
    struct tsx_reservation *r = &c->slots[slot];
    r->budget = r->remaining = budget;
    r->period = period;
    r->deadline = period;
    r->charged = 0;
    r->runnable = true;
    c->utilization += (uint32_t)scaled;
    return (int)slot;
}

bool tsx_set_runnable(struct tsx_clock *c, unsigned slot, bool runnable) {
    if (slot >= c->count) return false;
    c->slots[slot].runnable = runnable;
    return true;
}

/* Select and account for one abstract unit of CPU time, [now, now+1).
 * The caller must serialize accesses and advance exactly once per interval.
 * This is a scheduling model, not a hardware dispatcher.
 */
int tsx_tick(struct tsx_clock *c) {
    if (c->now >= UINT64_MAX - UINT32_MAX)
        return TSX_CLOCK_END;
    int best = TSX_IDLE;
    for (unsigned i = 0; i < c->count; ++i) {
        struct tsx_reservation *r = &c->slots[i];
        if (c->now == r->deadline) {
            r->deadline += r->period;
            r->remaining = r->budget; /* unused capacity expires */
        }
        if (!r->runnable || !r->remaining) continue;
        if (best == TSX_IDLE || r->deadline < c->slots[best].deadline)
            best = (int)i;
    }
    if (best != TSX_IDLE) {
        --c->slots[best].remaining;
        ++c->slots[best].charged;
    }
    ++c->now;
    return best;
}
