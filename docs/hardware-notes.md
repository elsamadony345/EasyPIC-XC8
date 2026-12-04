# PIC16F877A hardware notes

## Configuration bits

EasyPIC.h emits these unless you `#define EASYPIC_NO_CONFIG`:

| Setting | Value | Why |
|---|---|---|
| FOSC | HS if `_XTAL_FREQ` > 4 MHz, XT if > 200 kHz, else LP | crystal drive must match the frequency |
| WDTE | OFF | with the watchdog on and no `CLRWDT()`, the PIC resets every ~2.3 s (18 ms nominal x the 1:128 postscaler selected after reset) |
| PWRTE | ON | 72 ms power-up delay - clean start |
| BOREN | ON | reset cleanly on supply dips |
| LVP | OFF | otherwise RB3 is the PGM pin and cannot be used as I/O |
| CPD / WRT / CP | OFF | no protection |

Expected config word at 20 MHz: **0x3F72** (program address 0x2007).

**What happens without any config pragma** (your original `Embeded Sys.X` project): MPLAB X
passes `-mno-default-config-bits`, so nothing is written to 0x2007 and the build log says
*Configuration bits used 0h*. An erased word is all 1s = **WDT on, RC oscillator**. In
SimulIDE you then see `McuWdt::runEvent - Watchdog Reset` over and over, and a 1 s-per-step
LED chase restarts from RB0 every couple of steps.

Check what a HEX really contains: MPLAB X **Window > Target Memory Views > Configuration
Bits**, or look in the `.map`/HEX for address 0x400E (byte address of word 0x2007).

## Clock and delays

* `_XTAL_FREQ` is a promise to the compiler, not a setting of the hardware. If SimulIDE's
  PIC is set to 4 MHz while the code says 20 MHz, every delay is 5x longer.
* `Delay_ms(n)` / `Delay_us(n)` are XC8's `__delay_ms/__delay_us`: cycle-exact, constant
  argument only. Measured in simulation: 200 ms = 1,000,000 cycles at 20 MHz, exactly.
* `Vdelay_ms(variable)` loops over 1 ms steps; the loop adds a few cycles per step
  (measured value in [testing.md](testing.md)).
* Interrupts lengthen any software delay by the time spent in the ISR.

## Read-modify-write

PIC16 has no `LATx` registers. `RB1_bit = 1` becomes `BSF PORTB,1`, which **reads the pin
levels** of all of PORTB and writes them back with bit 1 set. If another output pin is
momentarily not at its driven level (heavy capacitive load, an LED with no resistor, a
pin shorted, or a pin just switched), its bit can be written back wrong.

Rules of thumb:
* Put a series resistor (220-470 R) on every LED.
* Avoid `RB1_bit = 1; RB2_bit = 1;` back-to-back on heavily loaded pins; or
* keep a RAM copy and write whole bytes (what `examples/led_chase_portc` does):
  ```c
  unsigned char leds = 0;
  leds |= 0x02;  PORTB = leds;
  ```
* Do not mix bit writes to the same port in `main` and in an interrupt routine.

## Pins with extra functions

| Pin(s) | Watch out for |
|---|---|
| RA0-RA3, RA5, RE0-RE2 | **analog after reset** - read as 0. Call `EasyPIC_AllDigital()` or `ADC_Init_Advanced(...)` |
| RA4 | open-drain output (can only pull low) - needs a pull-up resistor to drive an LED high |
| RB3 | PGM pin when LVP = ON (EasyPIC sets LVP = OFF) |
| RB6/RB7 | ICSP clock/data - fine for LEDs, but loads can disturb programming |
| RB0 | INT external interrupt |
| RC1/RC2 | CCP2/CCP1: PWM and **motor** outputs |
| RC3/RC4 | I2C/SPI (MSSP) |
| RC6/RC7 | UART TX/RX - not free for LEDs while UART1_Init has been called |
| MCLR (pin 1) | must be pulled up to VDD (10 k) or the PIC stays in reset |

## LCD (HD44780)

* R/W tied to GND (library never reads the busy flag; it waits the datasheet worst case).
* Contrast pin V0/VEE to a 10 k pot wiper. Blank display with backlight on is usually contrast.
* The library waits 50 ms before initialising; the LCD needs > 40 ms after power-up.

## DC motors

* **Never** drive a motor from a PIC pin. Use an H-bridge (L298N, L293D) or a transistor/MOSFET.
* Share GND between the PIC and the motor supply; keep motor current out of the PIC's GND trace.
* L298N: remove the ENA jumper so RC2 controls speed. Below ~20-30 % duty most small motors stall.
* Single transistor: add a flyback diode across the motor (cathode to +V).
* PWM frequency: default 5 kHz (`MOTOR_PWM_FREQ`). Higher is quieter but the L298N is slow
  and heats up above ~10-20 kHz; the PIC's PWM range at 20 MHz is 1221 Hz - 2.5 MHz.
* Direction changes on an H-bridge pause `MOTOR_REVERSE_DELAY_MS` (20 ms) with the motor off.

## UART

* 8N1, no flow control. RC6 = TX, RC7 = RX. Both TRIS bits are set to 1 as the datasheet requires.
* Baud must be a constant. Range at 20 MHz: 1221 .. 312500 baud with < 2 % error; the build
  fails with `EasyPIC_check_baud_rate_error_over_2_percent` otherwise.
