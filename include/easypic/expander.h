/* MCP23S17, BANK=0 register addresses. SPDX-License-Identifier: MIT */
#ifndef EASYPIC_EXPANDER_H
#define EASYPIC_EXPANDER_H

#if defined(SPExpanderCS) || defined(SPExpanderRST) || defined(SPExpanderCS_Direction) || defined(SPExpanderRST_Direction)
#if !defined(SPExpanderCS) || !defined(SPExpanderRST) || !defined(SPExpanderCS_Direction) || !defined(SPExpanderRST_Direction)
#error "EasyPIC expander: define CS, RST and both direction pins"
#endif
#else
#define SPExpanderCS EP_PORTB.F0
#define SPExpanderRST EP_PORTB.F1
#define SPExpanderCS_Direction EP_TRISB.F0
#define SPExpanderRST_Direction EP_TRISB.F1
#endif
#define EP_EXP_IO EP_SPI_RESOURCES; EP_PIN_CLAIM(SPExpanderCS, ep_exp_cs)
#define EP_EXP_INIT EP_EXP_IO; EP_PIN_CLAIM(SPExpanderRST, ep_exp_rst)
#define EP_EXP_IODIRA 0x00u
#define EP_EXP_GPPUA  0x0cu
#define EP_EXP_GPIOA  0x12u
#define EP_EXP_OLATA  0x14u

/* One CS assertion, three hardware shifts, no internal calls. */
static unsigned char ep_exp_reg(unsigned char address, unsigned char reg, unsigned char data, unsigned char read) {
    if (address > 7u) return 0xffu;
    SPExpanderCS = 0;
    EP_SPI_CLOCK((unsigned char)(0x40 | ((address & 7) << 1) | read));
    EP_SPI_CLOCK(reg);
    EP_SPI_CLOCK(data);
    unsigned char received = EP_SSPBUF.value;
    SPExpanderCS = 1;
    return received;
}
static void ep_exp_config(unsigned char address, unsigned char haen) {
    unsigned char config = haen ? 0x28u : 0x20u; /* SEQOP, optional HAEN */
    (void)ep_exp_reg(0, 0x0a, config, 0);
    /* Some silicon responds at address 4 after reset when A2 is strapped high. */
    (void)ep_exp_reg(4, 0x0a, config, 0);
    if (haen) (void)ep_exp_reg(address, 0x0a, config, 0);
}

/* XC8 internal call depth 2. Caller initializes the hardware SPI master. */
static void Expander_Init(unsigned char address) {
    if (address > 7u) return;
    SPExpanderCS = 1; SPExpanderCS_Direction = 0;
    SPExpanderRST = 0; SPExpanderRST_Direction = 0;
    Delay_us(2);
    SPExpanderRST = 1; Delay_us(2);
    ep_exp_config(address, 1);
}

/* XC8 internal call depth 2. A hardware reset affects all chips sharing this line. */
static void Expander_Init_Advanced(volatile void *port, unsigned char pin, unsigned char haen) {
    volatile unsigned char *dir = ep_pin_tris(port, pin);
    if (!dir) return;
    unsigned char mask = (unsigned char)(1u << pin);
    volatile unsigned char *data = (volatile unsigned char *)port;
    SPExpanderCS = 1; SPExpanderCS_Direction = 0;
    *data &= (unsigned char)~mask; *dir &= (unsigned char)~mask;
    Delay_us(2);
    *data |= mask; Delay_us(2);
    ep_exp_config(0, haen);
}

static uint16_t ep_exp_read_ab(unsigned char address) {
    uint16_t a = ep_exp_reg(address, EP_EXP_GPIOA, 0, 1);
    return (uint16_t)((a << 8) | ep_exp_reg(address, EP_EXP_GPIOA + 1u, 0, 1));
}
static void ep_exp_write_ab(unsigned char address, unsigned char reg, uint16_t ab) {
    (void)ep_exp_reg(address, reg, (unsigned char)(ab >> 8), 0);
    (void)ep_exp_reg(address, reg + 1u, (unsigned char)ab, 0);
}
#define EP_EXP_ADDRESS(a) EP_STATIC_CHECK(__builtin_choose_expr(EP_IS_INTEGER_CONSTANT(a), \
    (unsigned)(a) <= 7u, 1), expander_address_must_be_0_to_7)
#define Expander_Init(a) EP_CHECKED((Expander_Init)(a), EP_EXP_INIT; EP_EXP_ADDRESS(a))
#define Expander_Init_Advanced(p,n,h) EP_CHECKED((Expander_Init_Advanced)(p,n,h), EP_EXP_IO)
/* Single byte/port calls below have XC8 internal depth 0. AB calls have depth 1. */
#define Expander_Read_Byte(a,r) EP_CHECKED(ep_exp_reg(a,r,0,1), EP_EXP_IO; EP_EXP_ADDRESS(a))
#define Expander_Write_Byte(a,r,d) EP_CHECKED((void)ep_exp_reg(a,r,d,0), EP_EXP_IO; EP_EXP_ADDRESS(a))
#define Expander_Read_PortA(a) Expander_Read_Byte(a,EP_EXP_GPIOA)
#define Expander_Read_PortB(a) Expander_Read_Byte(a,EP_EXP_GPIOA+1u)
#define Expander_Read_PortAB(a) EP_CHECKED(ep_exp_read_ab(a), EP_EXP_IO; EP_EXP_ADDRESS(a))
#define Expander_Write_PortA(a,d) Expander_Write_Byte(a,EP_EXP_OLATA,d)
#define Expander_Write_PortB(a,d) Expander_Write_Byte(a,EP_EXP_OLATA+1u,d)
#define Expander_Write_PortAB(a,d) EP_CHECKED(ep_exp_write_ab(a,EP_EXP_OLATA,d), EP_EXP_IO; EP_EXP_ADDRESS(a))
#define Expander_Set_DirectionPortA(a,d) Expander_Write_Byte(a,EP_EXP_IODIRA,d)
#define Expander_Set_DirectionPortB(a,d) Expander_Write_Byte(a,EP_EXP_IODIRA+1u,d)
#define Expander_Set_DirectionPortAB(a,d) EP_CHECKED(ep_exp_write_ab(a,EP_EXP_IODIRA,d), EP_EXP_IO; EP_EXP_ADDRESS(a))
#define Expander_Set_PullUpsPortA(a,d) Expander_Write_Byte(a,EP_EXP_GPPUA,d)
#define Expander_Set_PullUpsPortB(a,d) Expander_Write_Byte(a,EP_EXP_GPPUA+1u,d)
#define Expander_Set_PullUpsPortAB(a,d) EP_CHECKED(ep_exp_write_ab(a,EP_EXP_GPPUA,d), EP_EXP_IO; EP_EXP_ADDRESS(a))
/* Additional spelling used by EasyPIC applications. */
#define Expander_Set_Direction_PortA Expander_Set_DirectionPortA
#define Expander_Set_Direction_PortB Expander_Set_DirectionPortB
#define Expander_Set_Direction_PortAB Expander_Set_DirectionPortAB
#endif
