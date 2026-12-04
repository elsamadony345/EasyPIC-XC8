/* EXPECT-ERROR: choose an eight-bit data port */
#define _XTAL_FREQ 20000000UL
#define T6963C_dataPort PORTE
#include "EasyPIC.h"
void main(void) {}
