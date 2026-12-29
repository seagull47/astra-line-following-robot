#include <assert.h>
#include <stdio.h>
#include "control.h"
#include "config.h"
static void run(u8 v,unsigned ticks) {
    while (ticks--) control_step(v,INITIAL_SPEED);
}
int main(void) {
    unsigned i;
    control_ready=1;
    for(i=0;i<=512;i++){
        assert(control_start(2));ring_beep=0;
        run(2,i);run(5,3);
        assert(!!ring_beep==(i==512));
    }
    assert(control_start(2));ring_beep=0;
    run(2,265);run(5,10);run(2,268);run(3,1);
    assert(!ring_beep && control_motion==1 && control_left==4);
    run(2,12);run(5,4);assert(ring_beep);ring_beep=0;
    run(2,140);run(3,1);assert(ring_beep && control_motion==3);
    assert(control_start(2));ring_beep=0;
    run(0,LOST_TICKS+RECOVERY_PAUSE_END+4);
    run(2,600);run(5,3);assert(ring_beep);
    assert(control_start(2));ring_beep=0;
    run(5,WIDE_TICKS);assert(!control_running && control_fault==FAULT_WIDE && !ring_beep);
    assert(control_start(2));run(10,1);assert(!control_running && control_fault==FAULT_OBSTACLE);
    puts("PASS launch guard, recovery, marker rearm, obstacle and wide-stop");
    return 0;
}
