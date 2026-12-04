#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
/* 320x240 single-panel LCD. The controller reads the internal character ROM. */
void main(void) {
    S1D13700_Init(320,240);
    S1D13700_Display_GrLayer(S1D13700_LAYER_OFF);
    S1D13700_TxtFill(' ');
    S1D13700_Write_Text("PIC",0,0,S1D13700_OVERLAY_OR);
    while (1) { }
}
