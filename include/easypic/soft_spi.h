/* Mode 1 software SPI master. SPDX-License-Identifier: MIT */
#ifndef EASYPIC_SOFT_SPI_H
#define EASYPIC_SOFT_SPI_H
#if defined(SoftSpi_CLK) || defined(SoftSpi_SDI) || defined(SoftSpi_SDO) || \
    defined(SoftSpi_CLK_Direction) || defined(SoftSpi_SDI_Direction) || defined(SoftSpi_SDO_Direction)
#if !defined(SoftSpi_CLK) || !defined(SoftSpi_SDI) || !defined(SoftSpi_SDO) || \
    !defined(SoftSpi_CLK_Direction) || !defined(SoftSpi_SDI_Direction) || !defined(SoftSpi_SDO_Direction)
#error "EasyPIC software SPI: define CLK, SDI, SDO and all three direction pins"
#endif
#else
#define SoftSpi_CLK EP_PORTD.F2
#define SoftSpi_SDI EP_PORTD.F3
#define SoftSpi_SDO EP_PORTD.F4
#define SoftSpi_CLK_Direction EP_TRISD.F2
#define SoftSpi_SDI_Direction EP_TRISD.F3
#define SoftSpi_SDO_Direction EP_TRISD.F4
#endif
#define EP_SSPI_CLAIMS EP_PIN_CLAIM(SoftSpi_CLK, ep_sspi_clock); \
    EP_PIN_CLAIM(SoftSpi_SDI, ep_sspi_in); EP_PIN_CLAIM(SoftSpi_SDO, ep_sspi_out)

/* XC8 internal call depth 0. The application controls each target's chip select. */
static void Soft_SPI_Init(void) {
    SoftSpi_SDI_Direction = 1;
    SoftSpi_CLK = 0;
    SoftSpi_CLK_Direction = 0;
    SoftSpi_SDO = 0;
    SoftSpi_SDO_Direction = 0;
}

/* XC8 internal call depth 0. Shift MSB first, launch on rising and sample on falling. */
static unsigned char Soft_SPI_Read(unsigned char value) {
    unsigned char count = 8;
    do {
        SoftSpi_CLK = 1;
        SoftSpi_SDO = (value & 0x80u) != 0;
        Delay_us(23);
        SoftSpi_CLK = 0;
        value <<= 1;
        if (SoftSpi_SDI) value |= 1u;
        Delay_us(23);
    } while (--count);
    return value;
}

/* XC8 internal call depth 1. */
static void Soft_SPI_Write(unsigned char value) {
    (void)Soft_SPI_Read(value);
}
#define Soft_SPI_Init() EP_CHECKED((Soft_SPI_Init)(), EP_SSPI_CLAIMS)
#define Soft_SPI_Read(value) EP_CHECKED((Soft_SPI_Read)(value), EP_SSPI_CLAIMS)
#define Soft_SPI_Write(value) EP_CHECKED((Soft_SPI_Write)(value), EP_SSPI_CLAIMS)
#endif
