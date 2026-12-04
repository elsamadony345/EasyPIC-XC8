#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
static const unsigned char image[48]={1};
static char byte;
static char *external(unsigned long off,unsigned int want,unsigned int *n) {
    (void)off; *n=want ? 1u : 0u; return &byte;
}
void main(void) {
    SPI_T6963C_Config(24,16,8,0,0,1,2,3); SPI_T6963C_waitReady();
    SPI_T6963C_writeData(0); SPI_T6963C_writeCommand(0x80); SPI_T6963C_setPtr(0,0x24);
    SPI_T6963C_fill(0,0,4); SPI_T6963C_set_cursor(1,1); SPI_T6963C_cursor_height(7);
    SPI_T6963C_setBit(0); SPI_T6963C_negBit(1); SPI_T6963C_clearBit(0);
    SPI_T6963C_displayGrPanel(0); SPI_T6963C_displayTxtPanel(0); SPI_T6963C_setGrPanel(0); SPI_T6963C_setTxtPanel(0);
    SPI_T6963C_panelFill(0); SPI_T6963C_grFill(0); SPI_T6963C_txtFill(0); SPI_T6963C_graphics(1); SPI_T6963C_text(1);
    SPI_T6963C_cursor(0); SPI_T6963C_cursor_blink(0); SPI_T6963C_write_char('A',0,0,T6963C_ROM_MODE_OR);
    SPI_T6963C_write_text("AB",0,1,T6963C_ROM_MODE_XOR); SPI_T6963C_dot(1,1,1); SPI_T6963C_line(1,1,12,7,1);
    SPI_T6963C_rectangle(0,0,20,10,1); SPI_T6963C_box(0,0,8,5,0);
    SPI_T6963C_rectangle_round_edges(0,0,12,12,2,1); SPI_T6963C_rectangle_round_edges_fill(0,0,12,12,2,1);
    SPI_T6963C_circle(9,8,6,1); SPI_T6963C_circle_fill(8,8,4,1); SPI_T6963C_sprite(0,0,image,8,4);
    SPI_T6963C_image(image); SPI_T6963C_PartialImage(1,1,4,4,8,8,image);
    SPI_T6963C_Set_Ext_Buffer(external); SPI_T6963C_Ext_Image(0); SPI_T6963C_Ext_PartialImage(1,1,8,8,8,8,0);
    while (1) { }
}
