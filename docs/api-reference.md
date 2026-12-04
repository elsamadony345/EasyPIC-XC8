# API reference

Status legend: **mikroC** = same name and argument order as mikroC PRO for PIC;
**ext** = EasyPIC extension (no mikroC equivalent). All functions are `static` in headers.

## Setup macros (define before `#include "EasyPIC.h"`)

| Macro | Default | Meaning |
|---|---|---|
| `_XTAL_FREQ` | *required* | oscillator frequency in Hz, e.g. `20000000UL` |
| `EASYPIC_NO_CONFIG` | off | do not emit `#pragma config` (you write your own) |
| `EASYPIC_DOT_SYNTAX` | off | SFRs become unions: `PORTB.F1`, whole byte `PORTB.value` |
| `LCD_RS` ... `LCD_D7_Direction` | RB4,RB5,RB0-RB3 | LCD pins (all 12 or none) |
| `LCD_RW`, `LCD_RW_Direction` | not used | optional R/W pin, driven low |
| `LCD_COLUMNS` | 16 | row 3/4 start addresses (use 20 for 20x4) |
| `MOTOR1_DRIVER`, `MOTOR2_DRIVER` | `MOTOR_DRIVER_HBRIDGE` | or `MOTOR_DRIVER_SINGLE` |
| `MOTOR1_IN1`, `MOTOR1_IN2` (+ `_Direction`) | RD0, RD1 | H-bridge direction pins |
| `MOTOR2_IN1`, `MOTOR2_IN2` (+ `_Direction`) | RD2, RD3 | |
| `MOTOR_USE_MOTOR2` | off | enable motor 2 (PWM2 / RC1) |
| `MOTOR_PWM_FREQ` | 5000 | Hz |
| `MOTOR_REVERSE_DELAY_MS` | 20 | off-time before a direction change |
| `SOFT_UART_TX`, `SOFT_UART_TX_Direction` | not used | software UART TX pin (enables `Soft_UART_Write`) |
| `SOFT_UART_RX`, `SOFT_UART_RX_Direction` | not used | software UART RX pin (enables `Soft_UART_Read`) |
| `SOFT_UART_BAUD` | 9600 | software UART baud, 1200..57600 at 20 MHz |
| `SOFT_UART_RX_TIMEOUT_MS` | 100 | how long `Soft_UART_Read` waits for a start bit |

Define `EASYPIC_RESERVE_TIMER0`, `EASYPIC_RESERVE_TIMER1`, or
`EASYPIC_RESERVE_TIMER2` above the include when an application configures that
timer directly. A library attempting to own the same timer then fails to build.

## Registers and pins

| Form | Example | Notes |
|---|---|---|
| whole SFR (native XC8) | `TRISB = 0; PORTB <<= 1;` | default mode |
| `Rxn_bit`, `TRISxn_bit` (mikroC) | `RB1_bit = 1; TRISB1_bit = 0;` | all modes; A0-5, B0-7, C0-7, D0-7, E0-2 |
| `REG_Fn` / `REG_Bn` (ext) | `PORTB_F1 = 1; INTCON_F7 = 0;` | all modes, any of 51 SFRs, n = 0..7 |
| `REG.Fn` / `REG.Bn` (mikroC) | `PORTB.F1 = 1;` | only with `EASYPIC_DOT_SYNTAX` (or the translator) |
| `REG.value` (ext) | `PORTB.value = 0xFF;` | whole byte in dot mode |
| `EasyPIC_AllDigital()` (ext) | | ADCON1 = 0x06, CMCON = 0x07: PORTA/PORTE digital |
| `Button(&port, pin, time_ms, active_state)` (mikroC) | `Button(&PORTB, 0, 20, 0)` | 255 for a stable press, 0 on an inactive sample. Samples every 100 µs plus loop overhead. Zero ms checks immediately |

SFRs with bit aliases: PORTA-E, TRISA-E, TMR0, INTCON, PIR1, PIR2, TMR1L/H, T1CON, TMR2,
T2CON, SSPBUF, SSPCON, CCPR1L/H, CCP1CON, RCSTA, TXREG, RCREG, CCPR2L/H, CCP2CON, ADRESH,
ADCON0, OPTION_REG, PIE1, PIE2, PCON, SSPCON2, PR2, SSPADD, SSPSTAT, TXSTA, SPBRG, CMCON,
CVRCON, ADRESL, ADCON1, EEDATA, EEADR, EEDATH, EEADRH, EECON1.
Not included on purpose: STATUS, PCL, PCLATH, FSR, INDF (the compiler owns them).

## Delays

| Function | Argument | Notes |
|---|---|---|
| `Delay_ms(n)` (mikroC) | constant | exact, inline |
| `Delay_us(n)` (mikroC) | constant | exact, inline |
| `Delay_Cyc(n)` (mikroC) | constant | n x 10 instruction cycles |
| `Delay_1us()` ... `Delay_1sec()` (mikroC) | - | 1us 10us 22us 50us 80us 500us 5500us 1ms 5ms 8ms 10ms 100ms 1sec |
| `Vdelay_ms(t)` (mikroC) | variable, 0..65535 | loop of 1 ms steps |

