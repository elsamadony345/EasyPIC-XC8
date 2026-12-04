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

static void ep_u16_to_str(unsigned int v, unsigned char neg, char *out, unsigned char width) {
    signed char i = (signed char)width;
    out[i] = 0;
    do {
        out[--i] = (char)('0' + (unsigned char)(v % 10u));
        v /= 10u;
    } while (v != 0u && i > 0);
    if (neg && i > 0) out[--i] = '-';
    while (i > 0) out[--i] = ' ';
}

static void ep_u32_to_str(unsigned long v, unsigned char neg, char *out, unsigned char width) {
    signed char i = (signed char)width;
    out[i] = 0;
    do {
        out[--i] = (char)('0' + (unsigned char)(v % 10ul));
        v /= 10ul;
    } while (v != 0ul && i > 0);
    if (neg && i > 0) out[--i] = '-';
    while (i > 0) out[--i] = ' ';
}

static void ByteToStr(unsigned char input, char *output) { ep_u16_to_str(input, 0, output, 3); }
static void WordToStr(unsigned int input, char *output) { ep_u16_to_str(input, 0, output, 5); }
static void ShortToStr(signed char input, char *output) {
    unsigned char neg = (unsigned char)(input < 0);
    ep_u16_to_str(neg ? (unsigned int)(-(int)input) : (unsigned int)input, neg, output, 4);
}
static void IntToStr(int input, char *output) {
    unsigned char neg = (unsigned char)(input < 0);
    /* -(unsigned)x is well defined and handles -32768 */
    ep_u16_to_str(neg ? (unsigned int)(0u - (unsigned int)input) : (unsigned int)input, neg, output, 6);
}
static void LongWordToStr(unsigned long input, char *output) { ep_u32_to_str(input, 0, output, 10); }
static void LongToStr(long input, char *output) {
    unsigned char neg = (unsigned char)(input < 0);
    ep_u32_to_str(neg ? (0ul - (unsigned long)input) : (unsigned long)input, neg, output, 11);
}

static char *Ltrim(char *string) {
    char *src = string, *dst = string;
    while (*src == ' ') src++;
    if (src != dst) { while ((*dst++ = *src++) != 0) { } }
    return string;
}

static unsigned char Dec2Bcd(unsigned char decnum) { return (unsigned char)(((decnum / 10u) << 4) | (decnum % 10u)); }
static unsigned char Bcd2Dec(unsigned char bcdnum) { return (unsigned char)((bcdnum >> 4) * 10u + (bcdnum & 0x0Fu)); }

#endif
