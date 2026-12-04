#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
volatile unsigned int frequency = 1000;
volatile unsigned char pin = 3;
void main(void) {
    Sound_Init(&PORTB, pin);
    Sound_Play(frequency, 20);
    while (1) { }
}