* A 2-byte receive FIFO: read at least once per character time or bytes are lost (OERR is
  then cleared automatically by `UART1_Data_Ready()`).

## Interrupts

EasyPIC defines no ISR and enables no interrupt, so it never conflicts with your own
`void __interrupt() isr(void)`. Library functions are not reentrant: do not call the same
module (e.g. `Lcd_Out`) from both main code and an ISR.

## Resource ownership

The library checks direct public API calls throughout the application's .c file
and included headers. Conflicting assignments name the shared peripheral or pin
in the compiler diagnostic, such as `ep_conflict_mssp` or `ep_conflict_pin_RB4`.
Two SPI devices can use the same bus with separate chip selects. Hardware I²C
occupies RC3 and RC4. Hardware SPI occupies RC3–RC5. The USART occupies RC6/RC7.

Both CCP PWM channels use Timer2 and must agree on its period. One PWM channel
can be reinitialized at another frequency when used alone. The motor driver owns
Timer2 and drives its configured CCP outputs. When Timer2 has another owner,
choose an oscillator divisor for SPI at compile time. A runtime SPI master-mode
selection is supported when Timer2 is free.

Use complete data/direction pin groups. The LCD R/W signal and each software UART
direction are independently optional pairs. Supported pin aliases identify the
same physical GPIO in all register modes. Application writes to bare SFRs are
outside the compiler's library ownership checks.

### Foundation measurements

XC8 v4.00, PIC16Fxxx_DFP 1.8.167, 20 MHz. The map of the resources example
shows 303 words at -O0, 268 words at -O2, and 30 bytes RAM at either level.
The include-only fixture uses 27/20 words and 5 bytes RAM respectively. The
resources example has three calls below main. The ownership declarations use
zero storage and zero hardware stack entries.

Baseline deepest internal calls below each emitted public function, taking the
maximum over both optimization levels and the compile fixtures, including XC8
helpers. The baseline predates the measured LCD and motor changes recorded below.
Use `python3 -I tools/xc8_usage.py build/xc8-O0/compile/t_all_api/t_all_api.lst`
to reproduce paths in the build being inspected.

| Internal calls | Functions |
|---|---|
| 0 | `ADC_Init_Advanced`, `EasyPIC_AllDigital`, `I2C1_Error`, `I2C1_Is_Idle`, `Ltrim`, `PWM1_Start`, `PWM1_Stop`, `PWM2_Start`, `PWM2_Stop`, `SPI1_Init_Advanced`, `SPI1_Read`, `SPI1_Write`, `Soft_UART_Read`, `Soft_UART_Write`, `UART1_Data_Ready`, `UART1_Read`, `UART1_Tx_Idle`, `UART1_Write`, `Vdelay_ms` |
| 1 | `ADC_Init`, `Bcd2Dec`, `Button`, `Dec2Bcd`, `EEPROM_Read`, `EEPROM_Write`, `I2C1_Rd`, `I2C1_Repeated_Start`, `I2C1_Start`, `I2C1_Stop`, `I2C1_Wr`, `Soft_UART_Write_Text`, `UART1_Write_Text` |
| 2 | `ADC_Read`, `ByteToStr`, `IntToStr`, `Lcd_Chr_Cp`, `Lcd_Cmd`, `LongToStr`, `LongWordToStr`, `PWM1_Set_Duty`, `PWM2_Set_Duty`, `ShortToStr`, `WordToStr` |
| 3 | `Lcd_Custom_Char`, `Lcd_Init`, `Lcd_Out_Cp`, `Motor1_Brake`, `Motor1_Stop`, `Motor2_Brake`, `Motor2_Stop` |
| 4 | `Lcd_Chr`, `Lcd_Out` |
| 5 | `Motor1_Forward`, `Motor1_Reverse`, `Motor2_Forward`, `Motor2_Reverse` |
| 6 | `Motor1_Set`, `Motor2_Set` |

### Button debounce

The active-high example drives RB1 after a stable press on RB0. The polling
loop samples at approximately 100 µs intervals without a timer. With the last
bounce at cycle 65,000, gpsim observed the LED turn on at cycle 168,817 (-O0)
and 167,790 (-O2). At 20 MHz these are 20.76 ms and 20.56 ms of stable input.

| Example | Words -O0 / -O2 | RAM bytes | Additional words / bytes vs include-only | Internal calls |
|---|---:|---:|---:|---:|
| button | 124 / 105 | 17 | 97 / 85 words, 12 bytes | Button 0 |

### ADC sampling

The ADC example connects a 10 kΩ potentiometer to AN0 and indicates the midpoint
on RB1. XC8 reports 106/93 program words at -O0/-O2 and 11 bytes RAM at each
level, or 79/73 words and 6 bytes above the include-only fixture. The deepest
internal paths are ADC_Get_Sample 0, ADC_Init_Advanced 0, ADC_Init 1 and ADC_Read 2.

### HD44780 character LCD

In the A9 build, the complete `lcd_hello` example uses 1779/1689 words and 89/89 RAM bytes at -O0/-O2. With the default pins, gpsim decodes “Hello EasyPIC” and the counter, including a raw 0x03 Return Home followed by data. Both builds have zero modeled busy-time violations.

At the earlier LCD implementation commit, the `lcd_hello` example used 840/766 program words and 39/39 RAM bytes at -O0/-O2. Compared with the include-only fixture this adds 813/746 words and 34/34 bytes.

