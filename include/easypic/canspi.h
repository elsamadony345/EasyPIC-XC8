/* MCP2515 standalone CAN controller, Microchip DS20001801.
 * SPDX-License-Identifier: MIT */
#ifndef EASYPIC_CANSPI_H
#define EASYPIC_CANSPI_H
#if defined(CanSpi_CS) || defined(CanSpi_CS_Direction) || defined(CanSpi_Rst) || defined(CanSpi_Rst_Direction)
#if !defined(CanSpi_CS) || !defined(CanSpi_CS_Direction) || !defined(CanSpi_Rst) || !defined(CanSpi_Rst_Direction)
#error "EasyPIC CANSPI: define CS, reset and both directions"
#endif
#else
#define CanSpi_CS EP_PORTC.F0
#define CanSpi_CS_Direction EP_TRISC.F0
#define CanSpi_Rst EP_PORTC.F2
#define CanSpi_Rst_Direction EP_TRISC.F2
#endif
#define EP_CAN_PINS EP_SPI_RESOURCES; EP_PIN_CLAIM(CanSpi_CS,ep_can_cs)
#define EP_CAN_INIT EP_CAN_PINS; EP_PIN_CLAIM(CanSpi_Rst,ep_can_reset)
#define _CANSPI_MODE_BITS 0xE0u
#define _CANSPI_MODE_NORMAL 0x00u
#define _CANSPI_MODE_SLEEP 0x20u
#define _CANSPI_MODE_LOOP 0x40u
#define _CANSPI_MODE_LISTEN 0x60u
#define _CANSPI_MODE_CONFIG 0x80u
#define _CANSPI_CONFIG_DEFAULT 0xFFu
#define _CANSPI_CONFIG_PHSEG2_PRG_BIT 0x01u
#define _CANSPI_CONFIG_PHSEG2_PRG_ON 0xFFu
#define _CANSPI_CONFIG_PHSEG2_PRG_OFF 0xFEu
#define _CANSPI_CONFIG_LINE_FILTER_BIT 0x02u
#define _CANSPI_CONFIG_LINE_FILTER_ON 0xFFu
#define _CANSPI_CONFIG_LINE_FILTER_OFF 0xFDu
#define _CANSPI_CONFIG_SAMPLE_BIT 0x04u
#define _CANSPI_CONFIG_SAMPLE_ONCE 0xFFu
#define _CANSPI_CONFIG_SAMPLE_THRICE 0xFBu
#define _CANSPI_CONFIG_MSG_TYPE_BIT 0x08u
#define _CANSPI_CONFIG_STD_MSG 0xFFu
#define _CANSPI_CONFIG_XTD_MSG 0xF7u
#define _CANSPI_CONFIG_DBL_BUFFER_BIT 0x10u
#define _CANSPI_CONFIG_DBL_BUFFER_ON 0xFFu
#define _CANSPI_CONFIG_DBL_BUFFER_OFF 0xEFu
#define _CANSPI_CONFIG_MSG_BITS 0x60u
#define _CANSPI_CONFIG_ALL_MSG 0xFFu
#define _CANSPI_CONFIG_VALID_XTD_MSG 0xDFu
#define _CANSPI_CONFIG_VALID_STD_MSG 0xBFu
#define _CANSPI_CONFIG_ALL_VALID_MSG 0x9Fu
#define _CANSPI_TX_PRIORITY_BITS 0x03u
#define _CANSPI_TX_PRIORITY_0 0xFCu
#define _CANSPI_TX_PRIORITY_1 0xFDu
#define _CANSPI_TX_PRIORITY_2 0xFEu
#define _CANSPI_TX_PRIORITY_3 0xFFu
#define _CANSPI_TX_FRAME_BIT 0x08u
#define _CANSPI_TX_STD_FRAME 0xFFu
#define _CANSPI_TX_XTD_FRAME 0xF7u
#define _CANSPI_TX_RTR_BIT 0x40u
#define _CANSPI_TX_NO_RTR_FRAME 0xFFu
#define _CANSPI_TX_RTR_FRAME 0xBFu
#define _CANSPI_RX_FILTER_BITS 0x07u
#define _CANSPI_RX_FILTER_1 0x00u
#define _CANSPI_RX_FILTER_2 0x01u
#define _CANSPI_RX_FILTER_3 0x02u
#define _CANSPI_RX_FILTER_4 0x03u
#define _CANSPI_RX_FILTER_5 0x04u
#define _CANSPI_RX_FILTER_6 0x05u
#define _CANSPI_RX_OVERFLOW 0x08u
#define _CANSPI_RX_INVALID_MSG 0x10u
#define _CANSPI_RX_XTD_FRAME 0x20u
#define _CANSPI_RX_RTR_FRAME 0x40u
#define _CANSPI_RX_DBL_BUFFERED 0x80u
#define _CANSPI_MASK_B1 0u
#define _CANSPI_MASK_B2 1u
#define _CANSPI_FILTER_B1_F1 0u
#define _CANSPI_FILTER_B1_F2 1u
#define _CANSPI_FILTER_B2_F1 2u
#define _CANSPI_FILTER_B2_F2 3u
#define _CANSPI_FILTER_B2_F3 4u
#define _CANSPI_FILTER_B2_F4 5u

