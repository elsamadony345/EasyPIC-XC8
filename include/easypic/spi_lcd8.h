/* HD44780 through an MCP23S17. SPDX-License-Identifier: MIT */
#ifndef EASYPIC_SPI_LCD8_H
#define EASYPIC_SPI_LCD8_H
#include "expander.h"
#include "lcd.h"

#include "detail/driver_state.h"
EP_DECLARE_STATE(unsigned char, ep_spi_lcd8_address);

/* GPB = data, GPA4 = E, GPA2 = RS. */
#define EP_CHAR_BYTE(rs, data) do { \
    unsigned char ep_rs = (rs) ? 4u : 0u; \
    (void)ep_exp_reg(ep_spi_lcd8_address, EP_EXP_OLATA, ep_rs, 0); \
    (void)ep_exp_reg(ep_spi_lcd8_address, EP_EXP_OLATA + 1u, data, 0); \
    (void)ep_exp_reg(ep_spi_lcd8_address, EP_EXP_OLATA, ep_rs | 16u, 0); \
    (void)ep_exp_reg(ep_spi_lcd8_address, EP_EXP_OLATA, ep_rs, 0); \
} while (0)

#define EP_CHAR(n) ep_spi_lcd8_##n
#define EP_CHAR_RESERVE() EP_RESERVE_STATE(ep_spi_lcd8_address, 1)
#include "detail/spi_character.inc"

/* Internal calls up to 3, including expander address setup. */
static void ep_spi_lcd8_config(unsigned char address) {
    if (address > 7u) return;
    ep_spi_lcd8_address = address;
    (Expander_Init)(address);
    (void)ep_exp_reg(address, EP_EXP_OLATA + 1u, 0, 0);

    (void)ep_exp_reg(address, EP_EXP_OLATA, 0, 0);
    (void)ep_exp_reg(address, EP_EXP_IODIRA, 0xebu, 0);
    (void)ep_exp_reg(address, EP_EXP_IODIRA + 1u, 0, 0);
    Delay_ms(50);
    ep_spi_lcd8_send(0, 0x30); Delay_ms(5);
    ep_spi_lcd8_send(0, 0x30); Delay_us(150);
    ep_spi_lcd8_send(0, 0x30);
    ep_spi_lcd8_send(0, 0x38);

    ep_spi_lcd8_send(0, _LCD_TURN_OFF);
    ep_spi_lcd8_send(0, _LCD_CLEAR);
    ep_spi_lcd8_send(0, 0x06);
    ep_spi_lcd8_send(0, _LCD_CURSOR_OFF);
}
#define SPI_Lcd8_Config(a) EP_CHECKED(ep_spi_lcd8_config(a), EP_EXP_INIT; EP_EXP_ADDRESS(a))
/* Cmd and Chr_Cp have one internal call. Positioned output and text reach two. */
#define SPI_Lcd8_Cmd(v) EP_CHECKED(ep_spi_lcd8_send(0,v), EP_EXP_IO)
#define SPI_Lcd8_Chr_Cp(c) EP_CHECKED(ep_spi_lcd8_send(1,c), EP_EXP_IO)
#define SPI_Lcd8_Chr(r,c,v) EP_CHECKED(ep_spi_lcd8_chr(r,c,v), EP_EXP_IO)
#define SPI_Lcd8_Out(r,c,s) EP_CHECKED(ep_spi_lcd8_text(r,c,s), EP_EXP_IO)
#define SPI_Lcd8_Out_Cp(s) EP_CHECKED(ep_spi_lcd8_text(0,0,s), EP_EXP_IO)
#define SPI_Lcd8_Chr_CP SPI_Lcd8_Chr_Cp
#define SPI_Lcd8_Out_CP SPI_Lcd8_Out_Cp
#endif
