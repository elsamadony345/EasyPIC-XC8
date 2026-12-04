/* EXPECT-ERROR: define PIN2 */
#define _XTAL_FREQ 20000000UL
#define SERVO_COUNT 2
#define SERVO_PIN2 RD1_bit
#include "EasyPIC.h"
void main(void) { Servo_Init(); }
