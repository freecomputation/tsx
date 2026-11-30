/* SPDX-License-Identifier: AGPL-3.0-only */
#include "interrupt.h"
#include "../../time/dispatch.h"
#include <stdint.h>

struct __attribute__((packed)) gate {
    uint16_t lo, selector;
    uint8_t ist, attrs;
    uint16_t mid;
    uint32_t hi, zero;
};
struct __attribute__((packed)) idtr { uint16_t limit; uint64_t address; };
_Static_assert(sizeof(struct gate)==16, "IDT gate");
_Static_assert(sizeof(struct idtr)==10, "IDTR");
static struct gate idt[256] __attribute__((aligned(16)));
extern const uintptr_t tsx_exception_table[32];
extern void isr_unexpected(void), isr_timer(void);
extern void tsx_panic_exception(uint64_t vector, uint64_t error, uint64_t rip) __attribute__((noreturn));
static volatile uint64_t ticks;
static inline void out8(uint16_t p, uint8_t v) {
    __asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p));
}
static void io_wait(void) { out8(0x80,0); }
static void pic_write(uint16_t port, uint8_t value) { out8(port,value); io_wait(); }
static void gate_set(unsigned n, uintptr_t fn) {
    idt[n].lo=(uint16_t)fn;
    idt[n].selector=8;
    idt[n].ist=0;
    idt[n].attrs=0x8e;
    idt[n].mid=(uint16_t)(fn>>16);
    idt[n].hi=(uint32_t)(fn>>32);
    idt[n].zero=0;
}
void tsx_interrupt_init(void) {
    __asm__ volatile("cli":::"memory");
    for(unsigned i=0;i<256;++i) gate_set(i,(uintptr_t)isr_unexpected);
    for(unsigned i=0;i<32;++i) gate_set(i,tsx_exception_table[i]);
    gate_set(32,(uintptr_t)isr_timer);
    const struct idtr d={sizeof(idt)-1,(uintptr_t)idt};
    __asm__ volatile("lidt %0"::"m"(d):"memory");
    pic_write(0x21,0xff); pic_write(0xa1,0xff);
    pic_write(0x20,0x11); pic_write(0xa0,0x11);
    pic_write(0x21,0x20); pic_write(0xa1,0x28);
    pic_write(0x21,4); pic_write(0xa1,2);
    pic_write(0x21,1); pic_write(0xa1,1);
    pic_write(0x21,0xff); pic_write(0xa1,0xff);
    /* PIT channel 0, mode 2, approximately 100 Hz. */
    const uint16_t divisor=11932;
    out8(0x43,0x34);
    out8(0x40,(uint8_t)divisor);
    out8(0x40,(uint8_t)(divisor>>8));
    ticks=0;
    pic_write(0x21,0xfe); /* IRQ0 only */
}
struct tsx_irq_frame *tsx_timer_irq(struct tsx_irq_frame *frame) {
    ++ticks;
    out8(0x20,0x20);
    return tsx_dispatch_tick(frame);
}
uint64_t tsx_timer_ticks(void) { return ticks; }
void tsx_exception(uint64_t vector, uint64_t error, uint64_t rip) {
    tsx_panic_exception(vector,error,rip);
}
