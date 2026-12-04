/* EXPECT-ERROR: ep_conflict_pin_RD2 */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) { Man_Send_Init(); RS485Master_Init(); }
