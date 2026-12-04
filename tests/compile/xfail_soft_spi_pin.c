/* EXPECT-ERROR: ep_conflict_pin_RD2 */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) { Keypad_Init(); Soft_SPI_Write(0); }
