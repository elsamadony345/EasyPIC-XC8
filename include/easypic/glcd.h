/* Parallel 128x64 KS0108. SPDX-License-Identifier: MIT */
#ifndef EASYPIC_GLCD_H
#define EASYPIC_GLCD_H
#include "detail/parallel8.h"
#include "detail/font5x7.h"
#ifndef GLCD_DataPort
#define GLCD_DataPort PORTD
#endif
#if !EP_PAR_ID(GLCD_DataPort)
#error "EasyPIC GLCD: GLCD_DataPort requires PORTB, PORTC or PORTD"
#endif
#if defined(GLCD_CS1) || \
    defined(GLCD_CS1_Direction) || \
    defined(GLCD_CS2) || \
    defined(GLCD_CS2_Direction) || \
    defined(GLCD_RS) || \
    defined(GLCD_RS_Direction) || \
    defined(GLCD_RW) || \
    defined(GLCD_RW_Direction) || \
    defined(GLCD_EN) || \
    defined(GLCD_EN_Direction) || \
    defined(GLCD_RST) || \
    defined(GLCD_RST_Direction)
#if !defined(GLCD_CS1) || \
    !defined(GLCD_CS1_Direction) || \
    !defined(GLCD_CS2) || \
    !defined(GLCD_CS2_Direction) || \
    !defined(GLCD_RS) || \
    !defined(GLCD_RS_Direction) || \
    !defined(GLCD_RW) || \
    !defined(GLCD_RW_Direction) || \
    !defined(GLCD_EN) || \
    !defined(GLCD_EN_Direction) || \
    !defined(GLCD_RST) || \
    !defined(GLCD_RST_Direction)
#error "EasyPIC GLCD: define all six control pins and their directions"
#endif
#else
#define GLCD_CS1 EP_PORTB.F0
#define GLCD_CS1_Direction EP_TRISB.F0
#define GLCD_CS2 EP_PORTB.F1
#define GLCD_CS2_Direction EP_TRISB.F1
#define GLCD_RS EP_PORTB.F2
#define GLCD_RS_Direction EP_TRISB.F2
#define GLCD_RW EP_PORTB.F3
#define GLCD_RW_Direction EP_TRISB.F3
#define GLCD_EN EP_PORTB.F4
#define GLCD_EN_Direction EP_TRISB.F4
#define GLCD_RST EP_PORTB.F5
#define GLCD_RST_Direction EP_TRISB.F5
#endif
#define EP_GLCD_PINS EP_PAR_PINS(EP_PAR_BANK(GLCD_DataPort),ep_glcd_data); \
    EP_PIN_CLAIM(GLCD_CS1,ep_glcd_cs1); \
    EP_PIN_CLAIM(GLCD_CS2,ep_glcd_cs2); \
    EP_PIN_CLAIM(GLCD_RS,ep_glcd_rs); \
    EP_PIN_CLAIM(GLCD_RW,ep_glcd_rw); \
    EP_PIN_CLAIM(GLCD_EN,ep_glcd_en); \
    EP_PIN_CLAIM(GLCD_RST,ep_glcd_rst)
#define EP_KS(n) ep_glcd_##n
#define EP_KS_SELECT(side) do { GLCD_CS1 = !(side); GLCD_CS2 = (side) != 0; } while (0)
static unsigned char ep_glcd_bus(unsigned char side, unsigned char op, unsigned char data) {
    GLCD_EN = 0;
    EP_KS_SELECT(side);
    GLCD_RS = op != 0; GLCD_RW = op == 2;
    if (op == 2) EP_PAR_TRIS(GLCD_DataPort).value = 0xffu;
    else {
        EP_PAR_DATA(GLCD_DataPort).value = data;
        EP_PAR_TRIS(GLCD_DataPort).value = 0;
    }
    Delay_us(1);
    GLCD_EN = 1; Delay_us(1);
    if (op == 2) data = EP_PAR_DATA(GLCD_DataPort).value;
    GLCD_EN = 0; Delay_us(2);
    return data;
}
#include "detail/ks0108.inc"
#undef EP_KS
#undef EP_KS_SELECT
/* XC8 internal call depth 2. */
static void Glcd_Init(void) {
    GLCD_EN = 0; GLCD_CS1 = 0; GLCD_CS2 = 0; GLCD_RS = 0; GLCD_RW = 0; GLCD_RST = 0;
    GLCD_EN_Direction = 0; GLCD_CS1_Direction = 0; GLCD_CS2_Direction = 0;
    GLCD_RS_Direction = 0; GLCD_RW_Direction = 0; GLCD_RST_Direction = 0;
#if EP_PAR_ID(GLCD_DataPort) == 3
    EP_TRISE.F4 = 0;
#endif
    Delay_ms(2); GLCD_RST = 1; Delay_ms(10);
    ep_glcd_init_controller();
}
#define Glcd_Init() EP_CHECKED((Glcd_Init)(), EP_GLCD_PINS)
/* Internal depth 0: select side/font/resource reader. Depth 1: set X/page,
 * raw reads/writes, fill, text, dot, image. Depth 2: shapes and partial or
 * external images. A user resource reader contributes its own calls. */
