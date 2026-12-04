// mikroC PRO for PIC style source. Translated to examples/mikroc_style/main.c by
//   python3 tools/mikroc2xc8.py examples/mikroc_style/app_mikroc.c -o examples/mikroc_style/main.c --xtal 20000000
// Shows the two forms plain C cannot mix: PORTD.F0 = 1 and PORTD = 0xFF.

// LCD module connections
sbit LCD_RS at RB4_bit;
sbit LCD_EN at RB5_bit;
sbit LCD_D4 at RB0_bit;
sbit LCD_D5 at RB1_bit;
sbit LCD_D6 at RB2_bit;
sbit LCD_D7 at RB3_bit;

sbit LCD_RS_Direction at TRISB4_bit;
sbit LCD_EN_Direction at TRISB5_bit;
sbit LCD_D4_Direction at TRISB0_bit;
sbit LCD_D5_Direction at TRISB1_bit;
sbit LCD_D6_Direction at TRISB2_bit;
sbit LCD_D7_Direction at TRISB3_bit;
// End LCD module connections

sbit LED at PORTD.B7;

unsigned short i;          // 8-bit in mikroC

void main() {
    TRISD = 0x00;          // whole port...
    PORTD = 0xFF;
    PORTD.F0 = 0;          // ...and single bits, same file
    TRISD.F7 = 0;

    Lcd_Init();
    Lcd_Cmd(_LCD_CLEAR);
    Lcd_Cmd(_LCD_CURSOR_OFF);
    Lcd_Out(1, 1, "mikroC style");

    while (1) {
        for (i = 0; i < 7; i++) {
            PORTD.F7 = !PORTD.F7;
            LED = PORTD.F7;
            Delay_ms(250);
        }
        PORTD = 0x0F;
    }
}
