#include <assert.h>
#include <stdio.h>
#include "control.h"
#include "config.h"
int main(void) {
 unsigned i;
 sensor_baseline=24; control_ready=1; assert(control_start(26));
 control_step(24^3,INITIAL_SPEED); assert(control_motion==1 && control_left==INITIAL_SPEED/MILD_TURN_DIVISOR && control_right==INITIAL_SPEED);
 control_step(24^1,INITIAL_SPEED); assert(control_motion==3 && control_left==TURN_REVERSE_DUTY && control_right==INITIAL_SPEED);
 /* Brief 000 (< LOST_BOOST_START) stays at fast11 mild crossing_speed, never fires 50% slam */
 for(i=1;i<LOST_BOOST_START;i++) {
  control_step(24^0,INITIAL_SPEED);
  assert(control_left<=CROSS_SPEED && control_right==CROSS_SPEED);
 }
 /* Confirmed corner overshoot (LOST_BOOST_START..LOST_BOOST_END-1) escalates to LOST_BOOST_DUTY (50%) */
 for(i=LOST_BOOST_START;i<LOST_BOOST_END;i++) {
  control_step(24^0,INITIAL_SPEED);
  assert(control_motion==3 && control_left==LOST_BOOST_DUTY && control_right==CROSS_SPEED);
 }
 /* After LOST_BOOST_END, stops reversing */
 control_step(24^0,INITIAL_SPEED);
 assert(control_motion==1 && control_left==0 && control_right==CROSS_SPEED);
 /* Straight white gap (from line==2, last_turn==0) never reverses */
 control_step(24^2,INITIAL_SPEED); assert(control_motion==1 && control_left==INITIAL_SPEED && control_right==INITIAL_SPEED);
 for(i=0;i<LOST_TICKS-1;i++) {
  control_step(24^0,INITIAL_SPEED);
  assert(control_motion==1 && control_left==CROSS_SPEED && control_right==CROSS_SPEED);
 }
 control_step(24^6,INITIAL_SPEED); assert(control_motion==1 && control_right==INITIAL_SPEED/MILD_TURN_DIVISOR);
 control_step(24^4,INITIAL_SPEED); assert(control_motion==4 && control_right==TURN_REVERSE_DUTY);
 control_step(24^7,INITIAL_SPEED); assert(control_motion==1 && control_left==control_right);
 puts("PASS fast11 straight stability + delayed corner-save strong pivot + straight gap");
 return 0;
}
