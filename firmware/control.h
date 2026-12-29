#ifndef CAR_CONTROL_H
#define CAR_CONTROL_H
#include "nec.h"

/* Normalized bits: left/center/right black, left/right obstacle. */
#define SENSOR_LINE_MASK 7
#define SENSOR_OBSTACLE_MASK 24
#define FAULT_NONE 0
#define FAULT_OBSTACLE 1
#define FAULT_LOST 2
#define FAULT_WIDE 3
#define FAULT_WATCHDOG 4

extern flag control_ready;
extern flag control_running;
extern flag ring_beep;
extern u8 control_fault;
extern u8 calibration_step;
extern u8 sensor_baseline;
extern u8 control_left;
extern u8 control_right;
extern u8 control_motion; /* 0 stop, 1 forward, 2 backward, 3/4 pivot */
extern u8 recovery_ticks; /* 0 normal; holds at REVERSE_STATE until confirmed line */

void control_stop(u8 reason);
/* First capture white/no obstacles; then toggle each bit; finally return white.
   Returns 0 rejection, 1 accepted step, 2 calibration complete. */
u8 control_calibrate(u8 raw);
u8 control_start(u8 raw);
/* Call every 5 ms with three-sample debounced inputs. */
void control_step(u8 raw, u8 speed);
#endif
