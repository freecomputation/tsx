/* SPDX-License-Identifier: AGPL-3.0-only */
#include "dispatch.h"
#include "reservation.h"
#include <stddef.h>

#define STACK_SIZE 16384u
#define DEMO_TICKS 100u
#define IDLE_INDEX 2u
_Static_assert(sizeof(struct tsx_irq_frame)==160, "IRQ frame size");
_Static_assert(offsetof(struct tsx_irq_frame,rip)==120, "IRQ hardware frame offset");
static uint8_t stacks[2][STACK_SIZE] __attribute__((aligned(16)));
static struct tsx_irq_frame *saved[3];
static struct tsx_clock clock_model;
static volatile uint64_t counters[2];
static unsigned current=IDLE_INDEX;
static bool active;
static volatile bool done;

static __attribute__((noreturn)) void workload_a(void) {
    for(;;) { ++counters[0]; __asm__ volatile("pause"); }
}
static __attribute__((noreturn)) void workload_b(void) {
    for(;;) { ++counters[1]; __asm__ volatile("pause"); }
}
static struct tsx_irq_frame *make_frame(unsigned n,void (*entry)(void)) {
    uintptr_t top=(uintptr_t)&stacks[n][STACK_SIZE];
    uintptr_t sp=top-8; /* System V ABI function-entry alignment. */
    *(uint64_t *)sp=0;
    struct tsx_irq_frame *f=(struct tsx_irq_frame *)(sp-sizeof *f);
    /* Initialize all registers without relying on libc. */
    *f=(struct tsx_irq_frame){.rip=(uintptr_t)entry,.cs=8,.rflags=0x202,.rsp=sp,.ss=16};
    return f;
}
bool tsx_dispatch_start(void) {
    /* Called exactly once with interrupts disabled on the BSP. */
    if(active || done) return false;
    tsx_clock_init(&clock_model);
    if(tsx_admit(&clock_model,2,5)!=0 || tsx_admit(&clock_model,3,10)!=1)
        return false;
    saved[0]=make_frame(0,workload_a);
    saved[1]=make_frame(1,workload_b);
    current=IDLE_INDEX;
    active=true;
    return true;
}
struct tsx_irq_frame *tsx_dispatch_tick(struct tsx_irq_frame *frame) {
    if(!active) return frame;
    saved[current]=frame;
    if(clock_model.now==DEMO_TICKS) {
        current=IDLE_INDEX;
        active=false;
        done=true;
        return saved[IDLE_INDEX];
    }
    int next=tsx_tick(&clock_model);
    current=next<0?IDLE_INDEX:(unsigned)next;
    return saved[current];
}
bool tsx_dispatch_done(void) { return done; }
bool tsx_dispatch_valid(void) {
    return done && clock_model.now==DEMO_TICKS &&
        clock_model.slots[0].charged==40 && clock_model.slots[1].charged==30 &&
        counters[0]!=0 && counters[1]!=0;
}
uint64_t tsx_dispatch_count(unsigned slot) {
    return slot<2?counters[slot]:0;
}
