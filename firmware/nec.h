#ifndef CAR_NEC_H
#define CAR_NEC_H

typedef unsigned char u8;
#ifdef HOST_TEST
typedef unsigned char flag;
#else
/* 8051 has directly addressable single-bit RAM for true/false state. */
#define flag bit
#endif
#ifdef HOST_TEST
typedef unsigned short u16;
#else
typedef unsigned int u16; /* Keil C51: 16 bits */
#endif

#define NEC_NONE    0
#define NEC_FRAME   1
#define NEC_REPEAT  2

void nec_reset(void);
/* Falling-edge interval in Timer1 ticks; overflow invalidates the interval. */
u8 nec_edge(u16 ticks, u8 overflow);
extern u8 nec_address;
extern u8 nec_command;

#endif
