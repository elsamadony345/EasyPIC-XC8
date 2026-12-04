# Getting started

## The three rules

1. `#define _XTAL_FREQ <Hz>` **before** `#include "EasyPIC.h"`. It is required: delays,
   UART baud rate, PWM frequency and the oscillator config bit are all computed from it.
2. Use EasyPIC from **one `.c` file** (the one with `main`). The functions are `static`
   (that is what makes "unused functions cost nothing" work); a second file that also
   includes EasyPIC.h gets its own copy and must add `#define EASYPIC_NO_CONFIG`.
3. Configure pins (LCD, motor) with `#define`s **above** the include, the way mikroC uses
   an `sbit ... at` block.

For flash-constrained builds, define `EASYPIC_CORE_ONLY` above `EasyPIC.h`.
This loads device definitions, configuration, resource checks, delays and GPIO.
Include the headers for your peripherals next, followed by their device drivers.
For example, include `easypic/uart.h` then `easypic/r307.h` for a fingerprint
reader. This excludes lookup tables that XC8 can retain from unrelated modules.

## Pin and port access

```c
TRISB = 0x00;            /* whole port: plain XC8, unchanged                */
PORTB = 0x01;
PORTB <<= 1;
RB1_bit = 1;             /* one pin: exact mikroC sbit name                 */
TRISB1_bit = 0;
PORTB_F1 = 1;            /* one bit of any SFR: close to mikroC PORTB.F1    */
if (RB0_bit == 0) { }    /* read a pin                                      */
```

Want literally `PORTB.F1 = 1;`? Two options, see [mikroc-compatibility.md](mikroc-compatibility.md):
* `#define EASYPIC_DOT_SYNTAX` - dot syntax works; whole byte becomes `PORTB.value`.
* `tools/mikroc2xc8.py` - write mikroC style (both forms) and translate before building.

## A tour in 30 lines

```c
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"

void main(void) {
    char txt[7];
    unsigned int pot;

    Lcd_Init();                       /* LCD on RB0-RB5 (mikroC EasyPIC wiring) */
    Lcd_Cmd(_LCD_CURSOR_OFF);
    UART1_Init(9600);                 /* RC6 TX, RC7 RX */
    Motor_Init();                     /* L298N: EN=RC2 (PWM), IN1=RD0, IN2=RD1 */

    while (1) {
        pot = ADC_Read(0);                            /* 0..1023 on RA0 */
        Motor1_Forward((unsigned char)(pot / 11));    /* ~0..93 % */
        IntToStr((int)pot, txt);
        Lcd_Out(1, 1, "Pot:");
        Lcd_Out(1, 6, txt);
        UART1_Write_Text(txt); UART1_Write_Text("\r\n");
        Delay_ms(100);
    }
}
```

Every example in [`examples/`](../examples) builds as-is; copy one into your `main.c`.

| Example | Shows |
|---|---|
| `blink_rb1` | `RB1_bit`, `Delay_ms` |
| `blink_rb1_dot` | exact `PORTB.F1` syntax (`EASYPIC_DOT_SYNTAX`) |
| `led_chase`, `led_bounce`, `led_chase_portc` | whole-port writes, shifts, the coursework demos |
| `button_led` | `Button()` debounce, weak pull-ups via `OPTION_REG_F7` |
| `lcd_hello` | LCD + `IntToStr` |
| `adc_lcd` | `ADC_Read`, `ADC_Init_Advanced`, `WordToStr` |
| `uart_echo` | UART init/write/read |
| `motor_hbridge` | L298N/L293D: forward ramp, brake, reverse, coast |
| `motor_single` | one transistor + pot speed control |
| `mikroc_style` | real mikroC source (`sbit`, `PORTD.F0`, `unsigned short`) via the translator |
