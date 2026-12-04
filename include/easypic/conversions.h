/* EasyPIC-XC8: number -> text (mikroC Conversions library names and output widths).
 * SPDX-License-Identifier: MIT
 *
 * Output is RIGHT-justified and padded with spaces, like mikroC, so values do not
 * jump around on an LCD. Buffer sizes (include the terminating 0):
 *   ByteToStr  unsigned char  char txt[4]     "  7"
 *   ShortToStr signed char    char txt[5]     " -12"
 *   WordToStr  unsigned int   char txt[6]     "65535"
 *   IntToStr   int            char txt[7]     "  -300"
 *   LongToStr  long           char txt[12]
 *   LongWordToStr unsigned long char txt[11]
 * Ltrim(txt) removes the leading spaces in place and returns txt.  */
#ifndef EASYPIC_CONVERSIONS_H
#define EASYPIC_CONVERSIONS_H

#include <stdint.h>

static void ep_u16_to_str(unsigned int v, unsigned char neg, char *out, unsigned char width, char pad) {
    signed char i = (signed char)width;
    out[i] = 0;
    do {
        out[--i] = (char)('0' + (unsigned char)(v % 10u));
        v /= 10u;
    } while (v != 0u && i > 0);
    if (neg && pad == ' ' && i > 0) out[--i] = '-';
    while (i > 0) out[--i] = pad;
    if (neg && pad == '0') out[0] = '-';
}

static void ep_u32_to_str(unsigned long v, unsigned char neg, char *out, unsigned char width, char pad) {
    signed char i = (signed char)width;
    out[i] = 0;
    do {
        out[--i] = (char)('0' + (unsigned char)(v % 10ul));
        v /= 10ul;
    } while (v != 0ul && i > 0);
    if (neg && pad == ' ' && i > 0) out[--i] = '-';
    while (i > 0) out[--i] = pad;
    if (neg && pad == '0') out[0] = '-';
}

/* XC8 internal call depth: 2. */
static void ByteToStr(unsigned char input, char *output) { ep_u16_to_str(input, 0, output, 3, ' '); }
/* XC8 internal call depth: 2. */
static void WordToStr(unsigned int input, char *output) { ep_u16_to_str(input, 0, output, 5, ' '); }
/* XC8 internal call depth: 2. */
static void ShortToStr(signed char input, char *output) {
    unsigned char neg = (unsigned char)(input < 0);
    ep_u16_to_str(neg ? (unsigned int)(-(int)input) : (unsigned int)input, neg, output, 4, ' ');
}
/* XC8 internal call depth: 2. */
static void IntToStr(int input, char *output) {
    unsigned char neg = (unsigned char)(input < 0);
    /* -(unsigned)x is well defined and handles -32768 */
    ep_u16_to_str(neg ? (unsigned int)(0u - (unsigned int)input) : (unsigned int)input, neg, output, 6, ' ');
}
/* XC8 internal call depth: 2. */
static void LongWordToStr(unsigned long input, char *output) { ep_u32_to_str(input, 0, output, 10, ' '); }
/* XC8 internal call depth: 2. */
static void LongToStr(long input, char *output) {
    unsigned char neg = (unsigned char)(input < 0);
    ep_u32_to_str(neg ? (0ul - (unsigned long)input) : (unsigned long)input, neg, output, 11, ' ');
}

/* XC8 internal call depth: 0. */
static char *Ltrim(char *string) {
    char *src = string, *dst = string;
    while (*src == ' ') src++;
    if (src != dst) { while ((*dst++ = *src++) != 0) { } }
    return string;
}

/* XC8 internal call depth: 1. */
static unsigned char Dec2Bcd(unsigned char decnum) { return (unsigned char)(((decnum / 10u) << 4) | (decnum % 10u)); }
/* XC8 internal call depth: 1. */
static unsigned char Bcd2Dec(unsigned char bcdnum) { return (unsigned char)((bcdnum >> 4) * 10u + (bcdnum & 0x0Fu)); }


/* XC8 internal call depth: 2. */
static void WordToStrWithZeros(unsigned int input, char *output) {
    ep_u16_to_str(input, 0, output, 5, '0');
}
/* XC8 internal call depth: 2. */
static void IntToStrWithZeros(int input, char *output) {
    unsigned char neg = input < 0;
    ep_u16_to_str(neg ? (unsigned int)(0u - (unsigned int)input) : (unsigned int)input,
                  neg, output, 6, '0');
}
/* XC8 internal call depth: 2. */
static void LongWordToStrWithZeros(unsigned long input, char *output) {
    ep_u32_to_str(input, 0, output, 10, '0');
}
/* XC8 internal call depth: 2. */
static void LongIntToStrWithZeros(long input, char *output) {
    unsigned char neg = input < 0;
    ep_u32_to_str(neg ? 0ul - (unsigned long)input : (unsigned long)input, neg, output, 11, '0');
}
#define LongToStrWithZeros LongIntToStrWithZeros

static void ep_hex(uint32_t input, char *output, unsigned char width) {
    output[width] = 0;
    do {
        unsigned char nibble = (unsigned char)(input & 15u);
        output[--width] = (char)(nibble < 10u ? '0' + nibble : 'A' + nibble - 10);
        input >>= 4;
    } while (width);
}
/* XC8 internal call depth: 1. */
static void ByteToHex(unsigned char input, char *out) { ep_hex(input, out, 2); }
/* XC8 internal call depth: 1. */
static void ShortToHex(signed char input, char *out) { ep_hex((uint8_t)input, out, 2); }
/* XC8 internal call depth: 1. */
static void WordToHex(unsigned int input, char *out) { ep_hex(input, out, 4); }
/* XC8 internal call depth: 1. */
static void IntToHex(int input, char *out) { ep_hex((uint16_t)input, out, 4); }
/* XC8 internal call depth: 1. */
static void LongWordToHex(unsigned long input, char *out) { ep_hex((uint32_t)input, out, 8); }
/* XC8 internal call depth: 1. */
static void LongIntToHex(long input, char *out) { ep_hex((uint32_t)input, out, 8); }

