/* EXPECT-ERROR: KEYPAD_PORT must be PORTB, PORTC or PORTD */
#define _XTAL_FREQ 20000000UL
#define KEYPAD_PORT PORTA
#include "EasyPIC.h"
void main(void) { Keypad_Init(); }
