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
static unsigned char SPI1_Read(unsigned char buffer) {
    EP_SSPCON.F7 = 0;                             /* clear WCOL */
    (void)EP_SSPBUF.value;                        /* clear a stale BF */
    EP_SSPBUF.value = buffer;
    while (!EP_SSPSTAT.F0) { }                    /* BF: 8 bits shifted */
    return EP_SSPBUF.value;
}

/* Sends one byte; the byte received at the same time is thrown away. */
static void SPI1_Write(unsigned char data_out) {
    /* same transfer as SPI1_Read, written out so it costs one call level, not two
       (the PIC16 return stack is only 8 deep) */
    EP_SSPCON.F7 = 0;
    (void)EP_SSPBUF.value;
    EP_SSPBUF.value = data_out;
    while (!EP_SSPSTAT.F0) { }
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

#endif
