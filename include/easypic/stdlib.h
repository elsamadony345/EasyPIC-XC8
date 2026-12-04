/* Integer helpers for PIC projects. SPDX-License-Identifier: MIT */
#ifndef EASYPIC_STDLIB_H
#define EASYPIC_STDLIB_H

#include <stdint.h>

/* Internal call depth 0. */
static int max(int a, int b) { return a > b ? a : b; }

/* Internal call depth 0. */
static int min(int a, int b) { return a < b ? a : b; }

/* Internal call depth 0. The unsigned result wraps to the PIC word width. */
static uint16_t xtoi(const char *text) {
    uint16_t value = 0;
    unsigned char negative;
    while (*text == ' ' || (*text >= '\t' && *text <= '\r')) ++text;
    negative = *text == '-';
    if (negative || *text == '+') ++text;
    while (*text) {
        unsigned char digit = (unsigned char)*text++;
        if (digit >= '0' && digit <= '9') digit -= '0';
        else if (digit >= 'a' && digit <= 'f') digit = (unsigned char)(digit - 'a' + 10);
        else if (digit >= 'A' && digit <= 'F') digit = (unsigned char)(digit - 'A' + 10);
        else break;
        value = (uint16_t)((value << 4) | digit);
    }
    return negative ? (uint16_t)(0u - value) : value;
}
#endif
