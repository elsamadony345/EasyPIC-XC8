/* EXPECTED FAIL: a single-transistor motor cannot reverse. */
#define _XTAL_FREQ 20000000UL
#define MOTOR1_DRIVER MOTOR_DRIVER_SINGLE
#include "EasyPIC.h"
void main(void) { Motor_Init(); Motor1_Reverse(50); while (1) { } }
