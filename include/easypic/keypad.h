/* Passive 4x4 matrix keyboard. SPDX-License-Identifier: MIT */
#ifndef EASYPIC_KEYPAD_H
#define EASYPIC_KEYPAD_H

#ifndef KEYPAD_PORT
#define KEYPAD_PORT PORTD
#endif
#include "detail/parallel8.h"
#if !EP_PAR_ID(KEYPAD_PORT)
#error "EasyPIC keypad: KEYPAD_PORT must be PORTB, PORTC or PORTD"
#endif
#define EP_KP_PORT EP_PAR_DATA(KEYPAD_PORT)
#define EP_KP_TRIS EP_PAR_TRIS(KEYPAD_PORT)
#define EP_KP_PINS EP_PAR_PINS(EP_PAR_BANK(KEYPAD_PORT),ep_keypad)

/* XC8 internal call depth 0. Rows are driven low individually via TRIS.
 * External pull-ups hold the columns high. Idle rows are high impedance. */
static void Keypad_Init(void) {
#if EP_PAR_ID(KEYPAD_PORT) == 3
    EP_TRISE.F4 = 0; /* parallel slave port off */
#endif
    EP_KP_TRIS.value = 0xffu;
    EP_KP_PORT.value = 0u;
}

/* XC8 internal call depth 0. Scan upper-nibble columns in row-major order. */
static unsigned char Keypad_Key_Press(void) {
    unsigned char row, mask = 1u;
    for (row = 0; row < 4u; ++row, mask <<= 1) {
        EP_KP_TRIS.value = (unsigned char)~mask;
        Delay_us(5);
        unsigned char columns = (unsigned char)(~EP_KP_PORT.value) & 0xf0u;
        if (columns) {
            unsigned char key = (unsigned char)((row << 2) + 1);
            while (!(columns & 0x10u)) { columns >>= 1; ++key; }
            EP_KP_TRIS.value = 0xffu;
            return key;
        }
    }
    EP_KP_TRIS.value = 0xffu;
    return 0;
}

/* XC8 internal call depth 1. Return the first stable key after all keys release. */
static unsigned char Keypad_Key_Click(void) {
    unsigned char key;
    do {
        do { key = Keypad_Key_Press(); } while (!key);
        Delay_ms(10);
    } while (Keypad_Key_Press() != key);
    do {
        while (Keypad_Key_Press()) { }
        Delay_ms(10);
    } while (Keypad_Key_Press());
    return key;
}

#define Keypad_Init() EP_CHECKED((Keypad_Init)(), EP_KP_PINS)
#define Keypad_Key_Press() EP_CHECKED((Keypad_Key_Press)(), EP_KP_PINS)
#define Keypad_Key_Click() EP_CHECKED((Keypad_Key_Click)(), EP_KP_PINS)
#endif
