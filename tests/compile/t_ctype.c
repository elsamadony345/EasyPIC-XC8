#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
#include <ctype.h>

volatile unsigned char input;
volatile int output;

void main(void) {
    int ch = input;
    output = isalnum(ch) + isalpha(ch) + iscntrl(ch) + isdigit(ch)
           + isgraph(ch) + isprint(ch) + islower(ch) + ispunct(ch) + isspace(ch)
           + isupper(ch) + isxdigit(ch) + tolower(ch) + toupper(ch);
    while (1) { }
}
