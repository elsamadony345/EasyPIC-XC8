/* EXPECT-ERROR: ep_conflict_pin_RD0 */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) { Keypad_Init(); S1D13700_Dot(0,0,1); }
