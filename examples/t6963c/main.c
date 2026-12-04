#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
/* 240x128, select 8-pixel character width on the panel. */
void main(void) {
    T6963C_init(240,128,8);
    T6963C_graphics(0); T6963C_txtFill(0);
    T6963C_write_text("PIC",0,0,T6963C_ROM_MODE_OR);
    while (1) { }
}
