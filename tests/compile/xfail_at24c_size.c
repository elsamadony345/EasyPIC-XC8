/* EXPECT-ERROR: select 32, 64 */
#define _XTAL_FREQ 20000000UL
#define AT24C_KBIT 16
#include "EasyPIC.h"
void main(void) { AT24C_Init(); }
