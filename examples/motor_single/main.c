/* One-direction DC motor through a transistor/MOSFET.      EasyPIC-XC8 example (MIT)
 * Wiring: RC2 -> 1k -> base/gate of NPN/logic-level N-MOSFET; motor between +V and
 * collector/drain; flyback diode across the motor (cathode to +V); common GND.
 * Speed follows a potentiometer on AN0 (RA0).                                      */
#define _XTAL_FREQ 20000000UL
#define MOTOR1_DRIVER MOTOR_DRIVER_SINGLE
#define MOTOR_PWM_FREQ 2000
#include "EasyPIC.h"

void main(void) {
    unsigned int raw;
    ADC_Init_Advanced(_ADC_AN0_ONLY);
    Motor_Init();

    while (1) {
        raw = ADC_Read(0);                                   /* 0..1023 */
        Motor1_Forward((unsigned char)((raw * 25u) >> 8));   /* ~0..100 % */
        Delay_ms(50);
    }
}