## Conversions (mikroC)

`ByteToStr(u8, txt[4])`, `ShortToStr(s8, txt[5])`, `WordToStr(u16, txt[6])`,
`IntToStr(int, txt[7])`, `LongWordToStr(u32, txt[11])`, `LongToStr(s32, txt[12])` -
right-aligned, space padded. `Ltrim(txt)` strips leading spaces in place and returns `txt`.
`Dec2Bcd(u8)`, `Bcd2Dec(u8)`.

Zero-padded decimal routines `WordToStrWithZeros`, `IntToStrWithZeros`,
`LongWordToStrWithZeros` and `LongIntToStrWithZeros` take the same buffer
sizes as their space-padded counterparts. `LongToStrWithZeros` aliases the signed
long form. Negative numbers have a leading minus sign. The six `*ToHex` names
write uppercase hexadecimal with 2/4/8 digits for an 8/16/32-bit input.
Allocate one additional byte for the terminator. Signed hex uses the bit pattern.

`Rtrim` removes trailing ASCII spaces in place. `StrToWord` and `StrToInt`
parse a decimal prefix with optional leading whitespace and sign, modulo 65536.
`Dec2Bcd16` and `Bcd2Dec16` convert four packed decimal digits (0–9999).

`FloatToStr(value, out)` requires 14 bytes. It truncates the exact binary32
value to seven significant decimal digits and strips trailing fractional zeros.
Exponents below −4 or above 6 use scientific notation. Return codes are 0 for
finite values, 1 for positive infinity, 2 for negative infinity and 3 for NaN.

## ANSI C Math

Include `<math.h>` for the XC8 implementation of the standard functions. The
target header dispatches operations to binary32 routines. With XC8 v4.00,
pass a `float *` as the second argument to `modf`. The compatibility table
lists the linked cost for each routine and optimization level.

## Character classification

Include `<ctype.h>` and pass an unsigned character value or EOF. Save the input
in a local variable when it comes from a peripheral or an expression with side
effects. XC8 v4.00 implements several predicates as macros that read it twice.

## String and memory functions

Include `<string.h>` for byte strings and memory operations. Destination
buffers must be writable. Use `memmove` when the source and destination
overlap. `strtok` modifies its input and retains parser state between calls.

## Standard utilities

Include `<stdlib.h>` for XC8 numeric conversions, division and pseudo-random
numbers. EasyPIC adds `min(int, int)`, `max(int, int)` and `xtoi(s)`. The latter
returns an unsigned 16-bit value and accepts leading ASCII whitespace, an
optional sign, and hexadecimal digits. It stops at the first other character.
Each argument is evaluated once.

## Integer trigonometry

Pass an unsigned angle in degrees to `sinE3(angle)` or `cosE3(angle)`.
The signed integer result is the nearest thousandth, so `sinE3(30)`
returns 500. Both functions accept the full 16-bit input range.

## Gregorian calendar conversions

Use `TimeStruct` fields `yy` (four-digit year), `mo` (1–12), `md` (day of month),
`hh`, `mn`, and `ss`. `Time_dateToEpoch(&date)` returns signed 32-bit UTC
seconds since 1970-01-01. Invalid fields or dates outside the signed epoch range
return −1, which also represents 1969-12-31 23:59:59. `Time_epochToDate(epoch, &date)`
also sets `wd` to 0 for Monday through 6 for Sunday. `Time_dateDiff(&first, &second)`
returns second minus first. Supply valid dates with a difference in the signed
32-bit range. The conversions use Gregorian days of 86,400 seconds.

## Matrix keypad

Call `Keypad_Init()` once. `Keypad_Key_Press()` returns 0 for idle or a key
from 1 to 16 in row-major order. `Keypad_Key_Click()` waits for a stable press
and release and returns the first detected key. Set `KEYPAD_PORT` to PORTB,
PORTC or PORTD above the include. PORTD is the default. Connect rows to bits
0–3 and columns to bits 4–7, with a 10 kΩ pull-up per column.

## Sound

`Sound_Init(&PORTB, 1)` selects RB1. `Sound_Play(hz, duration_ms)` blocks
while emitting a square wave and leaves the pin low. Zero frequency or
duration produces silence. The frequency saturates at Fosc/2048 (9765 Hz at
20 MHz). Duration is rounded to whole periods of the resulting frequency. Configure
analog-capable pins for digital I/O first. Interrupt activity stretches pulses.

## Software I²C

Define `Soft_I2C_Scl`, `Soft_I2C_Sda` and both corresponding
`_Direction` pins to move SCL/SDA from RD0/RD1. Call `Soft_I2C_Init()`,
`Soft_I2C_Start()`, and `Soft_I2C_Write(byte)`. Write returns 0 for ACK and 1
for NACK, collision or cancellation. Start also generates repeated START.
`Soft_I2C_Read(1)` acknowledges a received byte and `Soft_I2C_Read(0)`
ends a read with NACK. Finish with `Soft_I2C_Stop()`. Clock stretching
waits for SCL to rise. An ISR can call the zero-stack `Soft_I2C_Break()`
to cancel that wait. Call Init again once the bus is free after a break or collision.

