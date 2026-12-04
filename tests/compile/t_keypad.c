#define _XTAL_FREQ 20000000UL
#define EASYPIC_DOT_SYNTAX
#define KEYPAD_PORT PORTB
#include "EasyPIC.h"
volatile unsigned char key;
void main(void) {
    Keypad_Init();
    key = Keypad_Key_Press();
    key = Keypad_Key_Click();
    while (1) { }
}
