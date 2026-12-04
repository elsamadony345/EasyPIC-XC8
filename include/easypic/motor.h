/* EasyPIC-XC8: DC motor control (EasyPIC extension - mikroC has no motor library).
 * SPDX-License-Identifier: MIT
 *
 * Two driver styles, chosen per motor before #include "EasyPIC.h":
 *
 *  MOTOR_DRIVER_HBRIDGE (default) - L298N / L293D / similar:
 *      speed  : PWM on the driver's EN pin   (Motor 1 = CCP1/RC2, Motor 2 = CCP2/RC1)
 *      dir    : two GPIO pins IN1, IN2        (default Motor 1: RD0, RD1; Motor 2: RD2, RD3)
 *  MOTOR_DRIVER_SINGLE - one transistor / MOSFET / ULN2003 channel, one direction:
 *      speed  : PWM pin only (RC2 / RC1). No IN pins.
 *
 *     #define MOTOR1_DRIVER MOTOR_DRIVER_HBRIDGE   // or MOTOR_DRIVER_SINGLE
 *     #define MOTOR_USE_MOTOR2                     // only if you have a second motor
 *     #include "EasyPIC.h"
 *     Motor_Init();
 *     Motor1_Forward(75);     // percent 0..100
 *     Motor1_Reverse(40);     // H-bridge only
 *     Motor1_Brake();         // H-bridge only: short the motor -> fast stop
 *     Motor1_Stop();          // power off, motor coasts
 *     Motor1_Set(-60);        // -100..100, sign = direction (H-bridge), 0 = stop
 *
 * Override pins (all four names for that motor) before the include, e.g.
 *     #define MOTOR1_IN1 RB6_bit
 *     #define MOTOR1_IN1_Direction TRISB6_bit
 *     #define MOTOR1_IN2 RB7_bit
 *     #define MOTOR1_IN2_Direction TRISB7_bit
 * MOTOR_PWM_FREQ (default 5000 Hz) sets the PWM frequency for both motors.
 * MOTOR_REVERSE_DELAY_MS (default 20): when a running H-bridge motor is asked to change
 * direction, it is switched off for this long first (limits current spikes). Only
 * that call blocks; same-direction speed changes never wait.
 * The motor module owns PWM1 (and PWM2 with MOTOR_USE_MOTOR2): do not call PWMx_* too.
 * Never power a motor from a PIC pin directly - always through a driver.              */
#ifndef EASYPIC_MOTOR_H
#define EASYPIC_MOTOR_H

#define MOTOR_DRIVER_HBRIDGE 1
#define MOTOR_DRIVER_SINGLE  2

#ifndef MOTOR_PWM_FREQ
#define MOTOR_PWM_FREQ 5000
#endif
#ifndef MOTOR_REVERSE_DELAY_MS
#define MOTOR_REVERSE_DELAY_MS 20
#endif
#ifndef MOTOR1_DRIVER
#define MOTOR1_DRIVER MOTOR_DRIVER_HBRIDGE
#endif
#ifndef MOTOR2_DRIVER
#define MOTOR2_DRIVER MOTOR_DRIVER_HBRIDGE
#endif

#if defined(MOTOR1_IN1) || defined(MOTOR1_IN1_Direction) || defined(MOTOR1_IN2) || defined(MOTOR1_IN2_Direction)
#if !defined(MOTOR1_IN1) || !defined(MOTOR1_IN1_Direction) || !defined(MOTOR1_IN2) || !defined(MOTOR1_IN2_Direction)
#error "EasyPIC motor 1: define both direction pins and their TRIS bits"
#endif
#elif MOTOR1_DRIVER == MOTOR_DRIVER_HBRIDGE
  #define MOTOR1_IN1 RD0_bit
  #define MOTOR1_IN1_Direction TRISD0_bit
  #define MOTOR1_IN2 RD1_bit
  #define MOTOR1_IN2_Direction TRISD1_bit
#endif
#if defined(MOTOR2_IN1) || defined(MOTOR2_IN1_Direction) || defined(MOTOR2_IN2) || defined(MOTOR2_IN2_Direction)
#if !defined(MOTOR2_IN1) || !defined(MOTOR2_IN1_Direction) || !defined(MOTOR2_IN2) || !defined(MOTOR2_IN2_Direction)
#error "EasyPIC motor 2: define both direction pins and their TRIS bits"
#endif
#elif MOTOR2_DRIVER == MOTOR_DRIVER_HBRIDGE
  #define MOTOR2_IN1 RD2_bit
  #define MOTOR2_IN1_Direction TRISD2_bit
  #define MOTOR2_IN2 RD3_bit
  #define MOTOR2_IN2_Direction TRISD3_bit
#endif

/* percent 0..100 -> PWM duty 0..255 (100 -> 255 exactly) */
static unsigned char ep_motor_duty(unsigned char percent) {
    if (percent >= 100u) return 255u;
    return (unsigned char)(((unsigned int)percent * 51u) / 20u);
}

/* ---- motor 1 --------------------------------------------------------------------- */
static signed char ep_m1_dir = 0;   /* -1 reverse, 0 stopped, +1 forward */

