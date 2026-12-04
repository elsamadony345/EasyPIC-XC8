/* SD/SDHC and legacy MMC SPI block transport. SPDX-License-Identifier: MIT */
#ifndef EASYPIC_MMC_H
#define EASYPIC_MMC_H
#include "detail/driver_state.h"
#if defined(Mmc_Chip_Select) != defined(Mmc_Chip_Select_Direction)
#error "EasyPIC MMC: define chip select and its direction together"
#endif
#ifndef Mmc_Chip_Select
#define Mmc_Chip_Select EP_PORTC.F0
#define Mmc_Chip_Select_Direction EP_TRISC.F0
#endif
#define EP_SD_PINS EP_SPI_RESOURCES; EP_PIN_CLAIM(Mmc_Chip_Select,ep_sd_cs)
typedef struct {
    unsigned int remaining;
    unsigned char block_address, phase;
} ep_sd_state_t;
EP_DECLARE_STATE(ep_sd_state_t, ep_sd_state);
static void ep_sd_reserve(void) { EP_RESERVE_STATE(ep_sd_state,4); }
#define EP_SD_CALL(expr) EP_CHECKED((ep_sd_reserve(),(expr)), EP_SD_PINS)
#define EP_SD_RELEASE() do { Mmc_Chip_Select=1; EP_SPI_CLOCK(0xffu); } while (0)
enum { ep_sd_off, ep_sd_idle, ep_sd_reading, ep_sd_writing };

