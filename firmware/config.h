#ifndef CAR_CONFIG_H
#define CAR_CONFIG_H

/* Documented board connections; verify against the actual PCB before flashing. */
#define FOSC_HZ                 11059200UL
#define TIMER_CLOCK_DIV         12UL
#if TIMER_CLOCK_DIV != 12UL
#error This Timer0 configuration requires 12T mode. Verify the STC download options.
#endif
#define T0_COUNTS               ((FOSC_HZ / TIMER_CLOCK_DIV + 2000UL) / 4000UL)
#define T0_RELOAD               (256UL - T0_COUNTS)
#define PWM_STEPS               20
/* Trial timings from the previous Hybrid pass. Each update is about 4 ms. */
#define MARKER_SAMPLES          3
#define SKIP_FORK_TICKS         75   /* plus 8 crossing hold updates = 332 ms */
#define ENTER_TICKS             55   /* 220 ms including bridge dead time */
#define ALIGN_TICKS             45   /* merge: up to 180 ms biased left */
#define EXIT_TICKS             100   /* ignore the left re-entry branch for 400 ms */
#if ALIGN_TICKS > ENTER_TICKS || ALIGN_TICKS < 1 || EXIT_TICKS < 1 || EXIT_TICKS > 255
#error Check the ring exit timing.
#endif
#define STRAIGHT_TICKS          50   /* 200 ms of center-only tracking */
#define INITIAL_SPEED           12   /* 60% PWM before the centered boost */
#define MILD_TURN_DIVISOR       3    /* reduce inner-side duty during mild deviation */
#define MIN_SPEED               4
#define MAX_SPEED               15
#define SPEED_REPEAT_MS         200U
#define RAMP_STEP_MS            30
#define REVERSE_RAMP_STEP_MS    20   /* faster ramp only while backing up */
#define SIGNAL_TIMEOUT_MS       300U
#define REPEAT_WINDOW_MS        180U
#define LEARN_RELEASE_MS        300U
#define REVERSAL_TICKS          120U /* about 30 ms, with both enables low */
#define AUTO_LEASE_MS           100U
#define CONTROL_PERIOD_MS       4
#define SENSOR_STABLE_SAMPLES   3
#define GAP_TICKS               16   /* 80 ms: bridge a short blank */
#define SEARCH_SWEEP_TICKS      140  /* 700 ms per search direction */
#define SEARCH_MAX_SWEEPS       6    /* stop after approximately 4.2 seconds */
#define LOST_TICKS              125  /* 500 ms confirmed blank */
#define BACKOFF_LIMIT_TICKS     (255 - LOST_TICKS) /* 130 reverse requests, 520 ms; wrap stops */
#define CROSS_HOLD_TICKS        8    /* 32 ms after leaving a crossing */
#define WIDE_TICKS              75   /* 300 ms continuous both outer probes */
#define CROSS_SPEED             6
#define TURN_CONFIRM_TICKS      1    /* one 4 ms update for severe deviation */
#define TURN_REVERSE_TICKS      30   /* bounded 120 ms request, including dead time */
#define TURN_REVERSE_DUTY       7    /* inner reverse capped at 35% PWM on straight/mild entry */
#define LOST_BOOST_START        30   /* 120 ms in 000 confirms sharp corner overshoot */
#define LOST_BOOST_END          115  /* 340 ms strong pivot to save corner without backoff */
#define LOST_BOOST_DUTY         10   /* 50% inner reverse only after confirmed corner loss */
#if LOST_TICKS <= LOST_BOOST_END || LOST_TICKS > 255
#error Loss timer must allow the turn recovery and fit in u8.
#endif
/* Reverse time accumulates across failed settle checks in the same loss. */
#define RECOVERY_PAUSE_END      5    /* about 20 ms, outputs disabled */
#define RECOVERY_REVERSE_STATE  (RECOVERY_PAUSE_END + 1)
#define RECOVERY_SETTLE_END     (RECOVERY_REVERSE_STATE + 13) /* about 52 ms */
#define RECOVERY_FOUND_TICKS    3    /* 12 ms of filtered unambiguous line readings */
#define RECOVERY_DUTY           6    /* 30% maximum, capped by selected speed */
#if RECOVERY_DUTY < 1 || RECOVERY_DUTY > PWM_STEPS || RECOVERY_SETTLE_END > 255 || RECOVERY_FOUND_TICKS < 1 || RECOVERY_FOUND_TICKS > 255
#error Recovery duty and counters must fit their supported ranges.
#endif
#if RECOVERY_PAUSE_END < 1 || RECOVERY_REVERSE_STATE >= RECOVERY_SETTLE_END
#error Recovery phases must be ordered pause, reverse, settle.
#endif
#if TURN_CONFIRM_TICKS < 1 || TURN_CONFIRM_TICKS + TURN_REVERSE_TICKS > 255
#error Sharp-turn counters must fit in 8 bits.
#endif
#if TURN_REVERSE_TICKS * CONTROL_PERIOD_MS * 4 <= REVERSAL_TICKS
#error Reverse window must exceed the bridge dead time.
#endif

/* Set to 1 only after observing that this side rotates backwards. */
#define LEFT_REVERSED           0
#define RIGHT_REVERSED          0

/* Standard NEC address + inverse; extended NEC is deliberately unsupported. */
/* Divide FOSC first so intermediate arithmetic fits a C51 32-bit unsigned long. */
#define IR_TICKS_US(us) ((unsigned int)(((FOSC_HZ / 1000UL) * (us##UL)) / TIMER_CLOCK_DIV / 1000UL))

#endif
