#include <assert.h>
#include "control.h"
#include "config.h"

static void feed(u8 line, unsigned count)
{
    while (count--) control_step(line, INITIAL_SPEED);
}

static void approach(void)
{
    ring_beep = 0;
    feed(5, 4);
    assert(ring_beep);
    ring_beep = 0;
    feed(2, 45); /* near fork about 180 ms after marker */
    feed(3, 5);
    assert(control_motion == 1 && control_left == control_right);
    assert(!ring_beep);
    feed(2, 60); /* far fork about 440 ms after marker */
    feed(3, 1);
    assert(ring_beep);
    assert(control_motion == 3 && control_left == 7 && control_right == 12);
}

int main(void)
{
    control_ready = 1;
    assert(control_start(2));
    feed(2,512);
    feed(7, 6);
    feed(2, 150);
    feed(3, 1);
    assert(control_motion == 1 && control_left == 4);
    feed(5, 2);
    feed(2, 150);
    feed(3, 1);
    assert(control_motion == 1 && control_left == 4);
    feed(5, 4);
    feed(2, 300);
    feed(3, 1);
    assert(control_motion == 1 && control_left == 4);
    feed(2, 1);
    feed(0, 210);
    assert(control_motion == 2);
    feed(2, 25);
    assert(!recovery_ticks);
    approach();
    {
        unsigned tick;
        for (tick = 1; tick < 55; ++tick) {
            feed(2, 1);
            assert(control_motion == 3 && control_left == 7 && control_right == 12);
        }
    }
    feed(1, 1);
    assert(control_motion == 1 && control_left == 0);
    feed(2, 1);
    assert(control_motion == 1 && control_left == 12);
    feed(6, 4);
    feed(3, 1);
    assert(control_left == 4 && control_right == 12);
    feed(2, 520);
    /* A normal right correction followed by a left must not force straight. */
    feed(6, 4);
    feed(3, 1);
    assert(control_motion == 1 && control_left == 4);
    feed(7, 1);
    assert(control_motion == 3 && control_left == 7 && control_right == 12);
    feed(2, ALIGN_TICKS-1);
    assert(control_motion == 3);
    feed(3, 1);
    assert(control_motion == 1 && control_left == 12 && control_right == 12);
    feed(6, 1);
    assert(control_motion == 1 && control_left == 12 && control_right == 4);
    feed(3, EXIT_TICKS-2);
    assert(control_left == control_right);
    feed(3, 1);
    assert(control_left == 4);
    feed(5, 5);
    feed(2, 150);
    feed(3, 1);
    assert(control_motion == 1 && control_left == 4);
    control_stop(FAULT_NONE);
    assert(control_start(2));
    feed(2,512);
    approach();
    feed(10, 1);
    assert(!control_running && control_fault == FAULT_OBSTACLE);
    return 0;
}
