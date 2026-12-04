# EasyPIC-XC8

verified with XC8 4.00 + gpsim; not yet verified on SimulIDE or hardware

**mikroC-style programming for the free Microchip XC8 compiler.** Write
`Lcd_Out(1, 1, "Hello")`, `UART1_Init(9600)`, `ADC_Read(0)`, `Delay_ms(200)` and `RB1_bit = 1`
on a PIC16F877A, keep using MPLAB X and SimulIDE, and pay for nothing.

```c
#define _XTAL_FREQ 20000000UL
#include "EasyPIC.h"

void main(void) {
    char txt[7];
    int n = 0;
    TRISB1_bit = 0;
    Lcd_Init();
    Lcd_Out(1, 1, "Hello EasyPIC");
    while (1) {
        RB1_bit = !RB1_bit;
        IntToStr(n++, txt);
        Lcd_Out(2, 1, txt);
        Delay_ms(500);
    }
}
```

* **Header-only** - add one include path in MPLAB X. No `.c` files, nothing installed.
* **Safe by default** - oscillator and watchdog config bits are set for you (the #1 reason
  SimulIDE shows `Watchdog Reset`); impossible baud rates/PWM frequencies are compile errors.
* **Your XC8 code keeps working** - `TRISB = 0; PORTB <<= 1;` is untouched.
* **Exact mikroC dot syntax when you want it** - `#define EASYPIC_DOT_SYNTAX` for `PORTB.F1 = 1;`,
  or translate real mikroC sources (`sbit`, `PORTB.F1` *and* `PORTB = 0xFF`) with
  `tools/mikroc2xc8.py`. Why it's three options: [ADR 0001](docs/adr/0001-register-syntax.md).
* **Tested on the real compiler** - XC8 v4.00, with peripheral and timing scenarios run
  in gpsim ([results](docs/testing.md)).

## Status (PIC16F877A)

[Release measurements, commits and bench procedures](docs/release-0.5.0.md)

[0.6.0 device drivers, parking firmware measurements and bench wiring](docs/part-b-drivers.md)