#define Glcd_Set_Ext_Buffer(fn) EP_CHECKED(ep_glcd_set_reader(fn), EP_GLCD_PINS)
#define Glcd_Ext_Image(addr) EP_CHECKED(ep_glcd_external(0,0,128,64,128,64,addr), EP_GLCD_PINS)
#define Glcd_Ext_PartialImage(x,y,w,h,pw,ph,addr) EP_CHECKED(ep_glcd_external(x,y,w,h,pw,ph,addr), EP_GLCD_PINS)
#define Glcd_Set_Side(x) EP_CHECKED(ep_glcd_set_side(x), EP_GLCD_PINS)
#define Glcd_Set_X(x) EP_CHECKED(ep_glcd_set_x(x), EP_GLCD_PINS)
#define Glcd_Set_Page(p) EP_CHECKED(ep_glcd_set_page(p), EP_GLCD_PINS)
#define Glcd_Read_Data() EP_CHECKED(ep_glcd_raw(0,1), EP_GLCD_PINS)
#define Glcd_Write_Data(d) EP_CHECKED(ep_glcd_raw(d,0), EP_GLCD_PINS)
#define Glcd_Fill(d) EP_CHECKED(ep_glcd_fill(d), EP_GLCD_PINS)
#define Glcd_Dot(x,y,c) EP_CHECKED(ep_glcd_dot(x,y,c), EP_GLCD_PINS)
#define Glcd_Line(x,y,u,v,c) EP_CHECKED(ep_glcd_line(x,y,u,v,c), EP_GLCD_PINS)
#define Glcd_H_Line(x,u,y,c) EP_CHECKED(ep_glcd_axis(x,u,y,c,0), EP_GLCD_PINS)
#define Glcd_V_Line(y,v,x,c) EP_CHECKED(ep_glcd_axis(y,v,x,c,1), EP_GLCD_PINS)
#define Glcd_Rectangle(x,y,u,v,c) EP_CHECKED(ep_glcd_shape(x,y,u,v,0,c,0,0), EP_GLCD_PINS)
#define Glcd_Box(x,y,u,v,c) EP_CHECKED(ep_glcd_shape(x,y,u,v,0,c,1,0), EP_GLCD_PINS)
#define Glcd_Rectangle_Round_Edges(x,y,u,v,r,c) EP_CHECKED(ep_glcd_shape(x,y,u,v,r,c,0,0), EP_GLCD_PINS)
#define Glcd_Rectangle_Round_Edges_Fill(x,y,u,v,r,c) EP_CHECKED(ep_glcd_shape(x,y,u,v,r,c,1,0), EP_GLCD_PINS)
#define Glcd_Circle(x,y,r,c) EP_CHECKED(ep_glcd_shape(x,y,0,0,r,c,0,1), EP_GLCD_PINS)
#define Glcd_Circle_Fill(x,y,r,c) EP_CHECKED(ep_glcd_shape(x,y,0,0,r,c,1,1), EP_GLCD_PINS)
#define Glcd_Set_Font(f,w,h,o) EP_CHECKED(ep_glcd_set_font(f,w,h,o), EP_GLCD_PINS)
#define Glcd_Write_Char(ch,x,p,c) EP_CHECKED(ep_glcd_text(0,ch,x,p,c), EP_GLCD_PINS)
#define Glcd_Write_Text(str,x,p,c) EP_CHECKED(ep_glcd_text(str,0,x,p,c), EP_GLCD_PINS)
#define Glcd_Image(img) EP_CHECKED(ep_glcd_image(img), EP_GLCD_PINS)
#define Glcd_PartialImage(x,y,w,h,pw,ph,img) EP_CHECKED(ep_glcd_partial(x,y,w,h,pw,ph,img), EP_GLCD_PINS)
#endif
