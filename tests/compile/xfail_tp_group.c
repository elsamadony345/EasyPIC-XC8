/* EXPECT-ERROR: define DriveA, DriveB and both directions */
#define _XTAL_FREQ 20000000UL
#define DriveA RC2_bit
#include "EasyPIC.h"
void main(void){}
