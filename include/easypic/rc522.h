/* MFRC522 ISO/IEC 14443A reader, four-byte cascade-level-1 UIDs.
 * NXP MFRC522 data sheet, sections 8–10. SPDX-License-Identifier: MIT */
#ifndef EASYPIC_RC522_H
#define EASYPIC_RC522_H
#include "detail/driver_state.h"

#if defined(RC522_CS) || defined(RC522_CS_Direction) || defined(RC522_RST) || defined(RC522_RST_Direction)
#if !defined(RC522_CS) || !defined(RC522_CS_Direction) || !defined(RC522_RST) || !defined(RC522_RST_Direction)
#error "EasyPIC RC522: define CS, RST and both directions"
#endif
#else
#define RC522_CS EP_PORTC.F0
#define RC522_CS_Direction EP_TRISC.F0
#define RC522_RST EP_PORTC.F2
#define RC522_RST_Direction EP_TRISC.F2
#endif
#ifndef RC522_SPI_CLOCK
#define RC522_SPI_CLOCK _SPI_MASTER_OSC_DIV64
#endif
#define EP_RC522_PINS EP_SPI_RESOURCES; EP_PIN_CLAIM(RC522_CS, ep_rfid_cs)
#define EP_RC522_INIT EP_RC522_PINS; EP_PIN_CLAIM(RC522_RST, ep_rfid_reset); \
    EP_STATIC_CHECK((unsigned long)(RC522_SPI_CLOCK) <= _SPI_MASTER_TMR2, rc522_spi_clock_invalid); \
    EP_CLAIM_IF(timer2, ep_spi, (RC522_SPI_CLOCK) == _SPI_MASTER_TMR2)

typedef struct {
    unsigned char last[4], bits, present, misses;
} ep_rc522_state_t;
EP_DECLARE_STATE(ep_rc522_state_t, ep_rc522_state);
static void ep_rc522_reserve(void) { EP_RESERVE_STATE(ep_rc522_state, 7); }

#define EP_RC522_COMMANDREG    0x01
#define EP_RC522_COMMIRQREG    0x04
#define EP_RC522_ERRORREG      0x06
#define EP_RC522_FIFODATAREG   0x09
#define EP_RC522_FIFOLEVELREG  0x0A
#define EP_RC522_CONTROLREG    0x0C
#define EP_RC522_BITFRAMINGREG 0x0D
#define EP_RC522_COLLREG       0x0E
#define EP_RC522_MODEREG       0x11
#define EP_RC522_TXCONTROLREG  0x14
#define EP_RC522_TXASKREG      0x15
#define EP_RC522_TMODEREG      0x2A
#define EP_RC522_TPRESCALERREG 0x2B
#define EP_RC522_TRELOADREGH   0x2C
#define EP_RC522_TRELOADREGL   0x2D
#define EP_RC522_VERSIONREG    0x37

#define EP_RC522_PCD_IDLE       0x00
#define EP_RC522_PCD_TRANSCEIVE 0x0C
#define EP_RC522_PCD_SOFTRESET  0x0F
#define EP_RC522_PICC_REQA      0x26
#define EP_RC522_PICC_SEL_CL1   0x93

#define RC522_STATUS_OK       0
#define RC522_STATUS_TIMEOUT  1   /* no card answered */
#define RC522_STATUS_ERROR    2   /* a card answered but something was wrong */
#define RC522_STATUS_LONG_UID 3   /* cascade tag indicates a longer UID */

static unsigned char ep_rc522_read(unsigned char addr) {
    unsigned char val;
    RC522_CS = 0;
    EP_SPI_CLOCK((unsigned char)((((unsigned int)addr << 1) & 0x7Eu) | 0x80u));   /* bit7 = 1: read */
    EP_SPI_CLOCK(0);
    val = EP_SSPBUF.value;
    RC522_CS = 1;
    return val;
}

static void ep_rc522_write(unsigned char addr, unsigned char val) {
    RC522_CS = 0;
    EP_SPI_CLOCK((unsigned char)(((unsigned int)addr << 1) & 0x7Eu));             /* bit7 = 0: write */
    EP_SPI_CLOCK(val);
    RC522_CS = 1;
}

