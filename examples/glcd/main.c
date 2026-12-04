#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
/* KS0108 128x64. Display a label crossing the boundary between controllers. */
void main(void) {
    Glcd_Init(); Glcd_Fill(0);
    Glcd_Write_Text("Hi",60,2,1);
    while (1) { }
}
