/* T6963C on MCP23S17 GPIOB (data) / GPIOA (control). SPDX-License-Identifier: MIT */
#ifndef EASYPIC_SPI_T6963C_H
#define EASYPIC_SPI_T6963C_H
#include "expander.h"
#include "t6963c.h"
#include "detail/driver_state.h"

typedef char *(*ep_st_reader_t)(unsigned long, unsigned int, unsigned int *);
typedef union {
    struct {
        unsigned int width, gr_size, txt_size, gr, txt;
        unsigned char height, cell, stride, display, address;
        unsigned char wr, rd, cd, rst;
        ep_st_reader_t reader;
    };
    unsigned char allocation[21];
} ep_st_state_t;
EP_DECLARE_STATE(ep_st_state_t, ep_st_state);
static void ep_st_reserve(void) { EP_RESERVE_STATE(ep_st_state,21); }
#define EP_ST_CALL(expr, ...) EP_CHECKED((ep_st_reserve(), (expr)), __VA_ARGS__)
#define EP_ST_WRITE(reg,data) ((void)ep_exp_reg(ep_st_state.address,reg,data,0))

static unsigned char ep_st_io(unsigned char op, unsigned char data) {
    unsigned char idle = ep_st_state.wr | ep_st_state.rd | ep_st_state.rst;
    unsigned char command = idle | ep_st_state.cd;
    unsigned char tries = 255;
    EP_ST_WRITE(EP_EXP_IODIRA+1u, 0xffu);
    while (tries) {
        EP_ST_WRITE(EP_EXP_OLATA, command & (unsigned char)~ep_st_state.rd);
        unsigned char status = ep_exp_reg(ep_st_state.address,EP_EXP_GPIOA+1u,0,1);
        EP_ST_WRITE(EP_EXP_OLATA, command);
        if ((status & 3u) == 3u) break;
        --tries;
    }
    if (!tries || op == 2u) return tries != 0;
    if (op == 3u) {
        EP_ST_WRITE(EP_EXP_OLATA, idle & (unsigned char)~ep_st_state.rd);
        data = ep_exp_reg(ep_st_state.address,EP_EXP_GPIOA+1u,0,1);
        EP_ST_WRITE(EP_EXP_OLATA, idle);
    } else {
        if (op == 0) idle = command;
        EP_ST_WRITE(EP_EXP_OLATA, idle);
        EP_ST_WRITE(EP_EXP_OLATA+1u, data);
        EP_ST_WRITE(EP_EXP_IODIRA+1u, 0);
        EP_ST_WRITE(EP_EXP_OLATA, idle & (unsigned char)~ep_st_state.wr);
        EP_ST_WRITE(EP_EXP_OLATA, idle);
    }
    return data;
}
#define EP_TC(n) ep_st_##n
#define EP_TC_STORAGE(n) ep_st_state.n
#include "detail/t6963.inc"
#undef EP_TC
#define EP_ST_PINSET(w,r,c,s) ((w)<8u && (r)<8u && (c)<8u && (s)<8u && \
    (w)!=(r) && (w)!=(c) && (w)!=(s) && (r)!=(c) && (r)!=(s) && (c)!=(s))

/* Internal depth 3. CE is grounded and the font size is strapped on the panel. */
static void ep_st_init(unsigned int width, unsigned char height, unsigned char font,
                       unsigned char address, unsigned char wr, unsigned char rd,
                       unsigned char cd, unsigned char rst) {
    if (address > 7u || !EP_ST_PINSET(wr,rd,cd,rst)) return;
    ep_st_state.address = address;
    ep_st_state.wr = (unsigned char)(1u << wr);
    ep_st_state.rd = (unsigned char)(1u << rd);
    ep_st_state.cd = (unsigned char)(1u << cd);
    ep_st_state.rst = (unsigned char)(1u << rst);
    ep_st_state.reader = 0;
    (Expander_Init)(address);
    unsigned char idle = ep_st_state.wr | ep_st_state.rd | ep_st_state.cd;
    EP_ST_WRITE(EP_EXP_OLATA, idle);
    EP_ST_WRITE(EP_EXP_IODIRA, (unsigned char)~(idle | ep_st_state.rst));
    Delay_ms(2); EP_ST_WRITE(EP_EXP_OLATA, idle | ep_st_state.rst); Delay_ms(2);
    ep_st_config(width,height,font);
}
#define SPI_T6963C_Config(w,h,f,a,wr,rd,cd,rst) EP_ST_CALL(ep_st_init(w,h,f,a,wr,rd,cd,rst), \
    EP_EXP_INIT; EP_EXP_ADDRESS(a); \
    EP_STATIC_CHECK(__builtin_choose_expr(EP_IS_INTEGER_CONSTANT(wr) && EP_IS_INTEGER_CONSTANT(rd) && \
        EP_IS_INTEGER_CONSTANT(cd) && EP_IS_INTEGER_CONSTANT(rst), EP_ST_PINSET(wr,rd,cd,rst),1), \
        spi_t6963c_control_bits_must_be_distinct_and_within_port); \
    EP_STATIC_CHECK(__builtin_choose_expr(EP_IS_INTEGER_CONSTANT(f),(f)>=5 && (f)<=8,1), t6963c_font_width_must_match_5_to_8_pixel_strap); \
    EP_STATIC_CHECK(__builtin_choose_expr(EP_IS_INTEGER_CONSTANT(w) && EP_IS_INTEGER_CONSTANT(h) && EP_IS_INTEGER_CONSTANT(f), \
        EP_TC_GEOMETRY(w,h,f),1), t6963c_dimensions_exceed_controller_memory))
/* Raw I/O has one internal call, ordinary drawing/text two, shapes and
 * partial images three. Reader registration is depth zero. */