## Software SPI

Call `Soft_SPI_Init()` once. `Soft_SPI_Read(tx)` transmits and receives one
byte, MSB first. `Soft_SPI_Write(tx)` discards the received byte. Set all six
`SoftSpi_CLK`, `SoftSpi_SDI`, `SoftSpi_SDO` and matching `_Direction` macros
before the include to move the pins. Set up chip select separately.

## OneWire

Connect an external pull-up to the data line. `Ow_Reset(&PORTD, 0)` returns
0 for a detected presence pulse. `Ow_Write(&PORTD, 0, byte)` and
`Ow_Read(&PORTD, 0)` transfer bytes LSB first. Each time slot saves and
restores GIE. The example addresses one externally powered DS18B20 on the bus
and checks its scratchpad CRC before using the temperature.

## Manchester link

Call `Man_Send_Init()` then `Man_Send(byte)` for 500 bit/s output. The
idle level is high. Each frame starts low for 3 ms then high for 1 ms. The
eight bits follow MSB first, with a low-to-high mid-bit edge for one.
`Man_Receive_Init()` sets the input and waits for the first frame, returning
0 on success, 1 on framing error or 255 after `Man_Break()`. `Man_Synchro()`
acquires a frame and returns its approximate half-bit length in 10 µs units
or 255 on failure. Either call buffers the received byte. `Man_Receive(&err)`
consumes that byte or waits for another. A break from an ISR has zero calls.
Select each pin with `MANTXPIN` or `MANRXPIN` and its matching `_Direction`.

## PS/2 keyboard

Pull up clock and data to 5 V. After `Ps2_Config()`, poll
`Ps2_Key_Read(&value,&special,&pressed)` frequently. A return of 1 delivers
an event. Printable US-layout characters are ASCII. Special keys use the PIC
key codes, including Enter 13, Shift 21 and arrows 30–33. Pressed is 1 for
make and 0 for break. Parity errors and incomplete frames deliver no event.
Select `PS2_Data`, `PS2_Clock` and both `_Direction` settings before inclusion.

## RS-485

Initialize UART1 with the desired baud rate, then call `RS485Master_Init()`
or `RS485Slave_Init(address)`. Tie DE and active-low RE together on the
transceiver. Choose `RS485_rxtx_pin` and `RS485_rxtx_pin_direction` above
the include. Master_Send(data,n,address) and Slave_Send(data,n) send 0–3 bytes.
Call the corresponding Receive(buffer) frequently. A slave needs 6 bytes, a
master 7. Offsets 0–2 hold payload, 3 length, 4 receipt (255), 5 error (255)
and 6 the replying slave address for a master. Clear the flags after use.
Broadcast address 50 reaches all slaves except addresses 150 and 169.
On the wire, delimit with 96/A9 hex and escape 96/A9/7D as 7D followed by
the byte XOR 20 hex. The body is slave address, length (bit 7 for replies),
payload, and CRC-8 with polynomial 07 and initial value zero.

## Program flash

Call `FLASH_Read(word_address)` for a 14-bit program word. Define
`EASYPIC_FLASH_FIRST_WORD` and the exclusive `EASYPIC_FLASH_END_WORD` above
the include to enable `FLASH_Write(address, words)`. The four-word-aligned
interval reserves program space in the link. Pass four 16-bit words starting
at an aligned address inside that interval. The chip writes their low 14 bits
and automatically erases the destination block. An invalid constant address
is a compilation error. An invalid runtime write is ignored. Reprogramming
the firmware can reinitialize this region. It must be writable in the config bits.

## MCP23S17 port expander

Initialize SPI1 in mode 0 and call `Expander_Init(address)` with the A2:A0
strap value (0–7). The normal setup enables hardware addressing, uses BANK=0
and disables sequential addressing. `Expander_Init_Advanced(&port,pin,haen)`
selects the reset line and hardware addressing. `Expander_Read_Byte` and
`Expander_Write_Byte` accept a register address. Read_Port, Write_Port,
Set_DirectionPort and Set_PullUpsPort accept A, B or AB suffixes. In an AB
word the high byte belongs to port A. The aliases `Expander_Set_Direction_PortA`,
`Expander_Set_Direction_PortB` and `Expander_Set_Direction_PortAB` are also available. A direction bit of 1 selects input.
Select `SPExpanderCS` and `SPExpanderRST` with both `_Direction` macros.

## KS0108 graphic LCD

Use `Glcd_Init()` with a 128×64 dual-controller panel. The default data bus
is PORTD, controls CS1/CS2/RS/RW/EN/RST are RB0–RB5, active-high chip selects.
Set `GLCD_DataPort` to an 8-bit port. To remap controls, define all six control
signals and their `_Direction` pins. `Glcd_Set_Side(x)` selects the half
containing x. Set_X uses a column within that half and Set_Page selects 0–7.
Read_Data and Write_Data advance the logical column. Fill repeats a byte.
Dot, Line, H_Line, V_Line, Rectangle, Box, rounded rectangles, Circle and
Circle_Fill take pixel coordinates and a color (0 clear, 1 set, 2 invert).
Write_Char and Write_Text take (character or string, x, page, color).
The default printable ASCII font is 5×7. Set_Font selects a fixed-cell table
with width, height and first character code. Each glyph stores successive
eight-row pages, each with one byte per column, top pixel in bit zero.
Image loads 1024 bytes in page-major order. PartialImage draws the upper-left
portion of a source image at a pixel-aligned screen position. Set_Ext_Buffer
registers a reader for Ext_Image and Ext_PartialImage. The reader may return
a short chunk. A null or empty result stops the draw.

