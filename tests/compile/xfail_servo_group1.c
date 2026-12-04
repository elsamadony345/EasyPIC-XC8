/* EXPECT-ERROR: define PIN1 */
#define _XTAL_FREQ 20000000UL
#define SERVO_PIN1 RD0_bit
#include "EasyPIC.h"
void main(void) { Servo_Init(); }
