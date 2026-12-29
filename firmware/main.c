#include <REG52.H>
#include "config.h"
#include "nec.h"
#include "control.h"

sbit LEFT_A = P1^2;
sbit LEFT_B = P1^3;
sbit RIGHT_A = P1^4;
sbit RIGHT_B = P1^5;
sbit LEFT_EN = P1^6;
sbit RIGHT_EN = P1^7;
sbit IR_INPUT = P3^3;
sbit BUZZER = P2^3;
/* Schematic networks; commissioning verifies each channel before auto start. */
sbit LINE_L = P3^7;
sbit LINE_C = P0^0;
sbit LINE_R = P3^6;
sbit OBSTACLE_L = P3^4;
sbit OBSTACLE_R = P3^5;

#define STOP 0
#define FORWARD 1
#define BACKWARD 2
#define LEFT 3
#define RIGHT 4
#define KEY_COUNT 9

static volatile u16 milliseconds;
static volatile u16 drive_lease;
static volatile u16 buzzer_ms;
static volatile u8 requested_motion;
static volatile u8 left_duty;
static volatile u8 right_duty;
static volatile flag service_due;
static volatile flag watchdog_trip;
static volatile flag repeat_allowed;
static volatile u8 repeat_age;
static u8 ramp_limit;
static u8 ramp_ms;
static u8 left_state;
static u8 right_state;
static u8 left_wait;
static u8 right_wait;
static u8 phase;
static u8 sub_tick;
static u8 service_divider;
static u8 speed;

static volatile flag event_ready;
static volatile u8 event_type;
static volatile u8 event_command;
static volatile u8 event_address;
static volatile u16 event_time;
/* Captured remote, ordered 2, 8, 4, 6, 5, VOL+, VOL-, 0, EQ. */
/* On C51 the lookup table can be read directly from program memory. */
#ifdef HOST_TEST
#define KEY_ROM
#else
#define KEY_ROM code
#endif
static const u8 KEY_ROM keys[KEY_COUNT] = { 0x18, 0x52, 0x08, 0x5A, 0x1C, 0x15, 0x07, 0x16, 0x09 };
static flag have_activity;
static u16 last_activity;
static u8 last_key;
static u16 last_valid_time;
static u16 last_speed_change;
static u8 candidate;
static u8 previous_sample;
static u8 stable_raw;
static u8 stable_count;

static void directions_off(void)
{
    LEFT_EN = RIGHT_EN = 0;
    LEFT_A = LEFT_B = RIGHT_A = RIGHT_B = 0;
}

void timer0_isr(void) interrupt 1 using 1
{
    u8 wanted_left;
    u8 wanted_right;
    if (++sub_tick == 4) {
        sub_tick = 0;
        EX1 = 0;
        milliseconds++;
        EX1 = 1;
        if (++service_divider == CONTROL_PERIOD_MS) {
            service_divider = 0;
            service_due = 1;
        }
        /* Expiry also cancels an autonomous pause, whose motion is STOP. */
        if (drive_lease && --drive_lease == 0) watchdog_trip = 1;
        if (repeat_age < 255) repeat_age++;
        if (repeat_age >= REPEAT_WINDOW_MS) repeat_allowed = 0;
        if (!drive_lease) {
            requested_motion = STOP;
        }
        if (requested_motion != STOP && (left_state || right_state) &&
            ++ramp_ms >= (requested_motion == BACKWARD ? REVERSE_RAMP_STEP_MS : RAMP_STEP_MS)) {
            ramp_ms = 0;
            if (ramp_limit < PWM_STEPS) ramp_limit++;
        }
        if (buzzer_ms) buzzer_ms--;
        BUZZER = (buzzer_ms == 0);
    }
    if (requested_motion == STOP) {
        directions_off();
        left_state = right_state = left_wait = right_wait = 0;
        ramp_limit = ramp_ms = 0;
    } else {
        /* Motion codes 1/4 drive left forward; 1/3 drive right forward. */
        wanted_left = (requested_motion & 2) ? 2 : 1;
        wanted_right = (requested_motion & 1) ? 1 : 2;
        if (left_state && right_state && left_state != wanted_left && right_state != wanted_right)
            ramp_limit = ramp_ms = 0;
        /* Each bridge has its own break-before-make interval. The other side
           keeps driving, and an inner reversal does not reset the start ramp. */
        if (left_state != wanted_left) {
            LEFT_EN = LEFT_A = LEFT_B = 0;
            left_state = 0;
            if (!left_wait) left_wait = REVERSAL_TICKS;
            if (--left_wait == 0) {
                LEFT_A = (wanted_left == 1) ^ LEFT_REVERSED;
                LEFT_B = (wanted_left != 1) ^ LEFT_REVERSED;
                left_state = wanted_left;
            }
        } else LEFT_EN = (phase < left_duty && phase < ramp_limit);
        if (right_state != wanted_right) {
            RIGHT_EN = RIGHT_A = RIGHT_B = 0;
            right_state = 0;
            if (!right_wait) right_wait = REVERSAL_TICKS;
            if (--right_wait == 0) {
                RIGHT_A = (wanted_right == 1) ^ RIGHT_REVERSED;
                RIGHT_B = (wanted_right != 1) ^ RIGHT_REVERSED;
                right_state = wanted_right;
            }
        } else RIGHT_EN = (phase < right_duty && phase < ramp_limit);
    }
    if (++phase >= PWM_STEPS) phase = 0;
}

void int1_isr(void) interrupt 2 using 2
{
    u16 ticks;
    u8 overflow;
    u8 result;
    TR1 = 0;
    ticks = ((u16)TH1 << 8) | TL1;
    overflow = TF1;
    TH1 = TL1 = 0;
    TF1 = 0;
    TR1 = 1;
    result = nec_edge(ticks, overflow);
    if (result != NEC_NONE) {
        event_type = result;
        event_command = nec_command;
        event_address = nec_address;
        event_time = milliseconds;
        event_ready = 1;
    }
}

