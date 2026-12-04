/* HC-SR04 pulse ranging on Timer0. SPDX-License-Identifier: MIT */
#ifndef EASYPIC_HCSR04_H
#define EASYPIC_HCSR04_H
#include "detail/driver_state.h"

#ifndef SONAR_COUNT
#define SONAR_COUNT 1
#endif
#if SONAR_COUNT < 1 || SONAR_COUNT > 4
#error "EasyPIC Sonar: SONAR_COUNT must be 1..4"
#endif
#ifndef SONAR_MARGIN_MM
#define SONAR_MARGIN_MM 15u
#endif
#ifndef SONAR_ON_COUNT
#define SONAR_ON_COUNT 2u
#endif
#ifndef SONAR_OFF_COUNT
#define SONAR_OFF_COUNT 3u
#endif
#ifndef SONAR_FALLBACK_MM
#define SONAR_FALLBACK_MM 1000u
#endif
/* Maximum echo high time in microseconds, rounded up to a Timer0 wrap. */
#ifndef SONAR_ECHO_TIMEOUT_US
#define SONAR_ECHO_TIMEOUT_US 24000UL
#endif
#define SONAR_NONE 0xffffu

#if SONAR_COUNT >= 1
#if defined(SONAR_TRIG1) || defined(SONAR_TRIG1_Direction) || defined(SONAR_ECHO1) || defined(SONAR_ECHO1_Direction)
#if !defined(SONAR_TRIG1) || !defined(SONAR_TRIG1_Direction) || !defined(SONAR_ECHO1) || !defined(SONAR_ECHO1_Direction)
#error "EasyPIC Sonar 1: define TRIG, ECHO and both directions"
#endif
#else
#define SONAR_TRIG1 EP_PORTD.F0
#define SONAR_TRIG1_Direction EP_TRISD.F0
#define SONAR_ECHO1 EP_PORTD.F1
#define SONAR_ECHO1_Direction EP_TRISD.F1
#endif
#define EP_SONAR_PINS1 EP_PIN_CLAIM(SONAR_TRIG1, ep_sonar_trig1); EP_PIN_CLAIM(SONAR_ECHO1, ep_sonar_echo1)
#else
#define EP_SONAR_PINS1
#endif

#if SONAR_COUNT >= 2
#if defined(SONAR_TRIG2) || defined(SONAR_TRIG2_Direction) || defined(SONAR_ECHO2) || defined(SONAR_ECHO2_Direction)
#if !defined(SONAR_TRIG2) || !defined(SONAR_TRIG2_Direction) || !defined(SONAR_ECHO2) || !defined(SONAR_ECHO2_Direction)
#error "EasyPIC Sonar 2: define TRIG, ECHO and both directions"
#endif
#else
#define SONAR_TRIG2 EP_PORTD.F2
#define SONAR_TRIG2_Direction EP_TRISD.F2
#define SONAR_ECHO2 EP_PORTD.F3
#define SONAR_ECHO2_Direction EP_TRISD.F3
#endif
#define EP_SONAR_PINS2 EP_PIN_CLAIM(SONAR_TRIG2, ep_sonar_trig2); EP_PIN_CLAIM(SONAR_ECHO2, ep_sonar_echo2)
#else
#define EP_SONAR_PINS2
#endif

#if SONAR_COUNT >= 3
#if defined(SONAR_TRIG3) || defined(SONAR_TRIG3_Direction) || defined(SONAR_ECHO3) || defined(SONAR_ECHO3_Direction)
#if !defined(SONAR_TRIG3) || !defined(SONAR_TRIG3_Direction) || !defined(SONAR_ECHO3) || !defined(SONAR_ECHO3_Direction)
#error "EasyPIC Sonar 3: define TRIG, ECHO and both directions"
#endif
#else
#define SONAR_TRIG3 EP_PORTD.F4
#define SONAR_TRIG3_Direction EP_TRISD.F4
#define SONAR_ECHO3 EP_PORTD.F5
#define SONAR_ECHO3_Direction EP_TRISD.F5
#endif
#define EP_SONAR_PINS3 EP_PIN_CLAIM(SONAR_TRIG3, ep_sonar_trig3); EP_PIN_CLAIM(SONAR_ECHO3, ep_sonar_echo3)
#else
#define EP_SONAR_PINS3
#endif

