/* Compile test: including the library but calling nothing must cost ~0 code. */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) { TRISB = 0; PORTB = 0x55; while (1) { } }
