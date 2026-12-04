/* EasyPIC-XC8: hardware SPI master (MSSP): RC3 = SCK, RC4 = SDI (MISO), RC5 = SDO (MOSI).
 * SPDX-License-Identifier: MIT    Original implementation from the PIC16F87XA datasheet
 * (DS39582, section 9.3: SPI mode).
 *
 *     SPI1_Init();                         // master, Fosc/4, SPI mode 0
 *     CS = 0;  SPI1_Write(0x80 | reg);  value = SPI1_Read(0);  CS = 1;
 *
 * Chip select is yours: any output pin, driven by your code (like mikroC).
 * SPI1_Init() = SPI mode 0 (clock idles low, data sampled on the rising edge), which is
 * what most chips use (MFRC522, SD cards, ENC28J60, MAX7219...).
 *
 * SPI1_Init_Advanced(master, data_sample, clock_idle, transmit_edge) - one value from each:
 *   master        _SPI_MASTER_OSC_DIV4 | _DIV16 | _DIV64 | _SPI_MASTER_TMR2
 *                 (20 MHz: 5 MHz, 1.25 MHz, 312.5 kHz; TMR2 = Timer2 output / 2)
 *   data_sample   _SPI_DATA_SAMPLE_MIDDLE | _SPI_DATA_SAMPLE_END
 *   clock_idle    _SPI_CLK_IDLE_LOW | _SPI_CLK_IDLE_HIGH
 *   transmit_edge _SPI_ACTIVE_2_IDLE (CKE = 1)  | _SPI_IDLE_2_ACTIVE (CKE = 0)
 *                 mode 0 = IDLE_LOW + ACTIVE_2_IDLE      mode 1 = IDLE_LOW + IDLE_2_ACTIVE
 *                 mode 2 = IDLE_HIGH + ACTIVE_2_IDLE     mode 3 = IDLE_HIGH + IDLE_2_ACTIVE
 * Slow the clock down (DIV16) when the wires are long or go through level shifters.
 * Slave modes are not implemented.                                                    */
#ifndef EASYPIC_SPI_H
#define EASYPIC_SPI_H

#define _SPI_MASTER_OSC_DIV4    0x00   /* SSPM3:0 */
#define _SPI_MASTER_OSC_DIV16   0x01
#define _SPI_MASTER_OSC_DIV64   0x02
#define _SPI_MASTER_TMR2        0x03
#define _SPI_DATA_SAMPLE_MIDDLE 0x00   /* SSPSTAT.SMP */
#define _SPI_DATA_SAMPLE_END    0x80
#define _SPI_CLK_IDLE_LOW       0x00   /* SSPCON.CKP */
#define _SPI_CLK_IDLE_HIGH      0x10
#define _SPI_ACTIVE_2_IDLE      0x40   /* SSPSTAT.CKE */
#define _SPI_IDLE_2_ACTIVE      0x00

static void SPI1_Init_Advanced(unsigned char master, unsigned char data_sample,
                               unsigned char clock_idle, unsigned char transmit_edge) {
    EP_SSPCON.value = 0x00;                       /* module off while configuring */
    EP_TRISC.F3 = 0;                               /* SCK out (master) */
    EP_TRISC.F5 = 0;                               /* SDO out */
    EP_TRISC.F4 = 1;                               /* SDI in */
    EP_SSPSTAT.value = (unsigned char)((data_sample & 0x80u) | (transmit_edge & 0x40u));
    EP_SSPCON.value = (unsigned char)(0x20u | (clock_idle & 0x10u) | (master & 0x03u)); /* SSPEN */
}

#define SPI1_Init() SPI1_Init_Advanced(_SPI_MASTER_OSC_DIV4, _SPI_DATA_SAMPLE_MIDDLE, \
                                       _SPI_CLK_IDLE_LOW, _SPI_ACTIVE_2_IDLE)

/* Sends `buffer` and returns the byte clocked in at the same time. */
/* Shift one byte and leave the received byte in SSPBUF. The next transfer
 * drains any previous byte. Device drivers can use this without a stack call. */
#ifndef EP_SPI_CLOCK
#define EP_SPI_CLOCK(byte) do { \
    EP_SSPCON.F7 = 0; (void)EP_SSPBUF.value; EP_SSPBUF.value = (byte); \
    while (!EP_SSPSTAT.F0) { } \
} while (0)
#endif

/* XC8 internal call depth 0. */
static unsigned char SPI1_Read(unsigned char data_out) {
    EP_SPI_CLOCK(data_out);
    return EP_SSPBUF.value;
}

/* XC8 internal call depth 0. */
static void SPI1_Write(unsigned char data_out) {
    EP_SPI_CLOCK(data_out);
    (void)EP_SSPBUF.value;
}

/* A runtime master setting could select Timer2. It is legal unless another
 * driver reserves that timer; plain oscillator divisors never reserve it. */
#define SPI1_Init_Advanced(master, sample, idle, edge) \
    EP_CHECKED((SPI1_Init_Advanced)(master, sample, idle, edge), EP_SPI_RESOURCES; \
        EP_CLAIM_IF(timer2, ep_spi, __builtin_choose_expr(EP_IS_INTEGER_CONSTANT(master), \
                             ((master) & 3u) == _SPI_MASTER_TMR2, 1)))
#define SPI1_Read(out) EP_CHECKED((SPI1_Read)(out), EP_SPI_RESOURCES)
#define SPI1_Write(out) EP_CHECKED((SPI1_Write)(out), EP_SPI_RESOURCES)

/* The unnumbered operations default to the hardware master. Installing new
 * handlers changes only SPI_Read/SPI_Write; SPI1 calls always use MSSP. */
typedef unsigned char (*ep_spi_reader_t)(unsigned char);
typedef void (*ep_spi_writer_t)(unsigned char);
typedef union {
    struct { ep_spi_reader_t read; ep_spi_writer_t write; };
    unsigned char allocation[4];
} ep_spi_route_t;
#include "detail/driver_state.h"
EP_DECLARE_STATE(ep_spi_route_t, ep_spi_route);
static unsigned char ep_spi_routed;
static void ep_spi_reserve(void) { EP_RESERVE_STATE(ep_spi_route,4); }
/* Internal depth 0. Passing a null pair restores the hardware defaults. */
static void ep_spi_select(ep_spi_reader_t read,ep_spi_writer_t write) {
    if (!read) read=SPI1_Read;
    if (!write) write=SPI1_Write;
    ep_spi_route.read=read; ep_spi_route.write=write; ep_spi_routed=1;
}
/* Internal depth 1 to the built-in or application handler, plus its body. */
static unsigned char ep_spi_read_active(unsigned char byte) {
    if (ep_spi_routed) return ep_spi_route.read(byte);
    return (SPI1_Read)(byte);
}
static void ep_spi_write_active(unsigned char byte) {
    if (ep_spi_routed) ep_spi_route.write(byte);
    else (SPI1_Write)(byte);
}
#define SPI_Set_Active(r,w) EP_CHECKED((ep_spi_reserve(),ep_spi_select(r,w)),EP_SPI_RESOURCES)
#define SPI_Read(b) EP_CHECKED((ep_spi_reserve(),ep_spi_read_active(b)),EP_SPI_RESOURCES)
#define SPI_Write(b) EP_CHECKED((ep_spi_reserve(),ep_spi_write_active(b)),EP_SPI_RESOURCES)

#endif
