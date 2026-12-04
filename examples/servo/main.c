#define _XTAL_FREQ 20000000UL
#define SERVO_COUNT 2
#include "EasyPIC.h"

void __interrupt() isr(void) { SERVO_ISR(); }
void main(void) {
    Servo_Init();
    Servo_Set_us(0, 1000);
    Servo_Set_us(1, 2000);
    EP_INTCON.F7 = 1;
    while (1) { }
}
