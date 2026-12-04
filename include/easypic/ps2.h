/* PS/2 keyboard, scan set 2, US layout. SPDX-License-Identifier: MIT */
#ifndef EASYPIC_PS2_H
#define EASYPIC_PS2_H
#if defined(PS2_Data) || defined(PS2_Clock) || defined(PS2_Data_Direction) || defined(PS2_Clock_Direction)
#if !defined(PS2_Data) || !defined(PS2_Clock) || !defined(PS2_Data_Direction) || !defined(PS2_Clock_Direction)
#error "EasyPIC PS2: define both signal pins and both direction pins"
#endif
#else
#define PS2_Data EP_PORTD.F0
#define PS2_Clock EP_PORTD.F1
#define PS2_Data_Direction EP_TRISD.F0
#define PS2_Clock_Direction EP_TRISD.F1
#endif
#define EP_PS2_CLAIMS EP_PIN_CLAIM(PS2_Data, ep_ps2_data); EP_PIN_CLAIM(PS2_Clock, ep_ps2_clock)
static unsigned char ep_ps2_ext, ep_ps2_break, ep_ps2_pause, ep_ps2_shift;
static unsigned char ep_ps2_locks, ep_ps2_lock_down;

/* XC8 internal call depth 0. A keyboard powers up in scan set 2. */
static void Ps2_Config(void) {
    PS2_Data_Direction = 1;
    PS2_Clock_Direction = 1;
    ep_ps2_ext = ep_ps2_break = ep_ps2_pause = ep_ps2_shift = 0;
    ep_ps2_locks = ep_ps2_lock_down = 0;
}

/* Return 2 on timeout. Sample on the falling edge, then await clock release. */
static unsigned char ep_ps2_bit(void) {
    unsigned char left = 200;
    while (PS2_Clock) { if (!--left) return 2; Delay_us(1); }
    unsigned char bit_value = PS2_Data != 0;
    left = 200;
    while (!PS2_Clock) { if (!--left) return 2; Delay_us(1); }
    return bit_value;
}

/* Scan-set-2 code indexed US unshifted and shifted ASCII. */
static const unsigned char ep_ps2_ascii[] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x60, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x71, 0x31, 0x00,
    0x00, 0x00, 0x7a, 0x73, 0x61, 0x77, 0x32, 0x00, 0x00, 0x63, 0x78, 0x64,
    0x65, 0x34, 0x33, 0x00, 0x00, 0x20, 0x76, 0x66, 0x74, 0x72, 0x35, 0x00,
    0x00, 0x6e, 0x62, 0x68, 0x67, 0x79, 0x36, 0x00, 0x00, 0x00, 0x6d, 0x6a,
    0x75, 0x37, 0x38, 0x00, 0x00, 0x2c, 0x6b, 0x69, 0x6f, 0x30, 0x39, 0x00,
    0x00, 0x2e, 0x2f, 0x6c, 0x3b, 0x70, 0x2d, 0x00, 0x00, 0x00, 0x27, 0x00,
    0x5b, 0x3d, 0x00, 0x00, 0x00, 0x00, 0x00, 0x5d, 0x00, 0x5c, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x31, 0x00, 0x34,
    0x37, 0x00, 0x00, 0x00, 0x30, 0x2e, 0x32, 0x35, 0x36, 0x38, 0x00, 0x00,
    0x00, 0x2b, 0x33, 0x2d, 0x2a, 0x39
};
static const unsigned char ep_ps2_upper[] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x7e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x21, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x24, 0x23, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x25, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x5e, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x26, 0x2a, 0x00, 0x00, 0x3c, 0x00, 0x00, 0x00, 0x29, 0x28, 0x00,
    0x00, 0x3e, 0x3f, 0x00, 0x3a, 0x00, 0x5f, 0x00, 0x00, 0x00, 0x22, 0x00,
    0x7b, 0x2b, 0x00, 0x00, 0x00, 0x00, 0x00, 0x7d, 0x00, 0x7c
};

/* Values 1..35 are the PIC special key codes. Printable ASCII starts at 32,
 * so the regular table is separate from the special-key lookup. */