#ifndef EP_CAN_BEGIN
#define EP_CAN_BEGIN() (CanSpi_CS=0)
#endif
#define _CANSPI_CONFIG_MATCH_MSG_TYPE 0xffu
#define EP_CAN_READ 0x03u
#define EP_CAN_WRITE 0x02u
#define EP_CAN_CHANGE 0x05u
static unsigned char ep_can_reg(unsigned char op, unsigned char addr, unsigned char mask, unsigned char value) {
    EP_CAN_BEGIN(); EP_SPI_CLOCK(op); EP_SPI_CLOCK(addr);
    if (op == EP_CAN_CHANGE) { EP_SPI_CLOCK(mask); }
    EP_SPI_CLOCK(value); value = EP_SSPBUF.value; CanSpi_CS = 1;
    return value;
}
#define EP_CAN_GET(a) ep_can_reg(EP_CAN_READ,a,0,0)
#define EP_CAN_SET(a,v) ((void)ep_can_reg(EP_CAN_WRITE,a,0,v))
#define EP_CAN_BITS(a,m,v) ((void)ep_can_reg(EP_CAN_CHANGE,a,m,v))
/* One internal call for mode access and bitrate programming. */
static void ep_can_mode(unsigned char mode,unsigned char wait) {
    if (mode > _CANSPI_MODE_CONFIG || (mode & 31u)) return;
    EP_CAN_BITS(0x0f,0xe0u,mode);
    if (wait) {
        unsigned int tries = 2048;
        while (tries-- && (EP_CAN_GET(0x0e) & 0xe0u) != mode) { }
    }
}
#define EP_CAN_TIMING(s,b,p,q,g) ((s)>=1 && (s)<=4 && (b)>=1 && (b)<=64 && \
    (p)>=1 && (p)<=8 && (q)>=2 && (q)<=8 && (g)>=1 && (g)<=8 && (s)<=(q) && (p)+(g)>=(q))