- 1 internal calls — `Lcd_Chr_Cp`, `Lcd_Cmd`.
- 2 internal calls — `Lcd_Custom_Char`, `Lcd_Init`, `Lcd_Out_Cp`.
- 3 internal calls — `Lcd_Chr`, `Lcd_Out`.

### DC motor control

The `motor_hbridge` example uses 624/548 program words and 43/43 RAM bytes at -O0/-O2. Compared with the include-only fixture this adds 597/528 words and 38/38 bytes.

- 0 internal calls — `Motor1_Stop`, `Motor2_Stop`.
- 3 internal calls — `Motor1_Brake`, `Motor1_Forward`, `Motor1_Reverse`, `Motor1_Set`, `Motor2_Brake`, `Motor2_Forward`, `Motor2_Reverse`, `Motor2_Set`.

### UART text reception

The `uart` example uses 278/231 program words and 31/31 RAM bytes at -O0/-O2. Compared with the include-only fixture this adds 251/211 words and 26/26 bytes.

- 0 internal calls — `UART1_Data_Ready`, `UART1_Read`, `UART1_Tx_Idle`, `UART1_Write`.
- 1 internal calls — `UART1_Read_Text`, `UART1_Write_Text`.

### Software UART receive cancellation

The `soft_uart` example uses 267/223 program words and 17/17 RAM bytes at -O0/-O2. Compared with the include-only fixture this adds 240/203 words and 12/12 bytes.

- 0 internal calls — `Soft_UART_Read`, `Soft_UART_Write`.
- 1 internal calls — `Soft_UART_Write_Text`.

### Numeric conversions

The `conversions` example uses 1892/1697 program words and 135/135 RAM bytes at -O0/-O2. Compared with the include-only fixture this adds 1865/1677 words and 130/130 bytes.

- 0 internal calls — `Ltrim`, `Rtrim`.
- 1 internal calls — `Bcd2Dec`, `Bcd2Dec16`, `ByteToHex`, `Dec2Bcd`, `Dec2Bcd16`, `FloatToStr`, `IntToHex`, `LongIntToHex`, `LongWordToHex`, `ShortToHex`, `WordToHex`.
- 2 internal calls — `ByteToStr`, `IntToStr`, `IntToStrWithZeros`, `LongIntToStrWithZeros`, `LongToStr`, `LongWordToStr`, `LongWordToStrWithZeros`, `ShortToStr`, `StrToInt`, `StrToWord`, `WordToStr`, `WordToStrWithZeros`.

### Integer Sprint formatting

The `sprint` example uses 1327/1165 program words and 116/116 RAM bytes at -O0/-O2. Compared with the include-only fixture this adds 1300/1145 words and 111/111 bytes.

- 1 internal calls — `ep_sprint`.

### XC8 floating-point math

