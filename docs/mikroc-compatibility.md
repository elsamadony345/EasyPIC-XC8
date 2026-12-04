# mikroC compatibility

Three categories, per the project brief:
**Exact** = the mikroC line compiles unchanged · **Close** = small, documented change ·
**Unsupported** = different language feature or not implemented yet.
"Verified" = built with XC8 v4.00 *and* behaviour checked in gpsim (see testing.md);
"Built" = compiles with XC8 v4.00, behaviour not simulated.

## Registers and pins

| mikroC | Default mode | `EASYPIC_DOT_SYNTAX` | Translator | Status |
|---|---|---|---|---|
| `PORTB = 0xFF;` `PORTB <<= 1;` | **Exact** | Close: `PORTB.value = 0xFF;` | **Exact** | Verified |
| `PORTB.F1 = 1;` `TRISB.F1 = 0;` | Close: `PORTB_F1 = 1;` or `RB1_bit = 1;` | **Exact** | **Exact** | Verified |
| `PORTB.B1 = 1;` | Close: `PORTB_B1 = 1;` | **Exact** | **Exact** | Built |
| `RB1_bit = 1;` `TRISB1_bit = 0;` | **Exact** | **Exact** | **Exact** | Verified |
| `if (PORTB.F0)` read | Close: `if (RB0_bit)` | **Exact** | **Exact** | Verified (button_led) |
| `.F` on any SFR (`INTCON.F7`) | Close: `INTCON_F7` | **Exact** (51 SFRs) | **Exact** | Built |
| `.F` on a RAM variable (`flags.F3`) | Unsupported | Unsupported | Unsupported - reported as a warning; use `flags & (1 << 3)` | - |
| `sbit LED at RB0_bit;` | Close: `#define LED RB0_bit` | Close | **Exact** | Verified (mikroc_style) |
| `sbit LCD_RS at RB4_bit;` block | Close: same names as `#define` **before** the include | Close | **Exact** (hoisted) | Verified |
| `extern sfr sbit ...;` | not needed | not needed | removed | Verified |
| `ANSEL = 0;` | n/a on 877A - use `EasyPIC_AllDigital()` or `ADCON1 = 0x06;` | | | Built |
| `unsigned short` (8-bit in mikroC) | Close: `unsigned char` (XC8 `short` is 16-bit) | | **Exact** (rewritten) | Verified |
| `bit flag;` | Close: `__bit flag;` | | **Exact** | Built (translator test) |
| `void main()` | **Exact** | | | Verified |

## Libraries

| mikroC | EasyPIC-XC8 | Category | Status |
|---|---|---|---|
| `Delay_ms(200)` `Delay_us(50)` | same | Exact (constant argument, like mikroC) | Verified: 200.001 ms, 1000.00x ms |
| `Delay_ms(x)` with variable | compile error `(1387)` - use `Vdelay_ms(x)` | Exact behaviour (mikroC also requires a constant) | Verified (xfail test) |
| `Vdelay_ms(x)` | same | Exact | Verified via Button (20 ms -> 20.07 ms incl. polling) |
| `Delay_Cyc`, `Delay_1us` ... `Delay_1sec` | same | Exact | Built |
| `Button(&PORTB, 0, 20, 0)` | same, returns 255/0 | Exact | Verified |
| `ByteToStr` `ShortToStr` `WordToStr` `IntToStr` `LongToStr` `LongWordToStr` | same widths, right-aligned | Exact | Host-tested (17 cases) + Verified on LCD |
| `Ltrim` `Dec2Bcd` `Bcd2Dec` | same | Exact | Host-tested |
| `FloatToStr`, `sprintf` | - | Unsupported (use `IntToStr` on scaled values) | - |
| `Lcd_Init` `Lcd_Out` `Lcd_Out_Cp` `Lcd_Chr` `Lcd_Chr_Cp` `Lcd_Cmd` + `_LCD_*` | same | Exact | Verified (HD44780 model) |
| LCD pin `sbit` block | `#define` block | Close (Exact via translator) | Verified |
| `_LCD_THIRD_ROW` = 0x94 (20x4) | `0x80 + LCD_COLUMNS` (16 by default -> 0x90) | Close: set `#define LCD_COLUMNS 20` for 20x4 | Built |
| default cursor after `Lcd_Init` | off | Close (mikroC examples call `_LCD_CURSOR_OFF` anyway) | Verified |
| `UART1_Init(9600)` | same; compile error if > 2 % error | Exact | Verified (SPBRG 129, TX/RX echo) |
| `UART1_Write` `UART1_Write_Text` `UART1_Read` `UART1_Data_Ready` `UART1_Tx_Idle` | same | Exact | Verified (Tx_Idle: Built) |
| `UART1_Read_Text` `UART1_Write_Out` `UART_Set_Active` | - | Unsupported (planned) | - |
| `ADC_Read(0)` | same | Exact | Verified: 2.5 V -> 511, 1.0 V -> 205, 4.0 V -> 818 |
| `ADC_Init()` | same | Exact | Built |
| `ADC_Init_Advanced(...)` | takes PCFG (`_ADC_AN0_ONLY` ...) | Close (mikroC's argument set differs per device) | Verified |
| `PWM1_Init(5000)` `PWM1_Set_Duty` `PWM1_Start` `PWM1_Stop` (+ PWM2) | same; Stop also drives the pin low | Exact | Verified (PR2/T2CON/CCP registers) |
| DC motor | `Motor_Init`, `Motor1_Forward/Reverse/Brake/Stop/Set`, Motor2 | EasyPIC extension | Verified (H-bridge + single) |
| `EEPROM_Read` `EEPROM_Write` | same; both wait for a running write, so the 20 ms delay after a write is optional | Exact | Host-tested |
| `SPI1_Init` `SPI1_Read` `SPI1_Write` | same; `SPI1_Init()` = mode 0 | Exact | Host-tested |
| `SPI1_Init_Advanced(...)` | edge constants are `_SPI_ACTIVE_2_IDLE` / `_SPI_IDLE_2_ACTIVE` (named after the SSPSTAT.CKE bit) | Close | Host-tested |
| `I2C1_Init` `I2C1_Start` `I2C1_Repeated_Start` `I2C1_Is_Idle` `I2C1_Wr` `I2C1_Rd` `I2C1_Stop` | same; every wait times out (~10 ms) instead of hanging; `I2C1_Error()` (ext) reports it | Exact | Host-tested |
| `Soft_UART_Init` `Soft_UART_Write` `Soft_UART_Read` | pins + baud are compile-time defines (`SOFT_UART_TX`, `SOFT_UART_BAUD`); `Soft_UART_Init(baud)` must match; `Soft_UART_Read` times out | Close | Host-tested |
| `Keypad_*` `Sound_*` | - | Unsupported yet - see implementation-plan.md | - |

## Not planned

Binary compatibility, identical machine code, mikroC's IDE/project files, `.mcppi` projects,
mikroC's `code`/`rom`/`absolute`/`org` keywords (XC8 has `__at`, `const` in flash),
interrupts declared as `void interrupt()` (XC8: `void __interrupt() isr(void)`).
