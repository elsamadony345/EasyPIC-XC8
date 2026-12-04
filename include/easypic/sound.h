/* Software square-wave generator. SPDX-License-Identifier: MIT */
#ifndef EASYPIC_SOUND_H
#define EASYPIC_SOUND_H

#include "io_port.h"
#include <stdint.h>

static volatile unsigned char *ep_sound_port;
static unsigned char ep_sound_mask;

/* XC8 internal call depth 1. Configure the selected output and leave it low. */
static void Sound_Init(volatile void *port, unsigned char pin) {
    volatile unsigned char *dir = ep_pin_tris(port, pin);
    ep_sound_port = 0;
    if (dir) {
        ep_sound_port = (volatile unsigned char *)port;
        ep_sound_mask = (unsigned char)(1u << pin);
        *ep_sound_port &= (unsigned char)~ep_sound_mask;
        *dir &= (unsigned char)~ep_sound_mask;
    }
}

/* Each selected bit adds an exact power-of-two instruction-cycle delay. The
 * branches and pin writes have a fixed base cost, calibrated in the example.
 * One unit is 16 instruction cycles. Extra high bits cover slow tones. */
#define EP_SOUND_BIT(bit) do { if (ticks & (1UL << (bit))) _delay(16UL << (bit)); } while (0)
static void ep_sound_half(uint32_t ticks) {
    EP_SOUND_BIT(0);  EP_SOUND_BIT(1);  EP_SOUND_BIT(2);  EP_SOUND_BIT(3);
    EP_SOUND_BIT(4);  EP_SOUND_BIT(5);  EP_SOUND_BIT(6);  EP_SOUND_BIT(7);
    EP_SOUND_BIT(8);  EP_SOUND_BIT(9);  EP_SOUND_BIT(10); EP_SOUND_BIT(11);
    EP_SOUND_BIT(12); EP_SOUND_BIT(13); EP_SOUND_BIT(14); EP_SOUND_BIT(15);
    EP_SOUND_BIT(16); EP_SOUND_BIT(17);
}
#undef EP_SOUND_BIT

/* XC8 internal call depth 1. Zero frequency or zero duration produces silence. */
static void Sound_Play(unsigned int hz, unsigned int duration_ms) {
    if (!ep_sound_port || !hz || !duration_ms) return;
    /* Leave enough instruction cycles for both software edges. */
    if (hz > _XTAL_FREQ / 2048UL) hz = (unsigned int)(_XTAL_FREQ / 2048UL);
    if (!hz) return;
    uint32_t half = (_XTAL_FREQ / 8UL) / hz;
    uint32_t ticks = half > 110u ? (half - 110u + 8u) >> 4 : 0u;
    uint32_t periods = ((uint32_t)hz * duration_ms + 500u) / 1000u;
    while (periods) {
        *ep_sound_port |= ep_sound_mask;
        ep_sound_half(ticks);
        *ep_sound_port &= (unsigned char)~ep_sound_mask;
        ep_sound_half(ticks);
        --periods;
    }
}

#define Sound_Init(port, pin) EP_CHECKED((Sound_Init)((port), (pin)), \
    EP_STATIC_CHECK(__builtin_choose_expr(EP_IS_INTEGER_CONSTANT(pin), (unsigned)(pin) < 8u, 1), sound_pin_out_of_range))
#endif
