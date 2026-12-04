/* Epson S1D13700F01, generic 8080 indirect interface. SPDX-License-Identifier: MIT */
#ifndef EASYPIC_S1D13700_H
#define EASYPIC_S1D13700_H
#include "detail/parallel8.h"
#include "detail/driver_state.h"
#ifndef S1D13700_DATA
#define S1D13700_DATA PORTD
#endif
#if !EP_PAR_ID(S1D13700_DATA)
#error "EasyPIC S1D13700: choose an eight-bit data port"
#endif
#ifdef S1D13700_DATA_Direction
#define EP_S1_TRIS (*(volatile unsigned char *)&(S1D13700_DATA_Direction))
#else
#define EP_S1_TRIS EP_PAR_TRIS(S1D13700_DATA).value
#endif
#if defined(S1D13700_WR) || \
    defined(S1D13700_WR_Direction) || \
    defined(S1D13700_RD) || \
    defined(S1D13700_RD_Direction) || \
    defined(S1D13700_A0) || \
    defined(S1D13700_A0_Direction) || \
    defined(S1D13700_RES) || \
    defined(S1D13700_RES_Direction) || \
    defined(S1D13700_CS) || \
    defined(S1D13700_CS_Direction)
#if !defined(S1D13700_WR) || \
    !defined(S1D13700_WR_Direction) || \
    !defined(S1D13700_RD) || \
    !defined(S1D13700_RD_Direction) || \
    !defined(S1D13700_A0) || \
    !defined(S1D13700_A0_Direction) || \
    !defined(S1D13700_RES) || \
    !defined(S1D13700_RES_Direction) || \
    !defined(S1D13700_CS) || \
    !defined(S1D13700_CS_Direction)
#error "EasyPIC S1D13700: define WR, RD, A0, RES, CS and their directions"
#endif
#else
#define S1D13700_WR EP_PORTB.F0
#define S1D13700_WR_Direction EP_TRISB.F0
#define S1D13700_RD EP_PORTB.F1
#define S1D13700_RD_Direction EP_TRISB.F1
#define S1D13700_A0 EP_PORTB.F2
#define S1D13700_A0_Direction EP_TRISB.F2
#define S1D13700_RES EP_PORTB.F3
#define S1D13700_RES_Direction EP_TRISB.F3
#define S1D13700_CS EP_PORTB.F4
#define S1D13700_CS_Direction EP_TRISB.F4
#endif
#define EP_S1_PINS EP_PAR_PINS(EP_PAR_BANK(S1D13700_DATA),ep_s1_data); \
    EP_PIN_CLAIM(S1D13700_WR, ep_s1_wr); \
    EP_PIN_CLAIM(S1D13700_RD, ep_s1_rd); \
    EP_PIN_CLAIM(S1D13700_A0, ep_s1_a0); \
    EP_PIN_CLAIM(S1D13700_RES, ep_s1_res); \
    EP_PIN_CLAIM(S1D13700_CS, ep_s1_cs)
#define S1D13700_SYSTEM_SET 0x40u
#define S1D13700_MEMWRITE 0x42u
#define S1D13700_MEMREAD 0x43u
#define S1D13700_SCROLL 0x44u
#define S1D13700_CSRW 0x46u
#define S1D13700_CSRR 0x47u
#define S1D13700_CS_RIGHT 0x4cu
#define S1D13700_CS_LEFT 0x4du
#define S1D13700_CS_UP 0x4eu
#define S1D13700_CS_DOWN 0x4fu
#define S1D13700_POWER_SAVE 0x53u
#define S1D13700_DISP_OFF 0x58u
#define S1D13700_DISP_ON 0x59u
#define S1D13700_HDOT_SCR 0x5au
#define S1D13700_OVLAY 0x5bu
#define S1D13700_CGRAM_ADR 0x5cu
#define S1D13700_GRAYSCALE 0x60u
#define S1D13700_BLACK 0x00u
#define S1D13700_WHITE 0x01u
#define S1D13700_INVERT 0x02u
#define S1D13700_LAYER_OFF 0u
#define S1D13700_LAYER_ON 1u
#define S1D13700_LAYER_FLASH_2Hz 2u
#define S1D13700_LAYER_FLASH_16Hz 3u
#define S1D13700_CURSOR_OFF 0u
#define S1D13700_CURSOR_ON 1u
#define S1D13700_CURSOR_FLASH_2Hz 2u
#define S1D13700_CURSOR_FLASH_16Hz 3u
#define S1D13700_CURSOR_UNDERSCORE 0u
#define S1D13700_CURSOR_BLOCK 0x80u
#define S1D13700_OVERLAY_OR 0u
#define S1D13700_OVERLAY_XOR 1u
#define S1D13700_OVERLAY_AND 2u
typedef struct {
    unsigned int width, graphics_base, graphics_size;
    unsigned char height, stride, layers;
} ep_s1_state_t;
EP_DECLARE_STATE(ep_s1_state_t, ep_s1_state);

