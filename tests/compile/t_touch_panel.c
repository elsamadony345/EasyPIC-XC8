#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
void main(void) {
    unsigned int x,y,l,r,b,t;
    TP_Init(128,64,0,1); TP_Set_ADC_Threshold(900);
    if (TP_Press_Detect()) (void)TP_Get_Coordinates(&x,&y);
    TP_Calibrate_Bottom_Left(); TP_Calibrate_Upper_Right();
    TP_Get_Calibration_Consts(&l,&r,&b,&t);
    TP_Set_Calibration_Consts(l,r,b,t);
    while (1) { }
}
