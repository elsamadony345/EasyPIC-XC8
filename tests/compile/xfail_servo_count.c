/* EXPECT-ERROR: SERVO_COUNT must be */
#define _XTAL_FREQ 20000000UL
#define SERVO_COUNT 3
#include "EasyPIC.h"
void main(void) { Servo_Init(); }
