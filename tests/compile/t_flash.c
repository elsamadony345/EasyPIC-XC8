#define _XTAL_FREQ 20000000UL
#define EASYPIC_FLASH_FIRST_WORD 0x1ff8u
#define EASYPIC_FLASH_END_WORD 0x2000u
#include "EasyPIC.h"
static const uint16_t rom_words[] = {1,2,3,4};
static uint16_t ram_words[4];
volatile uint16_t address = EASYPIC_FLASH_FIRST_WORD;
void main(void) {
    FLASH_Write(address, rom_words);
    ram_words[0] = FLASH_Read(address);
    FLASH_Write(address + 4u, ram_words);
    while (1) { }
}
