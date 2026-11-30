/* SPDX-License-Identifier: AGPL-3.0-only */
#include "physical.h"
#define FRAMES (1u<<20)
static uint8_t bitmap[FRAMES/8];
static uint32_t count, hint;
static uint32_t read32(const uint8_t *p) {
    return (uint32_t)p[0] | (uint32_t)p[1]<<8 | (uint32_t)p[2]<<16 | (uint32_t)p[3]<<24;
}
static uint64_t read64(const uint8_t *p) {
    return read32(p) | (uint64_t)read32(p+4)<<32;
}
static bool available(uint32_t i) {
    return (bitmap[i/8] & (1u<<(i%8))) != 0;
}
static void set(uint32_t i,bool free) {
    uint8_t mask=(uint8_t)(1u<<(i%8));
    if (free && !available(i)) { bitmap[i/8]|=mask; ++count; }
    else if (!free && available(i)) { bitmap[i/8]&=(uint8_t)~mask; --count; }
}
static void reset(void) {
    for(unsigned i=0;i<sizeof(bitmap);++i) bitmap[i]=0;
    count=0; hint=0;
}
/* Usable ranges round inward; reserved ranges round outward. */
static void range(uint64_t start,uint64_t length,bool free) {
    if(!length || start>=TSX_PHYS_LIMIT) return;
    uint64_t end=length>TSX_PHYS_LIMIT-start?TSX_PHYS_LIMIT:start+length;
    uint64_t first=free?(start+4095)/4096:start/4096;
    uint64_t last=free?end/4096:(end+4095)/4096;
    for(uint64_t i=first;i<last;++i) set((uint32_t)i,free);
}
bool tsx_phys_init(const void *info,size_t supplied,uint64_t info_phys,uint64_t kernel_end) {
    reset();
    if(!info || supplied<16 || info_phys<0x100000 || (info_phys&7) ||
       info_phys>=TSX_PHYS_LIMIT || kernel_end<0x100000 || kernel_end>TSX_PHYS_LIMIT) return false;
    const uint8_t *p=info;
    uint32_t total=read32(p);
    if(total<16 || (total&7) || total>supplied || total>TSX_BOOTINFO_LIMIT ||
       total>TSX_PHYS_LIMIT-info_phys || read32(p+4)!=0) return false;
    const uint8_t *map=0;
    uint32_t map_size=0, stride=0;
    bool ended=false;
    for(uint32_t off=8;off<total;) {
        if(total-off<8) return false;
        uint32_t type=read32(p+off),size=read32(p+off+4);
        if(size<8 || size>total-off) return false;
        if(type==0) {
            if(size!=8 || off+8!=total) return false;
            ended=true; break;
        }
        if(type==3) return false; /* no boot modules supported yet */
        if(type==6) {
            if(map || size<16) return false;
            stride=read32(p+off+8);
            if(stride<24 || read32(p+off+12)!=0 || (size-16)%stride) return false;
            map=p+off+16; map_size=size-16;
        }
        uint32_t padded=(size+7u)&~7u;
        if(padded>total-off) return false;
        off+=padded;
    }
    if(!ended || !map) return false;
    /* Available records first, then all non-available records override. */
    for(unsigned pass=0;pass<2;++pass) {
        for(uint32_t off=0;off<map_size;off+=stride) {
            const uint8_t *e=map+off;
            bool usable=read32(e+16)==1;
            if(usable==(pass==0)) range(read64(e),read64(e+8),usable);
        }
    }
    range(0,kernel_end,false);
    range(info_phys,total,false);
    return count!=0;
}
uint32_t tsx_phys_free_count(void) { return count; }
/* Early, monotone allocator. Frame zero is never allocated. No free yet. */
uint64_t tsx_phys_alloc(void) {
    if(!count) return 0;
    while(hint<FRAMES && !available(hint)) ++hint;
    if(hint==FRAMES) return 0;
    uint32_t i=hint++;
    set(i,false);
    return (uint64_t)i*TSX_FRAME_SIZE;
}
