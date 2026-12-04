/* EasyPIC-XC8: HD44780 character LCD, 4-bit mode, R/W tied to GND.
 * SPDX-License-Identifier: MIT    Original implementation from the HD44780 datasheet.
 *
 *     Lcd_Init();
 *     Lcd_Cmd(_LCD_CURSOR_OFF);
 *     Lcd_Out(1, 1, "Hello");        // row 1..4, column 1..40
 *     Lcd_Out_Cp(" world");          // at the current cursor position
 *
 * Pins - default is the mikroC EasyPIC wiring. To change it, define ALL TWELVE names
 * before #include "EasyPIC.h" (this is the XC8 version of mikroC's `sbit ... at` block):
 *
 *     #define LCD_RS  RB4_bit        #define LCD_RS_Direction  TRISB4_bit
 *     #define LCD_EN  RB5_bit        #define LCD_EN_Direction  TRISB5_bit
 *     #define LCD_D4  RB0_bit        #define LCD_D4_Direction  TRISB0_bit
 *     #define LCD_D5  RB1_bit        #define LCD_D5_Direction  TRISB1_bit
 *     #define LCD_D6  RB2_bit        #define LCD_D6_Direction  TRISB2_bit
 *     #define LCD_D7  RB3_bit        #define LCD_D7_Direction  TRISB3_bit
 *
 * Optional: LCD_RW / LCD_RW_Direction (driven low) if R/W is wired to a pin instead of GND.
 *           LCD_COLUMNS (default 16) - sets the start address of rows 3 and 4.
 * No busy-flag reads: every command waits the datasheet worst case (2 ms clear/home,
 * 50 us others), so a missing or disconnected LCD never hangs the program.
 * Note: with RS/EN/D4-D7 on PORTB you cannot also use those PORTB pins for LEDs.  */
#ifndef EASYPIC_LCD_H
#define EASYPIC_LCD_H

#if defined(LCD_RS) || defined(LCD_EN) || defined(LCD_D4) || \
    defined(LCD_D5) || defined(LCD_D6) || defined(LCD_D7) || \
    defined(LCD_RS_Direction) || defined(LCD_EN_Direction) || defined(LCD_D4_Direction) || \
    defined(LCD_D5_Direction) || defined(LCD_D6_Direction) || defined(LCD_D7_Direction)
#if !defined(LCD_RS) || !defined(LCD_EN) || !defined(LCD_D4) || \
    !defined(LCD_D5) || !defined(LCD_D6) || !defined(LCD_D7) || \
    !defined(LCD_RS_Direction) || !defined(LCD_EN_Direction) || !defined(LCD_D4_Direction) || \
    !defined(LCD_D5_Direction) || !defined(LCD_D6_Direction) || !defined(LCD_D7_Direction)
#error "EasyPIC LCD: define all six data/control pins and their directions"
#endif
#else
  #define LCD_RS RB4_bit
  #define LCD_EN RB5_bit
  #define LCD_D4 RB0_bit
  #define LCD_D5 RB1_bit
  #define LCD_D6 RB2_bit
  #define LCD_D7 RB3_bit
  #define LCD_RS_Direction TRISB4_bit
  #define LCD_EN_Direction TRISB5_bit
  #define LCD_D4_Direction TRISB0_bit
  #define LCD_D5_Direction TRISB1_bit
  #define LCD_D6_Direction TRISB2_bit
  #define LCD_D7_Direction TRISB3_bit
#endif
#if defined(LCD_RW) != defined(LCD_RW_Direction)
#error "EasyPIC LCD: LCD_RW requires the matching direction"
#endif

#ifndef LCD_COLUMNS
#define LCD_COLUMNS 16
#endif

/* Lcd_Cmd() codes - mikroC names, standard HD44780 instruction values */
#define _LCD_FIRST_ROW          0x80
#define _LCD_SECOND_ROW         0xC0
#define _LCD_THIRD_ROW          (0x80 + LCD_COLUMNS)
#define _LCD_FOURTH_ROW         (0xC0 + LCD_COLUMNS)
#define _LCD_CLEAR              0x01
#define _LCD_RETURN_HOME        0x02
#define _LCD_CURSOR_OFF         0x0C
#define _LCD_UNDERLINE_ON       0x0E
#define _LCD_BLINK_CURSOR_ON    0x0F
#define _LCD_MOVE_CURSOR_LEFT   0x10
#define _LCD_MOVE_CURSOR_RIGHT  0x14
#define _LCD_TURN_ON            0x0C
#define _LCD_TURN_OFF           0x08
#define _LCD_SHIFT_LEFT         0x18
#define _LCD_SHIFT_RIGHT        0x1C

static void ep_lcd_nibble(unsigned char n) {
    LCD_D4 = (n & 0x01u) ? 1 : 0;
    LCD_D5 = (n & 0x02u) ? 1 : 0;
    LCD_D6 = (n & 0x04u) ? 1 : 0;
    LCD_D7 = (n & 0x08u) ? 1 : 0;
    LCD_EN = 1;            /* E high >= 450 ns */
    __delay_us(1);
    LCD_EN = 0;            /* data latched on the falling edge */
    __delay_us(1);
}

