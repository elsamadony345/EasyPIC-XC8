/* EXPECT-ERROR: ep_conflict_pin_RD0 */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) { Motor_Init(); (void)Keypad_Key_Press(); }
