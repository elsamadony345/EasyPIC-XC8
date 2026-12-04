/* Including optional timer drivers must work at a watch crystal frequency. */
#define _XTAL_FREQ 32768UL
#include "EasyPIC.h"
void main(void) { TRISB0_bit = 0; RB0_bit = 1; }
