#include <assert.h>
#include <stdio.h>
#include "control.h"
#include "config.h"
int main(void) {
 unsigned i; sensor_baseline=24; control_ready=1; assert(control_start(26));
 for(i=0;i<LOST_TICKS-1;i++) control_step(24,INITIAL_SPEED);
 assert(!recovery_ticks && control_running);
 control_step(24,INITIAL_SPEED); assert(recovery_ticks);
 for(i=0;i<RECOVERY_PAUSE_END;i++) control_step(24,INITIAL_SPEED);
 assert(control_motion==2 && recovery_ticks==RECOVERY_REVERSE_STATE);
 for(i=0;i<BACKOFF_LIMIT_TICKS-RECOVERY_FOUND_TICKS;i++) { control_step(24,INITIAL_SPEED); assert(control_running && control_motion==2); }
 for(i=0;i<RECOVERY_FOUND_TICKS;i++) control_step(26,INITIAL_SPEED);
 assert(control_motion==0);
 for(i=0;i<15;i++) control_step(26,INITIAL_SPEED);
 assert(!recovery_ticks && control_running);
 /* A first hit after spending the entire reverse budget cannot qualify. */
 for(i=0;i<LOST_TICKS+RECOVERY_PAUSE_END+BACKOFF_LIMIT_TICKS-1;i++) control_step(24,INITIAL_SPEED);
 assert(control_running && control_motion==2);
 control_step(26,INITIAL_SPEED);
 assert(!control_running && control_motion==0 && control_fault==FAULT_LOST);
 assert(control_start(26));
 control_stop(FAULT_NONE); assert(!control_running);
 puts("PASS 500ms loss, bounded pause, limited reverse, line reacquisition and stop"); return 0;
}
