/* EasyPIC integer formatter, single translation unit. SPDX-License-Identifier: MIT */
#ifndef EASYPIC_SPRINT_H
#define EASYPIC_SPRINT_H

#include <stdio.h>
#include <stdarg.h>

/* XC8 internal call depth: 1 (integer arithmetic helper). The caller supplies space
 * for the formatted result plus one terminator, as with C sprintf. */
static int ep_sprint(char *out, const char *format, ...) {
    va_list args;
    unsigned int length = 0;
    va_start(args, format);
    while (*format) {
        const char *start = format++;
        unsigned int width = 0, size = 0;
        unsigned char zero, extended, sign = 0;
        char code;
        if (*start != '%') { out[length++] = *start; continue; }
        if (*format == '%') { out[length++] = *format++; continue; }
        zero = *format == '0';
        while (*format >= '0' && *format <= '9') {
            width = (unsigned int)(width * 10u + (unsigned char)(*format++ - '0'));
        }
        extended = *format == 'l';
        if (extended) ++format;
        code = *format;
        if (code) ++format;
        if (!extended && (code == 's' || code == 'c')) {
            const char *text;
            char ch;
            if (code == 'c') {
                ch = (char)va_arg(args, int);
                text = &ch;
                size = 1;
            } else {
                text = va_arg(args, const char *);
                while (text[size]) ++size;
            }
            while (width > size) { out[length++] = ' '; --width; }
            while (size) { out[length++] = *text++; --size; }
        } else if (code == 'u' || code == 'd' || (!extended && (code == 'x' || code == 'X'))) {
            uint32_t magnitude;
            char digits[10];
            if (code == 'd') {
                int32_t value;
                if (extended) value = (int32_t)va_arg(args, long);
                else value = (int16_t)va_arg(args, int);
                sign = value < 0;
                magnitude = sign ? (uint32_t)(0u - (uint32_t)value) : (uint32_t)value;
            } else if (extended) magnitude = (uint32_t)va_arg(args, unsigned long);
            else magnitude = (uint16_t)va_arg(args, unsigned int);
            do {
                unsigned char digit;
                if (code == 'x' || code == 'X') {
                    digit = (unsigned char)(magnitude & 15u);
                    magnitude >>= 4;
                } else {
                    digit = (unsigned char)(magnitude % 10u);
                    magnitude /= 10u;
                }
                digits[size++] = digit < 10u ? (char)('0' + digit)
                    : (char)((code == 'x' ? 'a' : 'A') + digit - 10);
            } while (magnitude);
            if (sign && zero) out[length++] = '-';
            while (width > size + sign) { out[length++] = zero ? '0' : ' '; --width; }
            if (sign && !zero) out[length++] = '-';
            while (size) out[length++] = digits[--size];
        } else {
            while (start != format) out[length++] = *start++;
        }
    }
    va_end(args);
    out[length] = 0;
    return (int)length;
}

/* Include stdio above so either user include order preserves its declarations. */
#undef sprintf
#define sprintf ep_sprint
#define sprinti ep_sprint
#define sprintl ep_sprint
#endif