static void ep_lcd_byte(unsigned char rs, unsigned char b) {
    LCD_RS = rs ? 1 : 0;
    ep_lcd_nibble((unsigned char)(b >> 4));
    ep_lcd_nibble((unsigned char)(b & 0x0Fu));
}

static void Lcd_Cmd(unsigned char out_char) {
    ep_lcd_byte(0, out_char);
    if (out_char == _LCD_CLEAR || out_char == _LCD_RETURN_HOME) __delay_ms(2);
    else __delay_us(50);
}

static void Lcd_Chr_Cp(char out_char) {
    ep_lcd_byte(1, (unsigned char)out_char);
    __delay_us(50);
}

static void Lcd_Init(void) {
    LCD_RS_Direction = 0; LCD_EN_Direction = 0;
    LCD_D4_Direction = 0; LCD_D5_Direction = 0; LCD_D6_Direction = 0; LCD_D7_Direction = 0;
#ifdef LCD_RW
    LCD_RW_Direction = 0; LCD_RW = 0;
#endif
    LCD_RS = 0; LCD_EN = 0;
    __delay_ms(50);                     /* > 40 ms after VDD rises to 2.7 V */
    ep_lcd_nibble(0x03); __delay_ms(5); /* "function set 8-bit" x3: reset by instruction */
    ep_lcd_nibble(0x03); __delay_us(150);
    ep_lcd_nibble(0x03); __delay_us(150);
    ep_lcd_nibble(0x02); __delay_us(150); /* now in 4-bit mode */
    Lcd_Cmd(0x28);                      /* 4-bit, 2 lines, 5x8 font */
    Lcd_Cmd(_LCD_TURN_OFF);
    Lcd_Cmd(_LCD_CLEAR);
    Lcd_Cmd(0x06);                      /* entry mode: increment, no shift */
    Lcd_Cmd(_LCD_TURN_ON);              /* display on, cursor off */
}

static void ep_lcd_goto(unsigned char row, unsigned char column) {
    unsigned char a;
    switch (row) {
        case 2:  a = _LCD_SECOND_ROW; break;
        case 3:  a = _LCD_THIRD_ROW;  break;
        case 4:  a = _LCD_FOURTH_ROW; break;
        default: a = _LCD_FIRST_ROW;  break;
    }
    if (column > 0u) column--;
    Lcd_Cmd((unsigned char)(a + column));
}

static void Lcd_Out_Cp(const char *text) {
    while (*text) Lcd_Chr_Cp(*text++);
}

static void Lcd_Out(unsigned char row, unsigned char column, const char *text) {
    ep_lcd_goto(row, column);
    Lcd_Out_Cp(text);
}

static void Lcd_Chr(unsigned char row, unsigned char column, char out_char) {
    ep_lcd_goto(row, column);
    Lcd_Chr_Cp(out_char);
}

/* EasyPIC extension: define custom character `location` (0..7) from 8 row patterns
 * (5 low bits used). Print it with Lcd_Chr_Cp(location). Cursor returns to row 1, col 1. */
static void Lcd_Custom_Char(unsigned char location, const unsigned char *pattern) {
    unsigned char i;
    Lcd_Cmd((unsigned char)(0x40u | ((location & 7u) << 3)));
    for (i = 0; i < 8u; i++) Lcd_Chr_Cp((char)(pattern[i] & 0x1Fu));
    Lcd_Cmd(_LCD_FIRST_ROW);
}

#ifdef LCD_RW
#define EP_LCD_RW_CLAIM EP_PIN_CLAIM(LCD_RW, ep_lcd_rw)
#else
#define EP_LCD_RW_CLAIM
#endif
#define EP_LCD_RESOURCES \
    EP_PIN_CLAIM(LCD_RS, ep_lcd_rs); EP_PIN_CLAIM(LCD_EN, ep_lcd_en); \
    EP_PIN_CLAIM(LCD_D4, ep_lcd_d4); EP_PIN_CLAIM(LCD_D5, ep_lcd_d5); \
    EP_PIN_CLAIM(LCD_D6, ep_lcd_d6); EP_PIN_CLAIM(LCD_D7, ep_lcd_d7); EP_LCD_RW_CLAIM
#define Lcd_Init() EP_CHECKED((Lcd_Init)(), EP_LCD_RESOURCES)
#define Lcd_Cmd(cmd) EP_CHECKED((Lcd_Cmd)(cmd), EP_LCD_RESOURCES)
#define Lcd_Out(row, col, text) EP_CHECKED((Lcd_Out)(row, col, text), EP_LCD_RESOURCES)
#define Lcd_Out_Cp(text) EP_CHECKED((Lcd_Out_Cp)(text), EP_LCD_RESOURCES)
#define Lcd_Chr(row, col, ch) EP_CHECKED((Lcd_Chr)(row, col, ch), EP_LCD_RESOURCES)
#define Lcd_Chr_Cp(ch) EP_CHECKED((Lcd_Chr_Cp)(ch), EP_LCD_RESOURCES)
#define Lcd_Custom_Char(loc, pattern) EP_CHECKED((Lcd_Custom_Char)(loc, pattern), EP_LCD_RESOURCES)

#endif