For the `math` example, connect RB1 through a 1 kΩ resistor and an LED to ground.
The LED lights when the square root of the volatile input 9 equals 3. The
example uses 894/832 program words at -O0/-O2 and 64 bytes of RAM at both.
`sqrt` has zero internal calls in the single-function fixture. The example also
links the floating-point equality helper. See the [per-function measurements](mikroc-compatibility.md#xc8-floating-point-math-on-pic16f877a)
for the other 20 routines. The library uses no timers for these calculations.

### Character classification

Connect a 5 V compatible serial adapter's TX to RC7 and RX to RC6 with a
common ground. At 9600 8N1 the `ctype` example echoes lowercase ASCII as
uppercase and passes other bytes through. It uses 132/106 program words at
-O0/-O2 and 15 bytes of RAM at both. All 13 XC8 character macros expand
without calls in the compile fixture. They use no peripheral or timer.

### String and memory operations

Connect RC6 to the RX of a 5 V compatible serial adapter and join grounds.
The `string` example prints `blue` at 9600 8N1. It uses 200/167 words at
-O0/-O2 and 30 bytes of RAM at both. The fixture calling all 19 operations uses
2162/1929 words and 60 bytes with both flash and RAM sources. The routines use no peripherals or timers.

| Internal calls at both levels | Routines |
|---:|---|
| 0 | memset |
| 1 | memchr, memcmp, memcpy, memmove, strcat, strchr, strcmp, strcpy, strlen, strncat, strncmp, strncpy |
| 2 | strcspn, strpbrk, strrchr, strspn, strstr |
| 3 | strtok |

### Standard integer and conversion utilities

Connect RC6 to the RX of a 5 V compatible serial adapter and join grounds. The
`stdlib` example sends `511` at 9600 8N1 after parsing the hexadecimal text
`1ff`. It uses 636/530 words at -O0/-O2 and 29 RAM bytes at both.
The utilities themselves use no timer or I/O.

| Internal calls at both levels | Routines |
|---:|---|
| 0 | abs, labs, max, min, srand, xtoi |
| 1 | atoi, atol, div, ldiv, rand, uldiv |
| 2 | atof (XC8 strtof) |

### Integer trigonometry

Connect RB1 through a 1 kΩ resistor and an LED to ground. Both 45-degree
projections round to 707 and the example lights the LED. It uses 501/458
program words at -O0/-O2 and 24 RAM bytes. Both `sinE3` and `cosE3` reach
two internal calls when reading the quarter-wave table. The XC8 call graph
omits the ROM dispatch instruction. The measurement tool includes it from
the assembly listing. Neither function uses a timer.

### Gregorian calendar conversions

The `time` example lights an LED from RB1 through 1 kΩ to ground when UTC
epoch 951782400 decodes to Tuesday 29 February 2000. It uses 1253/1115
program words at -O0/-O2 and 63 bytes of RAM at both. Date-to-epoch and
epoch-to-date each use one internal call at maximum, and `Time_dateDiff`
uses two. Calendar arithmetic needs no oscillator peripheral or timer.

### Matrix keypad

Connect the four row wires to RD0–RD3 in order and the four columns to RD4–RD7.
Pull each column up to VDD with 10 kΩ. Connect LEDs through 1 kΩ to ground
on RB0–RB4 to read the binary result. Idle gives 0, row 2 column 3 gives 7,
and row 4 column 4 gives 16. The example uses 299/280 program words at
-O0/-O2 and 10 RAM bytes at both. Init and Press use zero internal calls and
Click uses one. Scanning uses no timer. Without isolation diodes, a three-key
combination can connect an extra row and column electrically.

### Sound

Connect RB1 to the logic input of a passive piezo driver and join grounds.
The example plays 1 kHz for 100 ms with 500 ms of silence between tones.
At 20 MHz gpsim recorded 100 pulses per burst and periods of 5023/4946
instruction cycles at -O0/-O2 (995/1011 Hz). The example uses 1093/988
program words and 57 RAM bytes. Init and Play each use one internal call
at maximum. Sound uses no hardware timer. RA4 needs an external pull-up.

### Software I²C

Pull RD0 (SCL) and RD1 (SDA) up to VDD with 4.7 kΩ each. Connect an LED
through 1 kΩ from RB1 to ground. With just the pull-ups, a logic analyzer
shows START, 0xA5 MSB first, NACK, then STOP, and RB1 lights. A target that
acknowledges address 0x52 for reading holds RB1 low. The example uses
505/421 words at -O0/-O2 and 13 RAM bytes. Init, Start, Write, Read and Stop
each use one internal call. Break is an ISR-safe flag store with zero calls.
No timer or MSSP is needed.

### Software SPI

Connect RD4 (SDO) to RD3 (SDI), attach a logic analyzer to RD2 (clock), and
connect an LED through 1 kΩ from RB1 to ground. The example lights RB1 after
receiving its own 0xA5. gpsim measured clock periods of 257–258 cycles at
-O0 and 251–252 at -O2, or about 19.4/19.9 kHz at 20 MHz. The example uses
294/275 words and 11 RAM bytes. Init and Read have zero internal calls and
Write has one. No timer or MSSP is used.

### DS18B20 and OneWire

Power one DS18B20 from VDD, join grounds, and connect DQ to RD0 with a
4.7 kΩ pull-up to VDD. Connect an LED through 1 kΩ from RB1 to ground.
After conversion, a valid reading of 25 °C or warmer lights RB1 until the
next sample. The example uses 832/774 words at -O0/-O2 and 38 RAM bytes.
All three OneWire calls have one internal call at maximum. At 20 MHz, gpsim
measured a 481 µs reset low, 5.4–5.8 µs write-one lows and 61.6–62 µs
write-zero lows. Its sensor peer supplied a valid 25 °C scratchpad and a
second with a corrupted CRC. Only the valid reading lit RB1. No timer is used.

### Manchester link

For an echo test, connect the sender's TX (default RD2) to the example's RX
(RD3), join grounds, and monitor the example's RD2 with a logic analyzer.
A transmitted 0xA6 appears on PORTB and is echoed at 500 bit/s. The receiver
must already be listening. The example uses 609/540 program words and 30 RAM
bytes. Send, Send_Init and the Break macro make zero internal calls. Receive,
Receive_Init and Synchro each make one. The link uses no timers.

### PS/2 keyboard

Connect a 5 V PS/2 keyboard's DATA to RD0 and CLK to RD1; pull each line to
5 V with 4.7 kΩ and join grounds. Connect RC6 to a 5 V compatible serial
adapter RX at 9600 8N1. Holding Shift while pressing A prints `A`; releasing
Shift and pressing A prints `a`. gpsim reproduced those events and rejected
a bad-parity frame at both optimization levels. The example uses 1291/1142
program words and 46 RAM bytes. Config uses zero internal calls and Key_Read
uses two. The driver uses no timer.

### RS-485

Connect the transceiver DI to RC6, RO to RC7 and tied DE/active-low RE to
RD2. Connect the A/B pair and a ground reference to a second compatible
RS-485 node. Terminate the pair at its ends. At 9600 8N1 the example at
address 7 echoes a received payload. gpsim sent one byte and observed the
reply plus DE remaining asserted through the final stop bit. The example
uses 1059/925 words and 63 RAM bytes. Master and slave Init use zero
internal calls, Send and Receive each use two. UART1 is the only peripheral.

### Program flash

The example reserves word addresses 0x1FF8 through 0x1FFF in the linker map.
Connect RB1 through 1 kΩ and an LED to ground. Successful readback of four
programmed 14-bit words lights RB1. The example skips the write when all
four already match. gpsim observed four latch loads and successful readback
at both levels. XC8 used 789/748 program words and 42/41 RAM bytes, including
the reserved program words. Read has zero internal calls. Write has at most
one when reading the source from ROM. Code execution pauses during the final
erase/write, typically 4 ms per DS39582C §3.6. No timer is claimed.

### MCP23S17 expander

Connect SCK/SDI/SDO on the PIC to MCP23S17 SCK/SO/SI (RC3/RC4/RC5).
Connect RB0 to CS and RB1 to RESET, strap A0–A2 to ground, and join supply
and ground. Connect GPA0 through 1 kΩ and an LED to ground. The example
sets GPA0 as output and lights the LED. gpsim checked the SPI bytes sent to
IODIRA and OLATA. The example uses 681/629 words and 41 RAM bytes. Init and
Init_Advanced have depth two, AB operations depth one, and single-register
operations depth zero. The expander uses the MSSP in SPI mode and no timer.

### KS0108 graphic LCD

Connect D0–D7 to RD0–RD7. Connect CS1, CS2, RS, RW, EN and active-low RESET
to RB0–RB5 in order. This wiring expects active-high chip selects. Set the
contrast voltage to suit the panel. The example clears the display and draws
`Hi` at x=60 on page 2, across the controller boundary. gpsim decoded the
write bus, and the host model checked dummy reads and pixel updates.
The example uses 1766/1683 words and 74 RAM bytes. It uses no hardware timer.

| Maximum internal calls | Operations |
|---:|---|
| 0 | Set_Side, Set_Font, Set_Ext_Buffer |
| 1 | Set_X, Set_Page, Read_Data, Write_Data, Fill, Dot, Write_Char, Write_Text, Image |
| 2 | Init, Line, H_Line, V_Line, Rectangle, Box, rounded rectangles, circles, PartialImage, Ext_Image, Ext_PartialImage |

An application-supplied external reader must also fit its caller's remaining stack.

### T6963C graphic LCD

For the 240×128 example, select the 8-pixel font on the panel. Connect
D0–D7 to RD0–RD7, WR/RD/C-D/RESET to RB0–RB3 in order, and CE to ground.
Set panel contrast and power to the panel specification. The example displays
`PIC` in the first three text cells. gpsim decoded controller RAM settings
and character-ROM bytes at both levels. The example uses 1948/1847 program
words and 90/92 PIC RAM bytes. A complete external VRAM panel uses 4320
bytes for this geometry. Two independent panels require 8640 on the display.
No MCU timer is needed.

Raw command/data, ready, cursor height and reader registration have depth
zero. Pointer, dot/bit, text, ordinary fills, panel selection, cursor/layer
controls and full images reach one internal call. Init, panelFill, shapes,
sprites and partial images reach two, excluding the user's callback body.

### Epson S1D13700

Use a 320×240 single-panel module configured for the generic indirect 8080
interface. Connect D0–D7 to RD0–RD7 and WR, RD, A0, RESET and CS to
RB0–RB4 respectively. Join grounds and use the panel's specified supply,
contrast and logic levels. A 5 V PIC needs a level translator for
non-5 V-tolerant inputs and a bidirectional translator for the data bus.
The example clears the text layer and displays `PIC` in the first three
cells. At both optimization levels gpsim decoded those cells and the
space at address 1199. The host model also exercised graphics RAM.

The example occupies 1878/1817 words at -O0/-O2 and 82 bytes of PIC RAM at
both levels. The driver reserves nine bytes of persistent working state only
when linked. It uses no timer. Raw command, read and write operations have
internal depth zero. Init, fills, cursor, layer, text, dot and full-image
operations have depth one. Lines, shapes and partial images reach depth two.

### SPI HD44780 (4-bit)

Wire RC3/RC4/RC5 to MCP23S17 SCK/SO/SI, RB0 to CS and RB1 to RESET. Ground A0–A2 and LCD RW. Connect GPB4–GPB7 to LCD D4–D7, GPB2 to RS and GPB3 to E. Set contrast. The example shows PIC on row 2 starting at column 3. gpsim decoded the startup nibbles, cursor address and three characters. No timer is used.

The example uses 1690/1625 words and 77/77 RAM bytes at -O0/-O2.

0 internal calls for `position`.

1 internal call for `send`.

2 internal calls for `chr`, `text`.

3 internal calls for `config`.

### SPI HD44780 (8-bit)

Wire RC3/RC4/RC5 to MCP23S17 SCK/SO/SI, RB0 to CS and RB1 to RESET. Ground A0–A2 and LCD RW. Connect GPB0–GPB7 to D0–D7, GPA2 to RS and GPA4 to E. The example shows PIC on row 2 at column 3. gpsim decoded the enable strobes and all three characters. No timer is used.

The example uses 1505/1440 words and 71/71 RAM bytes at -O0/-O2.

0 internal calls for `position`.

1 internal call for `send`.

2 internal calls for `chr`, `text`.

3 internal calls for `config`.

### SPI KS0108 graphic LCD

Connect RC3/RC4/RC5 to MCP23S17 SCK/SO/SI, RB0/RB1 to CS/RESET and A0–A2 to ground. Connect GPB0–7 to D0–7 and GPA0–5 to CS1, CS2, RS, RW, E and RESET on an active-high-select KS0108 panel. Set panel contrast. The example writes Hi at column 60, page 2. gpsim reconstructed the H across both controllers. No timer is used.

The example uses 2054/1933 words and 109/109 RAM bytes at -O0/-O2.

0 internal calls for `reserve`, `set_font`, `set_reader`.

1 internal call for `bus`, `inset`, `set_side`.

2 internal calls for `dot`, `fill`, `image`, `init_controller`, `raw`, `set_page`, `set_x`, `text`.

3 internal calls for `axis`, `external`, `init`, `line`, `partial`, `shape`.

### SPI T6963C graphic LCD

Connect RC3/RC4/RC5 to MCP23S17 SCK/SO/SI, RB0/RB1 to CS/RESET and A0–A2 to ground. Connect GPB0–7 to D0–7 and GPA0–3 to WR, RD, C/D and RESET. Ground panel CE. Select an 8-pixel font and set panel contrast. The 240×128 example writes PIC in the first three text cells. gpsim decoded both memory home addresses, widths and text writes. No timer is used.

The example uses 2422/2279 words and 117/119 RAM bytes at -O0/-O2.

0 internal calls for `reserve`, `set_reader`.

1 internal call for `inset`, `io`.

2 internal calls for `bit`, `config`, `cursor`, `dot`, `enable`, `fill`, `image`, `panel`, `ptr`, `text_run`.

3 internal calls for `init`, `line`, `panel_fill`, `partial`, `shape`.

### Resistive touch panel

Use the four-wire MikroE TouchPanel Controller transistor board. Wire DriveA/DriveB to RC0/RC1 and BOTTOM (ReadX)/LEFT (ReadY) to AN0/AN1. Connect the panel ribbon, supply and ground. A press produces pairs of binary x/y bytes on RC6 at 9600 8N1. The example maps 128×64 pixels. gpsim applied 2.5 V and 4.8 V, observed both drive phases and decoded (63, 2). The press, release and calibration cases used the host ADC model. No timer is used.

The example uses 1893/1759 words and 121/121 RAM bytes at -O0/-O2.

0 internal calls for `get`, `input`, `reserve`, `set`.

1 internal call for `axis`, `init`, `pressed`, `scale`.

2 internal calls for `calibrate`, `coordinates`.

### MCP2515 CAN over SPI

Wire RC3/RC4/RC5 to SCK/SO/SI, RC0 to CS and RC2 to active-low RESET. Match the voltage levels and fit the MCP2515 oscillator. With a 16 MHz crystal the example configures 500 kbit/s and uses internal loopback. RB0 lights after receiving ID 0x321 and its two-byte payload. The gpsim check decoded the timing registers and transmit request. The external CAN bus and arbitration need a transceiver and physical testing.

The example uses 2752/2374 words and 139/137 RAM bytes at -O0/-O2.

0 internal calls for `pack`, `reg`.

1 internal call for `filter`, `mode`, `receive`, `send`, `timing`.

2 internal calls for `init`.

### Raw SD/MMC storage

Use a 3.3 V socket and electrically compatible SPI levels between the PIC and card. Wire RC3 to CLK, RC5 to DI, RC4 to DO and RC0 to CS. Provide a pullup on DO. The read-only example lights RB0 and sends the first 16 bytes of sector zero on RC6 at 9600 8N1. RB1 indicates initialization or read failure. gpsim checked start clocks, CMD0 CRC and the missing-card indication. The host card model checked reads, writes, token rejection and both address conventions.

The example uses 2304/1960 words and 105/103 RAM bytes at -O0/-O2.

0 internal calls for `end_read`, `read`, `ready`, `reserve`, `token`, `write`.

1 internal call for `command`, `end_write`.

2 internal calls for `init`, `register`, `start`.

### Memory manager

Connect RB0 through a 1 kΩ resistor and LED to ground. The example allocates two blocks, writes sentinel bytes, frees both blocks and lights the LED when the arena has coalesced. gpsim observed RB0 high at both levels. No timer or dedicated peripheral is used.

The example uses 1665/1589 words and 113/113 RAM bytes at -O0/-O2.

0 internal calls for `alloc`, `available`, `free`, `reserve`.

### PrintOut

Wire RC6 to a 5 V-compatible serial receiver and join grounds. At 9600 8N1 the example prints ID=002A count=-7%. Both gpsim builds reproduced the complete byte stream. The measured two-call path includes the UART callback body.

The example uses 2150/1989 words and 119/119 RAM bytes at -O0/-O2.

2 internal calls for `PrintOut`.

### Active SPI port

Connect RC6 to a compatible serial receiver and attach a logic analyzer to RC3/RC5. The example first sends 0xA5 through the MSSP, then selects an inverting reader and a serial writer. gpsim decoded 0xA5 on both peripherals. The callback body in this example adds one UART call.

The example uses 1231/1171 words and 63/63 RAM bytes at -O0/-O2.

0 internal calls for `reserve`, `select`.

1 internal call for `read_active`.

2 internal calls for `write_active`.

### PIC built-in routines

Wire RB0 to an oscilloscope and RC6 to a 9600 8N1 serial receiver with common ground. At 20 MHz the example produces a nominal four-millisecond pulse and sends byte 0x87. gpsim measured 20117/20095 instruction cycles at -O0/-O2. The routines use no hardware timer.

The example uses 1591/1504 words and 101/101 RAM bytes at -O0/-O2.

Byte and word operations, frequency queries and Swap have depth zero. VDelay_Advanced_ms has depth one, including the XC8 arithmetic helper.

### Hardware I²C and internal EEPROM

At 20 MHz, connect an address-0x50 EEPROM to RC3 (SCL) and RC4 (SDA)
with 4.7 kΩ pull-ups to the bus supply and a common ground. The `i2c`
example lights RB0 after an address ACK at 100 kHz, or RB1 on failure.
The `eeprom` example writes 0x5A to internal EEPROM address 0x10 once
per reset and lights RB0 after matching readback. Use series resistors for
the LEDs. Both indicators were checked in gpsim at both optimization levels.

| Example | Words -O0/-O2 | RAM bytes -O0/-O2 | Deepest internal calls |
|---|---:|---:|---:|
| i2c | 1228/1148 | 62/62 | 1 |
| eeprom | 1034/1005 | 57/57 | 1 |

### Dual-channel PWM

Connect a scope ground to board ground and probe RC2 (CCP1) and RC1 (CCP2).
The `pwm` example sets both channels to 5 kHz. RC2 is high for 50 µs
and RC1 for 150 µs of each 200 µs period. Both gpsim builds checked
the Timer2 prescaler, period and ten-bit compare registers.

| Words -O0/-O2 | RAM bytes -O0/-O2 | Maximum internal calls |
|---:|---:|---|
| 1217/1174 | 76/76 | Init calls one leaf, Set_Duty goes two levels deep, Start and Stop are leaves |

### MFRC522 reader

At 20 MHz the default SPI clock is Fosc/64 (312.5 kHz). Connect RC3 to SCK,
RC5 to MOSI, MISO to RC4, RC0 to SDA/SS and RC2 to RST. Power the reader
at 3.3 V and use compatible levels in both directions between it and a 5 V PIC.
Join grounds. Connect RC6 to a compatible TTL serial receiver at 9600 8N1.
At reset the example prints the version byte, usually 91 or 92. Present a
four-byte UID tag to see eight hex digits once. Removing it for at least
three polls lets the same tag register again.

| Example | Words -O0/-O2 | RAM bytes -O0/-O2 | Calls below main |
|---|---:|---:|---:|
| rc522 | 2022/1870 | 116/116 | 4/4 |

Internal depths measured in the all-API listing at both levels are 0 for
`RC522_Read` and `RC522_Write`, 1 for `RC522_AntennaOn` and
`RC522_Transceive`, 2 for `RC522_Init`, `RC522_Request` and `RC522_Anticoll`,
and 3 for `RFID_Init` and `RFID_GetCard`. The linker reserves seven state
bytes when used and zero in the include-only test. gpsim checked the SPI
divider, reset command, version read and seven-bit REQA. The host reader
model checked UID handling, capacity, collision, BCC and partial frames.
Physical reader operation has not been tested.

### R307 fingerprint sensor

At 20 MHz, connect RC6 (TX) to sensor RX through a 2.2 kΩ series / 3.3 kΩ
to ground divider if the sensor uses 3.3 V logic. Connect sensor TX through
a suitable 3.3 V to 5 V buffer to RC7 (RX), and join grounds. For the
SN74LS245N bench arrangement, use A1 pin 2 to B1 pin 18, tie DIR high and
/OE low, power it at 5 V, and pull B1 up to 5 V with 2.2 kΩ. Tie unused A
inputs low. Supply the sensor according to its module label. Use a
resistor in series with each indicator LED.

After reset and password verification the example lights RB0. A valid
template count lights RB1 and puts its low byte on RD0–RD7. On an empty
module both RB indicators light and all eight RD outputs are low. The
example only queries the sensor.

| Linked image | Flash words -O0/-O2 | RAM bytes -O0/-O2 | Calls below main -O0/-O2 |
|---|---:|---:|---:|
| Example | 1744/1565 | 102/100 | 3/3 |
| All public operations | 2564/2295 | 110/108 | 4/4 |

| Internal depth at both levels | Public functions |
|---:|---|
| 0 | `fp_send`, `fp_flush`, `fp_read_byte`, `fp_get_reply` |
| 1 | `fp_command`, `fp_verify_password`, `fp_gen_img`, `fp_img2tz`, `fp_reg_model`, `fp_delete_all` |
| 2 | `fp_init`, `fp_store`, `fp_search_lib`, `fp_wait_remove`, `fp_save`, `fp_delete`, `fp_count` |
| 3 | `fp_identify`, `fp_capture`, `fp_enroll` |

The driver reserves 19 bytes when used. gpsim exchanged password and
template-count packets with the PIC at both optimization levels. Host
tests exercised enrolment, malformed packets and timeout paths. Physical
sensor testing is pending.

### HC-SR04 sonar

At 5 V connect VCC and GND to the sensor and PIC, RD0 to TRIG and ECHO to
RD1. Connect RC6 to a TTL serial receiver at 9600 8N1 and an LED with a
series resistor to RB0. Aim a flat target perpendicular to the beam about
170 mm away. The example prints the range in millimetres and lights RB0
within 250 mm. Aim into open space to see `none` when no echo arrives.

Timer0 uses the internal instruction clock with prescaler 1:16. The
driver preserves RBPU and INTEDG, disables the Timer0 interrupt, and
polls T0IF. Clocks from 1 to 20 MHz are supported. Interrupts may run
during ranging. Keep latency below a Timer0 wrap (819.2 µs at 20 MHz)
and short relative to the echo. The rising-edge and high-time limits are
4 and 24 ms by default, rounded up to a whole wrap. Set
`SONAR_ECHO_TIMEOUT_US` to tune the high-time limit.

| Linked image | Flash words -O0/-O2 | RAM bytes -O0/-O2 |
|---|---:|---:|
| One-channel serial example | 1748/1622 | 95/95 |
| Four channels, all APIs | 1850/1736 | 112/112 |

Internal depths at both levels are 0 for `Sonar_Init`, `Sonar_Present` and
`Sonar_FloorMM`, 1 for `Sonar_ReadMM`, and 2 for `Sonar_Calibrate` and
`Sonar_Update`, including the XC8 long multiply. The linker reserves
4 bytes per sensor plus one byte for the next channel. gpsim measured
10.6 µs trigger pulses, converted a 1 ms echo to 171/170 mm at -O0/-O2
and reported a missing echo on the next reading. Physical testing is pending.

### Timer1 servo

Connect RB0 and RB1 to two servo signal inputs or a logic analyser.
Power the servos from a supply rated for their current and join its ground
to PIC ground. At 20 MHz the two-channel example requests 1 ms on RB0 and
2 ms on RB1, repeated every 20 ms. The second pulse begins about 10 ms
after the first. On a servo the two signals command different positions.

| Linked image | Flash words -O0/-O2 | RAM bytes -O0/-O2 |
|---|---:|---:|
| Two-channel example | 1335/1284 | 88/88 |
| One channel, variable width | 1275/1227 | 89/89 |

Timer1 runs at Fosc/4, prescaler 1:1. `Servo_Init` has internal depth 0,
`Servo_Set_us` depth 1 including XC8 arithmetic, and `SERVO_ISR` depth 0.
The listings also give depth 1 for setting a variable width at 18.432 MHz.
The frame flag is a field read. State costs 6 bytes for one channel or 8
for two (10 bytes with `SERVO_ALIGNED`). In gpsim the pulses lasted 1.018 and 2.018–2.019 ms with a
20.063–20.066 ms period. Software interrupt latency adds to the scheduled
timer intervals. Physical testing is pending.

### DFPlayer Mini

Wire RC6/TX through 1 kΩ to DFPlayer RX and join PIC and player grounds.
Supply the player at its specified voltage, connect a suitable speaker to
SPK1/SPK2 and insert a FAT-formatted card containing `/MP3/0001.mp3`.
After startup the example sets volume 18 and plays that file once.

| Linked image | Flash words -O0/-O2 | RAM bytes -O0/-O2 |
|---|---:|---:|
| Default 64-byte queue example | 1308/1264 | 144/144 |
| All APIs, 32-byte queue | 1369/1328 | 112/112 |

The driver reserves the queue size plus three bytes when used. Internal
depths at both levels are 0 for `DF_Push` and `DF_Task`, 1 for `DF_Frame`
and `DF_Flush`, 2 for `DF_PlayTrack`, `DF_PlayMp3Folder` and `DF_SetVolume`,
and 3 for `DF_Init`. gpsim decoded the complete volume and 0x12 frames.
Host tests checked ring wrap, full-queue frame rejection and 16-bit track
numbers. Physical playback testing is pending.

### AT24C external EEPROM

For the example use a 24C256 with A0–A2 and WP at ground, VCC and GND
connected according to the chip rating, and a common PIC ground. Wire RC3
to SCL and RC4 to SDA, each with a 4.7 kΩ pull-up to a compatible rail.
Reserve addresses 0x003F and 0x0040 for the example. It writes 0x5A and
0xC3 on opposite sides of a 64-byte page boundary. RB0 lights after the
write completes, and RB1 lights after both bytes read back correctly.

| Linked image | Flash words -O0/-O2 | RAM bytes -O0/-O2 |
|---|---:|---:|
| 24C256 example | 1905/1697 | 90/90 |
| All APIs, 24C512 at 0x57 | 1895/1694 | 88/88 |

`AT24C_Init` issues a leaf call (internal depth 0). `AT24C_Ready`,
`AT24C_Read` and `AT24C_Write` each measure depth 3 at both levels.
The 32/64-kbit chips use 32-byte pages, 128/256 use 64-byte pages, and
512 uses 128-byte pages. gpsim verified the two writes and sequential
read on a 24C256 model. A separate host model enforced page wrap and
busy NACKs. Physical testing is pending.

### Four-byte UART link

Use one PIC for the `link_tx` example and one for `link`. Connect RD7 on
the transmitter to RC7 on the receiver with a common ground and matching
logic levels. The transmitter sends `AA 41 12 06` at 9600 8N1 every
half second. The receiver displays 0x12 on PORTD and toggles RB0 for each
accepted frame. A TTL serial source can supply those four binary bytes in
place of the transmitter. Hardware TX mode uses RC6.

| Linked image | Flash words -O0/-O2 | RAM bytes -O0/-O2 |
|---|---:|---:|
| UART1 receiver | 1410/1318 | 92/92 |
| Software TX example | 1056/1031 | 64/64 |
| Hardware TX compile fixture | 1028/1001 | 58/58 |

Internal depths are 1 for receiver `Link_Init`, 0 for transmitter
`Link_Init`, 1 for `Link_Send` on either transport, 0 for `Link_Poll`
and 0 for the `Link_RxIsr` expansion. The default receiver state uses
22 bytes. Transmitter-only builds allocate no receive queue. gpsim
decoded the RD7 signal and recovered two frames after a corrupted prefix
on RC7. Physical testing is pending.
