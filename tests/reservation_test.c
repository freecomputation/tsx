/* SPDX-License-Identifier: AGPL-3.0-only */
#include "../kernel/time/reservation.h"
#include <assert.h>
#include <stdio.h>

static void admission(void) {
    struct tsx_clock c;
    tsx_clock_init(&c);
    assert(tsx_admit(&c,0,10) < 0);
    assert(tsx_admit(&c,1,0) < 0);
    assert(tsx_admit(&c,11,10) < 0);
    assert(tsx_admit(&c,1,1) < 0);
    assert(tsx_admit(&c,4,10) == 0);
    assert(tsx_admit(&c,5,10) == 1);
    assert(tsx_admit(&c,1,100) < 0);
    assert(c.count == 2 && c.utilization == TSX_UTIL_LIMIT);
    assert(tsx_tick(&c) == 0);
    assert(tsx_admit(&c,1,100) < 0);
    assert(!tsx_set_runnable(&c,2,false));
    tsx_clock_init(&c);
    for (unsigned i=0; i<TSX_RESERVATIONS; ++i)
        assert(tsx_admit(&c,1,1000)==(int)i);
    assert(tsx_admit(&c,1,1000)<0);
    tsx_clock_init(&c);
    assert(tsx_admit(&c,1,3)==0 && c.utilization==333334);
    assert(tsx_admit(&c,UINT32_MAX/2,UINT32_MAX)==1);
}
static void blocked(void) {
    struct tsx_clock c;
    tsx_clock_init(&c);
    assert(tsx_admit(&c,2,5)==0);
    assert(tsx_tick(&c)==0);
    assert(tsx_set_runnable(&c,0,false));
    for (unsigned i=0;i<5;++i) assert(tsx_tick(&c)==TSX_IDLE);
    assert(c.slots[0].charged==1 && c.slots[0].remaining==2);
    assert(tsx_set_runnable(&c,0,true));
    assert(tsx_tick(&c)==0);
    assert(tsx_tick(&c)==0);
    assert(tsx_tick(&c)==TSX_IDLE);
    assert(c.slots[0].charged==3);
}
static void exhaustive(void) {
    unsigned cases=0;
    for (uint32_t p=2;p<=12;++p)
    for (uint32_t q=1;q<=p;++q)
    for (uint32_t s=2;s<=12;++s)
    for (uint32_t b=1;b<=s;++b) {
        struct tsx_clock c;
        tsx_clock_init(&c);
        if (tsx_admit(&c,q,p)<0 || tsx_admit(&c,b,s)<0) continue;
        unsigned used[2]={0,0}, idle=0;
        for (unsigned n=0;n<2*p*s;++n) {
            /* Independent per-period accounting for two synchronous tasks. */
            if (n && n%p==0) { assert(used[0]==q); used[0]=0; }
            if (n && n%s==0) { assert(used[1]==b); used[1]=0; }
            int pick=tsx_tick(&c);
            if (pick==0) assert(++used[0]<=q);
            else if (pick==1) assert(++used[1]<=b);
            else { assert(pick==TSX_IDLE); ++idle; }
            assert(c.slots[0].charged+c.slots[1].charged+idle==c.now);
        }
        assert(used[0]==q && used[1]==b);
        ++cases;
    }
    printf("PASS: %u admitted EDF task pairs across two common periods\n",cases);
}
int main(void) {
    admission(); blocked(); exhaustive();
    struct tsx_clock c;
    tsx_clock_init(&c);
    c.now=UINT64_MAX-UINT32_MAX;
    assert(tsx_tick(&c)==TSX_CLOCK_END);
    puts("PASS: admission, blocking, replenishment, conservation, clock boundary");
    return 0;
}
