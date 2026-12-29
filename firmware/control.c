#include "config.h"
#include "control.h"

flag control_ready;
flag control_running;
flag ring_beep;
u8 control_fault;
u8 calibration_step;
u8 sensor_baseline;
u8 control_left;
u8 control_right;
u8 control_motion;
u8 recovery_ticks;
static u8 centered_ticks;
static u8 sharp_ticks;
static u8 lost_ticks;
static u8 wide_ticks; /* normal wide-track timer, or line-confirm counter in recovery */
static u8 cross_hold;
static u8 last_turn; /* 0 none, 1 left, 2 right */

/* At start, two 256-update periods inhibit only the marker detector.
   WAIT_MARK samples the marker. LAP_FIRST through MERGE keep the V5B timing. */
enum { START_FIRST, START_SECOND, WAIT_MARK, LAP_FIRST, LAP_SECOND, MERGE,
       DONE, APPROACH, LEAVE, ENTER, ALIGN = ENTER + LEAVE - LAP_FIRST };
static u8 ring;
static u8 ring_ticks;

void control_stop(u8 reason)
{
    control_running = 0;
    control_fault = reason;
    control_left = control_right = 0;
    control_motion = 0;
    recovery_ticks = 0;
}

u8 control_start(u8 raw)
{
    u8 sensors;
    sensors = raw ^ sensor_baseline;
    if (!control_ready || (sensors & SENSOR_OBSTACLE_MASK) ||
        !(sensors & SENSOR_LINE_MASK) || (sensors & 5) == 5) return 0;
    ring = START_FIRST;
    ring_ticks = 0;
    centered_ticks = 0;
    lost_ticks = wide_ticks = cross_hold = last_turn = sharp_ticks = 0;
    recovery_ticks = 0;
    control_fault = FAULT_NONE;
    control_running = 1;
    return 1;
}

static void set_side(u8 side, u8 duty)
{
    if (side == 1) control_left = duty;
    else control_right = duty;
}

static void boost_corner(u8 side, u8 speed)
{
    u8 duty;
    /* A3 requests pivot on the first update, for at most 30 updates. */
    if (sharp_ticks >= TURN_REVERSE_TICKS) return;
    ++sharp_ticks;
    duty = (speed < TURN_REVERSE_DUTY) ? speed : TURN_REVERSE_DUTY;
    control_motion = side + 2;
    set_side(side, duty);
}