| Module | API | Status |
|---|---|---|
| MFRC522 reader (extension) | `RFID_Init`, `RFID_GetCard`, `RC522_*` | XC8, register-model and gpsim coverage |
| R307 fingerprint sensor (extension) | `fp_init`, `fp_enroll`, `fp_identify`, `fp_delete`, packet access | UART1 at 57600 8N1 |
| HC-SR04 sonar (extension) | `Sonar_Init`, `Sonar_ReadMM`, `Sonar_Calibrate`, `Sonar_Update`, `Sonar_Present`, `Sonar_FloorMM` | 1–4 sensors on Timer0 |
| Timer1 servo (extension) | `Servo_Init`, `Servo_Set_us`, `SERVO_ISR` | 1–2 independent 50 Hz outputs |
| DFPlayer Mini (extension) | `DF_Init`, `DF_Task`, `DF_PlayMp3Folder`, `DF_PlayTrack`, volume and frame access | Queued UART1 audio commands |
| AT24C serial EEPROM (extension) | `AT24C_Init`, `AT24C_Ready`, `AT24C_Read`, `AT24C_Write` | 32–512 kbit, page writes and ACK polling |
| Framed link (extension) | `Link_Init`, `Link_Send`, `Link_Poll`, `Link_RxIsr` | Software/hardware TX, interrupt-driven UART1 RX |
| Pins & ports | `RB1_bit`, `TRISB1_bit`, `PORTB_F1`, `PORTB.F1` (dot mode), `Button()` | XC8 + gpsim, including contact bounce |
| Delays | `Delay_ms`, `Delay_us`, `Vdelay_ms`, `Delay_1sec` ... | ✅ verified (200.001 ms) |
| Config bits | automatic from `_XTAL_FREQ` (opt-out) | ✅ verified (0x3F72) |
| ANSI C Math | XC8 `<math.h>` | Per-function footprint and link results in the compatibility table |
| Character classification | Mapped the PIC character predicates and case conversions to XC8 | Host, XC8 and gpsim |
| String and memory functions | 19 XC8 `<string.h>` routines | All built, delimiter lookup simulated |
| Standard utilities | Added signed min/max and hexadecimal parsing and mapped the standard utilities | Host, XC8 and gpsim |
| Integer trigonometry | Added whole-degree sine and cosine scaled by 1000 | Host, XC8 and gpsim |
| Gregorian calendar conversions | Added UTC calendar conversion across the signed 32-bit Unix epoch | Host, XC8 and gpsim |
| Keypad | `Keypad_Init`, `Keypad_Key_Press`, `Keypad_Key_Click` | XC8, host and simulated matrix input |
| Sound | `Sound_Init`, `Sound_Play` | Software square wave, XC8 and gpsim |
| Software I²C | Added a software I²C master with clock stretching and receive cancellation | XC8, host and gpsim |
| Software SPI | Added a full-duplex software SPI master | XC8, host and gpsim |
| OneWire | Added standard-speed 1-Wire transfers and a DS18B20 thermometer example | XC8, host and gpsim |
| Manchester link | Added Manchester transmit, receive, synchronization and ISR cancellation | XC8, host and gpsim |
| PS/2 keyboard | Added scan-set-2 PS/2 keyboard reception | XC8, host and gpsim |
| RS-485 | Added addressed half-duplex RS-485 master and slave messaging | XC8, host and gpsim |
| Program flash | Added guarded four-word program flash writes with linker-reserved storage | XC8, host and gpsim |
| MCP23S17 port expander | Added MCP23S17 register and paired-port operations | XC8, host and gpsim |
| KS0108 graphic LCD | Added a framebuffer-free KS0108 graphic LCD driver | XC8, host and gpsim |
| T6963C graphic LCD | Added T6963C controller, graphic and text panels and streamed bitmap drawing | XC8, host and gpsim |
| Epson S1D13700 graphic LCD | Added the Epson S1D13700 indirect display interface and graphics operations | XC8, host and gpsim |
| SPI HD44780 (4-bit) | Added SPI HD44780 (4-bit) commands and positioned text over MCP23S17 | XC8, host and gpsim |
| SPI HD44780 (8-bit) | Added SPI HD44780 (8-bit) commands and positioned text over MCP23S17 | XC8, host and gpsim |
| SPI KS0108 graphic LCD | Added KS0108 graphics through an MCP23S17 | XC8, host and gpsim |
| SPI T6963C graphic LCD | Added T6963C controller text and graphics over MCP23S17 | XC8, host and gpsim |
| Resistive touch panel | Added two-axis resistive touch sensing and corner calibration | XC8, host and gpsim |
| MCP2515 CAN over SPI | Added MCP2515 CAN frames, masks, filters and timing over hardware SPI | XC8, host and gpsim |
| Raw SD/MMC storage | Added chunked 512-byte SD/MMC sector transfers and card identification | XC8, host and gpsim |
| Memory manager | Added a bounded, coalescing PIC memory allocator | XC8, host and gpsim |
| PrintOut | Added streaming integer PrintOut with a character callback | XC8, host and gpsim |
| Active SPI port | Completed active-port selection and the unnumbered SPI operations | XC8, host and gpsim |
| PIC built-in routines | Mapped the remaining byte, clock and variable-delay PIC built-ins | XC8, host and gpsim |
| Sprint | `sprintf`, `sprinti`, `sprintl` | Integer formats, XC8 + gpsim |
| Conversions | `FloatToStr`, hex, zero padding, `IntToStr`, `WordToStr`, `ByteToStr`, `LongToStr`, `Ltrim` ... | ✅ verified |
| LCD 16x2 / 20x4 (HD44780, 4-bit; up to three internal calls) | `Lcd_Init`, `Lcd_Out`, `Lcd_Cmd(_LCD_CLEAR)` ... | HD44780 timing and both rows checked in gpsim |
| UART | `UART1_Init`, `UART1_Read_Text`, `UART1_Write_Text`, `UART1_Read`, `UART1_Data_Ready` | ✅ verified |
| ADC | `ADC_Init`, `ADC_Get_Sample`, `ADC_Read`, `ADC_Init_Advanced` | XC8 + gpsim analog stimulus |
| PWM | `PWM1_Init`, `PWM1_Set_Duty`, `PWM1_Start`/`Stop`, PWM2 | Dual-channel 5 kHz register settings checked in gpsim |
| DC motor (up to three internal calls) | `Motor1_Forward/Reverse/Brake/Stop/Set` - L298N/L293D or single transistor | ✅ verified |
| mikroC translator | `tools/mikroc2xc8.py` | ✅ verified on `examples/mikroc_style` |
| EEPROM (internal) | `EEPROM_Read`, `EEPROM_Write` | Host, XC8 and gpsim at -O0/-O2 |
| SPI master (MSSP) | `SPI1_Init`, `SPI1_Init_Advanced`, `SPI1_Read`, `SPI1_Write` | Host-tested and built with XC8 at -O0/-O2 |
| I2C master (MSSP) | `I2C1_Init`, `I2C1_Start`, `I2C1_Wr`, `I2C1_Rd`, `I2C1_Stop` ... | Host, XC8 and gpsim at -O0/-O2 |
| Software UART (any pin) | `Soft_UART_Init`, `Soft_UART_Write`, `Soft_UART_Read`, `Soft_UART_Break` | Host-tested and built with XC8 at -O0/-O2 |


"Verified" = builds with XC8 v4.00 at -O0/-O2 and passes simulation. SimulIDE and real
hardware: please report - see [simulide-guide.md](docs/simulide-guide.md).

## Start here

1. [Installation](docs/installation.md) - MPLAB X project + one include path (5 minutes)
2. [Getting started](docs/getting-started.md) - the three rules and a tour
3. [Examples](examples) - 12 programs that build as-is
4. [API reference](docs/api-reference.md) · [mikroC compatibility](docs/mikroc-compatibility.md)
5. [Hardware notes](docs/hardware-notes.md) - config bits, read-modify-write, pins, motors
6. [SimulIDE guide](docs/simulide-guide.md) - including the troubleshooting table

## Repository

```
include/EasyPIC.h            the only file you include
include/easypic/*.h          modules (types, config, delay, gpio, conversions, lcd, uart, adc, pwm, motor)
include/devices/pic16f877a.h generated register map (tools/gen_device.py)
examples/<name>/main.c       12 examples
tools/                       build.sh, mac_verify.sh, probe_xc8.sh, mikroc2xc8.py, gen_device.py
tests/feasibility            Phase 0 spikes      tests/compile   API + must-fail tests
tests/host                   gcc + Python tests  tests/simulation gpsim harness (+ HD44780 model)
docs/                        guides, ADR, plan, test results
```

## License

MIT - see [LICENSE](LICENSE). Original code written from Microchip and Hitachi datasheets.
Microchip XC8/MPLAB X and their headers are separate products, not included. mikroC is a
trademark of MikroElektronika; this project only mirrors public function names.