static void notify(u16 duration)
{
    EA = 0;
    buzzer_ms = duration;
    EA = 1;
}

static void motor_request(u8 motion, u8 ld, u8 rd, u16 lease)
{
    EA = 0;
    left_duty = ld;
    right_duty = rd;
    drive_lease = lease;
    requested_motion = motion;
    EA = 1;
}

static void stop_car(u8 reason)
{
    control_stop(reason);
    motor_request(STOP, 0, 0, 0);
    repeat_allowed = 0;
}

static u8 read_sensors(void)
{
    u8 raw = 0;
    if (LINE_L) raw |= 1;
    if (LINE_C) raw |= 2;
    if (LINE_R) raw |= 4;
    if (OBSTACLE_L) raw |= 8;
    if (OBSTACLE_R) raw |= 16;
    return raw;
}

static void service(void)
{
    u8 raw;
    EA = 0;
    service_due = 0;
    EA = 1;
    raw = read_sensors();
    /* Per-bit majority: a chattering line probe must not mask an obstacle. */
    stable_raw = (raw & candidate) | (raw & previous_sample) | (candidate & previous_sample);
    previous_sample = candidate;
    candidate = raw;
    /* On power-up, sample the white, obstacle-free baseline after about 252 ms. */
    if (stable_count < 63) {
        stable_count++;
        if (stable_count == 63) {
            sensor_baseline = stable_raw;
            control_ready = 1;
        }
    }
    if (watchdog_trip) {
        watchdog_trip = 0;
        stop_car(FAULT_WATCHDOG);
    }
    if (control_ready && ((stable_raw ^ sensor_baseline) & SENSOR_OBSTACLE_MASK)) {
        if (control_running || requested_motion != STOP) notify(300);
        stop_car(FAULT_OBSTACLE);
    }
    if (control_running) {
        control_step(stable_raw, speed);
        if (ring_beep) {
            ring_beep = 0;
            notify(70);
        }
        if (control_running) motor_request(control_motion, control_left, control_right, AUTO_LEASE_MS);
        else {
            motor_request(STOP, 0, 0, 0);
            notify(300);
        }
    }
}

static void handle_key(u8 key, u8 repeated)
{
    u8 result;
    u16 now;
    if (key == 4) { stop_car(FAULT_NONE); return; }
    if (key == 8) return;
    if (key == 7) {
        if (repeated || control_running) return;
        stop_car(FAULT_NONE);
        if (control_start(stable_raw)) notify(100);
        else notify(300);
        return;
    }
    if (key >= 5) {
        EA = 0;
        now = milliseconds;
        EA = 1;
        if (repeated && (u16)(now - last_speed_change) < SPEED_REPEAT_MS) return;
        last_speed_change = now;
        result = speed;
        if (key == 5 && speed < MAX_SPEED) speed++;
        if (key == 6 && speed > MIN_SPEED) speed--;
        /* Update manual PWM immediately, without renewing its drive lease. */
        EA = 0;
        if (!control_running && requested_motion != STOP) left_duty = right_duty = speed;
        EA = 1;
        notify(result == speed ? 200U : 50U);
        return;
    }
    /* Direction keys switch back to dead-man manual mode. */
    control_stop(FAULT_NONE);
    if (!control_ready || ((stable_raw ^ sensor_baseline) & SENSOR_OBSTACLE_MASK)) {
        stop_car(FAULT_NONE);
        return;
    }
    motor_request(key + 1, speed, speed, SIGNAL_TIMEOUT_MS);
}

static void process_event(void)
{
    u8 type;
    u8 command;
    u8 address;
    u8 key;
    u8 released;
    u16 stamp;
    EA = 0;
    if (!event_ready) { EA = 1; return; }
    type = event_type;
    command = event_command;
    address = event_address;
    stamp = event_time;
    event_ready = 0;
    EA = 1;
    released = (!have_activity || (u16)(stamp - last_activity) >= LEARN_RELEASE_MS);
    have_activity = 1;
    last_activity = stamp;
    if (type == NEC_REPEAT) {
        if (repeat_allowed && (u16)(stamp - last_valid_time) <= REPEAT_WINDOW_MS) {
            last_valid_time = stamp;
            repeat_age = 0;
            handle_key(last_key, 1);
        }
        return;
    }
    if (address != 0x00) { repeat_allowed = 0; return; }
    for (key = 0; key < KEY_COUNT; key++) if (keys[key] == command) break;
    if (key == KEY_COUNT || key == 4) { stop_car(FAULT_NONE); return; }
    if (!repeat_allowed && !released) return;
    handle_key(key, (repeat_allowed && last_key == key && !released));
    last_key = key;
    last_valid_time = stamp;
    repeat_age = 0;
    repeat_allowed = 1;
}

void main(void)
{
    EA = 0;
    directions_off();
    BUZZER = 1;
    IR_INPUT = LINE_L = LINE_C = LINE_R = OBSTACLE_L = OBSTACLE_R = 1;
    speed = INITIAL_SPEED;
    nec_reset();
    TMOD = 0x12;
    TH0 = TL0 = (u8)T0_RELOAD;
    TH1 = TL1 = 0;
    TF0 = TF1 = IE1 = 0;
    IT1 = 1;
    PX1 = 1;
    PT0 = ET1 = 0;
    ET0 = EX1 = TR0 = TR1 = 1;
    EA = 1;
    for (;;) {
        if (service_due) service();
        if (event_ready) process_event();
    }
}
