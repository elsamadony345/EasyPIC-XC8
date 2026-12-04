/* 500 bit/s Manchester link. SPDX-License-Identifier: MIT */
#ifndef EASYPIC_MANCHESTER_H
#define EASYPIC_MANCHESTER_H

#if defined(MANTXPIN) != defined(MANTXPIN_Direction)
#error "EasyPIC Manchester: define MANTXPIN and MANTXPIN_Direction together"
#elif !defined(MANTXPIN)
#define MANTXPIN EP_PORTD.F2
#define MANTXPIN_Direction EP_TRISD.F2
#endif
#if defined(MANRXPIN) != defined(MANRXPIN_Direction)
#error "EasyPIC Manchester: define MANRXPIN and MANRXPIN_Direction together"
#elif !defined(MANRXPIN)
#define MANRXPIN EP_PORTD.F3
#define MANRXPIN_Direction EP_TRISD.F3
#endif
static volatile unsigned char ep_man_abort;
static unsigned char ep_man_byte, ep_man_half, ep_man_ready;

/* XC8 internal call depth 0. Idle line is high. */
static void Man_Send_Init(void) {
    MANTXPIN = 1;
    MANTXPIN_Direction = 0;
}

/* XC8 internal call depth 0. A three-half-bit low marker precedes each byte. */
static void Man_Send(unsigned char byte) {
    MANTXPIN = 0; Delay_us(3000);
    MANTXPIN = 1; Delay_us(1000);
    unsigned char bits = 8;
    do {
        MANTXPIN = (byte & 0x80u) == 0;
        Delay_us(1000);
        MANTXPIN = (byte & 0x80u) != 0;
        Delay_us(1000);
        byte <<= 1;
    } while (--bits);
    MANTXPIN = 1; Delay_us(3000);
}

static unsigned char ep_man_capture(void) {
    unsigned char ticks = 0, bits = 8, byte = 0;
    ep_man_ready = 0;
    /* A previous final zero may still be in its low second half. */
    while (!MANRXPIN && !ep_man_abort) { Delay_us(10); }
    while (MANRXPIN && !ep_man_abort) { Delay_us(10); }
    while (!MANRXPIN && !ep_man_abort) {
        Delay_us(30);
        if (++ticks == 200u) return 1;
    }
    if (ep_man_abort) return 255u;
    if (ticks < 75u || ticks > 120u) return 1;
    /* 3 half-bits in the start marker; 30 us per poll plus loop overhead. */
    ep_man_half = ticks;
#ifdef __XC8
    /* At 20 MHz the tested XC8 loops take 15..20 instruction cycles in
     * addition to the explicit 150-cycle delay. Include that polling time. */
    ep_man_half += (unsigned char)((ticks + 4u) >> 3);
#endif
    do {
        /* After the sync rising edge or the previous mid-bit edge, the next
         * bit's first half is centered 1.5 ms later at the nominal rate. */
        Delay_us(1450);
        unsigned char first = MANRXPIN != 0;
        ticks = 0;
        while ((MANRXPIN != 0) == first && !ep_man_abort) {
            Delay_us(15);
            if (++ticks == 65u) return 1;
        }
        if (ep_man_abort) return 255u;
        byte <<= 1;
        if (!first) byte |= 1u;
    } while (--bits);
    ep_man_byte = byte;
    ep_man_ready = 1;
    return 0;
}

/* XC8 internal call depth 1. The first synchronized byte is buffered for Receive. */
static unsigned int Man_Receive_Init(void) {
    MANRXPIN_Direction = 1;
    ep_man_abort = 0;
    return ep_man_capture();
}

/* XC8 internal call depth 1. Return the estimated half-bit in 10 us units. */
static unsigned char Man_Synchro(void) {
    if (ep_man_capture()) return 255u;
    return ep_man_half;
}

/* XC8 internal call depth 1. On success set *error=0; format error=1, abort=255. */
static unsigned char Man_Receive(unsigned char *error) {
    *error = ep_man_abort ? 255u : ep_man_ready ? 0u : ep_man_capture();
    ep_man_ready = 0;
    return *error ? 0 : ep_man_byte;
}

/* ISR macro, zero internal calls. Init re-arms the receiver. */
#define Man_Break() do { ep_man_abort = 1; } while (0)
#define EP_MAN_TX EP_PIN_CLAIM(MANTXPIN, ep_man_tx)
#define EP_MAN_RX EP_PIN_CLAIM(MANRXPIN, ep_man_rx)
#define Man_Send_Init() EP_CHECKED((Man_Send_Init)(), EP_MAN_TX)
#define Man_Send(byte) EP_CHECKED((Man_Send)(byte), EP_MAN_TX)
#define Man_Receive_Init() EP_CHECKED((Man_Receive_Init)(), EP_MAN_RX)
#define Man_Synchro() EP_CHECKED((Man_Synchro)(), EP_MAN_RX)
#define Man_Receive(error) EP_CHECKED((Man_Receive)(error), EP_MAN_RX)
#endif
