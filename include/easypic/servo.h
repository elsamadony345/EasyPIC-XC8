/* One or two 50 Hz RC servos on Timer1. SPDX-License-Identifier: MIT */
#ifndef EASYPIC_SERVO_H
#define EASYPIC_SERVO_H
#include "detail/driver_state.h"

#ifndef SERVO_COUNT
#define SERVO_COUNT 1
#endif
#if SERVO_COUNT < 1 || SERVO_COUNT > 2
#error "EasyPIC Servo: SERVO_COUNT must be 1 or 2"
#endif
#if defined(SERVO_PIN1) != defined(SERVO_PIN1_Direction)
#error "EasyPIC Servo: define PIN1 and its direction"
#elif !defined(SERVO_PIN1)
#define SERVO_PIN1 EP_PORTB.F0
#define SERVO_PIN1_Direction EP_TRISB.F0
#endif
#if SERVO_COUNT == 2
#if defined(SERVO_PIN2) != defined(SERVO_PIN2_Direction)
#error "EasyPIC Servo: define PIN2 and its direction"
#elif !defined(SERVO_PIN2)
#define SERVO_PIN2 EP_PORTB.F1
#define SERVO_PIN2_Direction EP_TRISB.F1
#endif
#define EP_SERVO_PIN2_CLAIM EP_PIN_CLAIM(SERVO_PIN2, ep_servo2)
#define EP_SERVO_PIN2_SET(v) (SERVO_PIN2 = (v))
#else
#define EP_SERVO_PIN2_CLAIM
#define EP_SERVO_PIN2_SET(v) ((void)0)
#endif
#define EP_SERVO_RESOURCES EP_STATIC_CHECK(_XTAL_FREQ >= 1000000UL && _XTAL_FREQ <= 20000000UL, servo_clock_out_of_range); \
    EP_CLAIM(timer1, ep_servo1); EP_PIN_CLAIM(SERVO_PIN1, ep_servo1); EP_SERVO_PIN2_CLAIM

typedef struct {
    volatile unsigned int pulse[SERVO_COUNT];
    unsigned int rest;
#if SERVO_COUNT == 2 && defined(SERVO_ALIGNED)
    unsigned int delta;
#endif
    unsigned char stage;
    volatile unsigned char frame_start;
} ep_servo_state_t;
EP_DECLARE_STATE(ep_servo_state_t, ep_servo_state);
#define EP_SERVO_HALF ((unsigned int)((_XTAL_FREQ + 200UL) / 400UL))
#if _XTAL_FREQ % 4000000UL == 0
#define EP_SERVO_TICKS(us) ((unsigned int)((us) * (unsigned int)(_XTAL_FREQ / 4000000UL)))
#else
#define EP_SERVO_TICKS(us) ((unsigned int)(((unsigned long)(us) * (_XTAL_FREQ / 1000UL) + 2000UL) / 4000UL))
#endif
#define EP_SERVO_LOAD(ticks) do { \
    unsigned int ep_reload = (unsigned int)(0u - (ticks)); \
    EP_TMR1H.value = (unsigned char)(ep_reload >> 8); \
    EP_TMR1L.value = (unsigned char)ep_reload; \
} while (0)
static void ep_servo_reserve(void) {
#if SERVO_COUNT == 1
    EP_RESERVE_STATE(ep_servo_state, 6);
#elif defined(SERVO_ALIGNED)
    EP_RESERVE_STATE(ep_servo_state, 10);
#else
    EP_RESERVE_STATE(ep_servo_state, 8);
#endif
}
static void ep_servo_init(void) {
    EP_PIE1.F0 = 0;
    EP_T1CON.value = 0;
    SERVO_PIN1 = 0;
    SERVO_PIN1_Direction = 0;
    ep_servo_state.pulse[0] = EP_SERVO_TICKS(1500u);
#if SERVO_COUNT == 2
    SERVO_PIN2 = 0;
    SERVO_PIN2_Direction = 0;
    ep_servo_state.pulse[1] = EP_SERVO_TICKS(1500u);
#endif
    ep_servo_state.stage = ep_servo_state.frame_start = 0;
    EP_SERVO_LOAD(EP_SERVO_TICKS(100u));
    EP_PIR1.F0 = 0;
    EP_PIE1.F0 = 1;
    EP_INTCON.F6 = 1;
    EP_T1CON.value = 1;
}
static void ep_servo_set(unsigned char channel, unsigned int us) {
    unsigned int ticks;
    unsigned char enabled;
    if (channel >= SERVO_COUNT) return;
    if (us < 500u) us = 500u;
    if (us > 2500u) us = 2500u;
    ticks = EP_SERVO_TICKS(us);
    enabled = EP_PIE1.F0;
    EP_PIE1.F0 = 0;
    ep_servo_state.pulse[channel] = ticks;
    EP_PIE1.F0 = enabled;
}