## T6963C graphic LCD

Initialize with `T6963C_init(width,height,fontWidth)`. Match the panel's font
strap (5–8 pixels per cell). The default data pins are RD0–RD7 and active-low
WR/RD, C/D and active-low RESET are RB0–RB3. Tie active-low CE to ground.
`T6963C_dataPort` and the four `T6963C_ctrl*` pin/direction pairs select
other wiring. Panel 0 uses graphic RAM followed by text RAM. Panel 1 has the
same layout immediately afterwards. DisplayGrPanel/DisplayTxtPanel select
what is visible; SetGrPanel/SetTxtPanel select the drawing destination.
Address units are controller RAM bytes. Text coordinates are character cells.
Graphics use pixel coordinates and BLACK, WHITE or INVERT. Raw bus operations
poll STA0 and STA1, with a bounded wait for a disconnected controller.
Images are row-major, high bit first within each 5–8 pixel cell. Use
Set_Ext_Buffer with Ext_Image/Ext_PartialImage to stream an external image.

## Epson S1D13700 graphic LCD

Use `S1D13700_Init(width,height)` with an S1D13700F01 in indirect,
single-panel, generic 8080 interface mode. Connect the eight data pins
and WR, RD, A0, RESET and CS. Override `S1D13700_DATA` and the named
control pins with their `_Direction` settings. The text layer uses the
internal 8×8 CGROM. The graphics layer follows the text RAM and accepts
row-major, MSB-first monochrome images. The controller's 32 KiB display
RAM holds both layers. Use Read_Parameter/Write_Parameter/Write_Command for
raw commands. Fill takes a byte, start address and length. GrFill/TxtFill
target a layer. Display_GrLayer/Display_TxtLayer/Display_Cursor select
off/on/flash. Set_Cursor sets shape and cell size minus one. Write_Char
and Write_Text take column, row and an overlay mode. Dot, lines, rectangles,
rounded rectangles, boxes and circles use pixels and colors 0/1/2.

## SPI HD44780 (4-bit)

Initialize SPI1, then call `SPI_Lcd_Config(address)` with the MCP23S17 address (0–7). Config resets the expander. Connect D4–D7 to GPB4–GPB7, RS to GPB2 and E to GPB3, with RW grounded. Out and Chr use one-based row and column coordinates. Out_Cp and Chr_Cp write at the current cursor. Cmd accepts the standard `_LCD_*` commands. Set `LCD_COLUMNS` for the offsets of rows 3 and 4.

## SPI HD44780 (8-bit)

Initialize SPI1, then call `SPI_Lcd8_Config(address)` with the MCP23S17 address (0–7). Config resets the expander. Connect D0–D7 to GPB0–GPB7, RS to GPA2 and E to GPA4, with RW grounded. Out and Chr use one-based row and column coordinates. Out_Cp and Chr_Cp write at the current cursor. Cmd accepts the standard `_LCD_*` commands. Set `LCD_COLUMNS` for the offsets of rows 3 and 4.

## SPI KS0108 graphic LCD

Call `SPI1_Init()` then `SPI_Glcd_Init(address)`. The fixed-cell font, drawing and bitmap operations use the same coordinates as their parallel counterparts. External bitmap callbacks take a 32-bit offset, count and returned count. Register them after initialization.

## SPI T6963C graphic LCD

Call `SPI1_Init()` then `SPI_T6963C_Config(width,height,font,address,wr,rd,cd,rst)`. Connect GPIOB to D0–D7 and select four distinct GPIOA control bit numbers. Ground CE and strap the panel font width. Commands, graphics/text layers, cursor, drawing, sprites and images follow the parallel T6963C API.

## Resistive touch panel

Use `TP_Init(width,height,readX,readY)` with two distinct AN channels. The two digital outputs DriveA and DriveB default to RC0 and RC1. Their direction overrides are required as a pair with both pins. ADC configuration enables the analog inputs and uses VDD/VSS. TP_Press_Detect returns 1 on contact. TP_Get_Coordinates returns 0 for a calibrated pixel and leaves both outputs intact on failure. The two corner calibration calls wait for contact and then release. Save or restore their four constants in left, right, bottom, top order. Either axis can run backwards.

## MCP2515 CAN over SPI

Call SPI1_Init, then CANSPIInitialize(SJW,BRP,PHSEG1,PHSEG2,PROPSEG,flags). Timing arguments are counts starting at one. At 16 MHz MCP2515 oscillator, (1,2,3,3,1) gives 500 kbit/s. Mode changes requesting a wait have a bounded poll. Program masks, filters and timing in configuration mode. CANSPIWrite returns 255 when it queues a frame. CANSPIRead returns 255 when it consumes one; provide an eight-byte receive buffer. Flags use the PIC 7.x bit conventions.

