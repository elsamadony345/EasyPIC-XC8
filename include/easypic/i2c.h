/* EasyPIC-XC8: hardware I2C master (MSSP): RC3 = SCL, RC4 = SDA.
 * SPDX-License-Identifier: MIT    Original implementation from the PIC16F87XA datasheet
 * (DS39582, section 9.4: I2C mode, master).
 *
 *     I2C1_Init(100000);                   // constant clock in Hz (like mikroC)
 *     I2C1_Start();
 *     I2C1_Wr(0xA0);                       // address + write; returns 0 when ACKed
 *     I2C1_Wr(reg);
 *     I2C1_Repeated_Start();
 *     I2C1_Wr(0xA1);                       // address + read
 *     value = I2C1_Rd(0);                  // 0 = NACK (last byte), 1 = ACK (more to come)
 *     I2C1_Stop();
 *
 * Same names as mikroC's I2C library. Both lines need external pull-ups (4.7 kOhm to 5 V).
 * I2C1_Init computes SSPADD at compile time and refuses impossible clocks (compile error
 * "EasyPIC_check_i2c_clock_out_of_range"): 100 kHz and 400 kHz work at 4..20 MHz.
 * Every wait has a timeout (about 10 ms), so a missing chip or a missing pull-up cannot
 * hang the program: the call returns and I2C1_Error() reports 1 (cleared by I2C1_Start).  */
#ifndef EASYPIC_I2C_H
#define EASYPIC_I2C_H

#define EP_I2C_SSPADD(clk)  (((_XTAL_FREQ) / (4UL * (unsigned long)(clk))) - 1UL)
#define EP_I2C_OK(clk)      ((unsigned long)(clk) >= 10000UL && (unsigned long)(clk) <= 1000000UL && \
                             EP_I2C_SSPADD(clk) >= 2UL && EP_I2C_SSPADD(clk) <= 127UL)
#define EP_I2C_TIMEOUT      5000u     /* polling loops, ~10 ms at 20 MHz */

static unsigned char ep_i2c_error;

static void ep_i2c_init(unsigned char sspadd, unsigned char slew_off) {
    EP_TRISC.F3 = 1;                      /* datasheet: SCL/SDA pins as inputs, MSSP drives them */
    EP_TRISC.F4 = 1;
    EP_SSPCON.value = 0x00;
    EP_SSPADD.value = sspadd;
    EP_SSPSTAT.value = slew_off ? 0x80u : 0x00u;  /* SMP = 1: slew control off (100 kHz) */
    EP_SSPCON2.value = 0x00;
    EP_SSPCON.value = 0x28;              /* SSPEN + I2C master, clock = Fosc/(4*(SSPADD+1)) */
    ep_i2c_error = 0;
}

#define I2C1_Init(clock) do { \
        EP_I2C_RESOURCES; \
        EP_STATIC_CHECK(EP_I2C_OK(clock), i2c_clock_out_of_range); \
        ep_i2c_init((unsigned char)EP_I2C_SSPADD(clock), (unsigned char)((unsigned long)(clock) <= 100000UL)); \
    } while (0)

/* 1 if the bus is free (no start/stop/receive/ACK/transmit in progress). */
/* SEN..ACKEN all clear and no transfer (R/W) in progress. A macro inside the library so
   the wait loops do not spend a call level (the PIC16 return stack is only 8 deep). */
#define EP_I2C_IDLE()  ((EP_SSPCON2.value & 0x1Fu) == 0u && !EP_SSPSTAT.F2)

/* XC8 internal depth 0. */
static unsigned char I2C1_Is_Idle(void) {
    return EP_I2C_IDLE() ? 1u : 0u;
}

static unsigned char ep_i2c_wait_idle(void) {
    unsigned int t = EP_I2C_TIMEOUT;
    while (!EP_I2C_IDLE()) {
        if (--t == 0u) { ep_i2c_error = 1; return 0; }
    }
    return 1;
}

/* Waits until `bit_mask` of SSPCON2 clears (the hardware clears it when done). */
static void ep_i2c_wait_con2(unsigned char bit_mask) {
    unsigned int t = EP_I2C_TIMEOUT;
    while (EP_SSPCON2.value & bit_mask) {
        if (--t == 0u) { ep_i2c_error = 1; return; }
    }
}

