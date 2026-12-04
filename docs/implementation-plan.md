# PIC16F877A library implementation order

EasyPIC is a general-purpose single-translation-unit XC8 library. Device examples use
documented, configurable connections. Applications supply their own pin maps, policy
and calibration. The compatibility target is the public mikroC PRO for PIC 7.x API.

| Phase | Modules in implementation order | Release |
|---|---|---|
| Foundation | Diagnostic and resource checks, pin groups, compatibility inventory, XC8 memory and return-stack measurements | Development |
| A1–A3 | Button, ADC, UART, software UART, conversions, integer formatting, XC8 standard-library mappings, time and trigonometry | 0.5.0 |
| A4–A5 | Keypad, sound, software I²C and SPI, OneWire, Manchester, PS/2, RS-485, program flash | 0.5.0 |
| A6–A7 | MCP23S17, KS0108, T6963C, Epson S1D13700, SPI display variants, resistive touch | 0.5.0 |
| A8–A9 | MCP2515 CAN, streaming SD, catalog completion and feasibility assessments | 0.5.0 |
| B1–B7 | MFRC522, R307/ZFM, HC-SR04, Timer1 servo, DFPlayer Mini, AT24C, generic framed link | 0.6.0 |

The example budget is 4,096 program words and 184 RAM bytes at both optimization
levels. Evaluate conditional modules against actual standalone builds. Every public
routine must keep its deepest internal path within three calls, including compiler
helpers. For a macro-only ISR, inspect the listing for zero calls. See
[testing](testing.md) for commands and [compatibility](mikroc-compatibility.md)
for individual results. Hardware status requires an observation on a physical board.
