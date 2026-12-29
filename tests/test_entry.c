#include <stdio.h>
#include <assert.h>
#include "firmware_host.c"

static void sample(unsigned v) {
    unsigned i;
    LINE_L=v&1; LINE_C=(v>>1)&1; LINE_R=(v>>2)&1;
    OBSTACLE_L=(v>>3)&1; OBSTACLE_R=(v>>4)&1;
    service();
    for (i=0;i<16;++i) timer0_isr();
}
static void run(unsigned v,unsigned n) {while(n--) sample(v);}
static void enter(void) {
    handle_key(4,0);
    run(2,200);
    handle_key(7,0);
    assert(control_running);
    run(2,512);
    run(5,4);
    assert(buzzer_ms==66);
    run(2,45);
    run(3,5);
    assert(requested_motion==FORWARD);
    run(2,58);
    run(3,2);
    assert(buzzer_ms==66 && requested_motion==LEFT);
}
int main(void) {
    unsigned i,b,j,turns,wp,breaks;
    speed=INITIAL_SPEED;
    run(0,64);
    for (b=5;b<=7;b+=2) {
        enter();
        turns=1; wp=breaks=0;
        /* At 40 ms, a synthetic 24 ms wide patch followed by center. */
        for(i=1;i<55;i++){
            sample((i>=9 && i<15) ? b:2);
            if(requested_motion==LEFT) ++turns;
            if(left_state==2) ++wp;
            if(i>=8 && left_state!=2) ++breaks;
        }
        printf("wide=%u, pivot request in first 220 ms=%u ms, reverse state samples=%u, non-reverse after 32 ms=%u\n",b,turns*4,wp,breaks);
#ifndef TRACE_ONLY
        assert(turns==55 && breaks==0);
        sample(2);assert(requested_motion==FORWARD);
        enter();
        run(b,WIDE_TICKS); assert(control_running);
        sample(b); assert(!control_running && control_fault==FAULT_WIDE && !LEFT_EN && !RIGHT_EN);
        enter();
        run(b,10); run(b|8,2);
        assert(!control_running && control_fault==FAULT_OBSTACLE && !LEFT_EN && !RIGHT_EN);
        enter();
        run(b,10);handle_key(4,0);timer0_isr();
        assert(!control_running && requested_motion==STOP && !LEFT_EN && !RIGHT_EN);
        for(j=1;j<55;++j) {
            enter();
            run(3,j-1);run(b,1);run(6,54-j);
            assert(requested_motion==LEFT);
            sample(6); assert(requested_motion==FORWARD);
            run(6,11); assert(right_duty==4); /* allow majority filter + hold after entry */
        }
        assert(control_start(2));
        control_step(b,12);
        for(j=0;j<CROSS_HOLD_TICKS;++j) {
            control_step(3,12);
            assert(control_left==6 && control_right==6);
        }
        control_step(3,12);assert(control_left==4 && control_right==12);
#endif
    }
    return 0;
}
