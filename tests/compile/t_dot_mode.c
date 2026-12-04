/* Compile test: EASYPIC_DOT_SYNTAX - all 8 bits, reads, .value, library still works. */
#define _XTAL_FREQ 20000000UL
#define EASYPIC_DOT_SYNTAX
#include "EasyPIC.h"
volatile unsigned char sink;
void main(void) {
    TRISB.value = 0; TRISC.F2 = 0; TRISD.B0 = 0;
    PORTB.F0 = 1; PORTB.F1 = 1; PORTB.F2 = 1; PORTB.F3 = 1;
    PORTB.F4 = 1; PORTB.F5 = 1; PORTB.F6 = 1; PORTB.F7 = 1;
    PORTB.B0 = 0; sink = PORTB.F3; PORTB.value = 0xA5; PORTB.value <<= 1;
    ADCON1.value = 0x06; INTCON.F7 = 0; RB2_bit = 1; PORTD_F0 = 1;
    Lcd_Init(); Lcd_Out(1, 1, "dot"); UART1_Init(19200); UART1_Write('x');
    sink = (unsigned char)ADC_Read(1); Motor_Init(); Motor1_Forward(30);
    while (1) { PORTB.F1 = !PORTB.F1; }
}
