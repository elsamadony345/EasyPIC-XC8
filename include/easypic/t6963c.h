/* T6963C parallel 8080 interface, /CE wired low. SPDX-License-Identifier: MIT */
#ifndef EASYPIC_T6963C_H
#define EASYPIC_T6963C_H
#include "detail/parallel8.h"
#define T6963C_BLACK 0u
#define T6963C_WHITE 1u
#define T6963C_INVERT 2u
#define T6963C_ROM_MODE_OR 0x80u
#define T6963C_ROM_MODE_XOR 0x81u
#define T6963C_ROM_MODE_AND 0x83u
#define T6963C_ROM_MODE_TEXT 0x84u
#ifndef T6963C_dataPort
#define T6963C_dataPort PORTD
#endif
#if !EP_PAR_ID(T6963C_dataPort)
#error "EasyPIC T6963C: choose an eight-bit data port"
#endif
#if defined(T6963C_ctrlwr) || \
    defined(T6963C_ctrlwr_Direction) || \
    defined(T6963C_ctrlrd) || \
    defined(T6963C_ctrlrd_Direction) || \
    defined(T6963C_ctrlcd) || \
    defined(T6963C_ctrlcd_Direction) || \
    defined(T6963C_ctrlrst) || \
    defined(T6963C_ctrlrst_Direction)
#if !defined(T6963C_ctrlwr) || \
    !defined(T6963C_ctrlwr_Direction) || \
    !defined(T6963C_ctrlrd) || \
    !defined(T6963C_ctrlrd_Direction) || \
    !defined(T6963C_ctrlcd) || \
    !defined(T6963C_ctrlcd_Direction) || \
    !defined(T6963C_ctrlrst) || \
    !defined(T6963C_ctrlrst_Direction)
#error "EasyPIC T6963C: define WR, RD, CD, RST and their directions"
#endif
#else
#define T6963C_ctrlwr EP_PORTB.F0
#define T6963C_ctrlwr_Direction EP_TRISB.F0
#define T6963C_ctrlrd EP_PORTB.F1
#define T6963C_ctrlrd_Direction EP_TRISB.F1
#define T6963C_ctrlcd EP_PORTB.F2
#define T6963C_ctrlcd_Direction EP_TRISB.F2
#define T6963C_ctrlrst EP_PORTB.F3
#define T6963C_ctrlrst_Direction EP_TRISB.F3
#endif
#define EP_T_PINS EP_PAR_PINS(EP_PAR_BANK(T6963C_dataPort),ep_tc_data); \
    EP_PIN_CLAIM(T6963C_ctrlwr,ep_tc_wr); \
    EP_PIN_CLAIM(T6963C_ctrlrd,ep_tc_rd); \
    EP_PIN_CLAIM(T6963C_ctrlcd,ep_tc_cd); \
    EP_PIN_CLAIM(T6963C_ctrlrst,ep_tc_rst)
static unsigned char ep_tc_io(unsigned char op,unsigned char value) {
    unsigned char tries=255;
    EP_PAR_TRIS(T6963C_dataPort).value=0xffu;
    T6963C_ctrlcd=1;
    do {
        T6963C_ctrlrd=0; Delay_us(1);
        unsigned char status=EP_PAR_DATA(T6963C_dataPort).value;
        T6963C_ctrlrd=1; Delay_us(1);
        if ((status & 3u)==3u) break;
    } while (--tries);
    if (!tries || op==2u) return tries != 0;
    T6963C_ctrlcd=op==0;
    if (op==3u) {
        T6963C_ctrlrd=0; Delay_us(1);
        value=EP_PAR_DATA(T6963C_dataPort).value; T6963C_ctrlrd=1;
    } else {
        EP_PAR_TRIS(T6963C_dataPort).value=0;
        EP_PAR_DATA(T6963C_dataPort).value=value;
        T6963C_ctrlwr=0; Delay_us(1); T6963C_ctrlwr=1;
    }
    Delay_us(1);
    return value;
}
#define EP_TC(n) ep_tc_##n
#include "detail/t6963.inc"
#undef EP_TC
/* XC8 internal depth 2 (reset and configure). */
static void T6963C_init(unsigned int width,unsigned char height,unsigned char cell) {
    T6963C_ctrlwr=1; T6963C_ctrlrd=1; T6963C_ctrlcd=1; T6963C_ctrlrst=0;
    T6963C_ctrlwr_Direction=0; T6963C_ctrlrd_Direction=0;
    T6963C_ctrlcd_Direction=0; T6963C_ctrlrst_Direction=0;
#if EP_PAR_ID(T6963C_dataPort) == 3
    EP_TRISE.F4=0;
#endif
    Delay_ms(2); T6963C_ctrlrst=1; Delay_ms(2);
    ep_tc_config(width,height,cell);
}
#define EP_TC_COLS(w,f) (((unsigned long)(w) + (f) - 1u) / ((f) ? (f) : 1u))
#define EP_TC_GEOMETRY(w,h,f) ((w)>0 && (w)<=2040u && (h)>0 && (h)<=255u && \
    EP_TC_COLS(w,f)<=255u && EP_TC_COLS(w,f)*((h)+((h)+7u)/8u)<=32768UL)
#define T6963C_init(w,h,f) EP_CHECKED((T6963C_init)(w,h,f), EP_T_PINS; EP_STATIC_CHECK( \
    __builtin_choose_expr(EP_IS_INTEGER_CONSTANT(f), (f)>=5 && (f)<=8, 1), t6963c_font_width_must_match_5_to_8_pixel_strap); \
    EP_STATIC_CHECK(__builtin_choose_expr(EP_IS_INTEGER_CONSTANT(w) && EP_IS_INTEGER_CONSTANT(h) && EP_IS_INTEGER_CONSTANT(f), \
    EP_TC_GEOMETRY(w,h,f), 1), t6963c_dimensions_exceed_controller_memory))