static void ep_rc522_antennaon(void) {
    unsigned char t = ep_rc522_read(EP_RC522_TXCONTROLREG);
    if ((t & 0x03u) != 0x03u) ep_rc522_write(EP_RC522_TXCONTROLREG, (unsigned char)(t | 0x03u));
}

/* MFRC522 timer reload 1000 at approximately 25 microseconds per tick. */
static void ep_rc522_init(void) {
    ep_rc522_write(EP_RC522_COMMANDREG, EP_RC522_PCD_SOFTRESET);
    Delay_ms(50);
    ep_rc522_write(EP_RC522_TMODEREG, 0x80);        /* timer: 25 us per tick x 1000 = 25 ms timeout */
    ep_rc522_write(EP_RC522_TPRESCALERREG, 0xA9);
    ep_rc522_write(EP_RC522_TRELOADREGH, 0x03);
    ep_rc522_write(EP_RC522_TRELOADREGL, 0xE8);
    ep_rc522_write(EP_RC522_TXASKREG, 0x40);        /* 100 % ASK (MIFARE) */
    ep_rc522_write(EP_RC522_MODEREG, 0x3D);         /* CRC preset 0x6363 */
    ep_rc522_antennaon();
}

static unsigned char ep_rc522_transceive(const unsigned char *send, unsigned char send_len,
                                      unsigned char *back, unsigned char *back_len,
                                      unsigned char last_bits) {
    unsigned char i, irq, n;
    unsigned int wait;

    if (send_len > 64u || last_bits > 7u) return RC522_STATUS_ERROR;
    ep_rc522_write(EP_RC522_COMMANDREG, EP_RC522_PCD_IDLE);
    ep_rc522_write(EP_RC522_COMMIRQREG, 0x7F);
    ep_rc522_write(EP_RC522_FIFOLEVELREG, 0x80);
    for (i = 0; i < send_len; i++) ep_rc522_write(EP_RC522_FIFODATAREG, send[i]);
    ep_rc522_write(EP_RC522_BITFRAMINGREG, last_bits);
    ep_rc522_write(EP_RC522_COMMANDREG, EP_RC522_PCD_TRANSCEIVE);
    ep_rc522_write(EP_RC522_BITFRAMINGREG, (unsigned char)(last_bits | 0x80u));   /* StartSend */

    wait = 2000;
    do {
        irq = ep_rc522_read(EP_RC522_COMMIRQREG);
        if (irq & 0x30u) break;                    /* RxIRq / IdleIRq: answered */
        if (irq & 0x01u) return RC522_STATUS_TIMEOUT;    /* TimerIRq: 25 ms, no answer */
    } while (--wait);
    if (wait == 0u) return RC522_STATUS_TIMEOUT;

    unsigned char rc522_error = ep_rc522_read(EP_RC522_ERRORREG);
    if (rc522_error & 0xDBu) return RC522_STATUS_ERROR;

    n = ep_rc522_read(EP_RC522_FIFOLEVELREG);
    if (n > *back_len) return RC522_STATUS_ERROR;
    *back_len = n;
    for (i = 0; i < n; i++) back[i] = ep_rc522_read(EP_RC522_FIFODATAREG);
    ep_rc522_state.bits = ep_rc522_read(EP_RC522_CONTROLREG) & 0x07u;
    return RC522_STATUS_OK;
}

static unsigned char ep_rc522_request(unsigned char *atqa) {     /* REQA */
    unsigned char cmd, len, st;
    ep_rc522_write(EP_RC522_COLLREG, ep_rc522_read(EP_RC522_COLLREG) & 0x7Fu);
    cmd = EP_RC522_PICC_REQA;
    len = 2;
    st = ep_rc522_transceive(&cmd, 1, atqa, &len, 7);              /* 7-bit short frame */
    if (st != RC522_STATUS_OK) return st;
    if (len != 2u || ep_rc522_state.bits != 0u) return RC522_STATUS_ERROR;
    return RC522_STATUS_OK;
}

