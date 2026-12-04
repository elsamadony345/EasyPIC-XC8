/* EXPECT-ERROR: expander_address_must_be_0_to_7 */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) { Expander_Set_DirectionPortA(8,0xff); }
