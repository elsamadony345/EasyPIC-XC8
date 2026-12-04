/* Open-drain software I2C master. SPDX-License-Identifier: MIT */
#ifndef EASYPIC_SOFT_I2C_H
#define EASYPIC_SOFT_I2C_H

#if defined(Soft_I2C_Scl) || defined(Soft_I2C_Sda) || defined(Soft_I2C_Scl_Direction) || defined(Soft_I2C_Sda_Direction)
#if !defined(Soft_I2C_Scl) || !defined(Soft_I2C_Sda) || !defined(Soft_I2C_Scl_Direction) || !defined(Soft_I2C_Sda_Direction)
#error "EasyPIC software I2C: define both pins and both direction pins"
#endif
#else
#define Soft_I2C_Scl EP_PORTD.F0
#define Soft_I2C_Sda EP_PORTD.F1
#define Soft_I2C_Scl_Direction EP_TRISD.F0
#define Soft_I2C_Sda_Direction EP_TRISD.F1
#endif

#define EP_SI_CLAIMS EP_PIN_CLAIM(Soft_I2C_Scl, ep_si_scl); EP_PIN_CLAIM(Soft_I2C_Sda, ep_si_sda)
#define EP_SI_SCL_LOW() do { Soft_I2C_Scl = 0; Soft_I2C_Scl_Direction = 0; } while (0)
#define EP_SI_SDA_LOW() do { Soft_I2C_Sda = 0; Soft_I2C_Sda_Direction = 0; } while (0)
#define EP_SI_RELEASE() do { Soft_I2C_Sda_Direction = 1; Soft_I2C_Scl_Direction = 1; } while (0)
static volatile unsigned char ep_si_abort;

/* Return zero if an interrupt cancelled a clock-stretch wait. */
static unsigned char ep_si_clock_high(void) {
    Soft_I2C_Scl_Direction = 1;
    Delay_us(1);
    while (!Soft_I2C_Scl && !ep_si_abort) { Delay_us(1); }
    if (!ep_si_abort) Delay_us(5); /* tHIGH starts after stretching ends */
    if (ep_si_abort) { EP_SI_RELEASE(); return 0; }
    return 1;
}

/* XC8 internal call depth 1. Re-arm after a break and wait for an idle bus. */
static void Soft_I2C_Init(void) {
    ep_si_abort = 0;
    EP_SI_RELEASE();
    if (ep_si_clock_high()) {
        while (!Soft_I2C_Sda && !ep_si_abort) { Delay_us(1); }
    }
}

/* XC8 internal call depth 1. Also handles a repeated START. */
static void Soft_I2C_Start(void) {
    if (ep_si_abort) { EP_SI_RELEASE(); return; }
    Soft_I2C_Sda_Direction = 1;
    Delay_us(5);
    if (!ep_si_clock_high()) return;
    EP_SI_SDA_LOW();
    Delay_us(5);
    EP_SI_SCL_LOW();
}

/* XC8 internal call depth 1. Return zero for ACK, one for NACK/collision/abort. */
static unsigned char Soft_I2C_Write(unsigned char value) {
    unsigned char bits = 8;
    if (ep_si_abort) { EP_SI_RELEASE(); return 1; }
    do {
        if (value & 0x80u) Soft_I2C_Sda_Direction = 1;
        else EP_SI_SDA_LOW();
        Delay_us(5);
        if (!ep_si_clock_high()) return 1;
        if ((value & 0x80u) && !Soft_I2C_Sda) {
            ep_si_abort = 1;
            EP_SI_RELEASE();
            return 1;
        }
        EP_SI_SCL_LOW();
        value <<= 1;
    } while (--bits);
    Soft_I2C_Sda_Direction = 1;
    Delay_us(5);
    if (!ep_si_clock_high()) return 1;
    unsigned char nack = Soft_I2C_Sda != 0;
    EP_SI_SCL_LOW();
    return nack;
}

/* XC8 internal call depth 1. ack=1 pulls SDA low on clock nine. */
static unsigned char Soft_I2C_Read(unsigned int ack) {
    unsigned char value = 0, bits = 8;
    if (ep_si_abort) { EP_SI_RELEASE(); return 0; }
    Soft_I2C_Sda_Direction = 1;
    do {
        Delay_us(5);
        if (!ep_si_clock_high()) return 0;
        value <<= 1;
        if (Soft_I2C_Sda) value |= 1u;
        EP_SI_SCL_LOW();
    } while (--bits);
    if (ack) EP_SI_SDA_LOW();
    Delay_us(5);
    if (!ep_si_clock_high()) return 0;
    EP_SI_SCL_LOW();
    Soft_I2C_Sda_Direction = 1;
    return value;
}

/* XC8 internal call depth 1. Release SDA while SCL is high. */
static void Soft_I2C_Stop(void) {
    if (ep_si_abort) { EP_SI_RELEASE(); return; }
    EP_SI_SDA_LOW();
    Delay_us(5);
    if (!ep_si_clock_high()) return;
    Soft_I2C_Sda_Direction = 1;
    Delay_us(5);
}

/* ISR macro, zero calls. The foreground operation releases both lines. */
#define Soft_I2C_Break() do { ep_si_abort = 1; } while (0)
#define Soft_I2C_Init() EP_CHECKED((Soft_I2C_Init)(), EP_SI_CLAIMS)
#define Soft_I2C_Start() EP_CHECKED((Soft_I2C_Start)(), EP_SI_CLAIMS)
#define Soft_I2C_Stop() EP_CHECKED((Soft_I2C_Stop)(), EP_SI_CLAIMS)
#define Soft_I2C_Write(data) EP_CHECKED((Soft_I2C_Write)(data), EP_SI_CLAIMS)
#define Soft_I2C_Read(ack) EP_CHECKED((Soft_I2C_Read)(ack), EP_SI_CLAIMS)
#endif
