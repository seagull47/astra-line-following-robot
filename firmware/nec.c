#include "config.h"
#include "nec.h"


static flag receiving;
static u8 bit_count;
static u8 bytes[4];
u8 nec_address;
u8 nec_command;

void nec_reset(void)
{
    /* Only a new leader can set receiving; that path resets bit_count. */
    receiving = 0;
}

u8 nec_edge(u16 ticks, u8 overflow)
{
    u8 one;
    u8 index;
    if (overflow) {
        receiving = 0;
        return NEC_NONE;
    }
    /* 9 ms leader low + 4.5 ms leader high. */
    if (ticks >= IR_TICKS_US(12000) && ticks <= IR_TICKS_US(14500)) {
        receiving = 1;
        bit_count = 0;
        /* Eight shifts replace each byte completely before frame validation. */
        return NEC_NONE;
    }
    /* 9 ms leader low + 2.25 ms repeat space. */
    if (!receiving && ticks >= IR_TICKS_US(10300) && ticks <= IR_TICKS_US(11900)) {
        return NEC_REPEAT;
    }
    if (!receiving) return NEC_NONE;
    if (ticks >= IR_TICKS_US(850) && ticks <= IR_TICKS_US(1400)) one = 0;
    else if (ticks >= IR_TICKS_US(1850) && ticks <= IR_TICKS_US(2650)) one = 1;
    else {
        receiving = 0;
        return NEC_NONE;
    }
    index = bit_count >> 3;
    bytes[index] >>= 1;
    if (one) bytes[index] |= 0x80;
    bit_count++;
    if (bit_count != 32) return NEC_NONE;
    receiving = 0;
    if ((u8)(bytes[0] ^ bytes[1]) != 0xFF ||
        (u8)(bytes[2] ^ bytes[3]) != 0xFF) return NEC_NONE;
    nec_address = bytes[0];
    nec_command = bytes[2];
    return NEC_FRAME;
}
