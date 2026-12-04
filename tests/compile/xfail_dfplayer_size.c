/* EXPECT-ERROR: DF_QSIZE must be */
#define _XTAL_FREQ 20000000UL
#define DF_QSIZE 8
#include "EasyPIC.h"
void main(void) { DF_Init(0); }
