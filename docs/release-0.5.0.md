# EasyPIC-XC8 0.5.0 on PIC16F877A

This release completes Part A of the mikroC PRO for PIC 7.x review. Build target
is XC8 v4.00 at 20 MHz. The [compatibility inventory](mikroc-compatibility.md#7x-public-api-inventory)
records coverage and the limits of each library. The [hardware notes](hardware-notes.md)
give the pin connections, expected observations and individual call depths.

XC8 passed all 388 checks. All 52 examples and the positive compile tests
built with zero warnings at both optimization levels. Four historical compiler
feasibility probes intentionally exercise warning diagnostics. The 25 host
suites passed 275 checks, the translator passed 14 cases and gpsim passed
all 52 scenarios at each optimization level. The largest example was
`conversions` at 2793/2598 words and 184/184 bytes, the full example RAM budget.

These figures include the complete example and compiler runtime. The two
numbers in each cell correspond to -O0 and -O2. Main depth includes every
call below main in that example, including arithmetic helpers. The per-entry depths in the hardware notes include compiler helper calls.
The math inventory records routines that exceed the three-level allowance. The PIC has eight hardware return-stack levels.

| Example and bench procedure | Program words | RAM bytes | Calls below main |
|---|---:|---:|---:|
| [button](hardware-notes.md#button-debounce) | 1043/1014 | 66/66 | 1/1 |
| [adc](hardware-notes.md#adc-sampling) | 1031/1007 | 60/60 | 1/1 |
| [lcd_hello](hardware-notes.md#hd44780-character-lcd) | 1779/1689 | 89/89 | 4/4 |
| [motor_hbridge](hardware-notes.md#dc-motor-control) | 1542/1456 | 92/92 | 4/4 |
| [uart](hardware-notes.md#uart-text-reception) | 1217/1167 | 83/83 | 2/2 |
| [soft_uart](hardware-notes.md#software-uart-receive-cancellation) | 1190/1132 | 66/66 | 1/1 |
| [conversions](hardware-notes.md#numeric-conversions) | 2793/2598 | 184/184 | 3/3 |
| [sprint](hardware-notes.md#integer-sprint-formatting) | 2276/2118 | 167/167 | 2/2 |
| [math](hardware-notes.md#xc8-floating-point-math) | 1824/1748 | 113/113 | 1/1 |
| [ctype](hardware-notes.md#character-classification) | 1053/1016 | 64/64 | 1/1 |
| [string](hardware-notes.md#string-and-memory-operations) | 1116/1078 | 79/79 | 2/2 |
| [stdlib](hardware-notes.md#standard-integer-and-conversion-utilities) | 1571/1465 | 78/78 | 3/3 |
| [trigonometry](hardware-notes.md#integer-trigonometry) | 1236/1191 | 73/73 | 3/3 |
| [time](hardware-notes.md#gregorian-calendar-conversions) | 2009/1843 | 112/112 | 2/2 |
| [keypad](hardware-notes.md#matrix-keypad) | 1036/1007 | 59/59 | 1/1 |
| [sound](hardware-notes.md#sound) | 1828/1713 | 104/104 | 2/2 |
| [soft_i2c](hardware-notes.md#software-i²c) | 1239/1167 | 59/59 | 2/2 |
| [soft_spi](hardware-notes.md#software-spi) | 1028/999 | 57/57 | 1/1 |
| [onewire](hardware-notes.md#ds18b20-and-onewire) | 1559/1491 | 84/84 | 2/2 |
| [manchester](hardware-notes.md#manchester-link) | 1333/1254 | 72/72 | 2/2 |
| [ps2](hardware-notes.md#ps2-keyboard) | 1768/1619 | 82/82 | 3/3 |
| [rs485](hardware-notes.md#rs-485) | 1534/1400 | 89/89 | 3/3 |
| [flash](hardware-notes.md#program-flash) | 1264/1223 | 68/67 | 2/2 |
| [expander](hardware-notes.md#mcp23s17-expander) | 1156/1104 | 67/67 | 3/3 |
| [glcd](hardware-notes.md#ks0108-graphic-lcd) | 1766/1683 | 90/90 | 3/3 |
| [t6963c](hardware-notes.md#t6963c-graphic-lcd) | 1948/1847 | 91/93 | 3/3 |
| [s1d13700](hardware-notes.md#epson-s1d13700) | 1878/1817 | 83/83 | 2/2 |
| [spi_lcd](hardware-notes.md#spi-hd44780-4-bit) | 1693/1628 | 78/78 | 4/4 |
| [spi_lcd8](hardware-notes.md#spi-hd44780-8-bit) | 1508/1443 | 72/72 | 4/4 |
| [spi_glcd](hardware-notes.md#spi-ks0108-graphic-lcd) | 2054/1933 | 110/110 | 4/4 |
| [spi_t6963c](hardware-notes.md#spi-t6963c-graphic-lcd) | 2430/2279 | 118/120 | 4/4 |
| [touch_panel](hardware-notes.md#resistive-touch-panel) | 1893/1759 | 122/122 | 3/3 |
| [canspi](hardware-notes.md#mcp2515-can-over-spi) | 2746/2374 | 140/138 | 3/3 |
| [mmc](hardware-notes.md#raw-sdmmc-storage) | 2304/1960 | 106/104 | 3/3 |
| [memory_manager](hardware-notes.md#memory-manager) | 1665/1589 | 114/114 | 1/1 |
| [printout](hardware-notes.md#printout) | 2150/1989 | 120/120 | 3/3 |
| [spi_active](hardware-notes.md#active-spi-port) | 1231/1171 | 63/63 | 3/3 |
| [builtins](hardware-notes.md#pic-built-in-routines) | 1591/1504 | 101/101 | 2/2 |
| [i2c](hardware-notes.md#hardware-i²c-and-internal-eeprom) | 1228/1148 | 62/62 | 2/2 |
| [eeprom](hardware-notes.md#hardware-i²c-and-internal-eeprom) | 1034/1005 | 57/57 | 2/2 |
| [pwm](hardware-notes.md#dual-channel-pwm) | 1217/1174 | 76/76 | 3/3 |

## Bench observations for the serial and LCD examples

Use a common ground and a voltage-compatible TTL adapter. For `uart`,
connect adapter TX to RC7 and RX to RC6 at 9600 8N1, then send a line
ending in END. The PIC echoes its payload followed by an exclamation mark. For `conversions`, listen on RC6 for 00437, -03276, BEEF
and 123.4567. The `sprint` example sends "-00042 00AB A OK 4000000000 OK 17" on RC6.
For `lcd_hello`, wire RS/EN to RB4/RB5 and D4–D7 to RB0–RB3, tie RW low,
and adjust contrast. The first row reads “Hello EasyPIC” and the second counts.
The procedures linked above cover the remaining modules. No physical board was
flashed or verified for this release.

## Scope limits

The graphic display drivers support their documented fixed-cell text and bitmap
formats. Advanced Visual GLCD font containers remain partial. Math functions
with an oversized image, deep call chain or failed link are listed individually.
Raw SD/MMC sectors use chunks. The FAT interface requires a 512-byte buffer on a
part with 368 bytes of RAM. Ethernet, TFT and CompactFlash entries include measured
controller probes. USB, on-chip CAN, PPS and setjmp/longjmp have no implementation
on this target. Manchester and RS‑485 use the documented EasyPIC wire protocols.

## Implementation commits

- `50b619b` Require complete diagnostic-checked XC8 builds and run gpsim device models on macOS
- `3d2b1f9` Check PIC peripheral, timer, PWM and pin conflicts across direct API calls
- `e15bb18` Check button state throughout the debounce interval
- `476788a` Add ADC sampling with the configured conversion clock
- `4329c32` Reduce character LCD output paths to three internal calls
- `cce13b3` Bound both motor control channels to three internal calls
- `fcde5f4` Implement delimiter-based text input for the PIC USART
- `57fb40d` Cancel software UART receives from a call-free ISR macro
- `791a604` Complete fixed-width integer, text, BCD and binary32 conversions
- `1168b29` Provide integer Sprint formatting with width and zero padding
- `bee6d3c` Measure XC8 math library coverage on the PIC16F877A
- `ca2c205` Map PIC character classification and case conversion to XC8
- `84a8daa` Map all PIC string and memory operations to XC8
- `6c439a0` Provide mikroC integer utilities alongside the XC8 standard library
- `65cdf11` Implement integer-degree trigonometry and count flash lookup calls
- `dfc7da4` Convert PIC calendar dates across the signed Unix epoch
- `74ee9c2` Scan selectable four-by-four matrix keypads without row contention
- `a142c79` Generate selectable software tones without a hardware timer
- `5f4583e` Bit-bang open-drain I2C with stretching and ISR cancellation
- `e0b847a` Add full-duplex software SPI with selectable pins
- `7959b66` Implement standard-speed OneWire and a CRC-checked DS18B20 example
- `eaf7907` Add a software Manchester link with synchronized receive and abort
- `610fb29` Decode PS/2 keyboard frames and scan-set-2 key events
- `99d9669` Implement addressed RS-485 frames with UART turnaround and resync
- `4ee35c4` Reserve and verify an application-defined flash write region
- `b6baf96` Support hardware-addressed MCP23S17 ports and register access
- `01d066a` Drive KS0108 graphics, fixed-cell text and streamed bitmaps without a framebuffer
- `3c45f62` Drive T6963C text and graphics within the PIC example budget
- `af2893e` Drive S1D13700 text and graphics with demand-allocated display state
- `2a605b2` Drive four-bit HD44780 displays over MCP23S17
- `0b0fe8f` Add eight-bit HD44780 output through the MCP23S17
- `2b03676` Drive KS0108 displays through SPI using the shared graphics engine
- `4d00aef` Support T6963C graphics through selectable MCP23S17 control pins
- `8e86aab` Read and calibrate four-wire resistive touch panels
- `e395a2a` Support MCP2515 timing, acceptance filters and CAN frames over SPI
- `7190e9e` Stream raw SD and MMC sectors without a 512-byte PIC buffer
- `0815c96` Add a bank-bounded memory manager with free-block coalescing
- `7251bd7` Stream the shared integer formatter to a PrintOut character callback
- `61feb37` Complete SPI active-handler selection and generic transfers
- `79beec2` Provide PIC byte views, clock reporting and a clock-scaled delay
- `a7dea2f` Wait for the I2C address ACK and exercise both EEPROM peripherals
- `bbd68d2` Honor the full CCP frequency range and retain duty across restart
- `b4edbc9` Wait for both HD44780 Return Home encodings on parallel and SPI displays
