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
#define EP_FORMAT_CHAR(ch) (out[length++] = (ch))
#include "detail/integer_format.inc"
#undef EP_FORMAT_CHAR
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
