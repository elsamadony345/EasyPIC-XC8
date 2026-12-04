/* EXPECT-ERROR: baud_rate_error_over_2_percent */
#define _XTAL_FREQ 4000000UL
#include "EasyPIC.h"
void main(void) { (void)fp_init(); }
