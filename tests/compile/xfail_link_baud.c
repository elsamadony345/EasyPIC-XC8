/* EXPECT-ERROR: baud_rate_error_over_2_percent */
#define LINK_BAUD 115200UL
#define _XTAL_FREQ 4000000UL
#include "EasyPIC.h"
void main(void) { Link_Init(); }