void control_step(u8 raw, u8 speed)
{
    u8 sensors;
    u8 line;
    u8 crossing_speed;
    if (!control_running) return;
    control_motion = 1;
    sensors = raw ^ sensor_baseline;
    if (sensors & SENSOR_OBSTACLE_MASK) {
        control_stop(FAULT_OBSTACLE);
        return;
    }
    line = sensors & SENSOR_LINE_MASK;
    if (line != 2) centered_ticks = 0;
    crossing_speed = (speed < CROSS_SPEED) ? speed : CROSS_SPEED;
    if (recovery_ticks) {
        if ((line & 5) == 5) line = 0; /* ambiguous crossing is not reacquisition */
        if (recovery_ticks != RECOVERY_REVERSE_STATE) ++recovery_ticks;
        control_left = control_right = control_motion = 0;
        if (recovery_ticks == RECOVERY_REVERSE_STATE) {
            if (line) {
                if (++wide_ticks >= RECOVERY_FOUND_TICKS) {
                    ++recovery_ticks; /* stop now, then settle before a second check */
                    return;
                }
            } else wide_ticks = 0;
            /* Count only reverse requests. At entry lost_ticks is LOST_TICKS.
               Stop at wrap before issuing another backward request. */
            if (++lost_ticks == 0) {
                control_stop(FAULT_LOST);
                return;
            }
            control_motion = 2;
            control_left = control_right = (speed < RECOVERY_DUTY) ? speed : RECOVERY_DUTY;
        } else if (recovery_ticks >= RECOVERY_SETTLE_END) {
            if (line) recovery_ticks = lost_ticks = wide_ticks = cross_hold = sharp_ticks = 0;
            else {
                recovery_ticks = RECOVERY_REVERSE_STATE;
                wide_ticks = 0; /* line vanished while settling: resume backoff */
            }
        }
        return;
    }
    if (ring == WAIT_MARK) {
        if (line != 5) ring_ticks = 0;
        else if (++ring_ticks == MARKER_SAMPLES) {
            ring = APPROACH;
            ring_beep = 1;
            ring_ticks = 0;
        }
    } else if (ring <= MERGE && ++ring_ticks == 0) ++ring;
    if ((line & 5) == 5) {
        if (++wide_ticks >= WIDE_TICKS) {
            control_stop(FAULT_WIDE);
            return;
        }
        /* A fork may cover both outer probes. Keep the bounded entry
           pivot active, but count wide samples for the stop above. */
        if (ring == MERGE) {
            ring = ALIGN;
            ring_ticks = ENTER_TICKS - ALIGN_TICKS;
        }
        if (ring < ENTER) {
            cross_hold = CROSS_HOLD_TICKS;
            lost_ticks = 0;
            last_turn = 0;
            sharp_ticks = 0;
            control_left = control_right = crossing_speed;
            return;
        }
    } else wide_ticks = 0;
    if (cross_hold) {
        cross_hold--;
        control_left = control_right = crossing_speed;
        return;
    }
    if (ring == APPROACH) {
        /* Skip the near, incoming arc. Only a left probe can pick the far fork. */
        if (++ring_ticks == 0) ring = WAIT_MARK;
        else if (ring_ticks < SKIP_FORK_TICKS) {
            if (line & 1) line = 2;
        } else if (line & 1) {
            ring = ENTER;
            ring_beep = 1;
            ring_ticks = 0;
        }
    } else if (ring == LEAVE) {
        /* Ignore only the left branch. Right corrections and loss stay active. */
        if (line & 1) line = 2;
        if (++ring_ticks == EXIT_TICKS) ring = DONE;
    }
    if (ring >= ENTER) {
        /* Permit one pivot update per entry tick. The ordinary corner
           budget is exhausted on exit, so no extra 120 ms is appended. */
        sharp_ticks = TURN_REVERSE_TICKS - 1;
        if (line) line = 1;
        if (++ring_ticks == ENTER_TICKS) {
            ring -= ENTER - LAP_FIRST; /* ENTER -> LAP_FIRST, ALIGN -> LEAVE */
            ring_ticks = 0;
        }
    }
    if (line == 0) {
        if (++lost_ticks >= LOST_TICKS) {
            /* A loss before entry must still permit a fresh marker later. */
            if (ring > WAIT_MARK) ring = DONE;
            recovery_ticks = 1; /* line == 0 already cleared wide_ticks. */
            control_left = control_right = control_motion = 0;
            return;
        }
        control_left = control_right = crossing_speed;
        if (last_turn) {
            set_side(last_turn, 0);
            if (lost_ticks >= LOST_BOOST_START && lost_ticks < LOST_BOOST_END) {
                control_motion = last_turn + 2;
                set_side(last_turn, (speed < LOST_BOOST_DUTY) ? speed : LOST_BOOST_DUTY);
            } else boost_corner(last_turn, crossing_speed);
        }
        return;
    }
    lost_ticks = 0;
    control_left = control_right = speed;
    if (line == 2) {
        last_turn = sharp_ticks = 0;
        if (centered_ticks < STRAIGHT_TICKS) ++centered_ticks;
        if (centered_ticks == STRAIGHT_TICKS && speed < MAX_SPEED)
            control_left = control_right = speed + 1;
        return;
    }
    sensors = (line & 1) ? 1 : 2;
    if (last_turn != sensors) sharp_ticks = 0;
    last_turn = sensors;
    if (line & 2) {
        sharp_ticks = 0;
        set_side(last_turn, speed / MILD_TURN_DIVISOR);
    } else {
        set_side(last_turn, 0);
        boost_corner(last_turn, speed);
    }
}
