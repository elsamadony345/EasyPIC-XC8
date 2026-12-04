/* HD44780 through an MCP23S17. SPDX-License-Identifier: MIT */
#ifndef EASYPIC_SPI_LCD_H
#define EASYPIC_SPI_LCD_H
#include "expander.h"
#include "lcd.h"

#include "detail/driver_state.h"
EP_DECLARE_STATE(unsigned char, ep_spi_lcd_address);

/* GPB7:4 = data, GPB3 = E, GPB2 = RS. Write stable data before raising E. */
#define EP_LCD4_PULSE(value, select) do { \
    unsigned char ep_output = (unsigned char)(((value) & 0xf0u) | (select)); \
    (void)ep_exp_reg(ep_spi_lcd_address, EP_EXP_OLATA+1u, ep_output, 0); \
    (void)ep_exp_reg(ep_spi_lcd_address, EP_EXP_OLATA+1u, ep_output | 8u, 0); \
    (void)ep_exp_reg(ep_spi_lcd_address, EP_EXP_OLATA+1u, ep_output, 0); \
} while (0)
#define EP_CHAR_BYTE(rs, data) do { \
    unsigned char ep_rs = (rs) ? 4u : 0u; \
    EP_LCD4_PULSE(data, ep_rs); \
    EP_LCD4_PULSE((unsigned char)((data) << 4), ep_rs); \
} while (0)

#define EP_CHAR(n) ep_spi_lcd_##n
#define EP_CHAR_RESERVE() EP_RESERVE_STATE(ep_spi_lcd_address, 1)
#include "detail/spi_character.inc"

/* Internal calls up to 3, including expander address setup. */
static void ep_spi_lcd_config(unsigned char address) {
    if (address > 7u) return;
    ep_spi_lcd_address = address;
    (Expander_Init)(address);
    (void)ep_exp_reg(address, EP_EXP_OLATA + 1u, 0, 0);

    (void)ep_exp_reg(address, EP_EXP_IODIRA + 1u, 3u, 0);
    Delay_ms(50);
    EP_LCD4_PULSE(0x30, 0); Delay_ms(5);
    EP_LCD4_PULSE(0x30, 0); Delay_us(150);
    EP_LCD4_PULSE(0x30, 0); Delay_us(150);
    EP_LCD4_PULSE(0x20, 0); Delay_us(150);
    ep_spi_lcd_send(0, 0x28);

    ep_spi_lcd_send(0, _LCD_TURN_OFF);
    ep_spi_lcd_send(0, _LCD_CLEAR);
    ep_spi_lcd_send(0, 0x06);
    ep_spi_lcd_send(0, _LCD_CURSOR_OFF);
}
#define SPI_Lcd_Config(a) EP_CHECKED(ep_spi_lcd_config(a), EP_EXP_INIT; EP_EXP_ADDRESS(a))
/* Cmd and Chr_Cp have one internal call. Positioned output and text reach two. */
#define SPI_Lcd_Cmd(v) EP_CHECKED(ep_spi_lcd_send(0,v), EP_EXP_IO)
#define SPI_Lcd_Chr_Cp(c) EP_CHECKED(ep_spi_lcd_send(1,c), EP_EXP_IO)
#define SPI_Lcd_Chr(r,c,v) EP_CHECKED(ep_spi_lcd_chr(r,c,v), EP_EXP_IO)
#define SPI_Lcd_Out(r,c,s) EP_CHECKED(ep_spi_lcd_text(r,c,s), EP_EXP_IO)
#define SPI_Lcd_Out_Cp(s) EP_CHECKED(ep_spi_lcd_text(0,0,s), EP_EXP_IO)
#define SPI_Lcd_Chr_CP SPI_Lcd_Chr_Cp
#define SPI_Lcd_Out_CP SPI_Lcd_Out_Cp
#endif