static EP_STATE_OWNER unsigned char ep_s1_io(unsigned char op,unsigned char data) {
    EP_RESERVE_STATE(ep_s1_state, 9);
    S1D13700_A0 = op != 1u;
    S1D13700_CS = 0;
    if (op==2u) {
        EP_S1_TRIS=0xffu;
        S1D13700_RD=0; Delay_us(1);
        data=EP_PAR_DATA(S1D13700_DATA).value; S1D13700_RD=1;
    } else {
        EP_S1_TRIS=0; EP_PAR_DATA(S1D13700_DATA).value=data;
        S1D13700_WR=0; Delay_us(1); S1D13700_WR=1;
    }
    S1D13700_CS=1; Delay_us(2);
    return data;
}
#define EP_S1_ADDRESS(a) do { unsigned int ep_address=(a); ep_s1_io(0,0x46); \
    ep_s1_io(1,(unsigned char)ep_address); ep_s1_io(1,(unsigned char)(ep_address>>8)); } while (0)
#define EP_S1_COLS(w) (((unsigned long)(w)+7u)/8u)
#define EP_S1_VALID(w,h) ((w)>0 && (w)<=1600u && (h)>0 && (h)<=255u && \
    EP_S1_COLS(w)*((h)+((h)+7u)/8u)<=32768UL)

/* Internal calls 1. Generic single-panel, 8x8 internal CGROM, text plus graphics. */
static void S1D13700_Init(unsigned int w,unsigned char h) {
    ep_s1_state.layers=ep_s1_state.height=ep_s1_state.stride=0; ep_s1_state.width=ep_s1_state.graphics_base=ep_s1_state.graphics_size=0;
    if (!w || w > 1600u || !h) return;
    unsigned char columns = (unsigned char)((w + 7u) >> 3);
    unsigned int text_rows = (h + 7u) >> 3;
    if ((unsigned int)columns * (h + text_rows) > 32768u) return;
    S1D13700_CS=1; S1D13700_WR=1; S1D13700_RD=1; S1D13700_A0=0; S1D13700_RES=0;
    S1D13700_CS_Direction=0; S1D13700_WR_Direction=0; S1D13700_RD_Direction=0;
    S1D13700_A0_Direction=0; S1D13700_RES_Direction=0;
#if EP_PAR_ID(S1D13700_DATA) == 3
    EP_TRISE.F4=0;
#endif
    Delay_ms(2); S1D13700_RES=1; Delay_ms(5);
    ep_s1_state.width=w; ep_s1_state.height=h; ep_s1_state.stride=columns;
    ep_s1_state.graphics_base=(unsigned int)(ep_s1_state.stride*text_rows);
    ep_s1_state.graphics_size=(unsigned int)ep_s1_state.stride*h;
    ep_s1_io(0,0x40);
    ep_s1_io(1,0x30); ep_s1_io(1,0x87); ep_s1_io(1,7);
    ep_s1_io(1,(unsigned char)(ep_s1_state.stride-1u));
    ep_s1_io(1,(unsigned char)(ep_s1_state.stride + (ep_s1_state.stride >> 2) + 2u));
    ep_s1_io(1,(unsigned char)(h-1u)); ep_s1_io(1,ep_s1_state.stride); ep_s1_io(1,0);
    ep_s1_io(0,0x44); /* SCROLL: text SAD1=0, graphics SAD2 after text */
    ep_s1_io(1,0); ep_s1_io(1,0); ep_s1_io(1,(unsigned char)(h-1u));
    ep_s1_io(1,(unsigned char)ep_s1_state.graphics_base); ep_s1_io(1,(unsigned char)(ep_s1_state.graphics_base>>8));
    ep_s1_io(1,(unsigned char)(h-1u));
    for (unsigned char i=0;i<4u;++i) ep_s1_io(1,0);
    ep_s1_io(0,0x5a); ep_s1_io(1,0); /* horizontal dot scroll */
    ep_s1_io(0,0x5b); ep_s1_io(1,0); /* OR overlay */
    ep_s1_io(0,0x4c); /* cursor direction right */
    ep_s1_state.layers=0x14; ep_s1_io(0,0x59); ep_s1_io(1,ep_s1_state.layers);
}
#define S1D13700_Init(w,h) EP_CHECKED((S1D13700_Init)(w,h), EP_S1_PINS; \
    EP_STATIC_CHECK(__builtin_choose_expr(EP_IS_INTEGER_CONSTANT(w) && EP_IS_INTEGER_CONSTANT(h), \
    EP_S1_VALID(w,h),1), s1d13700_dimensions_exceed_display_memory))

