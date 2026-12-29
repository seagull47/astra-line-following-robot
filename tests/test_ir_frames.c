#include <assert.h>
#include <stdio.h>
#include "config.h"
#include "nec.h"
static void check_frame(unsigned char k) {
    unsigned char bytes[4]={0,255,k,(unsigned char)~k};
    unsigned i;
    assert(nec_edge(IR_TICKS_US(13500),0)==NEC_NONE);
    for(i=0;i<32;i++) {
        u16 ticks=(bytes[i/8]&(1u<<(i%8)))?IR_TICKS_US(2250):IR_TICKS_US(1125);
        assert(nec_edge(ticks,0)==(i==31?NEC_FRAME:NEC_NONE));
    }
    assert(nec_command==k && nec_address==0);
    assert(nec_edge(IR_TICKS_US(11250),0)==NEC_REPEAT);
}
int main(void) {
    unsigned i,j;
    for(i=0;i<256;i++){
        nec_edge(IR_TICKS_US(13500),0);
        for(j=0;j<i%32;j++) nec_edge(IR_TICKS_US(1125),0);
        if(i%3==0)nec_reset();
        else assert(nec_edge(50,i%3==1)==NEC_NONE);
        check_frame((unsigned char)i);
    }
    puts("PASS NEC reset, overflow, invalid timing, 256 commands and repeats");
    return 0;
}
