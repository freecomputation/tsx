/* SPDX-License-Identifier: AGPL-3.0-only */
#include "../kernel/mm/physical.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void w32(uint8_t *p,uint32_t n) {
    for(unsigned i=0;i<4;++i) p[i]=(uint8_t)(n>>(8*i));
}
static void w64(uint8_t *p,uint64_t n) { w32(p,(uint32_t)n); w32(p+4,(uint32_t)(n>>32)); }
static void entry(uint8_t *p,uint64_t start,uint64_t size,uint32_t type) {
    w64(p,start); w64(p+8,size); w32(p+16,type); w32(p+20,0);
}
int main(void) {
    uint8_t p[128]={0};
    w32(p,128); w32(p+8,6); w32(p+12,112); w32(p+16,24);
    entry(p+24,0x100001,0x9fff,1); /* frames 0x101000 through 0x109000 */
    entry(p+48,0x104fff,2,2); /* deny two frames */
    entry(p+72,0xfffff000,UINT64_MAX,1); /* clip at 4 GiB */
    entry(p+96,0x100000000,0x1000,1); /* outside current map */
    w32(p+124,8);
    assert(tsx_phys_init(p,sizeof p,0x106008,0x102000));
    const uint64_t expected[]={0x102000,0x103000,0x107000,0x108000,0x109000,0xfffff000};
    assert(tsx_phys_free_count()==sizeof expected/sizeof *expected);
    for(unsigned i=0;i<sizeof expected/sizeof *expected;++i)
        assert(tsx_phys_alloc()==expected[i]);
    assert(tsx_phys_alloc()==0 && tsx_phys_free_count()==0);
    assert(!tsx_phys_init(p,127,0x106008,0x102000));
    assert(!tsx_phys_init(p,128,0xffffffc0,0x102000));
    w32(p+16,0); assert(!tsx_phys_init(p,128,0x106008,0x102000));
    w32(p+16,24); w32(p+124,7); assert(!tsx_phys_init(p,128,0x106008,0x102000));
    assert(tsx_phys_alloc()==0);
    puts("PASS: physical map bounds, overlap precedence, reservations, exhaustion and 4 GiB clipping");
}
