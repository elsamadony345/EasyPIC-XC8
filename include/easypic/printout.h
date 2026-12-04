/* Integer PrintOut with a character sink. SPDX-License-Identifier: MIT */
#ifndef EASYPIC_PRINTOUT_H
#define EASYPIC_PRINTOUT_H
#include <stdarg.h>
/* A concrete sink also gives XC8 a valid callback target in translation
 * units that never call PrintOut. */
static void ep_print_discard(char byte) { (void)byte; __nop(); }
/* Internal depth 1 to an arithmetic helper or the callback entry. The
 * UART example's callback adds one more call to UART1_Write. */
static void PrintOut(void (*emit)(char),const char *format,...) {
    if (!format) return;
    if (!emit) emit=ep_print_discard;
    va_list args;
    va_start(args,format);
#define EP_FORMAT_CHAR(ch) (emit((char)(ch)))
#include "detail/integer_format.inc"
#undef EP_FORMAT_CHAR
    va_end(args);
}
#endif
