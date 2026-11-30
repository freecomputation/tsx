/* SPDX-License-Identifier: AGPL-3.0-only */
#include <stdint.h>
#include "arch/x86_64/interrupt.h"
#include "mm/physical.h"
#include "mm/virtual.h"
#include "time/dispatch.h"
extern char _kernel_end[];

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
    static const char digits[]="0123456789abcdef";
    char s[17];
    for(unsigned i=0;i<16;++i) s[i]=digits[(n>>(60-4*i))&15u];
    s[16]=0;
    print(s);
}
static volatile unsigned panicking;
__attribute__((noreturn))
void tsx_panic_exception(uint64_t vector,uint64_t error,uint64_t rip) {
    __asm__ volatile("cli":::"memory");
    if(panicking) for(;;) __asm__ volatile("hlt");
    panicking=1;
    print("\nTSX: FATAL EXCEPTION vector="); hex64(vector);
    print(" error="); hex64(error);
    print(" rip="); hex64(rip);
    print("\n");
    for(;;) __asm__ volatile("hlt");
}
void executive_main(uint32_t info_phys) {
    serial_init();
    for (unsigned i = 0; i < 80 * 25; ++i) vga[i] = 0x0720;
    print("TSX/200 - TIME-SHARING EXECUTIVE\n");
    print("EDITION 0 / BOOTSTRAP\n\n");
    print("BOOTSTRAP PROCESSOR: 64-BIT MODE\n");
    print("TSX: BOOT OK\n");
    tsx_interrupt_init();
    print("BOOT INFO ADDRESS: "); hex64(info_phys); print("\n");
    uint64_t info=info_phys;
    size_t supplied=(size_t)(TSX_PHYS_LIMIT-info);
    if(supplied>TSX_BOOTINFO_LIMIT) supplied=TSX_BOOTINFO_LIMIT;
    if(!tsx_phys_init((const void *)(uintptr_t)info,supplied,info,(uintptr_t)_kernel_end)) {
        print("TSX: MEMORY MAP REJECTED\n");
        for(;;) __asm__ volatile("cli; hlt");
    }
    print("FREE PHYSICAL FRAMES: "); hex64(tsx_phys_free_count()); print("\n");
    uint64_t frame=tsx_phys_alloc();
    if(!frame) { print("TSX: FRAME ALLOCATION FAILED\n"); for(;;) __asm__ volatile("cli; hlt"); }
    volatile uint64_t *mem=(volatile uint64_t *)(uintptr_t)frame;
    mem[0]=UINT64_C(0x5453582f32303021);
    mem[511]=~UINT64_C(0x5453582f32303021);
    if(mem[0]!=UINT64_C(0x5453582f32303021) || mem[511]!=~UINT64_C(0x5453582f32303021)) {
        print("TSX: FRAME TEST FAILED\n");
        for(;;) __asm__ volatile("cli; hlt");
    }
    print("TSX: MEMORY OK\n");
    if(!tsx_vm_protect_kernel()) {
        print("TSX: VM PROTECTION FAILED\n");
        for(;;) __asm__ volatile("cli; hlt");
    }
    print("TSX: VM PROTECTION OK\n");
    if(!tsx_dispatch_start()) {
        print("TSX: DISPATCH INITIALIZATION FAILED\n");
        for(;;) __asm__ volatile("cli; hlt");
    }
    __asm__ volatile("sti":::"memory");
    while(tsx_timer_ticks()<5) __asm__ volatile("hlt":::"memory");
    print("TSX: TIMER OK\n");
    while(!tsx_dispatch_done()) __asm__ volatile("hlt":::"memory");
    if(!tsx_dispatch_valid()) {
        print("TSX: DISPATCH TEST FAILED\n");
        for(;;) __asm__ volatile("cli; hlt");
    }
    print("COMPUTATION A ITERATIONS: "); hex64(tsx_dispatch_count(0)); print("\n");
    print("COMPUTATION B ITERATIONS: "); hex64(tsx_dispatch_count(1)); print("\n");
    print("TSX: DISPATCH OK\n");
    print("EXECUTIVE IDLE - KERNEL CONTEXTS ONLY\n");
    for (;;) __asm__ volatile ("hlt":::"memory");
}
