/* Aligned two-channel scheduler in a selectively included build. */
#define _XTAL_FREQ 20000000UL
#define EASYPIC_CORE_ONLY
#define SERVO_COUNT 2
#define SERVO_ALIGNED
#include "EasyPIC.h"
#include "easypic/servo.h"

void __interrupt() isr(void) { SERVO_ISR(); }
void main(void) {
    Servo_Init();
    Servo_Set_us(0, 1000);
    Servo_Set_us(1, 2000);
    EP_INTCON.F7 = 1;
    for (;;) { }
}
