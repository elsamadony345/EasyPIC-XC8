/* EXPECT-ERROR: EasyPIC motor 2: */
#define _XTAL_FREQ 20000000UL
#define MOTOR2_IN2 RD3_bit
#include "EasyPIC.h"
void main(void) {
    Motor_Init();
    while (1) { }
}