#define T6963C_Init T6963C_init
/* Internal call depth 0: raw I/O, waitReady, cursor_height and Set_Ext_Buffer.
 * Depth 1: pointer, single pixel/bit, text, ordinary fill, panel selection,
 * cursor and layer controls, full images. Depth 2: init, panelFill, shapes,
 * sprites and partial images, plus any calls inside a user resource reader. */
#define T6963C_writeData(d) EP_CHECKED(ep_tc_io(1,d), EP_T_PINS)
#define T6963C_writeCommand(c) EP_CHECKED(ep_tc_io(0,c), EP_T_PINS)
#define T6963C_waitReady() EP_CHECKED(ep_tc_io(2,0), EP_T_PINS)
#define T6963C_setPtr(p,c) EP_CHECKED(ep_tc_ptr(p,c), EP_T_PINS)
#define T6963C_fill(v,a,n) EP_CHECKED(ep_tc_fill(v,a,n), EP_T_PINS)
#define T6963C_dot(x,y,c) EP_CHECKED(ep_tc_dot(x,y,c), EP_T_PINS)
#define T6963C_set_cursor(x,y) EP_CHECKED(ep_tc_cursor(x,y), EP_T_PINS)
#define T6963C_cursor_height(n) EP_CHECKED(ep_tc_io(0,(unsigned char)(0xa0u|((n)&7u))), EP_T_PINS)
#define T6963C_clearBit(b) EP_CHECKED(ep_tc_bit(b,0), EP_T_PINS)
#define T6963C_setBit(b) EP_CHECKED(ep_tc_bit(b,1), EP_T_PINS)
#define T6963C_negBit(b) EP_CHECKED(ep_tc_bit(b,2), EP_T_PINS)
#define T6963C_displayGrPanel(n) EP_CHECKED(ep_tc_panel(n,1,1), EP_T_PINS)
#define T6963C_displayTxtPanel(n) EP_CHECKED(ep_tc_panel(n,0,1), EP_T_PINS)
#define T6963C_setGrPanel(n) EP_CHECKED(ep_tc_panel(n,1,0), EP_T_PINS)
#define T6963C_setTxtPanel(n) EP_CHECKED(ep_tc_panel(n,0,0), EP_T_PINS)
#define T6963C_panelFill(v) EP_CHECKED(ep_tc_panel_fill(v), EP_T_PINS)
#define T6963C_grFill(v) EP_CHECKED(ep_tc_fill(v,ep_tc_gr,ep_tc_gr_size), EP_T_PINS)
#define T6963C_txtFill(v) EP_CHECKED(ep_tc_fill(v,ep_tc_txt,ep_tc_txt_size), EP_T_PINS)
#define T6963C_graphics(on) EP_CHECKED(ep_tc_enable(8,on), EP_T_PINS)
#define T6963C_text(on) EP_CHECKED(ep_tc_enable(4,on), EP_T_PINS)
#define T6963C_cursor(on) EP_CHECKED(ep_tc_enable(2,on), EP_T_PINS)
#define T6963C_cursor_blink(on) EP_CHECKED(ep_tc_enable(1,on), EP_T_PINS)
#define T6963C_write_char(ch,x,y,m) EP_CHECKED(ep_tc_text_run(0,ch,x,y,m), EP_T_PINS)
#define T6963C_write_text(str,x,y,m) EP_CHECKED(ep_tc_text_run(str,0,x,y,m), EP_T_PINS)
#define T6963C_line(x,y,u,v,c) EP_CHECKED(ep_tc_line(x,y,u,v,c), EP_T_PINS)
#define T6963C_rectangle(x,y,u,v,c) EP_CHECKED(ep_tc_shape(x,y,u,v,0,c,0,0), EP_T_PINS)
#define T6963C_box(x,y,u,v,c) EP_CHECKED(ep_tc_shape(x,y,u,v,0,c,1,0), EP_T_PINS)
#define T6963C_rectangle_round_edges(x,y,u,v,r,c) EP_CHECKED(ep_tc_shape(x,y,u,v,r,c,0,0), EP_T_PINS)
#define T6963C_rectangle_round_edges_fill(x,y,u,v,r,c) EP_CHECKED(ep_tc_shape(x,y,u,v,r,c,1,0), EP_T_PINS)
#define T6963C_circle(x,y,r,c) EP_CHECKED(ep_tc_shape(x,y,0,0,r,c,0,1), EP_T_PINS)
#define T6963C_circle_fill(x,y,r,c) EP_CHECKED(ep_tc_shape(x,y,0,0,r,c,1,1), EP_T_PINS)
#define T6963C_image(src) EP_CHECKED(ep_tc_image(src,0,0), EP_T_PINS)
#define T6963C_Ext_Image(a) EP_CHECKED(ep_tc_image(0,a,1), EP_T_PINS)
#define T6963C_Set_Ext_Buffer(fn) EP_CHECKED(ep_tc_set_reader(fn), EP_T_PINS)
#define T6963C_PartialImage(x,y,w,h,pw,ph,img) EP_CHECKED(ep_tc_partial(x,y,w,h,pw,ph,img,0,0), EP_T_PINS)
#define T6963C_Ext_PartialImage(x,y,w,h,pw,ph,a) EP_CHECKED(ep_tc_partial(x,y,w,h,pw,ph,0,a,1), EP_T_PINS)
#define T6963C_sprite(x,y,p,w,h) EP_CHECKED(ep_tc_partial(x,y,w,h,0,0,(const unsigned char *)(p),0,2), EP_T_PINS)
#endif