/* XC8 internal depth 0. Timer1 uses Fosc/4, 1:1. Main enables GIE. */
#define Servo_Init() EP_CHECKED((ep_servo_reserve(), ep_servo_init()), EP_SERVO_RESOURCES)
/* XC8 internal depth 1 including the XC8 multiply/divide helper. */
#define Servo_Set_us(ch, us) EP_CHECKED((ep_servo_reserve(), ep_servo_set(ch, us)), EP_SERVO_RESOURCES)
/* True after the interrupt that starts channel 0. Sample inside that Timer1 ISR. */
#define SERVO_FRAME_START (ep_servo_state.frame_start)

/* In aligned mode, latch both widths on the common rising edge. Equal
 * widths share one falling edge. Distinct falling edges must be spaced
 * far enough apart for the application's ISR to finish. */
#if SERVO_COUNT == 2 && defined(SERVO_ALIGNED)
#define EP_SERVO_STEP(duration) do { \
    switch (ep_servo_state.stage) { \
    case 0: { \
        unsigned int a = ep_servo_state.pulse[0], b = ep_servo_state.pulse[1]; \
        if (a <= b) { \
            (duration) = a; ep_servo_state.delta = b - a; \
            ep_servo_state.rest = EP_SERVO_HALF - b; \
            ep_servo_state.stage = a == b ? 3 : 1; \
        } else { \
            (duration) = b; ep_servo_state.delta = a - b; \
            ep_servo_state.rest = EP_SERVO_HALF - a; ep_servo_state.stage = 2; \
        } \
        ep_servo_state.frame_start = 1; SERVO_PIN1 = 1; SERVO_PIN2 = 1; break; \
    } \
    case 1: \
        SERVO_PIN1 = 0; (duration) = ep_servo_state.delta; ep_servo_state.stage = 3; break; \
    case 2: \
        SERVO_PIN2 = 0; (duration) = ep_servo_state.delta; ep_servo_state.stage = 3; break; \
    case 3: \
        SERVO_PIN1 = 0; SERVO_PIN2 = 0; (duration) = EP_SERVO_HALF; \
        ep_servo_state.stage = 4; break; \
    default: (duration) = ep_servo_state.rest; ep_servo_state.stage = 0; break; \
    } \
} while (0)
#else
/* Stagger the two channel starts by 10 ms. Even nearly equal pulse widths
 * therefore leave ample time between interrupts. All arithmetic here uses
 * ticks. XC8 ISR expansion: 0 calls, including compiler helpers. */
#if SERVO_COUNT == 2
#define EP_SERVO_SECOND_SLOT(duration) do { \
    EP_SERVO_PIN2_SET(1); (duration) = ep_servo_state.pulse[1]; \
    ep_servo_state.rest = EP_SERVO_HALF - (duration); ep_servo_state.stage = 3; \
} while (0)
#else
#define EP_SERVO_SECOND_SLOT(duration) do { (duration) = EP_SERVO_HALF; ep_servo_state.stage = 0; } while (0)
#endif
#define EP_SERVO_STEP(duration) switch (ep_servo_state.stage) { \
        case 0: \
            SERVO_PIN1 = 1; ep_servo_state.frame_start = 1; \
            (duration) = ep_servo_state.pulse[0]; \
            ep_servo_state.rest = EP_SERVO_HALF - (duration); ep_servo_state.stage = 1; \
            break; \
        case 1: \
            SERVO_PIN1 = 0; (duration) = ep_servo_state.rest; ep_servo_state.stage = 2; break; \
        case 2: EP_SERVO_SECOND_SLOT((duration)); break; \
        default: EP_SERVO_PIN2_SET(0); (duration) = ep_servo_state.rest; ep_servo_state.stage = 0; break; \
        }
#endif
#define SERVO_ISR() do { \
    EP_SERVO_RESOURCES; \
    if (EP_PIE1.F0 && EP_PIR1.F0) { \
        unsigned int ep_duration; \
        EP_PIR1.F0 = 0; \
        ep_servo_state.frame_start = 0; \
        EP_SERVO_STEP(ep_duration); \
        EP_SERVO_LOAD(ep_duration); \
    } \
} while (0)
#endif