static unsigned char ep_rc522_anticoll(unsigned char *uid) {     /* UID + BCC, cascade 1 */
    unsigned char cmd[2], back[5];
    unsigned char len, st, i, bcc;
    ep_rc522_write(EP_RC522_COLLREG, ep_rc522_read(EP_RC522_COLLREG) & 0x7Fu);
    cmd[0] = EP_RC522_PICC_SEL_CL1;
    cmd[1] = 0x20;
    len = 5;
    st = ep_rc522_transceive(cmd, 2, back, &len, 0);
    if (st != RC522_STATUS_OK) return st;
    if (len != 5u || ep_rc522_state.bits != 0u) return RC522_STATUS_ERROR;
    bcc = back[0] ^ back[1] ^ back[2] ^ back[3];
    if (bcc != back[4]) return RC522_STATUS_ERROR;
    if (back[0] == 0x88u) return RC522_STATUS_LONG_UID;              /* another cascade level is required */
    for (i = 0; i < 4u; i++) uid[i] = back[i];
    return RC522_STATUS_OK;
}

/* Returns the silicon version register. MFRC522 revisions commonly read 0x91 or 0x92. */
static unsigned char ep_rfid_init(void) {
    RC522_CS = 1;
    RC522_RST = 0;
    RC522_CS_Direction  = 0;
    RC522_RST_Direction = 0;
    Delay_ms(50);         /* hardware reset */
    RC522_RST = 1; Delay_ms(50);
    (SPI1_Init_Advanced)(RC522_SPI_CLOCK, _SPI_DATA_SAMPLE_MIDDLE,
                       _SPI_CLK_IDLE_LOW, _SPI_ACTIVE_2_IDLE);
    ep_rc522_init();
    ep_rc522_state.present = 0;
    ep_rc522_state.misses = 0;
    return ep_rc522_read(EP_RC522_VERSIONREG);
}

/* 1 ONCE when a new card is put on the reader (UID -> uid[0..3]); 0 otherwise. */
static unsigned char ep_rfid_getcard(unsigned char *uid) {
    unsigned char atqa[2], tmp[4];
    unsigned char i, same;

    if (ep_rc522_request(atqa) != RC522_STATUS_OK || ep_rc522_anticoll(tmp) != RC522_STATUS_OK) {
        if (ep_rc522_state.misses < 3u) ep_rc522_state.misses++;
        if (ep_rc522_state.misses >= 3u) ep_rc522_state.present = 0;   /* card removed */
        return 0;
    }
    ep_rc522_state.misses = 0;

    if (ep_rc522_state.present) {
        same = 1;
        for (i = 0; i < 4u; i++)
            if (tmp[i] != ep_rc522_state.last[i]) same = 0;
        if (same) return 0;
    }
    for (i = 0; i < 4u; i++) {
        ep_rc522_state.last[i] = tmp[i];
        uid[i] = tmp[i];
    }
    ep_rc522_state.present = 1;
    return 1;
}

/* XC8 internal depth 0. */
#define RC522_Read(address) \
    EP_CHECKED(ep_rc522_read(address), EP_RC522_PINS)
/* XC8 internal depth 0. */
#define RC522_Write(address, value) \
    EP_CHECKED(ep_rc522_write(address, value), EP_RC522_PINS)
/* XC8 internal depth 1. */
#define RC522_AntennaOn() \
    EP_CHECKED(ep_rc522_antennaon(), EP_RC522_PINS)
/* XC8 internal depth 2. */
#define RC522_Init() \
    EP_CHECKED(ep_rc522_init(), EP_RC522_PINS)
/* XC8 internal depth 1. */
#define RC522_Transceive(send, length, back, capacity, last_bits) \
    EP_CHECKED((ep_rc522_reserve(), ep_rc522_transceive(send, length, back, capacity, last_bits)), EP_RC522_PINS)
/* XC8 internal depth 2. */
#define RC522_Request(atqa) \
    EP_CHECKED((ep_rc522_reserve(), ep_rc522_request(atqa)), EP_RC522_PINS)
/* XC8 internal depth 2. */
#define RC522_Anticoll(uid) \
    EP_CHECKED((ep_rc522_reserve(), ep_rc522_anticoll(uid)), EP_RC522_PINS)
/* XC8 internal depth 3. */
#define RFID_Init() \
    EP_CHECKED((ep_rc522_reserve(), ep_rfid_init()), EP_RC522_INIT)
/* XC8 internal depth 3. */
#define RFID_GetCard(uid) \
    EP_CHECKED((ep_rc522_reserve(), ep_rfid_getcard(uid)), EP_RC522_PINS)
#endif