/* XC8 internal call depth: at most 0. */
static void Motor1_Stop(void) {
    EP_PWM_STORE(1, 0u);
#if MOTOR1_DRIVER == MOTOR_DRIVER_HBRIDGE
    MOTOR1_IN1 = 0; MOTOR1_IN2 = 0;
#endif
    ep_m1_dir = 0;
}

#if MOTOR1_DRIVER == MOTOR_DRIVER_HBRIDGE
static void ep_motor1_run(signed char dir, unsigned char percent) {
    if (percent == 0u) { Motor1_Stop(); return; }
    if (ep_m1_dir != 0 && ep_m1_dir != dir) {      /* direction change while running */
        Motor1_Stop();
        Vdelay_ms(MOTOR_REVERSE_DELAY_MS);
    }
    if (dir > 0) { MOTOR1_IN2 = 0; MOTOR1_IN1 = 1; }
    else         { MOTOR1_IN1 = 0; MOTOR1_IN2 = 1; }
    EP_PWM_STORE(1, ep_pwm_duty10(ep_motor_duty(percent)));
    ep_m1_dir = dir;
}
/* XC8 internal call depth: at most 3. */
static void Motor1_Forward(unsigned char percent) { ep_motor1_run(1, percent); }
/* XC8 internal call depth: at most 3. */
static void Motor1_Reverse(unsigned char percent) { ep_motor1_run(-1, percent); }
/* XC8 internal call depth: at most 3. */
static void Motor1_Brake(void) {
    MOTOR1_IN1 = 0; MOTOR1_IN2 = 0;                /* both low + EN high = brake (L298N) */
    PWM1_Set_Duty(255);
    ep_m1_dir = 0;
}
/* XC8 internal call depth: at most 3. */
static void Motor1_Set(signed char speed) {
    ep_motor1_run(speed < 0 ? -1 : 1, (unsigned char)(speed < 0 ? -speed : speed));
}
#else
/* XC8 internal call depth: at most 3. */
static void Motor1_Forward(unsigned char percent) {
    EP_PWM_STORE(1, ep_pwm_duty10(ep_motor_duty(percent)));
    ep_m1_dir = percent ? 1 : 0;
}
/* XC8 internal call depth: at most 3. */
static void Motor1_Set(signed char speed) { Motor1_Forward(speed > 0 ? (unsigned char)speed : 0u); }
#define Motor1_Reverse(p) (EasyPIC_error_Motor1_Reverse_needs_MOTOR_DRIVER_HBRIDGE = 0)
#define Motor1_Brake() (EasyPIC_error_Motor1_Brake_needs_MOTOR_DRIVER_HBRIDGE = 0)
#endif

/* ---- motor 2 --------------------------------------------------------------------- */
#ifdef MOTOR_USE_MOTOR2
static signed char ep_m2_dir = 0;
/* XC8 internal call depth: at most 0. */
static void Motor2_Stop(void) {
    EP_PWM_STORE(2, 0u);
#if MOTOR2_DRIVER == MOTOR_DRIVER_HBRIDGE
    MOTOR2_IN1 = 0; MOTOR2_IN2 = 0;
#endif
    ep_m2_dir = 0;
}
#if MOTOR2_DRIVER == MOTOR_DRIVER_HBRIDGE
static void ep_motor2_run(signed char dir, unsigned char percent) {
    if (percent == 0u) { Motor2_Stop(); return; }
    if (ep_m2_dir != 0 && ep_m2_dir != dir) { Motor2_Stop(); Vdelay_ms(MOTOR_REVERSE_DELAY_MS); }
    if (dir > 0) { MOTOR2_IN2 = 0; MOTOR2_IN1 = 1; }
    else         { MOTOR2_IN1 = 0; MOTOR2_IN2 = 1; }
    EP_PWM_STORE(2, ep_pwm_duty10(ep_motor_duty(percent)));
    ep_m2_dir = dir;
}
/* XC8 internal call depth: at most 3. */
static void Motor2_Forward(unsigned char percent) { ep_motor2_run(1, percent); }
/* XC8 internal call depth: at most 3. */
static void Motor2_Reverse(unsigned char percent) { ep_motor2_run(-1, percent); }
/* XC8 internal call depth: at most 3. */
static void Motor2_Brake(void) { MOTOR2_IN1 = 0; MOTOR2_IN2 = 0; PWM2_Set_Duty(255); ep_m2_dir = 0; }
/* XC8 internal call depth: at most 3. */
static void Motor2_Set(signed char speed) {
    ep_motor2_run(speed < 0 ? -1 : 1, (unsigned char)(speed < 0 ? -speed : speed));
}
#else
/* XC8 internal call depth: at most 3. */
static void Motor2_Forward(unsigned char percent) { EP_PWM_STORE(2, ep_pwm_duty10(ep_motor_duty(percent))); ep_m2_dir = percent ? 1 : 0; }
/* XC8 internal call depth: at most 3. */
static void Motor2_Set(signed char speed) { Motor2_Forward(speed > 0 ? (unsigned char)speed : 0u); }
#define Motor2_Reverse(p) (EasyPIC_error_Motor2_Reverse_needs_MOTOR_DRIVER_HBRIDGE = 0)
#define Motor2_Brake() (EasyPIC_error_Motor2_Brake_needs_MOTOR_DRIVER_HBRIDGE = 0)
#endif
#endif /* MOTOR_USE_MOTOR2 */

