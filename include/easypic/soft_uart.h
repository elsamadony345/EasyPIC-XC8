/* EasyPIC-XC8: software UART (bit-banged, 8N1) on any pin - for when RC6/RC7 are taken.
 * SPDX-License-Identifier: MIT    Original implementation.
 *
 * Pins and baud are fixed at compile time (define BEFORE #include "EasyPIC.h"):
 *
 *     #define SOFT_UART_TX            RD7_bit      // required for Soft_UART_Write
 *     #define SOFT_UART_TX_Direction  TRISD7_bit
 *     #define SOFT_UART_RX            RD6_bit      // optional, only for Soft_UART_Read
 *     #define SOFT_UART_RX_Direction  TRISD6_bit
 *     #define SOFT_UART_BAUD          9600         // optional, default 9600
 *     #include "EasyPIC.h"
 *
 *     Soft_UART_Init(9600);                // must equal SOFT_UART_BAUD (compile error if not)
 *     Soft_UART_Write('A');
 *     char err; char c = Soft_UART_Read(&err);   // err = 1: timeout or framing error
 *
 * Difference from mikroC: mikroC passes the port, pins and baud to Soft_UART_Init at run
 * time; here they are compile-time defines so every bit is timed by an exact constant
 * delay. Interrupts are switched off while one byte is sent or received (~1 ms at
 * 9600 baud), then GIE is restored - keep that in mind if a Timer ISR must not jitter.
 * Soft_UART_Read waits at most SOFT_UART_RX_TIMEOUT_MS (default 100 ms) for a start bit.
 * Supported: 1200..57600 baud at 20 MHz (compile error outside the range for _XTAL_FREQ). */
#ifndef EASYPIC_SOFT_UART_H
#define EASYPIC_SOFT_UART_H

#if defined(SOFT_UART_TX) != defined(SOFT_UART_TX_Direction)
#error "EasyPIC software UART: TX pin and direction must be defined together"
#endif
#if defined(SOFT_UART_RX) != defined(SOFT_UART_RX_Direction)
#error "EasyPIC software UART: RX pin and direction must be defined together"
#endif

#if defined(SOFT_UART_TX) || defined(SOFT_UART_RX)

#ifndef SOFT_UART_BAUD
#define SOFT_UART_BAUD 9600UL
#endif
#ifndef SOFT_UART_RX_TIMEOUT_MS
#define SOFT_UART_RX_TIMEOUT_MS 100u
#endif

/* Instruction cycles per bit, minus the C code that runs between two bit edges. */
#define EP_SUART_CYCLES      ((_XTAL_FREQ) / 4UL / (unsigned long)(SOFT_UART_BAUD))
#define EP_SUART_OVERHEAD    12UL
#define EP_SUART_BIT_DELAY   (EP_SUART_CYCLES - EP_SUART_OVERHEAD)
#define EP_SUART_HALF_DELAY  (EP_SUART_CYCLES / 2UL - EP_SUART_OVERHEAD)
#define EP_SUART_OK(b)       ((unsigned long)(b) == (unsigned long)(SOFT_UART_BAUD) && \
                              EP_SUART_CYCLES >= 80UL && EP_SUART_CYCLES <= 5000UL)

/* XC8 macro expansion: one call to configure the pins. */
#define Soft_UART_Init(baud) do { \
        EP_STATIC_CHECK(EP_SUART_OK(baud), soft_uart_baud_must_equal_SOFT_UART_BAUD_and_be_in_range); \
        EP_SOFT_TX_CLAIM; EP_SOFT_RX_CLAIM; \
        ep_soft_uart_pins(); \
    } while (0)

static void ep_soft_uart_pins(void) {
#ifdef SOFT_UART_TX
    SOFT_UART_TX = 1;                    /* idle level of a serial line is high */
    SOFT_UART_TX_Direction = 0;
#endif
#ifdef SOFT_UART_RX
    SOFT_UART_RX_Direction = 1;
#endif
}

#ifdef SOFT_UART_TX
/* XC8 internal call depth: 0. */
static void Soft_UART_Write(char udata) {
    unsigned char i, b = (unsigned char)udata, gie = EP_INTCON.F7;
    EP_INTCON.F7 = 0;
    SOFT_UART_TX = 0;                    /* start bit */
    _delay(EP_SUART_BIT_DELAY);
    for (i = 0; i < 8u; i++) {           /* 8 data bits, least significant first */
        if (b & 1u) SOFT_UART_TX = 1; else SOFT_UART_TX = 0;
        b >>= 1;
        _delay(EP_SUART_BIT_DELAY);
    }
    SOFT_UART_TX = 1;                    /* stop bit */
    _delay(EP_SUART_BIT_DELAY);
    EP_INTCON.F7 = gie;
}

/* XC8 internal call depth: 1. */
static void Soft_UART_Write_Text(const char *text) {
    while (*text) Soft_UART_Write(*text++);
}
#endif

#ifdef SOFT_UART_RX
static volatile unsigned char ep_soft_abort;
/* For use in an ISR. Zero stack entries, one volatile byte shared with main. */
#define Soft_UART_Break() (ep_soft_abort = 1u)

/* XC8 internal call depth: 0. */
static char Soft_UART_Read(char *error) {
    unsigned char i, b = 0, gie;
    unsigned int t = (unsigned int)SOFT_UART_RX_TIMEOUT_MS * 100u;   /* 10 us steps */
    ep_soft_abort = 0;
    while (SOFT_UART_RX) {               /* wait for the start bit (line goes low) */
        if (ep_soft_abort) { *error = (char)255u; return 0; }
        if (--t == 0u) { *error = 1; return 0; }
        Delay_us(10);
    }
    gie = EP_INTCON.F7;
    EP_INTCON.F7 = 0;
    if (ep_soft_abort) {
        EP_INTCON.F7 = gie;
        *error = (char)255u;
        return 0;
    }
    _delay(EP_SUART_HALF_DELAY);         /* middle of the start bit */
    for (i = 0; i < 8u; i++) {
        _delay(EP_SUART_BIT_DELAY);      /* middle of the next data bit */
        b >>= 1;
        if (SOFT_UART_RX) b |= 0x80u;
    }
    _delay(EP_SUART_BIT_DELAY);          /* middle of the stop bit */
    *error = SOFT_UART_RX ? 0 : 1;       /* stop bit must be high */
    EP_INTCON.F7 = gie;
    return (char)b;
}
#endif

#endif /* SOFT_UART_TX || SOFT_UART_RX */

#ifdef SOFT_UART_TX
#define EP_SOFT_TX_CLAIM EP_PIN_CLAIM(SOFT_UART_TX, ep_soft_tx)
#define Soft_UART_Write(data) EP_CHECKED((Soft_UART_Write)(data), EP_SOFT_TX_CLAIM)
#define Soft_UART_Write_Text(text) EP_CHECKED((Soft_UART_Write_Text)(text), EP_SOFT_TX_CLAIM)
#else
#define EP_SOFT_TX_CLAIM
#endif
#ifdef SOFT_UART_RX
#define EP_SOFT_RX_CLAIM EP_PIN_CLAIM(SOFT_UART_RX, ep_soft_rx)
#define Soft_UART_Read(err) EP_CHECKED((Soft_UART_Read)(err), EP_SOFT_RX_CLAIM)
#else
#define EP_SOFT_RX_CLAIM
#endif

#endif
