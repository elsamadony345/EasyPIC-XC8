#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"
#include <string.h>

char buffer[24] = "abc";
char source[8] = "by";
volatile int result;
volatile unsigned char offset;
char *volatile position;
void main(void) {
    memset(buffer, 0, sizeof buffer);
    memcpy(buffer, source, 2);
    memmove(buffer + 1, buffer, 3);
    position = memchr(buffer, 'b', 4);
    result = memcmp(buffer, source, 2);
    strcpy(buffer, source);
    strcat(buffer, "!");
    strncat(buffer, source, 1);
    strncpy(buffer + 6, source, 4);
    result = strcmp(buffer, source);
    result = strncmp(buffer, source, 1);
    result = (int)strlen(buffer);
    position = strchr(buffer, 'b');
    position = strrchr(buffer, 'b');
    result = (int)strspn(buffer, "ab");
    result = (int)strcspn(buffer, "ab");
    position = strpbrk(buffer, "ab");
    position = strstr(buffer, source);
    position = strtok(buffer, "!");
    /* XC8 specializes generic pointers. Exercise reads from both RAM and flash. */
    const char *rom = &"amber"[offset & 1u];
    position = memchr(rom, 'b', 4);
    result = memcmp(buffer, rom, 2);
    memcpy(buffer, rom, 3);
    memmove(buffer, rom, 3);
    strcpy(buffer, rom);
    strcat(buffer, rom);
    strncat(buffer, rom, 2);
    strncpy(buffer + 14, rom, 3);
    result = strcmp(rom, buffer);
    result = strncmp(rom, buffer, 2);
    result = (int)strlen(rom);
    position = strchr(rom, 'm');
    position = strrchr(rom, 'm');
    result = (int)strspn(rom, source);
    result = (int)strcspn(rom, source);
    position = strpbrk(rom, source);
    position = strstr(rom, source);
    while (1) { }
}