## Raw SD/MMC storage

Mmc_Init returns 0 on success and negotiates SDHC/SDXC block or SDSC/MMC byte addressing. Read_Cid and Read_Csd take 16-byte outputs. For a sector, call Mmc_Read_Start(sector), Mmc_Read_Chunk(buffer,count) repeatedly, then Mmc_Read_End. End discards unread bytes. For writes use Write_Start/Write_Chunk/Write_End with the Mmc_ prefix. A short write returns an error and remains open until its full 512 bytes arrive. A rejected token or a programming timeout returns an error. Leave SPI and chip select exclusively with the transfer until End. Data CRC is disabled in SPI mode.

## Memory manager

Call MM_Init before allocating. Malloc(size) returns a pointer or null. FreeMem(pointer,size) requires the original pointer and size. MM_LargestFreeMemBlock and MM_TotalFreeMemSize report available payload bytes. The default arena is 32 bytes; an application can define HEAP_SIZE before EasyPIC.h for a different two-to-96-byte contiguous arena. Explicitly configured arenas reserve their RAM even if unused. Every block costs one byte of metadata. Reinitialization invalidates outstanding pointers.

## PrintOut

Pass a void callback taking one char, followed by the format and arguments. PrintOut sends each character directly to the callback. Its integer format grammar is shared with sprinti/sprintl. A UART callback is shown in the example. No line buffer is required.

## Active SPI port

SPI_Read and SPI_Write use SPI1 by default. SPI_Set_Active(read,write) takes a byte exchange and a byte write function. A null pair restores the hardware handlers. Numbered SPI1 calls continue to use the physical MSSP.

## PIC built-in routines

Lo, Hi, Higher and Highest select writable bytes from objects of sufficient size. LoWord and HiWord read the two 16-bit halves of a 32-bit value. Swap/swap exchanges nibbles. Clock_kHz, Clock_MHz and Get_Fosc_kHz round the configured oscillator. VDelay_Advanced_ms(time_ms,current_kHz) scales a blocking delay to the supplied clock; loop overhead adds to the nominal time.

## Sprint

`sprintf(out, format, ...)`, `sprinti`, and `sprintl` share one integer formatter.
The return value counts output bytes before the final terminator. The caller
provides storage. Formats are `%d %u %x %X %c %s %ld %lu` and `%%`. Decimal
width right-aligns results. A leading zero pads numbers after the sign. Strings
and characters accept space padding. Unsupported directives are emitted literally.
Include `<stdio.h>` in either order. On the PIC, use an int/unsigned int for
the 16-bit formats and a long/unsigned long for the 32-bit formats.

## LCD (mikroC Lcd library)

Direct and SPI character displays allow 2 ms for Clear Display and for either
encoding of Return Home (0x02 or 0x03).

LCD output and positioning use at most three internal calls on XC8.

| Function | Notes |
|---|---|
| `Lcd_Init()` | 4-bit init; display on, cursor off; ~65 ms |
| `Lcd_Out(row, col, text)` | row 1-4, col 1-40; text in RAM or a string literal |
| `Lcd_Out_Cp(text)` | at the cursor |
| `Lcd_Chr(row, col, c)`, `Lcd_Chr_Cp(c)` | one character |
| `Lcd_Cmd(cmd)` | `_LCD_CLEAR _LCD_RETURN_HOME _LCD_FIRST_ROW .. _LCD_FOURTH_ROW _LCD_CURSOR_OFF _LCD_UNDERLINE_ON _LCD_BLINK_CURSOR_ON _LCD_MOVE_CURSOR_LEFT/RIGHT _LCD_TURN_ON/OFF _LCD_SHIFT_LEFT/RIGHT` |
| `Lcd_Custom_Char(loc, pattern[8])` (ext) | define CGRAM char 0..7; print with `Lcd_Chr_Cp(loc)` |

## UART (mikroC UART library, channel 1)

| Function | Notes |
|---|---|
| `UART1_Init(baud)` | constant baud; compile error if > 2 % error |
| `UART1_Write(c)` | waits for TXREG free (<= 1 char time) |
| `UART1_Write_Text(text)` | zero-terminated, RAM or literal |
| `UART1_Data_Ready()` | 1 if a byte is waiting; clears overrun |
| `UART1_Read()` | returns the byte; does not wait |
| `UART1_Tx_Idle()` | 1 when the last bit has left |

`UART1_Read_Text(out, delimiter, attempts)` waits for received characters, includes
the first complete delimiter and terminates the string. Counts 1–254 limit bytes read.
Use a destination of at least `attempts + 1` bytes. A count of 255 waits indefinitely
and requires a protocol-level bound on the incoming message that fits the destination.
Zero attempts or an empty delimiter produces an empty string immediately.

## ADC (mikroC ADC library)

