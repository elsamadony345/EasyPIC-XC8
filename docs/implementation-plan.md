# EasyPIC-XC8 implementation plan

Status key: **DONE** = in the repo, builds with XC8 v4.00 and passes the listed checks ·
**PARTIAL** = implemented, some checks NOT VERIFIED · **NEXT** / **PLANNED**.
"Verified" always names the evidence (XC8 build, gpsim run, host test, SimulIDE by hand).

## Architecture (decided in ADR 0001)

```
your main.c ── #define _XTAL_FREQ / pin #defines
     │
     └─ #include "EasyPIC.h"            umbrella: version, device check, module order
          ├─ easypic/types.h            ep_reg8_t (byte + F0..F7/B0..B7), EP_STATIC_CHECK
          ├─ devices/pic16f877a.h       GENERATED: Rxn_bit, REG_Fn, EP_REG objects @ SFR address,
          │                             optional dot-syntax redefinitions
          ├─ easypic/config.h           #pragma config from _XTAL_FREQ (opt-out)
          ├─ delay.h gpio.h conversions.h
          └─ lcd.h uart.h adc.h pwm.h motor.h   (each: compile-time pin/clock config)

tools/mikroc2xc8.py   optional mikroC-subset → XC8 C translator (#line-mapped)
tools/build.sh        XC8 build with MPLAB X's exact flags · tools/mac_verify.sh = all checks
tests/host            gcc unit tests (mock <xc.h>) · tests/simulation  gpsim + HD44780 model
```

Principles: header-only and `static` (unused code costs 0 words, no MPLAB X file list);
every frequency/baud computed at compile time with a readable compile error when impossible;
all register access through Microchip's bit-fields or EasyPIC's `EP_*` objects at absolute
addresses (no pointer casts); no ISR, no heap, no hidden config except the documented one.

## Phases

| Phase | Scope | Status | Done when |
|---|---|---|---|
| 0 | Register-syntax spike, ADR 0001 | DONE | spikes compiled with XC8 v4.00, listings inspected, ADR written |
| 1 | Device map, GPIO/bit names, delays, config bits, Button, conversions, LED demos | DONE | examples build -O0/-O2; gpsim: timing exact, config word 0x3F72, no WDT reset |
| 2 | LCD 4-bit, UART (moved up from v0.2) | DONE | gpsim HD44780 model shows the text with no timing violation; UART TX bytes + pacing |
| 3a | ADC, PWM, DC motor (H-bridge + single) | DONE | register sequences + LCD readout of simulated 2.5 V |
| 3b | I2C master, SPI master | NEXT | loopback/EEPROM (24C02) in gpsim; RC522 register read on hardware |
| 3c | Timers + interrupt helpers, EEPROM, Soft_UART, Keypad 4x4, servo | PLANNED | see backlog |
| 4 | Translator v1 (done: `.Fn`, `sbit`, `short`, `bit`), MPLAB X pre-build recipe, more devices | PARTIAL | translator tests pass; pre-build step documented and tried in MPLAB X |
| 5 | Release: GitHub Actions (host tests + translator), tagged v0.x, issue templates | PLANNED | CI green on every PR |

## Backlog, in priority order

Ordered for the **parking-lot project (deadline 29 Nov)**: RFID/fingerprint + voice + LCD +
IR spot sensors + gate motor on PIC16F877A. Items marked ★ are on that critical path.

