/* EXPECT-ERROR: ep_conflict_pin_RB0 */
#define _XTAL_FREQ 20000000UL
#define SERVO_COUNT 2
#define SERVO_PIN2 RB0_bit
#define SERVO_PIN2_Direction TRISB0_bit
#include "EasyPIC.h"
void main(void) { Servo_Init(); }