#if SONAR_COUNT >= 4
#if defined(SONAR_TRIG4) || defined(SONAR_TRIG4_Direction) || defined(SONAR_ECHO4) || defined(SONAR_ECHO4_Direction)
#if !defined(SONAR_TRIG4) || !defined(SONAR_TRIG4_Direction) || !defined(SONAR_ECHO4) || !defined(SONAR_ECHO4_Direction)
#error "EasyPIC Sonar 4: define TRIG, ECHO and both directions"
#endif
#else
#define SONAR_TRIG4 EP_PORTD.F6
#define SONAR_TRIG4_Direction EP_TRISD.F6
#define SONAR_ECHO4 EP_PORTD.F7
#define SONAR_ECHO4_Direction EP_TRISD.F7
#endif
#define EP_SONAR_PINS4 EP_PIN_CLAIM(SONAR_TRIG4, ep_sonar_trig4); EP_PIN_CLAIM(SONAR_ECHO4, ep_sonar_echo4)
#else
#define EP_SONAR_PINS4
#endif

#define EP_SONAR_RESOURCES EP_STATIC_CHECK(_XTAL_FREQ >= 1000000UL && _XTAL_FREQ <= 20000000UL, sonar_clock_out_of_range); \
    EP_CLAIM(timer0, ep_sonar_trig1); EP_SONAR_PINS1; EP_SONAR_PINS2; EP_SONAR_PINS3; EP_SONAR_PINS4
typedef struct {
    unsigned int floor[SONAR_COUNT];
    unsigned char present[SONAR_COUNT], streak[SONAR_COUNT], next;
} ep_sonar_state_t;
EP_DECLARE_STATE(ep_sonar_state_t, ep_sonar_state);
static void ep_sonar_reserve(void) {
    EP_STATIC_CHECK(SONAR_ECHO_TIMEOUT_US >= 1 && SONAR_ECHO_TIMEOUT_US <= 50000UL, sonar_invalid_echo_timeout);
    EP_STATIC_CHECK(SONAR_ON_COUNT >= 1 && SONAR_ON_COUNT <= 255, sonar_invalid_on_count);
    EP_STATIC_CHECK(SONAR_OFF_COUNT >= 1 && SONAR_OFF_COUNT <= 255, sonar_invalid_off_count);
    EP_STATIC_CHECK(SONAR_MARGIN_MM >= 0 && SONAR_MARGIN_MM < 65535UL, sonar_invalid_margin);
    EP_STATIC_CHECK(SONAR_FALLBACK_MM >= 1 && SONAR_FALLBACK_MM < 65535UL, sonar_invalid_fallback);
#if SONAR_COUNT == 1
    EP_RESERVE_STATE(ep_sonar_state, 5);
#elif SONAR_COUNT == 2
    EP_RESERVE_STATE(ep_sonar_state, 9);
#elif SONAR_COUNT == 3
    EP_RESERVE_STATE(ep_sonar_state, 13);
#else
    EP_RESERVE_STATE(ep_sonar_state, 17);
#endif
}
#define EP_SONAR_INIT_PINS(n) do { SONAR_TRIG##n = 0; SONAR_TRIG##n##_Direction = 0; SONAR_ECHO##n##_Direction = 1; } while (0)
static void ep_sonar_init(void) {
    unsigned char s;
    EP_SONAR_INIT_PINS(1);
#if SONAR_COUNT >= 2
    EP_SONAR_INIT_PINS(2);
#endif
#if SONAR_COUNT >= 3
    EP_SONAR_INIT_PINS(3);
#endif
#if SONAR_COUNT == 4
    EP_SONAR_INIT_PINS(4);
#endif
    /* Internal clock, prescaler 1:16. Preserve pull-up and INT edge settings. */
    EP_OPTION_REG.value = (EP_OPTION_REG.value & 0xc0u) | 3u;
    EP_INTCON.F5 = 0;
    EP_INTCON.F2 = 0;
    ep_sonar_state.next = 0;
    for (s = 0; s < SONAR_COUNT; ++s) {
        ep_sonar_state.floor[s] = SONAR_FALLBACK_MM;
        ep_sonar_state.present[s] = ep_sonar_state.streak[s] = 0;
    }
}

static unsigned char ep_sonar_echo(unsigned char s) {
#if SONAR_COUNT >= 2
    if (s == 1) return SONAR_ECHO2;
#endif
#if SONAR_COUNT >= 3
    if (s == 2) return SONAR_ECHO3;
#endif
#if SONAR_COUNT == 4
    if (s == 3) return SONAR_ECHO4;
#endif
    (void)s;
    return SONAR_ECHO1;
}
#define EP_SONAR_PULSE(n) do { SONAR_TRIG##n = 1; Delay_us(10); SONAR_TRIG##n = 0; } while (0)
/* With Fosc/4 divided by 16, a tick lasts 64/Fosc seconds. Bound
 * waiting for a rise to 4 ms and round the echo timeout up to a wrap. */
