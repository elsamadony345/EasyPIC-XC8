/* EXPECT-ERROR: GLCD_DataPort requires PORTB, PORTC or PORTD */
#define _XTAL_FREQ 20000000UL
#define GLCD_DataPort PORTE
#include "EasyPIC.h"
void main(void) {}