static void ep_can_timing(unsigned char sjw,unsigned char brp,unsigned char ph1,unsigned char ph2,
                          unsigned char prop,unsigned char flags) {
    if (!EP_CAN_TIMING(sjw,brp,ph1,ph2,prop)) return;
    unsigned char cnf2 = (unsigned char)(((ph1-1u)<<3) | (prop-1u));
    if (flags & 1u) cnf2 |= 0x80u;
    if (!(flags & 4u)) cnf2 |= 0x40u;
    EP_CAN_SET(0x2a,(unsigned char)(((sjw-1u)<<6) | (brp-1u)));
    EP_CAN_SET(0x29,cnf2);
    EP_CAN_SET(0x28,(unsigned char)((ph2-1u) | ((flags & 2u) ? 0x40u : 0)));
}
static void ep_can_pack(unsigned long id,unsigned char ext,unsigned char *out) {
    if (ext) {
        out[0]=(unsigned char)(id>>21);
        out[1]=(unsigned char)(((id>>13)&0xe0u) | 8u | ((id>>16)&3u));
        out[2]=(unsigned char)(id>>8); out[3]=(unsigned char)id;
    } else {
        out[0]=(unsigned char)(id>>3); out[1]=(unsigned char)(id<<5);
        out[2]=out[3]=0;
    }
}
/* Mask/filter registers are writable in configuration mode. Depth 1. */
static void ep_can_filter(unsigned char index,unsigned long id,unsigned char flags,unsigned char mask) {
    unsigned char addr,bytes[4];
    if (mask) { if (index > 1u) return; addr=(unsigned char)(0x20u+4u*index); }
    else { if (index > 5u) return; addr=(unsigned char)(4u*index+(index>=3u ? 4u : 0u)); }
    ep_can_pack(id,!(flags & _CANSPI_CONFIG_MSG_TYPE_BIT),bytes);
    if (mask) bytes[1] &= 0xe3u; /* RXMnSIDL bits 4:2 are unimplemented. */
    EP_CAN_BEGIN(); EP_SPI_CLOCK(EP_CAN_WRITE); EP_SPI_CLOCK(addr);
    for (unsigned char i=0;i<4u;++i) { EP_SPI_CLOCK(bytes[i]); }
    CanSpi_CS=1;
}
/* Two internal calls (via timing, mode or mask setup). */
static void ep_can_init(unsigned char sjw,unsigned char brp,unsigned char ph1,unsigned char ph2,
                        unsigned char prop,unsigned char flags) {
    if (!EP_CAN_TIMING(sjw,brp,ph1,ph2,prop)) return;
    CanSpi_CS=1; CanSpi_CS_Direction=0; CanSpi_Rst=0; CanSpi_Rst_Direction=0;
    Delay_us(5); CanSpi_Rst=1; Delay_ms(2);
    ep_can_mode(_CANSPI_MODE_CONFIG,1);
    ep_can_timing(sjw,brp,ph1,ph2,prop,flags);
    unsigned char selection = flags & _CANSPI_CONFIG_MSG_BITS;
    unsigned char rx_mode = (selection == 0x60u) ? 0x60u : 0;
    EP_CAN_SET(0x60,rx_mode | ((flags & 0x10u) ? 4u : 0u));
    EP_CAN_SET(0x70,rx_mode);
    for (unsigned char i=0; i<2; ++i) ep_can_filter(i,0,flags,1);
    for (unsigned char i=0; i<6; ++i) {
        unsigned char extended = selection == 0x40u || (!selection && (i & 1u));
        ep_can_filter(i,0,extended ? _CANSPI_CONFIG_XTD_MSG : _CANSPI_CONFIG_STD_MSG,0);
    }
    EP_CAN_SET(0x2b,0); EP_CAN_SET(0x2c,0); ep_can_mode(_CANSPI_MODE_NORMAL,1);
}
/* Write queues one frame. TXREQ initiates arbitration, depth 1. */
static unsigned char ep_can_send(unsigned long id,const unsigned char *data,unsigned char len,unsigned char flags) {
    unsigned char ext=!(flags & _CANSPI_TX_FRAME_BIT), rtr=!(flags & _CANSPI_TX_RTR_BIT);
    if (len>8 || (!rtr && len && !data) || id>(ext ? 0x1fffffffUL : 0x7ffUL)) return 0;
    unsigned char base,raw[4];
    for (base=0x30u;base<=0x50u;base+=0x10u) if (!(EP_CAN_GET(base) & 8u)) break;
    if (base>0x50u) return 0;
    ep_can_pack(id,ext,raw);
    EP_CAN_BEGIN(); EP_SPI_CLOCK(EP_CAN_WRITE); EP_SPI_CLOCK((unsigned char)(base+1u));
    for (unsigned char i=0;i<4u;++i) { EP_SPI_CLOCK(raw[i]); }
    EP_SPI_CLOCK((unsigned char)(len | (rtr ? 0x40u : 0)));
    if (!rtr) for (unsigned char i=0;i<len;++i) { EP_SPI_CLOCK(data[i]); }
    CanSpi_CS=1;
    EP_CAN_SET(base,(unsigned char)(8u | (flags & 3u)));
    return 255;
}
/* Read one pending buffer and acknowledge it after consuming the frame. Depth 1. */
static unsigned char ep_can_receive(unsigned long *id,unsigned char *data,unsigned char *len,unsigned char *flags) {
    if (!id || !data || !len || !flags) return 0;
    unsigned char pending=EP_CAN_GET(0x2c);
    if (!(pending & 3u)) return 0;
    unsigned char first=pending & 1u, base=first ? 0x60u : 0x70u;
    unsigned char ctrl=EP_CAN_GET(base), errors=EP_CAN_GET(0x2d);
    unsigned char report=(unsigned char)(ctrl & (first ? 1u : 7u));
    if (!first && report<2u) report|=_CANSPI_RX_DBL_BUFFERED;
    unsigned char overflow=first ? 0x40u : 0x80u;
    if (errors & overflow) { report|=_CANSPI_RX_OVERFLOW; EP_CAN_BITS(0x2d,overflow,0); }
    if (pending & 0x80u) report|=_CANSPI_RX_INVALID_MSG;
    EP_CAN_BEGIN(); EP_SPI_CLOCK(EP_CAN_READ); EP_SPI_CLOCK((unsigned char)(base+1u));
    unsigned char raw[5];
    for (unsigned char i=0;i<5u;++i) { EP_SPI_CLOCK(0); raw[i]=EP_SSPBUF.value; }
    unsigned long value=((unsigned int)raw[0]<<3) | (raw[1]>>5);
    if (raw[1] & 8u) {
        report|=_CANSPI_RX_XTD_FRAME;
        value=(value<<18) | ((unsigned long)(raw[1]&3u)<<16) | ((unsigned int)raw[2]<<8) | raw[3];
    }
    unsigned char count=raw[4]&15u;
    if (count>8u) count=8;
    if (ctrl & 8u) report |= _CANSPI_RX_RTR_FRAME;
    else for (unsigned char i=0;i<count;++i) { EP_SPI_CLOCK(0); data[i]=EP_SSPBUF.value; }
    CanSpi_CS=1;
    *id=value; *len=count; *flags=report;
    EP_CAN_BITS(0x2c,(unsigned char)((first ? 1u : 2u) | (pending & 0x80u)),0);
    return 255;
}
#define EP_CAN_CHECK(s,b,p,q,g) EP_STATIC_CHECK(__builtin_choose_expr(EP_IS_INTEGER_CONSTANT(s) && \
    EP_IS_INTEGER_CONSTANT(b) && EP_IS_INTEGER_CONSTANT(p) && EP_IS_INTEGER_CONSTANT(q) && EP_IS_INTEGER_CONSTANT(g), \
    EP_CAN_TIMING(s,b,p,q,g),1),canspi_invalid_bit_timing_segments)