| Function | Notes |
|---|---|
| `ADC_Get_Sample(ch)` | Acquire and convert one channel (0–7) using the existing ADC setup. Configure the analog input and call ADC_Init or ADC_Init_Advanced first. Returns 0–1023. |
| `ADC_Read(ch)` | 0..1023; initialises on first call; ~40 us |
| `ADC_Init()` | right-justified, clock from `_XTAL_FREQ`, keeps analog-pin setting |
| `ADC_Init_Advanced(pcfg)` (ext signature) | `_ADC_ALL_ANALOG _ADC_AN0_TO_AN4 _ADC_AN0_AN1_AN3 _ADC_AN0_ONLY _ADC_ALL_DIGITAL` or raw PCFG 0..15 |

## PWM (mikroC PWM library)

| Function | Notes |
|---|---|
| `PWM1_Init(freq)`, `PWM2_Init(freq)` | constant Hz (1221–2500000 at 20 MHz); shared Timer2 period must agree across active channels |
| `PWM1_Set_Duty(0..255)`, `PWM2_Set_Duty` | 255 = 100 % (except when PR2 = 255) |
| `PWM1_Start()`, `PWM2_Start()` | RC2 / RC1 output |
| `PWM1_Stop()`, `PWM2_Stop()` | module off **and pin low**. Restart preserves all ten duty bits |

## Motor (ext)

Signed-speed commands call the direction logic directly. The deepest internal path is three calls.

| Function | H-bridge | Single |
|---|---|---|
| `Motor_Init()` | pins low, PWM running at 0 % | PWM running at 0 % |
| `Motor1_Forward(0..100)` | IN1=1 IN2=0 | duty |
| `Motor1_Reverse(0..100)` | IN1=0 IN2=1 (pauses on direction change) | compile error |
| `Motor1_Brake()` | IN1=IN2=0, EN 100 % | compile error |
| `Motor1_Stop()` | EN 0 %, IN1=IN2=0 (coast) | duty 0 |
| `Motor1_Set(-100..100)` | sign = direction | negative = stop |
| `Motor2_*` | same, with `MOTOR_USE_MOTOR2` | |

The MSSP master checks SSPIF after the ninth clock. A stuck transfer sets
I2C1_Error and prevents dependent bytes and receive strobes. I2C1_Start
clears the previous error before attempting a fresh transfer. I2C1_Stop can
still release the bus after a previous error when the peripheral is idle.

## EEPROM (mikroC EEPROM library, internal 256 bytes)

| Function | Notes |
|---|---|
| `EEPROM_Read(addr)` | 0..255; waits for a running write first; blank chip = 0xFF |
| `EEPROM_Write(addr, data)` | starts a ~4 ms write (waits for the previous one); GIE off only for the unlock |

## SPI (mikroC SPI library, MSSP master: RC3 SCK, RC4 SDI, RC5 SDO)

| Function | Notes |
|---|---|
| `SPI1_Init()` | master, Fosc/4, mode 0 (idle low, sample on rising edge) |
| `SPI1_Init_Advanced(master, sample, idle, edge)` | `_SPI_MASTER_OSC_DIV4/16/64 _SPI_MASTER_TMR2`, `_SPI_DATA_SAMPLE_MIDDLE/END`, `_SPI_CLK_IDLE_LOW/HIGH`, `_SPI_ACTIVE_2_IDLE/_SPI_IDLE_2_ACTIVE` |
| `SPI1_Read(out)` | sends `out`, returns the byte received |
| `SPI1_Write(out)` | sends, discards the received byte |

Chip select is any pin you drive yourself. SPI and I2C share the MSSP: one at a time.

## I2C (mikroC I2C library, MSSP master: RC3 SCL, RC4 SDA, 4.7 k pull-ups)

| Function | Notes |
|---|---|
| `I2C1_Init(clock)` | constant Hz (10 k..1 M, SSPADD 2..127); compile error otherwise |
| `I2C1_Start()` | 0 = OK; clears the error flag |
| `I2C1_Repeated_Start()`, `I2C1_Stop()` | |
| `I2C1_Wr(data)` | 0 = ACK, 1 = NACK or timeout |
| `I2C1_Rd(ack)` | 1 = send ACK (more bytes), 0 = NACK (last byte) |
| `I2C1_Is_Idle()` | 1 when the bus is free |
| `I2C1_Error()` (ext) | 1 if a wait timed out since `I2C1_Start` |

## Software UART (mikroC Soft_UART, compile-time pins)

| Function | Notes |
|---|---|
| `Soft_UART_Init(baud)` | constant, must equal `SOFT_UART_BAUD`; sets pin directions, TX idle high |
| `Soft_UART_Write(c)`, `Soft_UART_Write_Text(text)` (ext) | 8N1, GIE off during each byte |
| `Soft_UART_Read(&error)` | waits up to `SOFT_UART_RX_TIMEOUT_MS` for a start bit; error = 1 on timeout/framing |

## Version

`EASYPIC_VERSION_STRING`, `EASYPIC_VERSION_MAJOR/MINOR/PATCH`, `EASYPIC_DEVICE_NAME`.

`Soft_UART_Break()` is a call-free ISR macro for an enabled RX pin. It cancels a
pending start-bit wait. `Soft_UART_Read(&error)` then reports error 255. An idle
abort does not affect the next read. A framing error or timeout returns error 1.

## MFRC522 reader