/* 1 if a wait timed out since the last I2C1_Start (bus stuck, chip missing). */
/* XC8 internal depth 0. */
static unsigned char I2C1_Error(void) {
    return ep_i2c_error;
}

/* XC8 internal depth 1. */
static unsigned char I2C1_Start(void) {
    ep_i2c_error = 0;
    if (!ep_i2c_wait_idle()) return 1;
    EP_SSPCON2.F0 = 1;                   /* SEN */
    ep_i2c_wait_con2(0x01);
    return ep_i2c_error;                 /* 0 = OK, like mikroC */
}

/* XC8 internal depth 1. */
static void I2C1_Repeated_Start(void) {
    if (ep_i2c_error || !ep_i2c_wait_idle()) return;
    EP_SSPCON2.F1 = 1;                   /* RSEN */
    ep_i2c_wait_con2(0x02);
}

/* XC8 internal depth 1. */
static void I2C1_Stop(void) {
    if (!ep_i2c_wait_idle()) return;
    EP_SSPCON2.F2 = 1;                   /* PEN */
    ep_i2c_wait_con2(0x04);
}

/* Sends one byte. Returns 0 when the slave answered ACK, 1 for NACK or an error. */
/* XC8 internal depth 1. */
static unsigned char I2C1_Wr(unsigned char data_) {
    unsigned int t = EP_I2C_TIMEOUT;
    if (ep_i2c_error || !ep_i2c_wait_idle()) return 1;
    EP_SSPCON.F7 = 0;                    /* clear WCOL */
    EP_PIR1.F3 = 0;                     /* SSPIF marks the ninth clock / ACK. */
    EP_SSPBUF.value = data_;
    if (EP_SSPCON.F7) { ep_i2c_error = 1; return 1; }
    while (!EP_PIR1.F3) {
        if (--t == 0u) { ep_i2c_error = 1; return 1u; }
    }
    ep_i2c_wait_idle();
    if (ep_i2c_error) return 1u;
    return EP_SSPCON2.F6 ? 1u : 0u;      /* ACKSTAT: 0 = ACK */
}

/* Reads one byte. ack = 1: answer ACK (more bytes follow), ack = 0: NACK (last byte). */
/* XC8 internal depth 1. */
static unsigned char I2C1_Rd(unsigned char ack) {
    unsigned char value;
    unsigned int t = EP_I2C_TIMEOUT;
    if (ep_i2c_error || !ep_i2c_wait_idle()) return 0xffu;
    EP_SSPCON2.F3 = 1;                   /* RCEN */
    while (!EP_SSPSTAT.F0) {             /* BF: byte received */
        if (--t == 0u) { ep_i2c_error = 1; return 0xFFu; }
    }
    value = EP_SSPBUF.value;
    if (!ep_i2c_wait_idle()) return 0xffu;
    EP_SSPCON2.F5 = ack ? 0u : 1u;       /* ACKDT: 0 = ACK */
    EP_SSPCON2.F4 = 1;                   /* ACKEN */
    ep_i2c_wait_con2(0x10);
    return ep_i2c_error ? 0xffu : value;
}

#define I2C1_Start() EP_CHECKED((I2C1_Start)(), EP_I2C_RESOURCES)
#define I2C1_Repeated_Start() EP_CHECKED((I2C1_Repeated_Start)(), EP_I2C_RESOURCES)
#define I2C1_Stop() EP_CHECKED((I2C1_Stop)(), EP_I2C_RESOURCES)
#define I2C1_Rd(ack) EP_CHECKED((I2C1_Rd)(ack), EP_I2C_RESOURCES)
#define I2C1_Wr(data) EP_CHECKED((I2C1_Wr)(data), EP_I2C_RESOURCES)
#define I2C1_Is_Idle() EP_CHECKED((I2C1_Is_Idle)(), EP_I2C_RESOURCES)
#define I2C1_Error() EP_CHECKED((I2C1_Error)(), EP_I2C_RESOURCES)

#endif