| # | Item | API (mikroC name where one exists) | Size | Notes |
|---|---|---|---|---|
| 1 ★ | **Soft_UART** | `Soft_UART_Init(&PORTx, rx, tx, baud, inverted)`, `Soft_UART_Read/Write` | M | the 877A has ONE hardware UART; fingerprint (R307/AS608, 57600) on UART1 + voice (DFPlayer, 9600) needs a second one. Bit-banged TX is exact; RX needs polling or RB0/INT |
| 2 ★ | `UART1_Read_Text(out, delim, attempts)`, `UART1_Write_Bytes` | mikroC | S | packet protocols (fingerprint modules) need binary writes + bounded reads with timeout |
| 3 ★ | **SPI1** master | `SPI1_Init()`, `SPI1_Init_Advanced(...)`, `SPI1_Read(buffer)`, `SPI1_Write(data)` | S | RC522 RFID reader (13.56 MHz) is SPI; RC3=SCK RC4=SDI RC5=SDO |
| 4 ★ | **EEPROM** | `EEPROM_Read(addr)`, `EEPROM_Write(addr, data)` | S | store authorised card UIDs/fingerprint IDs and names (256 bytes on-chip) |
| 5 ★ | Gate: servo option | `Servo_Init(pin)`, `Servo_Angle(0..180)` (ext) | M | 50 Hz is below CCP-PWM's 1221 Hz minimum at 20 MHz → Timer1 compare + ISR helper. Or keep the DC motor + limit switches (already supported) |
| 6 ★ | IR spot sensors | already: `RBx_bit`, `Button()`; add `Pins_Read_Mask` example | XS | example `parking_sensors` |
| 7 | **I2C1** master | `I2C1_Init(clock)`, `I2C1_Start/Repeated_Start/Stop`, `I2C1_Wr`, `I2C1_Rd(ack)`, `I2C1_Is_Idle` | M | two-PIC link, I2C LCD backpack (PCF8574), RTC DS1307. Bounded waits, return error codes |
| 8 | I2C LCD (PCF8574) | `Lcd_I2C_*` mirror of Lcd_* (ext) | S | saves 6 pins |
| 9 | Keypad 4x4 | `Keypad_Init()`, `Keypad_Key_Press()`, `Keypad_Key_Click()` | S | PIN entry |
| 10 | Timer helpers | `Timer0_Init_ms`, `Timer1_...`, `millis()`-style tick (ext) | M | documents ISR integration; no hidden `__interrupt` unless `EASYPIC_USE_TICK` |
| 11 | `Sound_Init/Sound_Play(freq, ms)` | mikroC | S | buzzer beeps (DFPlayer does voice) |
| 12 | Translator: MPLAB X pre-build step, `--check` mode, more mikroC keywords (`sfr`, `code`, `absolute`) | | M | |
| 13 | Device: PIC16F876A/873A, then PIC16F887 | | M each | |
| 14 | CI (GitHub Actions): host tests, translator tests, header generation diff | | S | XC8 cannot be redistributed in CI; XC8 builds stay a local `mac_verify.sh` step unless a licensed runner is added |

Sizes: XS < 1 h, S ≈ 2-4 h, M ≈ 1 day, including tests and docs.

## Fast track for the 29 Nov deadline (suggested)

| Day | Work | Owner (example split for an 11-person team) |
|---|---|---|
| 1 | Everyone builds `blink_rb1` + `lcd_hello` in MPLAB X/SimulIDE with EasyPIC | all |
| 1-2 | Soft_UART + `UART1_Read_Text` (#1, #2) | library pair |
| 2 | EEPROM (#4); LCD "free spots / FULL / Hello <name>" screen | LCD pair |
| 2-3 | SPI + RC522 *or* fingerprint UART driver (choose one sensor first) | access pair |
| 3 | Gate: `motor_hbridge` + limit switch / IR "car near" logic | gate pair |
| 3-4 | DFPlayer voice over Soft_UART | audio pair |
| 4-6 | Integration on one PIC (pin budget below) or split over two PICs linked by UART/I2C | integration (3) |
| 7 | Hardware test, buffer day | all |

Pin budget on one PIC16F877A (40 pins, 33 I/O): LCD 6 (RB0-RB5) · gate motor 3 (RC2 + RD0/RD1)
· fingerprint UART 2 (RC6/RC7) · RFID SPI 4 (RC3/RC4/RC5 + CS on RD2) · DFPlayer Soft_UART 2
(RD4/RD5) · IR sensors n (RA0-RA5 digital, RE0-RE2) · gate limit switches 2 (RB6/RB7) → fits
with ~8 spare for spots. A second PIC is only needed if RAM/flash runs out (check the build
summary: 368 bytes RAM, 8 K words flash).

## Risks

| Risk | Mitigation |
|---|---|
| XC8 header/bit-name changes in future versions | `probe_xc8.sh` dumps names/addresses; generator + check script catch drift |
| Dot syntax surprises users (`PORTB = 0` stops compiling) | default mode keeps native syntax; dot mode is opt-in and documented with the error text |
| Static functions duplicated if EasyPIC.h is included in several .c files | documented; v1.0 may add `EASYPIC_IMPLEMENTATION` single-TU mode |
| SimulIDE behaviour differs from gpsim/hardware | SimulIDE steps documented as manual, marked NOT VERIFIED until reported |
| RAM pressure (368 B) with strings | string literals stay in flash (`const char *` parameters) |
