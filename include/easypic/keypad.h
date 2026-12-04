/* Passive 4x4 matrix keyboard. SPDX-License-Identifier: MIT */
#ifndef EASYPIC_KEYPAD_H
#define EASYPIC_KEYPAD_H

#ifndef KEYPAD_PORT
#define KEYPAD_PORT PORTD
#endif
#define EP_KP_JOIN_(a, b) a##b
#define EP_KP_JOIN(a, b) EP_KP_JOIN_(a, b)
#define EP_KP_ID_PORTB 1
#define EP_KP_ID_PORTC 2
#define EP_KP_ID_PORTD 3
#define EP_KP_ID_EP_PORTB 1
#define EP_KP_ID_EP_PORTC 2
#define EP_KP_ID_EP_PORTD 3
#define EP_KP_ID EP_KP_JOIN(EP_KP_ID_, KEYPAD_PORT)
#if EP_KP_ID == 1
#define EP_KP_BANK B
#elif EP_KP_ID == 2
#define EP_KP_BANK C
#elif EP_KP_ID == 3
#define EP_KP_BANK D
#else
#error "EasyPIC keypad: KEYPAD_PORT must be PORTB, PORTC or PORTD"
#endif
#define EP_KP_PORT EP_KP_JOIN(EP_PORT, EP_KP_BANK)
#define EP_KP_TRIS EP_KP_JOIN(EP_TRIS, EP_KP_BANK)
#define EP_KP_PINS_(bank) EP_CLAIM(pin_R##bank##0, ep_keypad); EP_CLAIM(pin_R##bank##1, ep_keypad); \
    EP_CLAIM(pin_R##bank##2, ep_keypad); EP_CLAIM(pin_R##bank##3, ep_keypad); \
    EP_CLAIM(pin_R##bank##4, ep_keypad); EP_CLAIM(pin_R##bank##5, ep_keypad); \
    EP_CLAIM(pin_R##bank##6, ep_keypad); EP_CLAIM(pin_R##bank##7, ep_keypad)
#define EP_KP_PINS(bank) EP_KP_PINS_(bank)

/* XC8 internal call depth 0. Rows are driven low individually via TRIS.
 * External pull-ups hold the columns high. Idle rows are high impedance. */
static void Keypad_Init(void) {
#if EP_KP_ID == 3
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

#define Keypad_Init() EP_CHECKED((Keypad_Init)(), EP_KP_PINS(EP_KP_BANK))
#define Keypad_Key_Press() EP_CHECKED((Keypad_Key_Press)(), EP_KP_PINS(EP_KP_BANK))
#define Keypad_Key_Click() EP_CHECKED((Keypad_Key_Click)(), EP_KP_PINS(EP_KP_BANK))
#endif