static unsigned char ep_sd_ready(void) {
    unsigned int tries = 3000;
    do {
        EP_SPI_CLOCK(0xffu);
        if (EP_SSPBUF.value == 0xffu) return 1;
        Delay_us(100);
    } while (--tries);
    return 0;
}
/* Leaves CS asserted for the response tail or following data transfer. */
static unsigned char ep_sd_command(unsigned char cmd,unsigned long arg,unsigned char crc) {
    EP_SD_RELEASE(); Mmc_Chip_Select=0;
    if (!ep_sd_ready()) return 0xff;
    EP_SPI_CLOCK((unsigned char)(0x40u | cmd));
    EP_SPI_CLOCK((unsigned char)(arg>>24)); EP_SPI_CLOCK((unsigned char)(arg>>16));
    EP_SPI_CLOCK((unsigned char)(arg>>8)); EP_SPI_CLOCK((unsigned char)arg);
    EP_SPI_CLOCK(crc);
    for (unsigned char i=0; i<10u; ++i) {
        EP_SPI_CLOCK(0xffu);
        if (!(EP_SSPBUF.value & 0x80u)) return EP_SSPBUF.value;
    }
    return 0xff;
}
static unsigned char ep_sd_token(void) {
    unsigned int tries=1500;
    do {
        EP_SPI_CLOCK(0xffu);
        unsigned char token=EP_SSPBUF.value;
        if (token != 0xffu) return token == 0xfeu;
        Delay_us(100);
    } while (--tries);
    return 0;
}
/* Init: depth 2. 80 startup clocks with DI high, mode 0, Fosc/64. */
static unsigned char ep_sd_init(void) {
    unsigned char reply=255,v2=0,mmc=0;
    ep_sd_state.phase=ep_sd_off; ep_sd_state.block_address=0; ep_sd_state.remaining=0;
    Mmc_Chip_Select=1; Mmc_Chip_Select_Direction=0;
    (SPI1_Init_Advanced)(_SPI_MASTER_OSC_DIV64,_SPI_DATA_SAMPLE_MIDDLE,_SPI_CLK_IDLE_LOW,_SPI_ACTIVE_2_IDLE);
    Delay_ms(2);
    for (unsigned char i=0;i<10u;++i) { EP_SPI_CLOCK(0xffu); }
    for (unsigned char i=0;i<10u && reply!=1u;++i) reply=ep_sd_command(0,0,0x95);
    if (reply!=1u) goto failed;
    reply=ep_sd_command(8,0x1aa,0x87);
    if (reply==1u) {
        EP_SPI_CLOCK(0xffu); EP_SPI_CLOCK(0xffu); EP_SPI_CLOCK(0xffu);
        unsigned char voltage=EP_SSPBUF.value;
        EP_SPI_CLOCK(0xffu);
        if (voltage!=1u || EP_SSPBUF.value!=0xaau) goto failed;
        v2=1;
    } else if (reply!=5u) goto failed;
    for (unsigned int i=0;i<1000u;++i) {
        if (!mmc) {
            reply=ep_sd_command(55,0,1);
            if (reply<=1u) reply=ep_sd_command(41,v2 ? 0x40000000UL : 0,1);
            if (!v2 && reply==5u) mmc=1;
        }
        if (mmc) reply=ep_sd_command(1,0,1);
        if (!reply) break;
        if (reply!=1u) goto failed;
        Delay_ms(1);
    }
    if (reply) goto failed;
    if (!mmc) {
        if (ep_sd_command(58,0,1)) goto failed;
        EP_SPI_CLOCK(0xffu); unsigned char status=EP_SSPBUF.value;
        EP_SPI_CLOCK(0xffu); unsigned char voltage=EP_SSPBUF.value;
        EP_SPI_CLOCK(0xffu); voltage |= EP_SSPBUF.value & 0x80u;
        EP_SPI_CLOCK(0xffu);
        if (!(status & 0x80u) || !voltage) goto failed;
        ep_sd_state.block_address=(unsigned char)(v2 && (status & 0x40u));
    }
    if (!ep_sd_state.block_address && ep_sd_command(16,512,1)) goto failed;
    EP_SD_RELEASE();
    (SPI1_Init_Advanced)(_SPI_MASTER_OSC_DIV4,_SPI_DATA_SAMPLE_MIDDLE,_SPI_CLK_IDLE_LOW,_SPI_ACTIVE_2_IDLE);
    ep_sd_state.phase=ep_sd_idle; return 0;
failed:
    EP_SD_RELEASE(); return 1;
}
/* Start: depth 2. A repeated start cannot interrupt an open sector. */
static unsigned char ep_sd_start(unsigned long sector,unsigned char writing) {
    if (ep_sd_state.phase!=ep_sd_idle) return 1;
    if (!ep_sd_state.block_address) {
        if (sector>0x7fffffUL) return 1;
        sector<<=9;
    }
    if (ep_sd_command(writing ? 24u : 17u,sector,1)) { EP_SD_RELEASE(); return 1; }
    if (writing) { EP_SPI_CLOCK(0xffu); EP_SPI_CLOCK(0xfeu); }
    else if (!ep_sd_token()) { EP_SD_RELEASE(); return 1; }
    ep_sd_state.phase=writing ? ep_sd_writing : ep_sd_reading;
    ep_sd_state.remaining=512; return 0;
}
/* Both chunk calls have depth zero. */
static unsigned char ep_sd_read(unsigned char *buf,unsigned int count) {
    if (ep_sd_state.phase!=ep_sd_reading || count>ep_sd_state.remaining || (!buf && count)) return 1;
    ep_sd_state.remaining-=count;
    while (count--) { EP_SPI_CLOCK(0xffu); *buf++=EP_SSPBUF.value; }
    return 0;
}
static unsigned char ep_sd_write(const unsigned char *buf,unsigned int count) {
    if (ep_sd_state.phase!=ep_sd_writing || count>ep_sd_state.remaining || (!buf && count)) return 1;
    ep_sd_state.remaining-=count;
    while (count--) { EP_SPI_CLOCK(*buf++); }
    return 0;
}
/* Read_End: depth zero. Discard unread payload and the two CRC bytes. */
static unsigned char ep_sd_end_read(void) {
    if (ep_sd_state.phase!=ep_sd_reading) return 1;
    while (ep_sd_state.remaining) { EP_SPI_CLOCK(0xffu); --ep_sd_state.remaining; }
    EP_SPI_CLOCK(0xffu); EP_SPI_CLOCK(0xffu); EP_SD_RELEASE();
    ep_sd_state.phase=ep_sd_idle; return 0;
}
/* Write_End: depth 1. A short write remains open for the missing bytes. */
static unsigned char ep_sd_end_write(void) {
    if (ep_sd_state.phase!=ep_sd_writing || ep_sd_state.remaining) return 1;
    EP_SPI_CLOCK(0xffu); EP_SPI_CLOCK(0xffu);
    unsigned char token=0xff;
    for (unsigned char i=0;i<8u && token==0xffu;++i) { EP_SPI_CLOCK(0xffu); token=EP_SSPBUF.value; }
    unsigned char ready=ep_sd_ready();
    EP_SD_RELEASE(); ep_sd_state.phase=ready ? ep_sd_idle : ep_sd_off;
    return (token & 31u)!=5u || !ready;
}
/* Read_Cid/Read_Csd: depth 2. Caller supplies 16 bytes. */
static unsigned char ep_sd_register(unsigned char cmd,unsigned char *buf) {
    if (!buf || ep_sd_state.phase!=ep_sd_idle) return 1;
    if (ep_sd_command(cmd,0,1) || !ep_sd_token()) { EP_SD_RELEASE(); return 1; }
    for (unsigned char i=0;i<16u;++i) { EP_SPI_CLOCK(0xffu); *buf++=EP_SSPBUF.value; }
    EP_SPI_CLOCK(0xffu); EP_SPI_CLOCK(0xffu); EP_SD_RELEASE(); return 0;
}
#define Mmc_Init() EP_SD_CALL(ep_sd_init())
#define Mmc_Read_Cid(p) EP_SD_CALL(ep_sd_register(10,(unsigned char *)(p)))
#define Mmc_Read_Csd(p) EP_SD_CALL(ep_sd_register(9,(unsigned char *)(p)))
#define Mmc_Read_Start(n) EP_SD_CALL(ep_sd_start(n,0))
#define Mmc_Read_Chunk(p,n) EP_SD_CALL(ep_sd_read((unsigned char *)(p),n))
#define Mmc_Read_End() EP_SD_CALL(ep_sd_end_read())
#define Mmc_Write_Start(n) EP_SD_CALL(ep_sd_start(n,1))
#define Mmc_Write_Chunk(p,n) EP_SD_CALL(ep_sd_write((const unsigned char *)(p),n))
#define Mmc_Write_End() EP_SD_CALL(ep_sd_end_write())
#endif
