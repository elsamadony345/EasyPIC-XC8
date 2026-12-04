/* EXPECT-ERROR: t6963c_font_width_must_match_5_to_8_pixel_strap */
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) { T6963C_init(240,128,3); }
