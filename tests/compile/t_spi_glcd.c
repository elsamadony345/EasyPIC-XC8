#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
static const unsigned char logo[1024] = {1};
volatile unsigned char pixel;
static char bytes[4];
static char *reader(unsigned long offset, unsigned long count, unsigned long *n) {
    (void)offset;
    *n = count > sizeof bytes ? sizeof bytes : count;
    return bytes;
}
void main(void) {
    SPI_Glcd_Init(0); SPI_Glcd_Set_Side(64); SPI_Glcd_Set_X(0); SPI_Glcd_Set_Page(0);
    SPI_Glcd_Write_Data(0xaa); pixel=SPI_Glcd_Read_Data(); SPI_Glcd_Fill(0);
    SPI_Glcd_Dot(1,1,1); SPI_Glcd_Line(0,0,90,40,2); SPI_Glcd_H_Line(0,9,2,1); SPI_Glcd_V_Line(0,9,2,1);
    SPI_Glcd_Rectangle(0,0,12,12,1); SPI_Glcd_Box(0,0,5,5,0);
    SPI_Glcd_Rectangle_Round_Edges(2,2,20,15,2,1); SPI_Glcd_Rectangle_Round_Edges_Fill(2,2,20,15,3,2);
    SPI_Glcd_Circle(30,20,12,1); SPI_Glcd_Circle_Fill(50,30,10,0);
    SPI_Glcd_Set_Font(logo,1,8,32); SPI_Glcd_Write_Char('A',0,0,1); SPI_Glcd_Write_Text("Hi",10,0,1);
    SPI_Glcd_Set_Ext_Buffer(reader); SPI_Glcd_Ext_Image(0); SPI_Glcd_Ext_PartialImage(0,0,2,2,2,2,0);
    SPI_Glcd_Image(logo); SPI_Glcd_PartialImage(10,4,5,5,128,64,logo);
    while (1) { }
}
