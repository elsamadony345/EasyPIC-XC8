/* EXPECT-ERROR: define WR, RD, CD, RST and their directions */
#define _XTAL_FREQ 20000000UL
#define T6963C_ctrlrd RD4_bit
#include "EasyPIC.h"
void main(void) {}
