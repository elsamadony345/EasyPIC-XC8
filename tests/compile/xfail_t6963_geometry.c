/* EXPECT-ERROR: t6963c_dimensions_exceed_controller_memory */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) { T6963C_init(2040,255,8); }