#define EP_SONAR_WRAPS(ms) (((_XTAL_FREQ / 1000UL) * (ms) + 16383UL) / 16384UL)
#define EP_SONAR_ECHO_WRAPS (((_XTAL_FREQ / 1000UL) * SONAR_ECHO_TIMEOUT_US + 16383999UL) / 16384000UL)
#ifdef SONAR_TRUNCATE_MM
#define EP_SONAR_ROUND 0UL
#else
#define EP_SONAR_ROUND 128UL
#endif
#define EP_SONAR_MM_Q8 ((2809856000UL + _XTAL_FREQ / 2) / _XTAL_FREQ)
static unsigned int ep_sonar_read(unsigned char s) {
    unsigned char wraps = 0, low;
    unsigned int ticks;
    if (s >= SONAR_COUNT) return SONAR_NONE;
    switch (s) {
#if SONAR_COUNT >= 2
    case 1: EP_SONAR_PULSE(2); break;
#endif
#if SONAR_COUNT >= 3
    case 2: EP_SONAR_PULSE(3); break;
#endif
#if SONAR_COUNT == 4
    case 3: EP_SONAR_PULSE(4); break;
#endif
    default: EP_SONAR_PULSE(1); break;
    }
    EP_TMR0.value = 0;
    EP_INTCON.F2 = 0;
    while (!ep_sonar_echo(s)) {
        if (EP_INTCON.F2) {
            EP_INTCON.F2 = 0;
            if (++wraps >= EP_SONAR_WRAPS(4)) return SONAR_NONE;
        }
    }
    EP_TMR0.value = 0;
    EP_INTCON.F2 = 0;
    wraps = 0;
    while (ep_sonar_echo(s)) {
        if (EP_INTCON.F2) {
            EP_INTCON.F2 = 0;
            if (++wraps >= EP_SONAR_ECHO_WRAPS) return SONAR_NONE;
        }
    }
    low = EP_TMR0.value;
    if (EP_INTCON.F2 && low < 128u) ++wraps;
    ticks = ((unsigned int)wraps << 8) | low;
    return (unsigned int)(((unsigned long)ticks * EP_SONAR_MM_Q8 + EP_SONAR_ROUND) >> 8);
}
#ifndef EP_SONAR_MEASURE
#define EP_SONAR_MEASURE(s) ep_sonar_read(s)
#endif
static void ep_sonar_calibrate(void) {
    unsigned char s, i;
    for (s = 0; s < SONAR_COUNT; ++s) {
        unsigned int floor = 0;
        for (i = 0; i < 5; ++i) {
            unsigned int d = EP_SONAR_MEASURE(s);
            if (d != SONAR_NONE && d > floor) floor = d;
            Delay_ms(60);
        }
        ep_sonar_state.floor[s] = floor ? floor : SONAR_FALLBACK_MM;
        ep_sonar_state.present[s] = ep_sonar_state.streak[s] = 0;
    }
    ep_sonar_state.next = 0;
}
static void ep_sonar_update(void) {
    unsigned char s = ep_sonar_state.next;
    unsigned int d = EP_SONAR_MEASURE(s), floor = ep_sonar_state.floor[s];
    unsigned char near = d < floor && floor - d > SONAR_MARGIN_MM;
    if (++ep_sonar_state.next >= SONAR_COUNT) ep_sonar_state.next = 0;
    if (near == ep_sonar_state.present[s]) {
        ep_sonar_state.streak[s] = 0;
    } else if (++ep_sonar_state.streak[s] >= (near ? SONAR_ON_COUNT : SONAR_OFF_COUNT)) {
        ep_sonar_state.present[s] = near;
        ep_sonar_state.streak[s] = 0;
    }
}
static unsigned char ep_sonar_present(unsigned char s) {
    return s < SONAR_COUNT ? ep_sonar_state.present[s] : 0;
}
static unsigned int ep_sonar_floor(unsigned char s) {
    return s < SONAR_COUNT ? ep_sonar_state.floor[s] : SONAR_NONE;
}
#define EP_SONAR_PUBLIC(call) EP_CHECKED((ep_sonar_reserve(), (call)), EP_SONAR_RESOURCES)
/* XC8 internal depth 0. */
#define Sonar_Init() EP_SONAR_PUBLIC(ep_sonar_init())
/* XC8 internal depth 1. */
#define Sonar_ReadMM(s) EP_SONAR_PUBLIC(ep_sonar_read(s))
/* XC8 internal depth 2. */
#define Sonar_Calibrate() EP_SONAR_PUBLIC(ep_sonar_calibrate())
/* XC8 internal depth 2. */
#define Sonar_Update() EP_SONAR_PUBLIC(ep_sonar_update())
/* XC8 internal depth 0. */
#define Sonar_Present(s) EP_SONAR_PUBLIC(ep_sonar_present(s))
/* XC8 internal depth 0. */
#define Sonar_FloorMM(s) EP_SONAR_PUBLIC(ep_sonar_floor(s))
#endif
