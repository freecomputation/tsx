/* SPDX-License-Identifier: AGPL-3.0-only */
#include "virtual.h"
#include <stdint.h>
#define PRESENT UINT64_C(1)
#define WRITE UINT64_C(2)
#define USER UINT64_C(4)
#define LARGE UINT64_C(128)
#define NX (UINT64_C(1)<<63)
#define EFER 0xc0000080u
#define NXE (UINT64_C(1)<<11)
#define WP (UINT64_C(1)<<16)
extern uint64_t tsx_boot_pd[2048];
extern char _kernel_start[],_text_start[],_text_end[],_rodata_end[];
static uint64_t first_pt[512] __attribute__((aligned(4096)));
static void cpuid(uint32_t leaf,uint32_t *a,uint32_t *d) {
    uint32_t b,c;
    __asm__ volatile("cpuid":"=a"(*a),"=b"(b),"=c"(c),"=d"(*d):"a"(leaf),"c"(0));
}
static uint64_t rdmsr(uint32_t n) {
    uint32_t lo,hi;
    __asm__ volatile("rdmsr":"=a"(lo),"=d"(hi):"c"(n));
    return lo | (uint64_t)hi<<32;
}
static void wrmsr(uint32_t n,uint64_t v) {
    __asm__ volatile("wrmsr"::"c"(n),"a"((uint32_t)v),"d"((uint32_t)(v>>32)):"memory");
}
static uint64_t read_cr0(void) {
    uint64_t v;
    __asm__ volatile("mov %%cr0,%0":"=r"(v));
    return v;
}
static bool in(uintptr_t x,const char *begin,const char *end) {
    return x>=(uintptr_t)begin && x<(uintptr_t)end;
}
bool tsx_vm_protect_kernel(void) {
    /* Single BSP, interrupts disabled, no device driver mappings yet. */
    uint32_t a,d;
    cpuid(0x80000000u,&a,&d);
    if(a<0x80000001u) return false;
    cpuid(0x80000001u,&a,&d);
    if(!(d&(1u<<20))) return false;
    if(((uintptr_t)_text_start | (uintptr_t)_text_end | (uintptr_t)_rodata_end) & 4095u)
        return false;
    wrmsr(EFER,rdmsr(EFER)|NXE);
    first_pt[0]=0; /* trap null dereferences */
    for(unsigned j=1;j<512;++j) {
        uintptr_t addr=(uintptr_t)j*4096u;
        uint64_t flags=PRESENT|WRITE|NX;
        if(in(addr,_text_start,_text_end)) flags=PRESENT;
        else if(in(addr,_kernel_start,_rodata_end)) flags=PRESENT|NX;
        first_pt[j]=addr|flags;
    }
    /* All other initial identity-mapped regions remain supervisor-only,
       writable and non-executable. No kernel driver should treat this
       broad mapping as a general-purpose MMIO mapping. */
    for(unsigned j=1;j<2048;++j) tsx_boot_pd[j]|=NX;
    tsx_boot_pd[0]=(uintptr_t)first_pt|PRESENT|WRITE;
    uint64_t cr3;
    __asm__ volatile("mov %%cr3,%0; mov %0,%%cr3":"=&r"(cr3)::"memory");
    uint64_t cr0=read_cr0()|WP;
    __asm__ volatile("mov %0,%%cr0"::"r"(cr0):"memory");
    unsigned text=(unsigned)((uintptr_t)_text_start/4096);
    unsigned data=(unsigned)((uintptr_t)first_pt/4096);
    return (rdmsr(EFER)&NXE) && (read_cr0()&WP) &&
        first_pt[0]==0 && !(tsx_boot_pd[0]&(LARGE|USER)) &&
        (first_pt[text]&(PRESENT|WRITE|USER|NX))==PRESENT &&
        (first_pt[data]&(PRESENT|WRITE|USER|NX))==(PRESENT|WRITE|NX) &&
        (tsx_boot_pd[1]&(LARGE|NX|USER))==(LARGE|NX);
}