static unsigned char ep_ps2_special(unsigned char code, unsigned char extended) {
    if (extended) {
        switch (code) {
        case 0x11: return 22; case 0x14: return 20; case 0x1f: case 0x27: return 19;
        case 0x5a: return 13; case 0x69: return 26; case 0x6b: return 30;
        case 0x6c: return 27; case 0x70: return 17; case 0x71: return 18;
        case 0x72: return 33; case 0x74: return 31; case 0x75: return 32;
        case 0x7a: return 15; case 0x7c: return 23; case 0x7d: return 14;
        default: return 0;
        }
    }
    switch (code) {
    case 0x05: return 1; case 0x06: return 2; case 0x04: return 3; case 0x0c: return 4;
    case 0x03: return 5; case 0x0b: return 6; case 0x83: return 7; case 0x0a: return 8;
    case 0x01: return 9; case 0x09: return 10; case 0x78: return 11; case 0x07: return 12;
    case 0x5a: return 13; case 0x66: return 16; case 0x14: return 20;
    case 0x12: case 0x59: return 21; case 0x11: return 22; case 0x58: return 25;
    case 0x7e: return 28; case 0x77: return 29; case 0x76: return 34; case 0x0d: return 35;
    default: return 0;
    }
}
static unsigned char ep_ps2_decode(unsigned char code, unsigned char *value,
                                   unsigned char *special, unsigned char *pressed) {
    static const unsigned char pause_seq[] = {0x14,0x77,0xe1,0xf0,0x14,0xf0,0x77};
    if (ep_ps2_pause) {
        if (code != pause_seq[ep_ps2_pause - 1u]) { ep_ps2_pause = 0; return 0; }
        if (++ep_ps2_pause != 8u) return 0;
        ep_ps2_pause = 0; *value = 24; *special = *pressed = 1; return 1;
    }
    if (code == 0xe1u) { ep_ps2_break = ep_ps2_ext = 0; ep_ps2_pause = 1; return 0; }
    if (code == 0xe0u) { ep_ps2_ext = 1; return 0; }
    if (code == 0xf0u) { ep_ps2_break = 1; return 0; }
    unsigned char ext = ep_ps2_ext, down = !ep_ps2_break;
    ep_ps2_break = ep_ps2_ext = 0;
    unsigned char key = ep_ps2_special(code, ext);
    unsigned char is_special = key != 0;
    if (key == 21u) {
        unsigned char side = code == 0x12u ? 1u : 2u;
        if (down) ep_ps2_shift |= side; else ep_ps2_shift &= (unsigned char)~side;
    } else if (key == 25u || key == 29u) {
        unsigned char lock = key == 25u ? 1u : 2u;
        if (!down) ep_ps2_lock_down &= (unsigned char)~lock;
        else if (!(ep_ps2_lock_down & lock)) {
            ep_ps2_lock_down |= lock;
            ep_ps2_locks ^= lock;
        }
    } else if (!key && ext) {
        if (code == 0x4au) key = '/'; /* keypad divide */
    } else if (!key && code < sizeof ep_ps2_ascii) {
        key = ep_ps2_ascii[code];
        if (key >= 'a' && key <= 'z') {
            if ((ep_ps2_shift != 0) != ((ep_ps2_locks & 1u) != 0)) key -= 32u;
        } else if (code >= 0x69u && !(ep_ps2_locks & 2u) && key != '+' && key != '-' && key != '*') {
            key = ep_ps2_special(code, 1);
            is_special = key != 0;
        } else if (ep_ps2_shift && code < sizeof ep_ps2_upper && ep_ps2_upper[code]) {
            key = ep_ps2_upper[code];
        }
    }
    if (!key) return 0;
    *value = key; *special = is_special; *pressed = down; return 1;
}

/* XC8 internal call depth: 2. Return 1 for a completed key event. */
static unsigned char Ps2_Key_Read(unsigned char *value, unsigned char *special, unsigned char *pressed) {
    if (PS2_Data && PS2_Clock) return 0;
    unsigned char code = 0, parity = 0, index;
    if (ep_ps2_bit() == 0) {
        for (index = 0; index < 8u; ++index) {
            unsigned char bit_value = ep_ps2_bit();
            if (bit_value > 1u) break;
            code >>= 1;
            if (bit_value) { code |= 0x80u; parity ^= 1u; }
        }
        if (index == 8u && ep_ps2_bit() == (unsigned char)(parity ^ 1u) && ep_ps2_bit() == 1u)
            return ep_ps2_decode(code, value, special, pressed);
    }
    ep_ps2_ext = ep_ps2_break = ep_ps2_pause = 0;
    return 0;
}
#define Ps2_Config() EP_CHECKED((Ps2_Config)(), EP_PS2_CLAIMS)
#define Ps2_Key_Read(v,s,p) EP_CHECKED((Ps2_Key_Read)((v),(s),(p)), EP_PS2_CLAIMS)
#endif