static void ep_s1_fill(unsigned char value,unsigned int address,unsigned int length) {
    if (address>=32768u || length>32768u-address) return;
    EP_S1_ADDRESS(address); ep_s1_io(0,0x42);
    while (length--) ep_s1_io(1,value);
}
static void ep_s1_layer(unsigned char shift,unsigned char mode) {
    unsigned char mask=(unsigned char)(3u<<shift);
    ep_s1_state.layers=(unsigned char)((ep_s1_state.layers & (unsigned char)~mask) | ((mode & 3u)<<shift));
    ep_s1_io(0,0x59); ep_s1_io(1,ep_s1_state.layers);
}
static void ep_s1_cursor(unsigned char width,unsigned char height,unsigned char mode) {
    ep_s1_io(0,0x5d); ep_s1_io(1,width & 15u); ep_s1_io(1,(height & 15u) | (mode & 0x80u));
}
static void ep_s1_text(const void *text,unsigned char c,unsigned int x,unsigned int y,unsigned char overlay) {
    if (x>=ep_s1_state.stride || y>=(ep_s1_state.height+7u)/8u) return;
    const unsigned char *p=(const unsigned char *)text;
    ep_s1_io(0,0x5b); ep_s1_io(1,overlay & 3u);
    EP_S1_ADDRESS(y*ep_s1_state.stride+x); ep_s1_io(0,0x42);
    do {
        if (p) { c=*p++; if (!c) return; }
        ep_s1_io(1,c);
    } while (p && ++x<ep_s1_state.stride);
}
static void ep_s1_dot(int x,int y,unsigned char color) {
    if ((unsigned)x>=ep_s1_state.width || (unsigned)y>=ep_s1_state.height || color>2u) return;
    unsigned int address=ep_s1_state.graphics_base+(unsigned)y*ep_s1_state.stride+((unsigned)x>>3);
    unsigned char mask=(unsigned char)(0x80u>>((unsigned)x & 7u));
    EP_S1_ADDRESS(address); ep_s1_io(0,0x43);
    unsigned char data=ep_s1_io(2,0);
    if (color==2u) data^=mask; else if (color) data|=mask; else data&=(unsigned char)~mask;
    EP_S1_ADDRESS(address); ep_s1_io(0,0x42); ep_s1_io(1,data);
}
static void ep_s1_image(const unsigned char *image) {
    unsigned int n=ep_s1_state.graphics_size;
    EP_S1_ADDRESS(ep_s1_state.graphics_base); ep_s1_io(0,0x42);
    while (n--) ep_s1_io(1,*image++);
}
static void ep_s1_partial(unsigned int x,unsigned int y,unsigned int w,unsigned int h,
                          unsigned int source_w,unsigned int source_h,const unsigned char *image) {
    if (x>=ep_s1_state.width || y>=ep_s1_state.height) return;
    if (w>ep_s1_state.width-x) w=ep_s1_state.width-x;
    if (h>ep_s1_state.height-y) h=ep_s1_state.height-y;
    if (w>source_w) w=source_w;
    if (h>source_h) h=source_h;
    unsigned int pitch=(source_w>>3)+((source_w & 7u)!=0);
    for (unsigned int row=0; row<h; ++row)
        for (unsigned int col=0; col<w; ++col)
            ep_s1_dot((int)(x+col),(int)(y+row),(image[row*pitch+(col>>3)] & (0x80u>>(col&7u)))!=0);
}
#define EP_GFX(n) ep_s1_##n
#define EP_GFX_WIDTH ep_s1_state.width
#define EP_GFX_HEIGHT ep_s1_state.height
#define EP_GFX_PIXEL(x,y,c) ep_s1_dot(x,y,c)
#include "detail/raster.inc"
/* Depth 0 for raw bus calls; at most 1 for memory, cursor, layer and text
 * calls; at most 2 for lines, shapes and partial images. */