/* XC8 internal call depth: 0. */
static char *Rtrim(char *text) {
    char *end = text;
    while (*end) ++end;
    while (end > text && end[-1] == ' ') --end;
    *end = 0;
    return text;
}

static uint16_t ep_parse_word(const char *text) {
    uint16_t value = 0;
    unsigned char neg;
    while (*text == ' ' || (*text >= '\t' && *text <= '\r')) ++text;
    neg = *text == '-';
    if (neg || *text == '+') ++text;
    while (*text >= '0' && *text <= '9') {
        value = (uint16_t)(value * 10u + (unsigned char)(*text++ - '0'));
    }
    return neg ? (uint16_t)(0u - value) : value;
}
/* XC8 internal call depth: 2. */
static unsigned int StrToWord(const char *text) { return ep_parse_word(text); }
/* XC8 internal call depth: 2. */
static int StrToInt(const char *text) { return (int16_t)ep_parse_word(text); }

/* XC8 internal call depth: 1. */
static unsigned int Dec2Bcd16(unsigned int value) {
    unsigned char i;
    unsigned int result = 0;
    for (i = 0; i < 4; ++i) {
        result = (unsigned int)((result >> 4) | ((unsigned int)(value % 10u) << 12));
        value /= 10u;
    }
    return result;
}
/* XC8 internal call depth: 1. */
static unsigned int Bcd2Dec16(unsigned int bcd) {
    unsigned char i;
    unsigned int result = 0;
    for (i = 0; i < 4; ++i) {
        result = (unsigned int)(result * 10u + ((bcd >> 12) & 15u));
        bcd = (unsigned int)(bcd << 4);
    }
    return result;
}

/* Original binary32 conversion. The exact positive magnitude is an integer
 * times 10^-scale. Base-100 pairs fit inside one RAM bank even at 2^-149. */
/* XC8 internal call depth: 1. */
static unsigned char FloatToStr(float input, void *destination) {
    char *out = (char *)destination;
    union { float f; uint32_t u; } bits;
    unsigned char pairs[56], digits[7];
    unsigned char length = 0, kept = 0, i, top, carry, negative;
    int exponent, scale, decimal_exponent;
    uint32_t mantissa;

    bits.f = input;
    negative = (unsigned char)(bits.u >> 31);
    exponent = (int)((bits.u >> 23) & 255u);
    mantissa = bits.u & UINT32_C(0x007fffff);
    if (exponent == 255) {
        if (mantissa) {
            *out++ = 'N'; *out++ = 'a'; *out++ = 'N'; *out = 0;
            return 3;
        }
        if (negative) *out++ = '-';
        *out++ = 'I'; *out++ = 'N'; *out++ = 'F'; *out = 0;
        return negative ? 2u : 1u;
    }
    if (negative) *out++ = '-';
    if (!exponent && !mantissa) { *out++ = '0'; *out = 0; return 0; }
    if (exponent) {
        mantissa |= UINT32_C(0x00800000);
        exponent -= 150;
    } else exponent = -149;
    do {
        pairs[length++] = (unsigned char)(mantissa % 100ul);
        mantissa /= 100ul;
    } while (mantissa);
    scale = exponent < 0 ? -exponent : 0;
    while (exponent) {
        carry = 0;
        for (i = 0; i < length; ++i) {
            unsigned int part = pairs[i];
            part = exponent > 0 ? (part << 1) : ((part << 2) + part);
            part += carry;
            carry = 0;
            while (part >= 100u) { part -= 100u; ++carry; }
            pairs[i] = (unsigned char)part;
        }
        if (carry) pairs[length++] = carry;
        if (exponent > 0) --exponent; else ++exponent;
    }
    top = pairs[length-1u];
    decimal_exponent = 2 * (int)length - (top >= 10u ? 1 : 2) - scale;
    if (top < 10u) { digits[kept++] = top; --length; }
    while (length && kept < 7u) {
        top = pairs[--length];
        digits[kept++] = (unsigned char)(top / 10u);
        if (kept < 7u) digits[kept++] = (unsigned char)(top % 10u);
    }
    while (kept > 1u && !digits[kept-1u]) --kept;
    if (decimal_exponent < -4 || decimal_exponent >= 7) {
        unsigned char magnitude = (unsigned char)(decimal_exponent < 0 ? -decimal_exponent : decimal_exponent);
        *out++ = (char)('0' + digits[0]);
        if (kept > 1u) *out++ = '.';
        for (i = 1; i < kept; ++i) *out++ = (char)('0' + digits[i]);
        *out++ = 'e';
        if (decimal_exponent < 0) *out++ = '-';
        if (magnitude >= 10u) *out++ = (char)('0' + magnitude / 10u);
        *out++ = (char)('0' + magnitude % 10u);
    } else if (decimal_exponent < 0) {
        *out++ = '0'; *out++ = '.';
        while (++decimal_exponent < 0) *out++ = '0';
        for (i = 0; i < kept; ++i) *out++ = (char)('0' + digits[i]);
    } else {
        for (i = 0; i <= (unsigned char)decimal_exponent || i < kept; ++i) {
            if (i == decimal_exponent + 1) *out++ = '.';
            *out++ = i < kept ? (char)('0' + digits[i]) : '0';
        }
    }
    *out = 0;
    return 0;
}

#endif
