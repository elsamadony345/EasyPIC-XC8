/* Standard-speed 1-Wire master, external pull-up. SPDX-License-Identifier: MIT */
#ifndef EASYPIC_ONEWIRE_H
#define EASYPIC_ONEWIRE_H
#include "io_port.h"

/* XC8 internal call depth 1. Zero means a presence pulse was sampled. */
static unsigned char Ow_Reset(volatile void *port, unsigned char pin) {
    volatile unsigned char *dir = ep_pin_tris(port, pin);
    volatile unsigned char *data = (volatile unsigned char *)port;
    if (!dir) return 1;
    unsigned char mask = (unsigned char)(1u << pin);
    unsigned char gie = EP_INTCON.F7;
    EP_INTCON.F7 = 0;
    *data &= (unsigned char)~mask;
    *dir &= (unsigned char)~mask;
    Delay_us(480);
    *dir |= mask;
    Delay_us(68);
    unsigned char absent = (*data & mask) != 0;
    EP_INTCON.F7 = gie;
    Delay_us(412);
    return absent;
}

/* XC8 internal call depth 1. Slots are LSB first. Restore GIE between bits. */
static void Ow_Write(volatile void *port, unsigned char pin, unsigned char byte) {
    volatile unsigned char *dir = ep_pin_tris(port, pin);
    volatile unsigned char *data = (volatile unsigned char *)port;
    if (!dir) return;
    unsigned char mask = (unsigned char)(1u << pin);
    unsigned char bits = 8;
    do {
        unsigned char gie = EP_INTCON.F7;
        EP_INTCON.F7 = 0;
        *data &= (unsigned char)~mask;
        *dir &= (unsigned char)~mask;
        if (byte & 1u) {
            Delay_us(4);
            *dir |= mask;
            Delay_us(60);
        } else {
            Delay_us(60);
            *dir |= mask;
            Delay_us(4);
        }
        EP_INTCON.F7 = gie;
        byte >>= 1;
    } while (--bits);
}

/* XC8 internal call depth 1. Sample within the first 15 us of each slot. */
static unsigned char Ow_Read(volatile void *port, unsigned char pin) {
    volatile unsigned char *dir = ep_pin_tris(port, pin);
    volatile unsigned char *data = (volatile unsigned char *)port;
    if (!dir) return 0xffu;
    unsigned char mask = (unsigned char)(1u << pin);
    unsigned char value = 0, bits = 8;
    do {
        unsigned char gie = EP_INTCON.F7;
        EP_INTCON.F7 = 0;
        *data &= (unsigned char)~mask;
        *dir &= (unsigned char)~mask;
        Delay_us(3);
        *dir |= mask;
        Delay_us(5);
        value >>= 1;
        if (*data & mask) value |= 0x80u;
        Delay_us(52);
        EP_INTCON.F7 = gie;
    } while (--bits);
    return value;
}
#define EP_OW_CHECK(pin) EP_STATIC_CHECK(__builtin_choose_expr(EP_IS_INTEGER_CONSTANT(pin), \
    (unsigned)(pin) < 8u, 1), onewire_pin_out_of_range)
#define Ow_Reset(port, pin) EP_CHECKED((Ow_Reset)((port), (pin)), EP_OW_CHECK(pin))
#define Ow_Read(port, pin) EP_CHECKED((Ow_Read)((port), (pin)), EP_OW_CHECK(pin))
#define Ow_Write(port, pin, byte) EP_CHECKED((Ow_Write)((port), (pin), (byte)), EP_OW_CHECK(pin))
#endif