#define CANSPISetOperationMode(m,w) EP_CHECKED(ep_can_mode(m,w),EP_CAN_PINS)
#define CANSPIGetOperationMode() EP_CHECKED((unsigned char)(EP_CAN_GET(0x0e)&0xe0u),EP_CAN_PINS)
#define CANSPIInitialize(s,b,p,q,g,f) EP_CHECKED(ep_can_init(s,b,p,q,g,f),EP_CAN_INIT; EP_CAN_CHECK(s,b,p,q,g))
#define CANSPISetBaudRate(s,b,p,q,g,f) EP_CHECKED(ep_can_timing(s,b,p,q,g,f),EP_CAN_PINS; EP_CAN_CHECK(s,b,p,q,g))
#define CANSPISetMask(n,id,f) EP_CHECKED(ep_can_filter(n,id,f,1),EP_CAN_PINS)
#define CANSPISetFilter(n,id,f) EP_CHECKED(ep_can_filter(n,id,f,0),EP_CAN_PINS)
#define CANSPIWrite(id,d,n,f) EP_CHECKED(ep_can_send(id,(const unsigned char *)(d),n,f),EP_CAN_PINS)
#define CANSPIRead(id,d,n,f) EP_CHECKED(ep_can_receive((unsigned long *)(id),(unsigned char *)(d),(unsigned char *)(n),(unsigned char *)(f)),EP_CAN_PINS)
#endif
