/* AT24C32..AT24C512, 16-bit word address on the hardware I2C bus. SPDX-License-Identifier: MIT */
#ifndef EASYPIC_AT24C_H
#define EASYPIC_AT24C_H
#ifndef AT24C_KBIT
#define AT24C_KBIT 256
#endif
#ifndef AT24C_ADDRESS
#define AT24C_ADDRESS 0x50u
#endif
#if AT24C_KBIT == 32 || AT24C_KBIT == 64
#define EP_AT24_PAGE 32u
#elif AT24C_KBIT == 128 || AT24C_KBIT == 256
#define EP_AT24_PAGE 64u
#elif AT24C_KBIT == 512
#define EP_AT24_PAGE 128u
#else
#error "EasyPIC AT24C: select 32, 64, 128, 256 or 512 kbit"
#endif
#define EP_AT24_RESOURCES EP_I2C_RESOURCES; EP_STATIC_CHECK(AT24C_ADDRESS >= 0x50 && AT24C_ADDRESS <= 0x57, at24c_invalid_address)
#define EP_AT24_WRITE_ADDRESS ((unsigned char)(AT24C_ADDRESS << 1))
#define EP_AT24_CAPACITY (AT24C_KBIT * 128UL)
#ifndef EP_AT24_START
#define EP_AT24_START() (I2C1_Start)()
#define EP_AT24_STOP() (I2C1_Stop)()
#define EP_AT24_RESTART() (I2C1_Repeated_Start)()
#define EP_AT24_WR(v) (I2C1_Wr)(v)
#define EP_AT24_RD(ack) (I2C1_Rd)(ack)
#define EP_AT24_ERROR() ep_i2c_error
#endif

/* Returns with the EEPROM selected for writing on ACK, bus stopped on failure. */
static unsigned char ep_at24_select(void) {
    unsigned char attempt;
    for (attempt = 0; attempt < 21; ++attempt) {
        if (!EP_AT24_START() && !EP_AT24_WR(EP_AT24_WRITE_ADDRESS)) return 1;
        EP_AT24_STOP();
        if (EP_AT24_ERROR() || attempt == 20) break;
        Delay_us(500);
    }
    return 0;
}
static unsigned char ep_at24_ready(void) {
    if (!ep_at24_select()) return 0;
    EP_AT24_STOP();
    return !EP_AT24_ERROR();
}
#define EP_AT24_SET_ADDRESS(addr) (!EP_AT24_WR((unsigned char)((addr) >> 8)) && !EP_AT24_WR((unsigned char)(addr)))
static unsigned char ep_at24_write(unsigned int address, const unsigned char *src, unsigned int length) {
    if ((unsigned long)address + length > EP_AT24_CAPACITY || (length && !src)) return 0;
    while (length) {
        unsigned char left = EP_AT24_PAGE - (address & (EP_AT24_PAGE - 1u));
        unsigned char ok;
        if (!ep_at24_select()) return 0;
        ok = EP_AT24_SET_ADDRESS(address);
        while (ok && left && length) {
            ok = !EP_AT24_WR(*src++);
            ++address; --length; --left;
        }
        EP_AT24_STOP();
        if (!ok || EP_AT24_ERROR()) return 0;
        if (!length) {
            if (!ep_at24_select()) return 0;
            EP_AT24_STOP();
            return !EP_AT24_ERROR();
        }
    }
    return 1;
}
static unsigned char ep_at24_read(unsigned int address, unsigned char *dst, unsigned int length) {
    unsigned char ok;
    if ((unsigned long)address + length > EP_AT24_CAPACITY || (length && !dst)) return 0;
    if (!length) return 1;
    if (!ep_at24_select()) return 0;
    ok = EP_AT24_SET_ADDRESS(address);
    if (ok) {
        EP_AT24_RESTART();
        ok = !EP_AT24_ERROR() && !EP_AT24_WR(EP_AT24_WRITE_ADDRESS | 1u);
    }
    while (ok && length) {
        unsigned char byte = EP_AT24_RD(--length != 0);
        ok = !EP_AT24_ERROR();
        if (ok) *dst++ = byte;
    }
    EP_AT24_STOP();
    return ok && !EP_AT24_ERROR();
}
/* XC8 macro issues one leaf call. */
#define AT24C_Init() do { EP_AT24_RESOURCES; I2C1_Init(100000); } while (0)
/* XC8 internal depth 3. */
#define AT24C_Ready() EP_CHECKED(ep_at24_ready(), EP_AT24_RESOURCES)
/* XC8 internal depth 3. */
#define AT24C_Write(addr, src, len) EP_CHECKED(ep_at24_write(addr, src, len), EP_AT24_RESOURCES)
/* XC8 internal depth 3. */
#define AT24C_Read(addr, dst, len) EP_CHECKED(ep_at24_read(addr, dst, len), EP_AT24_RESOURCES)
#endif