#define S1D13700_Write_Command(c) EP_CHECKED(ep_s1_io(0,c), EP_S1_PINS)
#define S1D13700_Write_Parameter(d) EP_CHECKED(ep_s1_io(1,d), EP_S1_PINS)
#define S1D13700_Read_Parameter() EP_CHECKED(ep_s1_io(2,0), EP_S1_PINS)
#define S1D13700_Fill(v,a,n) EP_CHECKED(ep_s1_fill(v,a,n), EP_S1_PINS)
#define S1D13700_GrFill(v) EP_CHECKED(ep_s1_fill(v,ep_s1_state.graphics_base,ep_s1_state.graphics_size), EP_S1_PINS)
#define S1D13700_TxtFill(v) EP_CHECKED(ep_s1_fill(v,0,ep_s1_state.graphics_base), EP_S1_PINS)
#define S1D13700_Display_GrLayer(m) EP_CHECKED(ep_s1_layer(4,m), EP_S1_PINS)
#define S1D13700_Display_TxtLayer(m) EP_CHECKED(ep_s1_layer(2,m), EP_S1_PINS)
#define S1D13700_Display_Cursor(m) EP_CHECKED(ep_s1_layer(0,m), EP_S1_PINS)
#define S1D13700_Set_Cursor(w,h,m) EP_CHECKED(ep_s1_cursor(w,h,m), EP_S1_PINS)
#define S1D13700_Write_Char(c,x,y,m) EP_CHECKED(ep_s1_text(0,c,x,y,m), EP_S1_PINS)
#define S1D13700_Write_Text(s,x,y,m) EP_CHECKED(ep_s1_text(s,0,x,y,m), EP_S1_PINS)
#define S1D13700_Dot(x,y,c) EP_CHECKED(ep_s1_dot(x,y,c), EP_S1_PINS)
#define S1D13700_Line(x,y,u,v,c) EP_CHECKED(ep_s1_line(x,y,u,v,c), EP_S1_PINS)
#define S1D13700_H_Line(x,u,y,c) EP_CHECKED(ep_s1_axis(x,u,y,c,0), EP_S1_PINS)
#define S1D13700_V_Line(y,v,x,c) EP_CHECKED(ep_s1_axis(y,v,x,c,1), EP_S1_PINS)
#define S1D13700_Rectangle(x,y,u,v,c) EP_CHECKED(ep_s1_shape(x,y,u,v,0,c,0,0), EP_S1_PINS)
#define S1D13700_Box(x,y,u,v,c) EP_CHECKED(ep_s1_shape(x,y,u,v,0,c,1,0), EP_S1_PINS)
#define S1D13700_Rectangle_Round_Edges(x,y,u,v,r,c) EP_CHECKED(ep_s1_shape(x,y,u,v,r,c,0,0), EP_S1_PINS)
#define S1D13700_Rectangle_Round_Edges_Fill(x,y,u,v,r,c) EP_CHECKED(ep_s1_shape(x,y,u,v,r,c,1,0), EP_S1_PINS)
#define S1D13700_Circle(x,y,r,c) EP_CHECKED(ep_s1_shape(x,y,0,0,r,c,0,1), EP_S1_PINS)
#define S1D13700_Circle_Fill(x,y,r,c) EP_CHECKED(ep_s1_shape(x,y,0,0,r,c,1,1), EP_S1_PINS)
#define S1D13700_Image(p) EP_CHECKED(ep_s1_image(p), EP_S1_PINS)
#define S1D13700_PartialImage(x,y,w,h,pw,ph,p) EP_CHECKED(ep_s1_partial(x,y,w,h,pw,ph,p), EP_S1_PINS)
#endif