#define SPI_T6963C_writeData(d) EP_ST_CALL(ep_st_io(1,d), EP_EXP_IO)
#define SPI_T6963C_writeCommand(c) EP_ST_CALL(ep_st_io(0,c), EP_EXP_IO)
#define SPI_T6963C_waitReady() EP_ST_CALL(ep_st_io(2,0), EP_EXP_IO)
#define SPI_T6963C_setPtr(p,c) EP_ST_CALL(ep_st_ptr(p,c), EP_EXP_IO)
#define SPI_T6963C_fill(v,a,n) EP_ST_CALL(ep_st_fill(v,a,n), EP_EXP_IO)
#define SPI_T6963C_dot(x,y,c) EP_ST_CALL(ep_st_dot(x,y,c), EP_EXP_IO)
#define SPI_T6963C_set_cursor(x,y) EP_ST_CALL(ep_st_cursor(x,y), EP_EXP_IO)
#define SPI_T6963C_cursor_height(n) EP_ST_CALL(ep_st_io(0,(unsigned char)(0xa0u|((n)&7u))), EP_EXP_IO)
#define SPI_T6963C_clearBit(b) EP_ST_CALL(ep_st_bit(b,0), EP_EXP_IO)
#define SPI_T6963C_setBit(b) EP_ST_CALL(ep_st_bit(b,1), EP_EXP_IO)
#define SPI_T6963C_negBit(b) EP_ST_CALL(ep_st_bit(b,2), EP_EXP_IO)
#define SPI_T6963C_displayGrPanel(n) EP_ST_CALL(ep_st_panel(n,1,1), EP_EXP_IO)
#define SPI_T6963C_displayTxtPanel(n) EP_ST_CALL(ep_st_panel(n,0,1), EP_EXP_IO)
#define SPI_T6963C_setGrPanel(n) EP_ST_CALL(ep_st_panel(n,1,0), EP_EXP_IO)
#define SPI_T6963C_setTxtPanel(n) EP_ST_CALL(ep_st_panel(n,0,0), EP_EXP_IO)
#define SPI_T6963C_panelFill(v) EP_ST_CALL(ep_st_panel_fill(v), EP_EXP_IO)
#define SPI_T6963C_grFill(v) EP_ST_CALL(ep_st_fill(v,ep_st_state.gr,ep_st_state.gr_size), EP_EXP_IO)
#define SPI_T6963C_txtFill(v) EP_ST_CALL(ep_st_fill(v,ep_st_state.txt,ep_st_state.txt_size), EP_EXP_IO)
#define SPI_T6963C_graphics(on) EP_ST_CALL(ep_st_enable(8,on), EP_EXP_IO)
#define SPI_T6963C_text(on) EP_ST_CALL(ep_st_enable(4,on), EP_EXP_IO)
#define SPI_T6963C_cursor(on) EP_ST_CALL(ep_st_enable(2,on), EP_EXP_IO)
#define SPI_T6963C_cursor_blink(on) EP_ST_CALL(ep_st_enable(1,on), EP_EXP_IO)
#define SPI_T6963C_write_char(ch,x,y,m) EP_ST_CALL(ep_st_text_run(0,ch,x,y,m), EP_EXP_IO)
#define SPI_T6963C_write_text(str,x,y,m) EP_ST_CALL(ep_st_text_run(str,0,x,y,m), EP_EXP_IO)
#define SPI_T6963C_line(x,y,u,v,c) EP_ST_CALL(ep_st_line(x,y,u,v,c), EP_EXP_IO)
#define SPI_T6963C_rectangle(x,y,u,v,c) EP_ST_CALL(ep_st_shape(x,y,u,v,0,c,0,0), EP_EXP_IO)
#define SPI_T6963C_box(x,y,u,v,c) EP_ST_CALL(ep_st_shape(x,y,u,v,0,c,1,0), EP_EXP_IO)
#define SPI_T6963C_rectangle_round_edges(x,y,u,v,r,c) EP_ST_CALL(ep_st_shape(x,y,u,v,r,c,0,0), EP_EXP_IO)
#define SPI_T6963C_rectangle_round_edges_fill(x,y,u,v,r,c) EP_ST_CALL(ep_st_shape(x,y,u,v,r,c,1,0), EP_EXP_IO)
#define SPI_T6963C_circle(x,y,r,c) EP_ST_CALL(ep_st_shape(x,y,0,0,r,c,0,1), EP_EXP_IO)
#define SPI_T6963C_circle_fill(x,y,r,c) EP_ST_CALL(ep_st_shape(x,y,0,0,r,c,1,1), EP_EXP_IO)
#define SPI_T6963C_image(src) EP_ST_CALL(ep_st_image(src,0,0), EP_EXP_IO)
#define SPI_T6963C_Ext_Image(a) EP_ST_CALL(ep_st_image(0,a,1), EP_EXP_IO)
#define SPI_T6963C_Set_Ext_Buffer(fn) EP_ST_CALL(ep_st_set_reader(fn), EP_EXP_IO)
#define SPI_T6963C_PartialImage(x,y,w,h,pw,ph,img) EP_ST_CALL(ep_st_partial(x,y,w,h,pw,ph,img,0,0), EP_EXP_IO)
#define SPI_T6963C_Ext_PartialImage(x,y,w,h,pw,ph,a) EP_ST_CALL(ep_st_partial(x,y,w,h,pw,ph,0,a,1), EP_EXP_IO)
#define SPI_T6963C_sprite(x,y,p,w,h) EP_ST_CALL(ep_st_partial(x,y,w,h,0,0,(const unsigned char *)(p),0,2), EP_EXP_IO)
#endif