`RFID_Init()` resets the reader, initializes the MSSP in SPI mode 0 and
returns VersionReg. `RFID_GetCard(uid)` returns 1 and copies four UID bytes
for a newly seen card. It suppresses repeats until the UID changes or three
successive polls miss. Allocate four bytes for `uid` and call the initializer
before polling. Longer cascade UIDs are unsupported.

| Low-level call | Behavior |
|---|---|
| `RC522_Read(reg)`, `RC522_Write(reg, value)` | Transfer one chip register using CS. |
| `RC522_AntennaOn()`, `RC522_Init()` | Enable the RF antenna or perform reader register setup on an already configured bus. |
| `RC522_Transceive(send, n, back, &length, last_bits)` | Send up to 64 bytes. Supply receive capacity in length. On success, length holds the received byte count. last_bits is 0 for a full byte or 1–7 for a partial final byte. |
| `RC522_Request(atqa)`, `RC522_Anticoll(uid)` | Read the two-byte ATQA or the four-byte first-level UID and validate its BCC. |

The last three transfers return `RC522_STATUS_OK`, `RC522_STATUS_TIMEOUT`,
`RC522_STATUS_ERROR` or, for an anticollision cascade tag,
`RC522_STATUS_LONG_UID`. Set `RC522_SPI_CLOCK` above the include to select
the SPI divider. Its default is `_SPI_MASTER_OSC_DIV64` (312.5 kHz at 20 MHz).
The alternate Timer2 source requires the application to configure Timer2.
Set all four pin definitions together to override CS and RST.

## R307 fingerprint sensor

Call `fp_init()` at power-up. It starts UART1 at 57600 8N1 and verifies
the password, retrying up to three times. Set `FP_ADDRESS` (default
`0xFFFFFFFFUL`), `FP_PASSWORD` (zero) and `FP_LIB_SIZE` (1000) above
the include to match the module. IDs run from zero through `FP_LIB_SIZE - 1`.

| Operation | Behaviour |
|---|---|
| `fp_identify(&id)` | Capture once and search. On success, returns the matched ID through the pointer and updates `fp_score`. |
| `fp_enroll(id)` | Capture into buffer 1, wait for release, capture the same finger into buffer 2, create a model and store it. |
| `fp_capture(buffer)`, `fp_wait_remove()`, `fp_save(id)` | Run those enrolment stages separately. Capture accepts buffer 1 or 2. `FP_TRIES` controls touch/release polls (1–255, default 100, 200 ms apart). |
| `fp_count(&count)`, `fp_delete(id)`, `fp_delete_all()` | Read the template count, delete one slot, or empty the sensor library. |
| `fp_verify_password()`, `fp_gen_img()`, `fp_img2tz(buffer)`, `fp_reg_model()`, `fp_store(buffer,id)`, `fp_search_lib(buffer,&id)` | Send individual sensor instructions. A successful search also sets `fp_score`. |
| `fp_command(n)` | Flush pending UART bytes, send the first 1–8 bytes of `fp_cmd` (instruction first), and read an ACK into `fp_reply`. |
| `fp_send(n)`, `fp_flush()`, `fp_read_byte(&byte,ticks)`, `fp_get_reply(ticks)` | Send without reading, discard buffered bytes, read one byte (1 on success, 0 on timeout), or receive an ACK. The wait unit is approximately 50 µs. |

Sensor commands return the confirmation byte, including `FP_OK`,
`FP_NO_FINGER`, `FP_NOT_FOUND` and `FP_DIFFERENT`. Local errors include
`FP_BAD_ID`, `FP_TIMEOUT` and `FP_BAD_REPLY`. The receiver validates
the address, packet type, length and checksum. Only a complete successful
search or count changes its output. The command wait is about 1 s for the
first byte and 10 ms between bytes. Use the driver from foreground code.

## HC-SR04 sonar

Define `SONAR_COUNT` (1–4, default 1) and call `Sonar_Init()`. Sensor
indices are zero-based. The default trigger/echo pairs are RD0/RD1,
RD2/RD3, RD4/RD5 and RD6/RD7. To move a pair, define `SONAR_TRIG1`,
`SONAR_TRIG1_Direction`, `SONAR_ECHO1` and `SONAR_ECHO1_Direction` before
the include, substituting 2, 3 or 4 for subsequent pairs. Set any remapped
analog pins to digital mode before initialization.

- `Sonar_ReadMM(s)` measures one echo in millimetres. `SONAR_NONE` means
  invalid index or timeout. Space triggers at least 60 ms apart.
  `SONAR_ECHO_TIMEOUT_US` sets the maximum high time (1–50000 µs, default
  24000), rounded up to a Timer0 wrap. Define `SONAR_TRUNCATE_MM` to
  discard fractional millimetres. The default rounds to the nearest millimetre.
- `Sonar_Calibrate()` takes five readings per channel, 60 ms apart, and
  stores the longest valid floor distance. `SONAR_FALLBACK_MM` defaults to
  1000 when calibration gets no echo. `Sonar_FloorMM(s)` reads the reference.
