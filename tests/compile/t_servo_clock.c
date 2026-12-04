#define _XTAL_FREQ 18432000UL
#include "EasyPIC.h"
volatile unsigned int us;
volatile unsigned char frame;
void __interrupt() isr(void) { SERVO_ISR(); frame = SERVO_FRAME_START; }
void main(void) { Servo_Init(); Servo_Set_us(0, us); }