/* Motor_Init(): pins low, PWM at MOTOR_PWM_FREQ with 0 % duty, PWM outputs running.
 * Motors are stopped afterwards. (A macro because the PWM frequency is computed at
 * compile time.) */
#if MOTOR1_DRIVER == MOTOR_DRIVER_HBRIDGE
  #define EP_M1_PINS_INIT() do { MOTOR1_IN1 = 0; MOTOR1_IN2 = 0; MOTOR1_IN1_Direction = 0; MOTOR1_IN2_Direction = 0; } while (0)
#else
  #define EP_M1_PINS_INIT() do { } while (0)
#endif
#if defined(MOTOR_USE_MOTOR2) && MOTOR2_DRIVER == MOTOR_DRIVER_HBRIDGE
  #define EP_M2_PINS_INIT() do { MOTOR2_IN1 = 0; MOTOR2_IN2 = 0; MOTOR2_IN1_Direction = 0; MOTOR2_IN2_Direction = 0; } while (0)
#else
  #define EP_M2_PINS_INIT() do { } while (0)
#endif
#ifdef MOTOR_USE_MOTOR2
  #define EP_M2_PWM_START() do { EP_PWM_STORE(2, 0u); (PWM2_Start)(); ep_m2_dir = 0; } while (0)
#else
  #define EP_M2_PWM_START() do { } while (0)
#endif

/* XC8 macro expansion: at most one hardware call level. */
#define Motor_Init() do { \
        EP_MOTOR_RESOURCES; \
        EP_M1_PINS_INIT(); EP_M2_PINS_INIT(); \
        EP_PWM_INIT(MOTOR_PWM_FREQ); \
        EP_PWM_STORE(1, 0u); (PWM1_Start)(); \
        EP_M2_PWM_START(); \
        ep_m1_dir = 0; \
    } while (0)

#if MOTOR1_DRIVER == MOTOR_DRIVER_HBRIDGE
#define EP_M1_DIR_CLAIM EP_PIN_CLAIM(MOTOR1_IN1, ep_motor_in1); EP_PIN_CLAIM(MOTOR1_IN2, ep_motor_in2)
#else
#define EP_M1_DIR_CLAIM
#endif
#ifdef MOTOR_USE_MOTOR2
#define EP_M2_PWM_CLAIM EP_CLAIM(pin_RC1, ep_motor)
#if MOTOR2_DRIVER == MOTOR_DRIVER_HBRIDGE
#define EP_M2_DIR_CLAIM EP_PIN_CLAIM(MOTOR2_IN1, ep_motor2_in1); EP_PIN_CLAIM(MOTOR2_IN2, ep_motor2_in2)
#endif
#else
#define EP_M2_PWM_CLAIM
#endif
#ifndef EP_M2_DIR_CLAIM
#define EP_M2_DIR_CLAIM
#endif
#define EP_MOTOR_RESOURCES EP_CLAIM(timer2, ep_motor); EP_CLAIM(pin_RC2, ep_motor); \
    EP_M1_DIR_CLAIM; EP_M2_DIR_CLAIM; EP_M2_PWM_CLAIM
#define Motor1_Forward(p) EP_CHECKED((Motor1_Forward)(p), EP_MOTOR_RESOURCES)
#define Motor1_Set(s) EP_CHECKED((Motor1_Set)(s), EP_MOTOR_RESOURCES)
#define Motor1_Stop() EP_CHECKED((Motor1_Stop)(), EP_MOTOR_RESOURCES)
#if MOTOR1_DRIVER == MOTOR_DRIVER_HBRIDGE
#define Motor1_Reverse(p) EP_CHECKED((Motor1_Reverse)(p), EP_MOTOR_RESOURCES)
#define Motor1_Brake() EP_CHECKED((Motor1_Brake)(), EP_MOTOR_RESOURCES)
#endif
#ifdef MOTOR_USE_MOTOR2
#define Motor2_Forward(p) EP_CHECKED((Motor2_Forward)(p), EP_MOTOR_RESOURCES)
#define Motor2_Set(s) EP_CHECKED((Motor2_Set)(s), EP_MOTOR_RESOURCES)
#define Motor2_Stop() EP_CHECKED((Motor2_Stop)(), EP_MOTOR_RESOURCES)
#endif
#if MOTOR2_DRIVER == MOTOR_DRIVER_HBRIDGE && defined(MOTOR_USE_MOTOR2)
#define Motor2_Reverse(p) EP_CHECKED((Motor2_Reverse)(p), EP_MOTOR_RESOURCES)
#define Motor2_Brake() EP_CHECKED((Motor2_Brake)(), EP_MOTOR_RESOURCES)
#endif

#endif