- Call `Sonar_Update()` every 60 ms or longer. It samples one channel per
  call in round-robin order. A reading must be more than `SONAR_MARGIN_MM`
  (default 15) closer than the floor to count as near. `Sonar_Present(s)`
  switches on after `SONAR_ON_COUNT` consecutive near readings and off
  after `SONAR_OFF_COUNT` consecutive clear or missing echoes (defaults 2/3).

## Timer1 servo

Call `Servo_Init()`, call `SERVO_ISR()` from the interrupt handler, and
enable global interrupts in the application. Initialization enables
Timer1 and PEIE, starts each configured output at 1500 µs and preserves
the application's GIE setting. The ISR checks both TMR1IE and TMR1IF.

`Servo_Set_us(channel, us)` sets a zero-based output to a pulse width
in microseconds, limited to 500–2500. Invalid channels have no effect.
It updates a 16-bit tick count atomically. A new width takes effect at
the next pulse on that channel. The two outputs default to separate 10 ms
slots of each 20 ms frame. Inside the Timer1 interrupt branch,
`SERVO_FRAME_START` signals the start of the first slot after `SERVO_ISR()`.

For two channels, define `SERVO_ALIGNED` to latch both widths on a common
rising edge. Equal widths share a falling edge. Allow enough time between
unequal falling edges for your interrupt handler to complete.

Set `SERVO_COUNT` to 1 (default) or 2. Outputs default to RB0 and RB1.
To reroute one, define `SERVO_PIN1` and `SERVO_PIN1_Direction` together
(or the matching pair ending in 2). Configure remapped analog pins as
digital first. The driver accepts oscillator frequencies from 1 to 20 MHz.

## DFPlayer Mini

`DF_Init(volume)` starts UART1 at 9600 8N1, clears the queue, waits 1 s
for module boot, sends volume (0–30), and allows 100 ms for settling.
`DF_SIMULATION` shortens these delays to 50 and 10 ms.

- `DF_PlayMp3Folder(n)` queues instruction 0x12. File 1 is
  `/MP3/0001.mp3`, file 2 is `/MP3/0002.mp3`, and so on.
  `DF_PlayTrack(n)` queues instruction 0x03 using the card's copy order.
- `DF_SetVolume(v)` limits values to 30. `DF_Frame(cmd,hi,lo)` queues a
  complete check-summed command. With fewer than ten free bytes the
  whole command is dropped. `DF_Push(b)` enqueues one raw byte if space permits.
- Call `DF_Task()` frequently from foreground code. It sends at most one
  byte when TXREG is ready. `DF_Flush()` blocks until all software-queued
  bytes have reached TXREG. `UART1_Tx_Idle()` indicates wire completion.

Define `DF_QSIZE` as 16, 32 or 64 bytes (default 64). All queue operations
use a single foreground producer/consumer context. The driver only transmits.

## AT24C external EEPROM

Set `AT24C_KBIT` to 32, 64, 128, 256 (default) or 512 to match the chip,
and `AT24C_ADDRESS` to its 7-bit address (0x50–0x57, default 0x50).
`AT24C_Init()` starts hardware I²C at 100 kHz. `AT24C_Ready()` polls for an
ACK, releases the bus, and returns 1 on success or 0 on failure.

`AT24C_Write(address, src, length)` and `AT24C_Read(address, dst, length)`
transfer a byte span starting at the 16-bit word address. Both return 1
on success. A zero-length request at a valid offset succeeds without I/O.
An invalid span, missing chip, NACK or bus error returns 0. A failed
write can have programmed a prefix, and a failed read can have delivered
a prefix to the caller. Writes split on physical page boundaries and
ACK-poll through completion of the final page. Reads use a repeated
START and NACK the last byte. The driver allocates no page buffer.

## Four-byte framed link

Define `LINK_MODE` above the include. Each image uses one direction and
frames consist of `0xAA, type, arg, type ^ arg ^ 0x55`. Every octet value
is available to the application as a type or argument.

| Mode | Setup and calls |
|---|---|
| `LINK_UART_RX` (default) | `Link_Init()` sets up UART1, enables RCIE/PEIE and preserves GIE. Call `Link_RxIsr()` from the interrupt handler and enable GIE in the application. Call `Link_Poll(&type,&arg)` in the foreground. It returns 1 for one valid frame and sets the two outputs. |
| `LINK_UART_TX` | `Link_Init()` configures the hardware UART and `Link_Send(type,arg)` sends four bytes on RC6. |
| `LINK_SOFT_TX` | Define `SOFT_UART_TX` and its direction. `Link_Init()` configures the software UART and `Link_Send(type,arg)` transmits the same frame. |

`LINK_BAUD` defaults to 9600. Match the software UART baud when using
software TX. The hardware receiver can coexist with DFPlayer TX at 9600.
If UART1 already has the requested asynchronous receive settings,
`Link_Init()` retains its hardware FIFO. Initialization resets the parser
and its software queue. Set `LINK_QSIZE` to 8, 16 (default) or 32 bytes.
The ring holds one fewer usable byte. Drain it often enough for the baud.

On a checksum mismatch the parser retains an embedded start marker.
On a receive overrun, framing error or ring overflow it discards the
ambiguous backlog and resumes on the next start after polling. The XOR
check and start byte do not uniquely distinguish every damaged stream.
