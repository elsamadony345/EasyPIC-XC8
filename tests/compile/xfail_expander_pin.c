/* EXPECT-ERROR: ep_conflict_pin_RB0 */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) { Lcd_Init(); Expander_Init(0); }
