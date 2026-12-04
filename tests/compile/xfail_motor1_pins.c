/* EXPECT-ERROR: EasyPIC motor 1: */
#define _XTAL_FREQ 20000000UL
#define MOTOR1_IN2 RD3_bit
#include "EasyPIC.h"
void main(void) {
    Motor_Init();
    while (1) { }
}
