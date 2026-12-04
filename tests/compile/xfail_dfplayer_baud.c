/* EXPECT-ERROR: baud_rate_error_over_2_percent */
#define _XTAL_FREQ 1000000UL
#include "EasyPIC.h"
void main(void) { DF_Init(0); }
