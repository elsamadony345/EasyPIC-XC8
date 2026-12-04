/* EXPECT-ERROR: canspi_invalid_bit_timing_segments */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void){CANSPIInitialize(1,0,3,3,1,255);}
