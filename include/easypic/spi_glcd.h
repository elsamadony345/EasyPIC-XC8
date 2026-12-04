/* KS0108 on MCP23S17 GPIOB (data), GPIOA (control). SPDX-License-Identifier: MIT */
#ifndef EASYPIC_SPI_GLCD_H
#define EASYPIC_SPI_GLCD_H
#include "expander.h"
#include "detail/font5x7.h"
#include "detail/driver_state.h"

typedef char *(*ep_sg_reader_t)(unsigned long, unsigned long, unsigned long *);
typedef union {
    struct {
        const unsigned char *font;
        ep_sg_reader_t reader;
        unsigned int first;
        unsigned char side, column, page, fw, fh, address;
    };
    unsigned char allocation[12];
} ep_sg_state_t;
EP_DECLARE_STATE(ep_sg_state_t, ep_sg_state);

/* Reserve once even when only a state-setting API appears in the program. */
static void ep_sg_reserve(void) { EP_RESERVE_STATE(ep_sg_state,12); }
#define EP_SG_CALL(expr, ...) EP_CHECKED((ep_sg_reserve(), (expr)), __VA_ARGS__)
#define EP_SG_WRITE(reg,value) ((void)ep_exp_reg(ep_sg_state.address, reg, value, 0))
#define EP_KS_SELECT(side) EP_SG_WRITE(EP_EXP_OLATA, (unsigned char)(0x21u + (side)))
static unsigned char ep_sg_bus(unsigned char side, unsigned char op, unsigned char data) {
    unsigned char control = side ? 0x22u : 0x21u;
    if (op) control |= 4u;
    if (op == 2u) {
        EP_SG_WRITE(EP_EXP_IODIRA+1u, 0xffu);
        control |= 8u;
    } else {
        EP_SG_WRITE(EP_EXP_OLATA+1u, data);
        EP_SG_WRITE(EP_EXP_IODIRA+1u, 0);
    }
    EP_SG_WRITE(EP_EXP_OLATA, control);
    EP_SG_WRITE(EP_EXP_OLATA, control | 16u);
    if (op == 2u) data = ep_exp_reg(ep_sg_state.address, EP_EXP_GPIOA+1u, 0, 1);
    EP_SG_WRITE(EP_EXP_OLATA, control);
    return data;
}
#define EP_KS(n) ep_sg_##n
#define EP_KS_STORAGE(n) ep_sg_state.n
#define EP_KS_COUNT unsigned long
#define EP_KS_EXTERNAL_STATE
#include "detail/ks0108.inc"
#undef EP_KS
#undef EP_KS_SELECT

/* Internal depth 3. Caller initializes the SPI master. */
static void ep_sg_init(unsigned char address) {
    if (address > 7u) return;
    ep_sg_state.address = address;
    ep_sg_state.reader = 0;
    (Expander_Init)(address);
    EP_SG_WRITE(EP_EXP_OLATA, 0);
    EP_SG_WRITE(EP_EXP_IODIRA, 0xc0u);
    Delay_ms(2);
    EP_SG_WRITE(EP_EXP_OLATA, 0x20u);
    Delay_ms(10);
    ep_sg_init_controller();
}
#define SPI_Glcd_Init(a) EP_SG_CALL(ep_sg_init(a), EP_EXP_INIT; EP_EXP_ADDRESS(a))
/* Internal depth 0 for font/reader registration, 1 for side selection, 2
 * for raw data, addresses, fill, text, pixels and image, 3 for shapes and
 * partial/external images (plus any calls in a custom reader). */
#define SPI_Glcd_Set_Ext_Buffer(fn) EP_SG_CALL(ep_sg_set_reader(fn), EP_EXP_IO)
#define SPI_Glcd_Ext_Image(addr) EP_SG_CALL(ep_sg_external(0,0,128,64,128,64,addr), EP_EXP_IO)
#define SPI_Glcd_Ext_PartialImage(x,y,w,h,pw,ph,addr) EP_SG_CALL(ep_sg_external(x,y,w,h,pw,ph,addr), EP_EXP_IO)
#define SPI_Glcd_Set_Side(x) EP_SG_CALL(ep_sg_set_side(x), EP_EXP_IO)
#define SPI_Glcd_Set_X(x) EP_SG_CALL(ep_sg_set_x(x), EP_EXP_IO)
#define SPI_Glcd_Set_Page(p) EP_SG_CALL(ep_sg_set_page(p), EP_EXP_IO)
#define SPI_Glcd_Read_Data() EP_SG_CALL(ep_sg_raw(0,1), EP_EXP_IO)
#define SPI_Glcd_Write_Data(d) EP_SG_CALL(ep_sg_raw(d,0), EP_EXP_IO)
#define SPI_Glcd_Fill(d) EP_SG_CALL(ep_sg_fill(d), EP_EXP_IO)
#define SPI_Glcd_Dot(x,y,c) EP_SG_CALL(ep_sg_dot(x,y,c), EP_EXP_IO)
#define SPI_Glcd_Line(x,y,u,v,c) EP_SG_CALL(ep_sg_line(x,y,u,v,c), EP_EXP_IO)
#define SPI_Glcd_H_Line(x,u,y,c) EP_SG_CALL(ep_sg_axis(x,u,y,c,0), EP_EXP_IO)
#define SPI_Glcd_V_Line(y,v,x,c) EP_SG_CALL(ep_sg_axis(y,v,x,c,1), EP_EXP_IO)
#define SPI_Glcd_Rectangle(x,y,u,v,c) EP_SG_CALL(ep_sg_shape(x,y,u,v,0,c,0,0), EP_EXP_IO)
#define SPI_Glcd_Box(x,y,u,v,c) EP_SG_CALL(ep_sg_shape(x,y,u,v,0,c,1,0), EP_EXP_IO)
#define SPI_Glcd_Rectangle_Round_Edges(x,y,u,v,r,c) EP_SG_CALL(ep_sg_shape(x,y,u,v,r,c,0,0), EP_EXP_IO)
#define SPI_Glcd_Rectangle_Round_Edges_Fill(x,y,u,v,r,c) EP_SG_CALL(ep_sg_shape(x,y,u,v,r,c,1,0), EP_EXP_IO)
#define SPI_Glcd_Circle(x,y,r,c) EP_SG_CALL(ep_sg_shape(x,y,0,0,r,c,0,1), EP_EXP_IO)
#define SPI_Glcd_Circle_Fill(x,y,r,c) EP_SG_CALL(ep_sg_shape(x,y,0,0,r,c,1,1), EP_EXP_IO)
#define SPI_Glcd_Set_Font(f,w,h,o) EP_SG_CALL(ep_sg_set_font(f,w,h,o), EP_EXP_IO)
#define SPI_Glcd_Write_Char(ch,x,p,c) EP_SG_CALL(ep_sg_text(0,ch,x,p,c), EP_EXP_IO)
#define SPI_Glcd_Write_Text(str,x,p,c) EP_SG_CALL(ep_sg_text(str,0,x,p,c), EP_EXP_IO)
#define SPI_Glcd_Image(img) EP_SG_CALL(ep_sg_image(img), EP_EXP_IO)
#define SPI_Glcd_PartialImage(x,y,w,h,pw,ph,img) EP_SG_CALL(ep_sg_partial(x,y,w,h,pw,ph,img), EP_EXP_IO)
#endif
