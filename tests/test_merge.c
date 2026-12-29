#include <assert.h>
#include <stdio.h>
#include "control.h"
#include "config.h"
static void feed(u8 v,unsigned n) {while(n--) control_step(v,INITIAL_SPEED);}
static void start_lap(void) {
    assert(control_start(2));
    feed(2,512);
    ring_beep=0;feed(5,4);assert(ring_beep);ring_beep=0;
    feed(2,100);feed(3,1);assert(ring_beep);ring_beep=0;
    feed(2,ENTER_TICKS-1);assert(control_motion==3);
}
int main(void) {
    unsigned i,b;
    control_ready=1;
    for(b=5;b<=7;b+=2) {
        for(i=510;i<=769;i++) {
            start_lap();feed(2,i);feed(b,1);
            if(i>=511 && i<=766) {
                assert(control_motion==3);
                feed(2,ALIGN_TICKS-1);assert(control_motion==3);
                feed(2,EXIT_TICKS);feed(3,1);assert(control_left==4);
            } else assert(control_motion==1 && control_left==CROSS_SPEED);
            assert(!ring_beep);
        }
        start_lap();feed(2,700);feed(b,WIDE_TICKS);
        assert(!control_running && control_fault==FAULT_WIDE);
        start_lap();feed(2,700);feed(b,2);feed(10,1);
        assert(!control_running && control_fault==FAULT_OBSTACLE);
    }
    start_lap();feed(2,800);feed(6,2);feed(3,1);
    assert(control_left==4 && control_right==12);
    feed(5,5);feed(2,100);feed(1,1);
    assert(!ring_beep && control_motion==3);
    feed(2,1);assert(control_motion==1);
    /* Verify ordinary reverse reacquisition and sustained blank behaviour. */
    feed(0,LOST_TICKS-1);assert(!recovery_ticks);
    feed(0,1);assert(recovery_ticks);
    feed(0,RECOVERY_PAUSE_END+50);assert(control_motion==2);
    feed(2,24);assert(!recovery_ticks && control_running);
    feed(0,LOST_TICKS+RECOVERY_PAUSE_END);assert(control_motion==2);
#ifdef BACKOFF_LIMIT_TICKS
    feed(0,BACKOFF_LIMIT_TICKS-1);
    assert(control_motion==2 && control_running);
    feed(0,1);assert(!control_running && control_fault==FAULT_LOST && !control_motion);
    feed(2,30);assert(!control_running);
    assert(control_start(2));
#else
    feed(0,500);assert(control_running && control_motion==2);
#endif
    printf("PASS merge boundaries, wide stop, obstacle, no re-entry and loss %u ms\n", LOST_TICKS*CONTROL_PERIOD_MS);
    return 0;
}
