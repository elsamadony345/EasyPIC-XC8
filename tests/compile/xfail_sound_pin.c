/* EXPECT-ERROR: sound_pin_out_of_range */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) { Sound_Init(&PORTB, 8); }
