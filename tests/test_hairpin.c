#include <assert.h>
#include <stdio.h>
#include "firmware_host.c"
#ifdef RIGHT_REVERSE_DUTY
#define RCAP 9
#else
#define RCAP 7
#endif
int main(void) {
    unsigned sp,i;
    control_ready=1;
    for (sp=MIN_SPEED;sp<=MAX_SPEED;sp++){
        assert(control_start(2));
        control_step(6,sp);
        assert(control_motion==1 && control_left==sp && control_right==sp/3);
        for(i=0;i<TURN_REVERSE_TICKS;i++){
            control_step(4,sp);
            assert(control_motion==4 && control_left==sp && control_right==(sp<RCAP?sp:RCAP));
        }
        control_step(4,sp);assert(control_motion==1 && control_right==0);
        control_step(2,sp);control_step(4,sp);control_step(0,sp);
        assert(control_motion==4 && control_right==(sp<6?sp:6));
        control_step(2,sp);control_step(1,sp);
        assert(control_motion==3 && control_left==(sp<7?sp:7) && control_right==sp);
    }
    handle_key(4,0);
    speed=12;
    for(i=0;i<20;i++) handle_key(5,0);
    assert(speed==15);
    handle_key(8,0);assert(speed==15);
    for(i=0;i<20;i++) handle_key(6,0);
    assert(speed==4);
    handle_key(8,0);assert(speed==4);
    printf("PASS turn PWM cap %d, 12 speed settings, recovery, steering budget, speed keys\n",RCAP);
    return 0;
}
