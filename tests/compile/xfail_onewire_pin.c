/* EXPECT-ERROR: onewire_pin_out_of_range */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) { (void)Ow_Reset(&PORTB, 8); }
