/* EasyPIC-XC8: digital I/O helpers.
 * SPDX-License-Identifier: MIT
 *
 * Register access - three ways, pick one per project (see docs/mikroc-compatibility.md):
 *
 *   Default (no option)          EASYPIC_DOT_SYNTAX            tools/mikroc2xc8.py
 *   TRISB = 0x00;   (native)     TRISB.value = 0x00;           TRISB = 0x00;
 *   RB1_bit = 1;    (mikroC)     PORTB.F1 = 1;  (mikroC)       PORTB.F1 = 1;
 *   PORTB_F1 = 1;   (close)      PORTB_F1 = 1;                 (both forms, translated)
 *
 * Read-modify-write: a single-bit write such as RB1_bit = 1 compiles to BSF, which
 * READS the whole port's pin levels and writes them all back. A pin that is slow to
 * reach its level (big capacitive load, LED without resistor, pin shorted) can then
 * flip other output bits. On the PIC16F877A (no LAT registers) write whole bytes from a
 * RAM copy when that matters - docs/hardware-notes.md#read-modify-write.  */
#ifndef EASYPIC_GPIO_H
#define EASYPIC_GPIO_H

/* Make every PORTA/PORTE pin digital (PCFG = 011x) and keep the comparators off.
 * After power-up those pins are ANALOG and read as 0. Not needed for PORTB/C/D.
 * Undo with ADC_Init_Advanced() if you later need analog inputs. */
/* XC8 internal call depth: 0. */
static void EasyPIC_AllDigital(void) {
    EP_ADCON1.value = 0x06;
    EP_CMCON.value = 0x07;
}

/* mikroC Button(): returns 255 when `pin` of `port` is at `active_state` (0 or 1) throughout the sampled
 * debounce interval of `time_ms` milliseconds (debounce); otherwise 0.
 *     if (Button(&PORTB, 0, 20, 0)) { ... }     // RB0 pressed (active-low), 20 ms debounce
 * Blocks for time_ms when the pin is active. */
/* XC8 internal call depth: 0 at -O0 and -O2. */
static unsigned char Button(volatile void *port, unsigned char pin,
                            unsigned char time_ms, unsigned char active_state) {
    volatile unsigned char *p = (volatile unsigned char *)port;
    unsigned char mask = (unsigned char)(1u << (pin & 7u));
    unsigned char want = active_state ? mask : 0u;
    if ((*p & mask) != want) return 0u;
    while (time_ms--) {
        unsigned char sample = 10u;
        do {
            Delay_us(100);
            if ((*p & mask) != want) return 0u;
        } while (--sample);
    }
    return 255u;
}

#endif
