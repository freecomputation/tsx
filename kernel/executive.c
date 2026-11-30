/* SPDX-License-Identifier: AGPL-3.0-only */
#include <stdint.h>
#include "arch/x86_64/interrupt.h"

static inline void out8(uint16_t port, uint8_t value) {
    __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}
static inline uint8_t in8(uint16_t port) {
    uint8_t value;
    __asm__ volatile ("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}
static void serial_init(void) {
    out8(0x3f9, 0); out8(0x3fb, 0x80);
    out8(0x3f8, 1); out8(0x3f9, 0);
    out8(0x3fb, 3); out8(0x3fa, 0xc7); out8(0x3fc, 3);
}
static void serial_put(char c) {
    for (unsigned i = 0; i < 100000; ++i) {
        if (in8(0x3fd) & 0x20) { out8(0x3f8, (uint8_t)c); return; }
    }
}
static volatile uint16_t *const vga = (volatile uint16_t *)0xb8000;
static unsigned cursor;
static void print(const char *s) {
    for (; *s; ++s) {
        if (*s == '\n') {
            serial_put('\r'); serial_put('\n');
            cursor = (cursor / 80 + 1) * 80;
        } else {
            serial_put(*s);
            if (cursor < 80 * 25) vga[cursor++] = 0x0700 | (uint8_t)*s;
        }
    }
}
static void hex64(uint64_t n) {
    const char digits[]="0123456789abcdef";
    char s[17];
    for(unsigned i=0;i<16;++i) s[i]=digits[(n>>(60-4*i))&15u];
    s[16]=0;
    print(s);
}
__attribute__((noreturn))
void tsx_panic_exception(uint64_t vector,uint64_t error,uint64_t rip) {
    __asm__ volatile("cli":::"memory");
    print("\nTSX: FATAL EXCEPTION vector="); hex64(vector);
    print(" error="); hex64(error);
    print(" rip="); hex64(rip);
    print("\n");
    for(;;) __asm__ volatile("hlt");
}
void executive_main(void) {
    serial_init();
    for (unsigned i = 0; i < 80 * 25; ++i) vga[i] = 0x0720;
    print("TSX/200 - TIME-SHARING EXECUTIVE\n");
    print("EDITION 0 / BOOTSTRAP\n\n");
    print("BOOTSTRAP PROCESSOR: 64-BIT MODE\n");
    print("TSX: BOOT OK\n");
    tsx_interrupt_init();
    __asm__ volatile("sti":::"memory");
    while(tsx_timer_ticks()<5) __asm__ volatile("hlt":::"memory");
    print("TSX: TIMER OK\n");
    print("EXECUTIVE IDLE - NO CONTEXT DISPATCH YET\n");
    for (;;) __asm__ volatile ("hlt":::"memory");
}
