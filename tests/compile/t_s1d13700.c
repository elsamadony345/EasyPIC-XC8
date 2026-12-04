#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
static const unsigned char pic[48]={0x80};
volatile unsigned char result;
void main(void) {
    S1D13700_Init(24,16); S1D13700_Write_Command(S1D13700_CSRR);
    result=S1D13700_Read_Parameter(); S1D13700_Write_Command(S1D13700_OVLAY); S1D13700_Write_Parameter(0);
    S1D13700_Fill(0,0,4); S1D13700_GrFill(0); S1D13700_TxtFill(32);
    S1D13700_Display_GrLayer(1); S1D13700_Display_TxtLayer(1); S1D13700_Display_Cursor(0);
    S1D13700_Set_Cursor(7,7,S1D13700_CURSOR_BLOCK);
    S1D13700_Write_Char('A',0,1,S1D13700_OVERLAY_OR); S1D13700_Write_Text("AB",0,0,S1D13700_OVERLAY_XOR);
    S1D13700_Dot(0,0,1); S1D13700_Line(0,0,12,12,2); S1D13700_H_Line(0,9,1,1);
    S1D13700_V_Line(0,9,1,1); S1D13700_Rectangle(0,0,12,12,1); S1D13700_Box(3,3,8,8,1);
    S1D13700_Rectangle_Round_Edges(0,0,12,12,2,1); S1D13700_Rectangle_Round_Edges_Fill(0,0,12,12,2,1);
    S1D13700_Circle(8,8,6,1); S1D13700_Circle_Fill(8,8,4,1);
    S1D13700_Image(pic); S1D13700_PartialImage(1,1,6,6,8,8,pic);
    while (1) { }
}
