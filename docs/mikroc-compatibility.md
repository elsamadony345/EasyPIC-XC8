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

Software UART supports the PIC receive-abort code 255. Its compile-time pin setup and bounded receive wait remain EasyPIC differences.

The PIC 7.x UART initializer is `UART1_Init(baud)`. The dsPIC and PIC32 editions
publish different `UART1_Init_Advanced` signatures. EasyPIC implements the PIC API.
`UART1_Read_Text` counts received bytes and returns a NUL-terminated string
including the matched delimiter. Exact delimiter retention has not been compared
against a mikroC-built binary. Single-UART aliases select UART1. User-selected
function-pointer routing (`UART_Set_Active`) is outside this fixed-port subset.

The EasyPIC motor extension supports forward, reverse, brake and signed-speed control with a three-call internal stack ceiling.

HD44780 text output retains its command timing with a three-call internal stack ceiling.

| mikroC | EasyPIC-XC8 | Category | Status |
|---|---|---|---|
| `Delay_ms(200)` `Delay_us(50)` | same | Exact (constant argument, like mikroC) | Verified: 200.001 ms, 1000.00x ms |
| `Delay_ms(x)` with variable | compile error `(1387)` - use `Vdelay_ms(x)` | Exact behaviour (mikroC also requires a constant) | Verified (xfail test) |
| `Vdelay_ms(x)` | same | Exact | Verified via Button (20 ms -> 20.07 ms incl. polling) |
| `Delay_Cyc`, `Delay_1us` ... `Delay_1sec` | same | Exact | Built |
| `Button(&PORTB, 0, 20, 0)` | samples the full debounce period, returns 255/0 | Exact | Verified |
| `ByteToStr` `ShortToStr` `WordToStr` `IntToStr` `LongToStr` `LongWordToStr` | same widths, right-aligned | Exact | Host-tested (17 cases) + Verified on LCD |
| `Ltrim` `Dec2Bcd` `Bcd2Dec` | same | Exact | Host-tested |
| `sprintf`, `sprinti`, `sprintl` | Integer formats, width and zero-padding | Partial | Host and simulated XC8 output |
| Conversions — decimal, zero padding, hex, trimming, 8/16-bit BCD, `FloatToStr` | All catalog routines; decimal parser aliases included | Done | Host and XC8; sample output simulated |
| `Lcd_Init` `Lcd_Out` `Lcd_Out_Cp` `Lcd_Chr` `Lcd_Chr_Cp` `Lcd_Cmd` + `_LCD_*` | same | Exact | Verified (HD44780 model, including both Return Home encodings) |
| LCD pin `sbit` block | `#define` block | Close (Exact via translator) | Verified |
| `_LCD_THIRD_ROW` = 0x94 (20x4) | `0x80 + LCD_COLUMNS` (16 by default -> 0x90) | Close: set `#define LCD_COLUMNS 20` for 20x4 | Built |
| default cursor after `Lcd_Init` | off | Close (mikroC examples call `_LCD_CURSOR_OFF` anyway) | Verified |
| `UART1_Init(9600)` | same; compile error if > 2 % error | Exact | Verified (SPBRG 129, TX/RX echo) |
| `UART1_Write` `UART1_Write_Text` `UART1_Read` `UART1_Data_Ready` `UART1_Tx_Idle` | same | Exact | Verified (Tx_Idle: Built) |
| `UART1_Read_Text` | received text through delimiter | Partial (delimiter retention documented above) | XC8 + gpsim |
| `UART_Set_Active` | fixed-port aliases select UART1 | Partial | one hardware USART |
| `ADC_Read(0)` | same | Exact | Verified: 2.5 V -> 511, 1.0 V -> 205, 4.0 V -> 818 |
| `ADC_Get_Sample(ch)` | sample an initialized 10-bit ADC | Exact | XC8 + gpsim at 1 V and 4 V |
| `ADC_Init()`, first `ADC_Read` | EasyPIC selects the conversion clock from `_XTAL_FREQ` (Fosc/32 at 20 MHz). mikroC selects the internal RC oscillator. DS39582 recommends RC for conversions during Sleep above 1 MHz. | Partial timing compatibility | XC8 and gpsim |
| `ADC_Init_Advanced(...)` | takes PCFG (`_ADC_AN0_ONLY` ...) | Close (mikroC's argument set differs per device) | Verified |
| `PWM1_Init(5000)` `PWM1_Set_Duty` `PWM1_Start` `PWM1_Stop` (+ PWM2) | same; Stop also drives the pin low | Exact | Verified on both CCP channels (PR2/T2CON/CCP registers) |
| DC motor | `Motor_Init`, `Motor1_Forward/Reverse/Brake/Stop/Set`, Motor2 | EasyPIC extension | Verified (H-bridge + single) |
| `EEPROM_Read` `EEPROM_Write` | same; both wait for a running write, so the 20 ms delay after a write is optional | Exact | Host, XC8 and gpsim |
| `SPI1_Init` `SPI1_Read` `SPI1_Write` | same; `SPI1_Init()` = mode 0 | Exact | Host-tested |
| `SPI1_Init_Advanced(...)` | edge constants are `_SPI_ACTIVE_2_IDLE` / `_SPI_IDLE_2_ACTIVE` (named after the SSPSTAT.CKE bit) | Close | Host-tested |
| `I2C1_Init` `I2C1_Start` `I2C1_Repeated_Start` `I2C1_Is_Idle` `I2C1_Wr` `I2C1_Rd` `I2C1_Stop` | same; every wait times out (~10 ms) instead of hanging; `I2C1_Error()` (ext) reports it | Exact | Host, XC8 and gpsim |
| `Soft_UART_Init` `Soft_UART_Write` `Soft_UART_Read` | pins + baud are compile-time defines (`SOFT_UART_TX`, `SOFT_UART_BAUD`); `Soft_UART_Init(baud)` must match; `Soft_UART_Read` times out | Close | Host-tested |
| `Keypad_Init`, `Keypad_Key_Press`, `Keypad_Key_Click` | Same calls, select the port with `KEYPAD_PORT` | Done | Matrix scanning simulated, click and release host-tested |
| `Sound_Init`, `Sound_Play` | Same names, port/pin argument and Hz/ms units | Partial at high frequencies due to software timing | XC8 and gpsim |

## Not planned

Binary compatibility, identical machine code, mikroC's IDE/project files, `.mcppi` projects,
mikroC's `code`/`rom`/`absolute`/`org` keywords (XC8 has `__at`, `const` in flash),
interrupts declared as `void interrupt()` (XC8: `void __interrupt() isr(void)`).

## PIC16F877A standard-library target exclusions

| mikroC 7.x | XC8 v4.00 on PIC16F877A | Coverage |
|---|---|---|
| Setjmp / `setjmp`, Longjmp / `longjmp` | No target implementation. Including `<setjmp.h>` produces “Processor type not supported, or not defined.” The eight-level hardware return stack has no software-readable or writable stack pointer. | Not possible with the supported XC8 calling convention. |

## Character classification

| mikroC PIC routine | XC8 equivalent | Coverage |
|---|---|---|
| `isalnum`, `isalpha`, `iscntrl`, `isdigit`, `isgraph`, `isprint`, `islower`, `isspace`, `isupper`, `isxdigit` | Same names in `<ctype.h>` | Done for ASCII. |
| `ispunct` | XC8 `<ctype.h>` | Partial. XC8 excludes space and includes @. The PIC 7.x published ranges include space and omit @. |
| `toupper`, `tolower` | Same names in `<ctype.h>` | Done |

## String and memory functions

| mikroC PIC routine | XC8 equivalent | Coverage |
|---|---|---|
| `memchr`, `memcmp`, `memcpy`, `memmove`, `memset` | Same names in `<string.h>` | Done |
| `strcat`, `strchr`, `strcmp`, `strcpy`, `strlen`, `strncat`, `strncmp`, `strncpy`, `strspn`, `strstr`, `strcspn`, `strpbrk`, `strrchr`, `strtok` | Same names in `<string.h>` | Done |

## Standard utilities

| mikroC PIC routine | XC8 equivalent | Coverage |
|---|---|---|
| `abs`, `atof`, `atoi`, `atol`, `labs`, `div`, `ldiv`, `uldiv`, `rand`, `srand` | Same names in XC8 `<stdlib.h>` (`atof` maps to `strtof`) | Done at the API level. The random sequence is implementation-specific. |
| `min`, `max`, `xtoi` | EasyPIC functions | Done |

## Integer trigonometry

| mikroC PIC routine | EasyPIC equivalent | Coverage |
|---|---|---|
| `sinE3`, `cosE3` | Same names and degree units | Done |

## Gregorian calendar conversions

| mikroC PIC routine | EasyPIC equivalent | Coverage |
|---|---|---|
| `Time_dateToEpoch`, `Time_epochToDate`, `Time_dateDiff` | Same names and fields via `EasyPIC.h` | Done for signed 32-bit Unix time |

## Software I²C

Done for the six PIC calls. The XC8 write status also reports a target NACK.
The driver supports clock stretching and uses external pull-ups, with no MSSP dependency.

## Software SPI

Done for the three PIC calls. The clock idles low, data launches on rising
and is sampled at falling edges (SPI mode 1). The software clock is nominally 20 kHz.

## OneWire

Done for `Ow_Reset`, `Ow_Read` and `Ow_Write` at standard speed and 20 MHz.
Select the physical line with the port and pin arguments.

## Manchester link

Partial. All six PIC entry points are available. EasyPIC uses its own
500 bit/s frame marker and decodes this rate. Both endpoints should use the
documented frame format.

## PS/2 keyboard

Partial. Both PIC calls support scan set 2, US printable keys, modifiers,
F1–F12, keypad, navigation, Print Screen and Pause. Lock state is local to the
PIC. Keyboard LED commands and alternate national layouts are outside this driver.

## RS-485

Partial. All six master/slave calls and PIC receive-buffer layouts are
supported over UART1. EasyPIC defines its own escaped wire framing and CRC.

## Program flash

Done for the two applicable PIC16F877A commands, `FLASH_Read` and
`FLASH_Write`. This part erases a four-word block as part of writing it.
The separate erase call targets PIC16 parts without automatic erase/write.
Byte reads and size-suffixed PIC18 routines use a different addressing model.

## MCP23S17 port expander

Done for the 16 MCP23S17 PIC calls listed in the inventory. Pair operations
use two CS assertions because initialization selects byte mode.

## KS0108 graphic LCD

Partial. The parallel controller, RAM access, drawing primitives, fixed-cell
font, text, in-memory images and external bitmap readers are supported.
The Visual GLCD advanced-font container is outside the fixed-cell font implementation.

## T6963C graphic LCD

Partial. The controller, internal-ROM text, cursor, two panels, pixel and
shape operations, sprites and bitmap streaming are supported. Advanced
Visual GLCD font containers require a separate resource-format decoder.

## Epson S1D13700 graphic LCD

Done for the 25 published S1D13700 calls in the 8080 single-panel
configuration. Native text and graphics are stored in the display controller.
Initialization follows the register sequence in Epson X42A-A-002-04 §15.

## SPI HD44780 (4-bit)

Done. All six 7.x SPI_Lcd routines use the MCP23S17 and HD44780.

## SPI HD44780 (8-bit)

Done. All six 7.x SPI_Lcd8 routines use the MCP23S17 and HD44780.

## SPI KS0108 graphic LCD

Partial. MCP23S17 bus cycles, ordinary text, drawing and internal/external bitmaps are implemented. Advanced Visual GLCD fonts have the same limitation as the parallel driver.

## SPI T6963C graphic LCD

Partial. The MCP23S17 version supports the ordinary T6963C text, drawing and image operations. Advanced Visual GLCD font containers are outside the fixed text implementation.

## Resistive touch panel

Done for the eight PIC touch-panel calls using the transistor-based controller. Calibration and thresholds use native 10-bit ADC counts (0–1023). The default threshold is 975, equivalent to 3900 on a 12-bit ADC.

## MCP2515 CAN over SPI

Done for the eight public MCP2515 calls. Normal, listen-only, configuration, sleep and loopback modes, both identifier sizes and remote frames are supported. The controller and oscillator are external.

## Raw SD/MMC storage

Partial. CID, CSD and initialization use the 7.x names. Raw sector reads/writes use chunks because the one-buffer and multi-block APIs require a 512-byte caller buffer. That exceeds total PIC RAM by 144 bytes and the example RAM budget by 328 bytes. FAT is unavailable with that buffer contract.

## Memory manager

Done for all five PIC memory-manager calls. The arena resides in one bank. Allocation uses first fit and FreeMem merges neighboring free blocks.

## PrintOut

Partial. An integer-only counterpart of the PIC18 PrintOut is available on this PIC16. It accepts the Sprint formats, width, zero padding and %%. Floating-point, precision and pointer formats are outside the integer formatter.

## Active SPI port

Done for the seven SPI calls on the single MSSP. Users can pass the SPI1_Read/SPI1_Write pair or their own compatible handlers to SPI_Set_Active.

## PIC built-in routines

Done for byte and word access, nibble swap, fixed-clock reporting, constant delays and variable delays. The 877A oscillator frequency comes from the application configuration.

## XC8 floating-point math on PIC16F877A

Each mikroC name below maps to the same spelling in XC8 `<math.h>`. Each image
calls a single routine with volatile input and stores its result. Counts include
startup, arguments, output and compiler helpers. The internal depth excludes
the call from main. A dash means the linker could not place the program in
8,192 words. Reproduce with `python3 -I tests/feasibility/math_check.py`.

| Routine | Words -O0 / -O2 | RAM bytes -O0 / -O2 | Internal calls -O0 / -O2 | Coverage |
|---|---:|---:|---:|---|
| `acos` | 4681 / 3886 | 178 / 178 | 3 / 3 | Partial. Fits at -O2 only. |
| `asin` | 3882 / 3358 | 136 / 136 | 3 / 3 | Done |
| `atan` | 4022 / 3286 | 150 / 150 | 2 / 2 | Done |
| `atan2` | 5310 / 4337 | 204 / 204 | 3 / 3 | Partial. Exceeds budget at both levels. |
| `ceil` | 305 / 272 | 34 / 34 | 0 / 0 | Done |
| `cos` | 5095 / 4010 | 166 / 166 | 3 / 3 | Partial. Fits at -O2 only. |
| `cosh` | — / 7553 | — / 274 | — / 5 | Partial. Link fails at -O0. Exceeds budget at -O2. |
| `exp` | 4148 / 3460 | 160 / 160 | 3 / 3 | Partial. Fits at -O2 only. |
| `fabs` | 83 / 76 | 22 / 22 | 0 / 0 | Done |
| `floor` | 305 / 272 | 34 / 34 | 0 / 0 | Done |
| `frexp` | 1250 / 1096 | 66 / 66 | 2 / 2 | Done |
| `ldexp` | 1249 / 1103 | 67 / 67 | 2 / 2 | Done |
| `log` | 4015 / 3236 | 167 / 167 | 2 / 2 | Done |
| `log10` | 4515 / 3614 | 187 / 187 | 2 / 2 | Partial. Exceeds budget at both levels. |
| `modf` | 991 / 871 | 67 / 67 | 2 / 2 | Done |
| `pow` | — / — | — / — | — / — | Not possible with this XC8 implementation. Both links fail. |
| `sin` | 4902 / 3938 | 163 / 163 | 3 / 3 | Partial. Fits at -O2 only. |
| `sinh` | — / 7792 | — / 306 | — / 5 | Partial. Link fails at -O0. Exceeds budget at -O2. |
| `sqrt` | 761 / 710 | 53 / 53 | 0 / 0 | Done |
| `tan` | 5121 / 4033 | 160 / 160 | 3 / 3 | Partial. Fits at -O2 only. |
| `tanh` | 7278 / 6223 | 218 / 218 | 3 / 3 | Partial. Exceeds budget at both levels. |

`modf` needs a `float *` integer-part destination in the XC8 v4.00 target header.

The approved standalone example ceiling is 4,096 words and 184 RAM bytes.

## 7.x public API inventory

The inventory records the public routine names, target coverage and
limits of the 0.5.0 implementation. Numbered `x` peripheral names apply to
the peripherals present on the target, and device-specific flash variants are
assessed against the 16F877A write geometry.

[Vendor library index](https://download.mikroe.com/documents/compilers/mikroc/pic/help/mikroc_pro_libraries.htm)

| Library | Public routine names | 16F877A coverage |
|---|---|---|
| [ADC Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/adc_library.htm) | `ADC_Init`, `ADC_Get_Sample`, `ADC_Read` | Done. Clock derives from Fosc. |
| [CAN Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/can_library.htm) | `CANSetOperationMode`, `CANGetOperationMode`, `CANInitialize`, `CANSetBaudRate`, `CANSetMask`, `CANSetFilter`, `CANRead`, `CANWrite`, `CANSetTxIdleLevel` | Not possible. Zero on-chip CAN controllers. Use external MCP2515. |
| [CANSPI Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/canspi_library.htm) | `CANSPISetOperationMode`, `CANSPIGetOperationMode`, `CANSPIInitialize`, `CANSPISetBaudRate`, `CANSPISetMask`, `CANSPISetFilter`, `CANSPIRead`, `CANSPIWrite` | Done. MCP2515 over MSSP. |
| [Compact Flash Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/compact_flash_library.htm) | `Cf_Init`, `Cf_Detect`, `Cf_Enable`, `Cf_Disable`, `Cf_Read_Init`, `Cf_Read_Byte`, `Cf_Write_Init`, `Cf_Write_Byte`, `Cf_Read_Sector`, `Cf_Write_Sector`, `Cf_Fat_Init`, `Cf_Fat_QuickFormat`, `Cf_Fat_Assign`, `Cf_Fat_Reset`, `Cf_Fat_Read`, `Cf_Fat_Rewrite`, `Cf_Fat_Append`, `Cf_Fat_Delete`, `Cf_Fat_Write`, `Cf_Fat_Set_File_Date`, `Cf_Fat_Get_File_Date`, `Cf_Fat_Get_File_Date_Modified`, `Cf_Fat_Get_File_Size`, `Cf_Fat_Get_Swap_File` | Partial assessment. IDENTIFY probe only. See figures below. |
| [EEPROM Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/eeprom_library.htm) | `EEPROM_Read`, `EEPROM_Write` | Done. 256-byte internal data EEPROM. |
| [Epson S1D13700 Graphic Lcd Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/epson_graphic_lcd_library.htm) | `S1D13700_Init`, `S1D13700_Write_Command`, `S1D13700_Write_Parameter`, `S1D13700_Read_Parameter`, `S1D13700_Fill`, `S1D13700_GrFill`, `S1D13700_TxtFill`, `S1D13700_Display_GrLayer`, `S1D13700_Display_TxtLayer`, `S1D13700_Set_Cursor`, `S1D13700_Display_Cursor`, `S1D13700_Write_Char`, `S1D13700_Write_Text`, `S1D13700_Dot`, `S1D13700_Line`, `S1D13700_H_Line`, `S1D13700_V_Line`, `S1D13700_Rectangle`, `S1D13700_Box`, `S1D13700_Rectangle_Round_Edges`, `S1D13700_Rectangle_Round_Edges_Fill`, `S1D13700_Circle`, `S1D13700_Circle_Fill`, `S1D13700_Image`, `S1D13700_PartialImage` | Done for the generic indirect interface. |
| [Ethernet PIC18FxxJ60 Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/ethernet_j60_library.htm) | `Ethernet_Init`, `Ethernet_Enable`, `Ethernet_Disable`, `Ethernet_doPacket`, `Ethernet_putByte`, `Ethernet_putBytes`, `Ethernet_putString`, `Ethernet_putConstString`, `Ethernet_putConstBytes`, `Ethernet_getByte`, `Ethernet_getBytes`, `Ethernet_UserTCP`, `Ethernet_UserUDP`, `Ethernet_getIpAddress`, `Ethernet_getGwIpAddress`, `Ethernet_getDnsIpAddress`, `Ethernet_getIpMask`, `Ethernet_confNetwork`, `Ethernet_arpResolve`, `Ethernet_sendUDP`, `Ethernet_dnsResolve`, `Ethernet_initDHCP`, `Ethernet_doDHCPLeaseTime`, `Ethernet_renewDHCP` | Not possible. Zero on-chip Ethernet MAC/PHY peripherals. |
| [Flash Memory Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/flash_memory_library.htm) | `FLASH_Read`, `FLASH_Read_N_Bytes`, `FLASH_Write`, `FLASH_Write_8`, `FLASH_Write_16`, `FLASH_Write_32`, `FLASH_Write_64`, `FLASH_Erase`, `FLASH_Erase_64`, `FLASH_Erase_1024`, `FLASH_Erase_Write`, `FLASH_Erase_Write_64`, `FLASH_Erase_Write_1024` | Done for this chip’s two applicable routines, four-word writes. |
| [Graphic Lcd Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/graphic_lcd_library.htm) | `Glcd_Init`, `Glcd_Set_Side`, `Glcd_Set_X`, `Glcd_Set_Page`, `Glcd_Read_Data`, `Glcd_Write_Data`, `Glcd_Set_Ext_Buffer`, `Glcd_Fill`, `Glcd_Dot`, `Glcd_Line`, `Glcd_V_Line`, `Glcd_H_Line`, `Glcd_Rectangle`, `Glcd_Rectangle_Round_Edges`, `Glcd_Rectangle_Round_Edges_Fill`, `Glcd_Box`, `Glcd_Circle`, `Glcd_Circle_Fill`, `Glcd_Set_Font`, `Glcd_Set_Font_Adv`, `Glcd_Set_Ext_Font_Adv`, `Glcd_Write_Char`, `Glcd_Write_Char_Adv`, `Glcd_Write_Text`, `Glcd_Write_Text_Adv`, `Glcd_Write_Const_Text_Adv`, `Glcd_Image`, `Glcd_Ext_Image`, `Glcd_PartialImage`, `Glcd_Ext_PartialImage` | Partial. KS0108 fixed-cell text, graphics and bitmaps; advanced fonts excluded. |
| [I²C Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/i2c_library.htm) | `I2C1_Init`, `I2C1_Start`, `I2C1_Repeated_Start`, `I2C1_Is_Idle`, `I2C1_Rd`, `I2C1_Wr`, `I2C1_Stop` | Done. Seven MSSP master routines, bounded waits. |
| [Keypad Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/keypad_library.htm) | `Keypad_Init`, `Keypad_Key_Press`, `Keypad_Key_Click` | Done. Port-selectable 4×4 matrix. |
| [Lcd Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/lcd_library.htm) | `Lcd_Init`, `Lcd_Out`, `Lcd_Out_Cp`, `Lcd_Chr`, `Lcd_Chr_Cp`, `Lcd_Cmd` | Done. Six HD44780 routines. |
| [Manchester Code Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/manchester_code_library.htm) | `Man_Receive_Init`, `Man_Receive`, `Man_Send_Init`, `Man_Send`, `Man_Synchro`, `Man_Break` | Partial. Six routines, EasyPIC wire encoding. |
| [Memory Manager Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/memory_manager_library.htm) | `MM_Init`, `Malloc`, `FreeMem`, `MM_LargestFreeMemBlock`, `MM_TotalFreeMemSize` | Done. One bank-local arena. |
| [Multi Media Card Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/mmc_library.htm) | `Mmc_Init`, `Mmc_Fat_Init`, `Mmc_Read_Sector`, `Mmc_Write_Sector`, `Mmc_Read_Cid`, `Mmc_Read_Csd`, `Mmc_Multi_Read_Start`, `Mmc_Multi_Read_Sector`, `Mmc_Multi_Read_Stop`, `Mmc_Fat_QuickFormat`, `Mmc_Fat_Assign`, `Mmc_Fat_Reset`, `Mmc_Fat_Read`, `Mmc_Fat_Rewrite`, `Mmc_Fat_Append`, `Mmc_Fat_Delete`, `Mmc_Fat_Write`, `Mmc_Fat_Set_File_Date`, `Mmc_Fat_Get_File_Date`, `Mmc_Fat_Get_File_Date_Modified`, `Mmc_Fat_Get_File_Size`, `Mmc_Get_File_Write_Sector`, `Mmc_Fat_Get_Swap_File`, `Mmc_Fat_Tell`, `Mmc_Fat_Seek`, `Mmc_Fat_Rename`, `Mmc_Fat_MakeDir`, `Mmc_Fat_RenameDir`, `Mmc_Fat_RemoveDir`, `Mmc_Fat_ChangeDir`, `Mmc_Fat_Exists`, `Mmc_Fat_Dir`, `Mmc_Fat_ReadDir`, `Mmc_Fat_Activate`, `Mmc_Fat_ReadN`, `Mmc_Fat_Open`, `Mmc_Fat_Close`, `Mmc_Fat_EOF` | Partial. Raw SD/MMC streams and registers. No FAT or 512-byte caller buffer. |
| [OneWire Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/onewire_library.htm) | `Ow_Reset`, `Ow_Read`, `Ow_Write` | Done. Standard-speed mode. |
| [Peripheral Pin Select](https://download.mikroe.com/documents/compilers/mikroc/pic/help/peripheral_pin_select_library.htm) | `Unlock_IOLOCK`, `Lock_IOLOCK`, `PPS_Mapping`, `PPS_Mapping_NoLock` | Not possible. Zero PPS registers. |
| [Port Expander Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/port_expander_library.htm) | `Expander_Init`, `Expander_Init_Advanced`, `Expander_Read_Byte`, `Expander_Write_Byte`, `Expander_Read_PortA`, `Expander_Read_PortB`, `Expander_Read_PortAB`, `Expander_Write_PortA`, `Expander_Write_PortB`, `Expander_Write_PortAB`, `Expander_Set_DirectionPortA`, `Expander_Set_DirectionPortB`, `Expander_Set_DirectionPortAB`, `Expander_Set_PullUpsPortA`, `Expander_Set_PullUpsPortB`, `Expander_Set_PullUpsPortAB` | Done. MCP23S17 with 3-bit addresses. |
| [PS/2 Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/ps2_library.htm) | `Ps2_Config`, `Ps2_Key_Read` | Partial. US scan set 2, local lock state. |
| [PWM Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/pwm_library.htm) | `PWM1_Init`, `PWM1_Set_Duty`, `PWM1_Start`, `PWM1_Stop` | Done. CCP1/CCP2 with shared Timer2. |
| [RS-485 Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/rs-485_library.htm) | `RS485Master_Init`, `RS485Master_Receive`, `RS485Master_Send`, `RS485Slave_Init`, `RS485Slave_Receive`, `RS485Slave_Send` | Partial. Six routines and EasyPIC framing. |
| [Software I²C Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/software_i2c_library.htm) | `Soft_I2C_Init`, `Soft_I2C_Start`, `Soft_I2C_Read`, `Soft_I2C_Write`, `Soft_I2C_Stop`, `Soft_I2C_Break` | Done. Software master. |
| [Software SPI Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/software_spi_library.htm) | `Soft_SPI_Init`, `Soft_SPI_Read`, `Soft_SPI_Write` | Done. Mode 1 master. |
| [Software UART Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/software_uart_library.htm) | `Soft_UART_Init`, `Soft_UART_Read`, `Soft_UART_Write`, `Soft_UART_Break` | Partial. Pin and timing selection at compile time. |
| [Sound Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/sound_library.htm) | `Sound_Init`, `Sound_Play` | Partial. Software toggling limits high-frequency accuracy. |
| [SPI Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/spi_library.htm) | `SPI_Set_Active`, `SPIx_Init_Advanced`, `SPIx_Init`, `SPIx_Read`, `SPIx_Write`, `SPI_Read`, `SPI_Write` | Done. One MSSP, numbered and active-handler calls. |
| [SPI Remappable Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/spi_remappable_library.htm) | `SPI_Remappable_Init`, `SPI_Remappable_Init_Advanced`, `SPI_Remappable_Read`, `SPI_Remappable_Write` | Not possible. Zero PPS registers. |
| [SPI Ethernet Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/spi_ethernet_library.htm) | `SPI_Ethernet_Init`, `SPI_Ethernet_Enable`, `SPI_Ethernet_Disable`, `SPI_Ethernet_doPacket`, `SPI_Ethernet_putByte`, `SPI_Ethernet_putBytes`, `SPI_Ethernet_putString`, `SPI_Ethernet_putConstString`, `SPI_Ethernet_putConstBytes`, `SPI_Ethernet_getByte`, `SPI_Ethernet_getBytes`, `SPI_Ethernet_UserTCP`, `SPI_Ethernet_UserUDP`, `SPI_Ethernet_getIpAddress`, `SPI_Ethernet_getGwIpAddress`, `SPI_Ethernet_getDnsIpAddress`, `SPI_Ethernet_getIpMask`, `SPI_Ethernet_confNetwork`, `SPI_Ethernet_arpResolve`, `SPI_Ethernet_sendUDP`, `SPI_Ethernet_dnsResolve`, `SPI_Ethernet_initDHCP`, `SPI_Ethernet_doDHCPLeaseTime`, `SPI_Ethernet_renewDHCP` | Partial assessment. ENC28J60 register probe only. See figures below. |
| [SPI Ethernet ENC24J600 Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/spi_ethernet_24j600_library.htm) | `SPI_Ethernet_24j600_Init`, `SPI_Ethernet_24j600_Enable`, `SPI_Ethernet_24j600_Disable`, `SPI_Ethernet_24j600_doPacket`, `SPI_Ethernet_24j600_putByte`, `SPI_Ethernet_24j600_putBytes`, `SPI_Ethernet_24j600_putString`, `SPI_Ethernet_24j600_putConstString`, `SPI_Ethernet_24j600_putConstBytes`, `SPI_Ethernet_24j600_getByte`, `SPI_Ethernet_24j600_getBytes`, `SPI_Ethernet_24j600_UserTCP`, `SPI_Ethernet_24j600_UserUDP`, `SPI_Ethernet_24j600_getIpAddress`, `SPI_Ethernet_24j600_getGwIpAddress`, `SPI_Ethernet_24j600_getDnsIpAddress`, `SPI_Ethernet_24j600_getIpMask`, `SPI_Ethernet_24j600_confNetwork`, `SPI_Ethernet_24j600_arpResolve`, `SPI_Ethernet_24j600_sendUDP`, `SPI_Ethernet_24j600_dnsResolve`, `SPI_Ethernet_24j600_initDHCP`, `SPI_Ethernet_24j600_doDHCPLeaseTime`, `SPI_Ethernet_24j600_renewDHCP` | Partial assessment. External controller with 24 KiB packet memory. No network stack supplied. |
| [SPI Graphic Lcd Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/spi_graphic_lcd_library.htm) | `SPI_Glcd_Init`, `SPI_Glcd_Set_Side`, `SPI_Glcd_Set_Page`, `SPI_Glcd_Set_X`, `SPI_Glcd_Read_Data`, `SPI_Glcd_Write_Data`, `SPI_Glcd_Set_Ext_Buffer`, `SPI_Glcd_Fill`, `SPI_Glcd_Dot`, `SPI_Glcd_Line`, `SPI_Glcd_V_Line`, `SPI_Glcd_H_Line`, `SPI_Glcd_Rectangle`, `SPI_Glcd_Rectangle_Round_Edges`, `SPI_Glcd_Rectangle_Round_Edges_Fill`, `SPI_Glcd_Box`, `SPI_Glcd_Circle`, `SPI_Glcd_Circle_Fill`, `SPI_Glcd_Set_Font`, `SPI_Glcd_Set_Font_Adv`, `SPI_Glcd_Set_Ext_Font_Adv`, `SPI_Glcd_Write_Char`, `SPI_Glcd_Write_Char_Adv`, `SPI_Glcd_Write_Text`, `SPI_Glcd_Write_Text_Adv`, `SPI_Glcd_Write_Const_Text_Adv`, `SPI_Glcd_Image`, `SPI_Glcd_Ext_Image`, `SPI_Glcd_PartialImage`, `SPI_Glcd_Ext_PartialImage` | Partial. MCP23S17 KS0108, as for the parallel graphics driver. |
| [SPI Lcd Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/spi_lcd_library.htm) | `SPI_Lcd_Config`, `SPI_Lcd_Out`, `SPI_Lcd_Out_Cp`, `SPI_Lcd_Chr`, `SPI_Lcd_Chr_Cp`, `SPI_Lcd_Cmd` | Done. Four-bit HD44780. |
| [SPI Lcd8 Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/spi_lcd8_library.htm) | `SPI_Lcd8_Config`, `SPI_Lcd8_Out`, `SPI_Lcd8_Out_Cp`, `SPI_Lcd8_Chr`, `SPI_Lcd8_Chr_Cp`, `SPI_Lcd8_Cmd` | Done. Eight-bit HD44780. |
| [SPI T6963C Graphic Lcd Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/spi_t6963c_graphic_lcd_library.htm) | `SPI_T6963C_Config`, `SPI_T6963C_writeData`, `SPI_T6963C_writeCommand`, `SPI_T6963C_setPtr`, `SPI_T6963C_Set_Ext_Buffer`, `SPI_T6963C_waitReady`, `SPI_T6963C_fill`, `SPI_T6963C_dot`, `SPI_T6963C_Set_Font_Adv`, `SPI_T6963C_Set_Font_Ext_Adv`, `SPI_T6963C_write_char`, `SPI_T6963C_Write_Char_Adv`, `SPI_T6963C_write_text`, `SPI_T6963C_Write_Text_Adv`, `SPI_T6963C_Write_Const_Text_Adv`, `SPI_T6963C_line`, `SPI_T6963C_rectangle`, `SPI_T6963C_rectangle_round_edges`, `SPI_T6963C_rectangle_round_edges_fill`, `SPI_T6963C_box`, `SPI_T6963C_circle`, `SPI_T6963C_circle_fill`, `SPI_T6963C_image`, `SPI_T6963C_Ext_Image`, `SPI_T6963C_PartialImage`, `SPI_T6963C_Ext_PartialImage`, `SPI_T6963C_sprite`, `SPI_T6963C_set_cursor`, `SPI_T6963C_clearBit`, `SPI_T6963C_setBit`, `SPI_T6963C_negBit`, `SPI_T6963C_displayGrPanel`, `SPI_T6963C_displayTxtPanel`, `SPI_T6963C_setGrPanel`, `SPI_T6963C_setTxtPanel`, `SPI_T6963C_panelFill`, `SPI_T6963C_grFill`, `SPI_T6963C_txtFill`, `SPI_T6963C_cursor_height`, `SPI_T6963C_graphics`, `SPI_T6963C_text`, `SPI_T6963C_cursor`, `SPI_T6963C_cursor_blink` | Partial. Fixed text, sprites and graphics; advanced fonts excluded. |
| [T6963C Graphic Lcd Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/t6963c_graphic_lcd_library.htm) | `T6963C_init`, `T6963C_writeData`, `T6963C_writeCommand`, `T6963C_setPtr`, `T6963C_Set_Ext_Buffer`, `T6963C_waitReady`, `T6963C_fill`, `T6963C_dot`, `T6963C_Set_Font_Adv`, `T6963C_Set_Font_Ext_Adv`, `T6963C_write_char`, `T6963C_Write_Char_Adv`, `T6963C_write_text`, `T6963C_Write_Text_Adv`, `T6963C_Write_Const_Text_Adv`, `T6963C_line`, `T6963C_rectangle`, `T6963C_rectangle_round_edges`, `T6963C_rectangle_round_edges_fill`, `T6963C_box`, `T6963C_circle`, `T6963C_circle_fill`, `T6963C_image`, `T6963C_Ext_Image`, `T6963C_PartialImage`, `T6963C_Ext_PartialImage`, `T6963C_sprite`, `T6963C_set_cursor`, `T6963C_clearBit`, `T6963C_setBit`, `T6963C_negBit`, `T6963C_displayGrPanel`, `T6963C_displayTxtPanel`, `T6963C_setGrPanel`, `T6963C_setTxtPanel`, `T6963C_panelFill`, `T6963C_grFill`, `T6963C_txtFill`, `T6963C_cursor_height`, `T6963C_graphics`, `T6963C_text`, `T6963C_cursor`, `T6963C_cursor_blink`, `T6963C_Init` | Partial. Fixed text, sprites and graphics; advanced fonts excluded. |
| [TFT Display Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/tft_library.htm) | `TFT_Init`, `TFT_Init_HX8347G`, `TFT_Init_SSD1963_8bit`, `TFT_Init_R61526`, `TFT_Init_SST7715R`, `TFT_Init_ILI9340_8bit`, `TFT_Init_ILI9481_8bit`, `TFT_Set_Index`, `TFT_Write_Command`, `TFT_Write_Data`, `TFT_Set_Reg`, `TFT_Set_Ext_Buffer`, `TFT_Set_Active`, `TFT_Set_Default_Mode`, `TFT_Set_Font`, `TFT_Set_Ext_Font`, `TFT_Write_Char`, `TFT_Write_Text`, `TFT_Write_Const_Text`, `TFT_Fill_Screen`, `TFT_Set_Pen`, `TFT_Set_Brush`, `TFT_Dot`, `TFT_Line`, `TFT_H_Line`, `TFT_V_Line`, `TFT_Rectangle`, `TFT_Rectangle_Round_Edges`, `TFT_Circle`, `TFT_Image`, `TFT_Ext_Image`, `TFT_Partial_Image`, `TFT_Ext_Partial_Image`, `TFT_Image_Jpeg`, `TFT_RGBToColor16bit`, `TFT_Color16bitToRGB`, `TFT_Rotate_180` | Partial assessment. RGB565 fill probe only. See figures below. |
| [TFT 16-bit Display Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/tft_16bit_library.htm) | `TFT_Init_HX8347D`, `TFT_Init_HX8352A`, `TFT_Init_SSD1963`, `TFT_Init_ILI9340`, `TFT_Init_ILI9342`, `TFT_Init_ILI9481`, `TFT_Init_HX8347G_16bit`, `TFT_16bit_Set_Index`, `TFT_16bit_Write_Command`, `TFT_16bit_Write_Data`, `TFT_16bit_Set_Reg`, `TFT_16bit_Set_Ext_Buffer`, `TFT_16bit_Set_Active`, `TFT_16bit_Set_Default_Mode`, `TFT_16bit_Set_Font`, `TFT_16bit_Set_Ext_Font`, `TFT_16bit_Write_Char`, `TFT_16bit_Write_Text`, `TFT_16bit_Write_Const_Text`, `TFT_16bit_Fill_Screen`, `TFT_16bit_Set_Pen`, `TFT_16bit_Set_Brush`, `TFT_16bit_Dot`, `TFT_16bit_Line`, `TFT_16bit_H_Line`, `TFT_16bit_V_Line`, `TFT_16bit_Rectangle`, `TFT_16bit_Rectangle_Round_Edges`, `TFT_16bit_Circle`, `TFT_16bit_Image`, `TFT_16bit_Ext_Image`, `TFT_16bit_Partial_Image`, `TFT_16bit_Ext_Partial_Image`, `TFT_16bit_Image_Jpeg`, `TFT_16bit_RGBToColor16bit`, `TFT_16bit_Color16bitToRGB`, `TFT_16bit_Rotate_180` | Partial assessment. A 16-bit parallel bus needs 16 data pins plus controls. No TFT library supplied. |
| [Touch Panel Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/touch_panel_library.htm) | `TP_Init`, `TP_Set_ADC_Threshold`, `TP_Press_Detect`, `TP_Get_Coordinates`, `TP_Calibrate_Bottom_Left`, `TP_Calibrate_Upper_Right`, `TP_Get_Calibration_Consts`, `TP_Set_Calibration_Consts` | Done. Calibrated analog transistor-controller interface. |
| [Touch Panel TFT Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/tft_touch_panel_library.htm) | `TP_TFT_Init`, `TP_TFT_Rotate`, `TP_TFT_Set_ADC_Threshold`, `TP_TFT_Press_Detect`, `TP_TFT_Get_Coordinates`, `TP_TFT_Calibrate_Min`, `TP_TFT_Calibrate_Max`, `TP_TFT_Get_Calibration_Consts`, `TP_TFT_Set_Calibration_Consts` | Partial. The generic resistive driver supplies coordinates. No TFT rotation or display integration. |
| [UART Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/uart_library.htm) | `UART_Set_Active`, `UARTx_Init`, `UARTx_Data_Ready`, `UARTx_Tx_Idle`, `UARTx_Read`, `UARTx_Read_Text`, `UARTx_Write`, `UARTx_Write_Text`, `UART_Data_Ready`, `UART_Tx_Idle`, `UART_Read`, `UART_Read_Text`, `UART_Write`, `UART_Write_Text` | Partial. UART1 and fixed-port aliases. Dynamic active-port switching excluded. |
| [UART Remappable Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/uart_remappable_library.htm) | `UART_Remappable_Init`, `UART_Remappable_Data_Ready`, `UART_Remappable_Tx_Idle`, `UART_Remappable_Read`, `UART_Remappable_Read_Text`, `UART_Remappable_Write`, `UART_Remappable_Write_Text` | Not possible. Zero PPS registers. |
| [USB Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/usb_hid_library.htm) | `HID_Enable`, `HID_Read`, `HID_Write`, `HID_Disable`, `USB_Interrupt_Proc`, `USB_Polling_Proc`, `Gen_Enable`, `Gen_Read`, `Gen_Write` | Not possible. Zero on-chip USB peripherals. |
| [ANSI C Ctype Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/ansi_ctype_library.htm) | `isalnum`, `isalpha`, `iscntrl`, `isdigit`, `isgraph`, `isprint`, `islower`, `ispunct`, `isspace`, `isupper`, `isxdigit`, `toupper`, `tolower` | Partial. ASCII mapping with the ispunct difference listed above. |
| [ANSI C Math Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/ansi_math_library.htm) | `acos`, `asin`, `atan`, `atan2`, `ceil`, `cos`, `cosh`, `exp`, `fabs`, `floor`, `frexp`, `ldexp`, `log`, `log10`, `modf`, `pow`, `sin`, `sinh`, `sqrt`, `tan`, `tanh` | Partial. Per-function map and stack results above. |
| [ANSI C Stdlib Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/ansi_stdlib_library.htm) | `abs`, `atof`, `atoi`, `atol`, `div`, `ldiv`, `uldiv`, `labs`, `max`, `min`, `rand`, `srand`, `xtoi` | Done at the API level. See XC8 mappings. |
| [ANSI C String Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/ansi_string_library.htm) | `memchr`, `memcmp`, `memcpy`, `memmove`, `memset`, `strcat`, `strchr`, `strcmp`, `strcpy`, `strlen`, `strncat`, `strncpy`, `strspn`, `strncmp`, `strstr`, `strcspn`, `strpbrk`, `strrchr`, `strtok` | Done. XC8 libc mappings. |
| [Button Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/button_library.htm) | `Button` | Done. Debounce and 255/0 result. |
| [Conversions Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/conversions_library.htm) | `ByteToStr`, `ShortToStr`, `WordToStr`, `IntToStr`, `LongToStr`, `LongWordToStr`, `FloatToStr`, `WordToStrWithZeros`, `IntToStrWithZeros`, `LongWordToStrWithZeros`, `LongIntToStrWithZeros`, `ByteToHex`, `ShortToHex`, `WordToHex`, `IntToHex`, `LongWordToHex`, `LongIntToHex`, `Rtrim`, `Ltrim`, `Dec2Bcd`, `Bcd2Dec`, `Dec2Bcd16`, `Bcd2Dec16` | Done within the documented fixed-width conversion formats. |
| [PrintOut Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/printout_library.htm) | `PrintOut` | Partial. Integer callback formatter on PIC16. |
| [Setjmp Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/setjmp_library.htm) | `Setjmp`, `Longjmp` | Not possible. XC8 PIC16 lacks setjmp/longjmp. |
| [Sprint Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/sprint_library.htm) | `sprintf`, `sprintl`, `sprinti` | Partial. Integer formats, width and zero padding. |
| [Time Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/time_library.htm) | `Time_dateToEpoch`, `Time_epochToDate`, `Time_dateDiff` | Done. Signed 32-bit Unix epoch range. |
| [Trigonometry Library](https://download.mikroe.com/documents/compilers/mikroc/pic/help/trigonometry_library.htm) | `sinE3`, `cosE3` | Done. Integer degree lookup functions. |
| [Built-in Routines](https://download.mikroe.com/documents/compilers/mikroc/pic/help/built-in_routines.htm) | `Lo`, `Hi`, `Higher`, `Highest`, `LoWord`, `HiWord`, `Delay_us`, `Delay_ms`, `Vdelay_ms`, `Vdelay_Advanced_ms`, `Delay_Cyc`, `Clock_kHz`, `Clock_MHz`, `Get_Fosc_kHz`, `Swap` | Done for the fixed-clock PIC16 list. |

### External-controller feasibility

The following XC8 link measurements cover the named operations at 20 MHz.
Numbers are program words and PIC RAM bytes (both optimization levels). Full network, graphics and filesystem implementations have additional costs.

| Actual probe | Words -O0/-O2 | RAM -O0/-O2 | Internal calls from main |
|---|---:|---:|---:|
| ENC28J60 SPI reset, bank select and revision read | 1092/1044 | 61/61 | 2/2 |
| ILI9341 RGB565 240×320 solid rectangle streamed over SPI | 1189/1152 | 64/64 | 2/2 |
| CompactFlash 16-bit task file and 256-word IDENTIFY transfer | 1087/1055 | 60/60 | 1/1 |

One 1518-byte Ethernet frame exceeds the PIC’s 368 bytes by 1150 bytes.
The ENC28J60 has 8192 bytes of external packet RAM. A streaming network
implementation is possible in principle; protocol and socket costs are unmeasured.
A 240×320 RGB565 framebuffer requires 153600 bytes, while a streamed solid fill
requires no PIC framebuffer. A 512-byte CF sector exceeds the PIC RAM total by
144 bytes. The IDENTIFY probe consumes a word at a time. The three probes were compiled only.

## MFRC522 extension

EasyPIC supplies register access and four-byte UID detection over the hardware MSSP. The RC522 and RFID entry points are device extensions.

## R307 extension

The `fp_*` functions implement the R307/ZFM command and ACK protocol on UART1.
They retain the existing fingerprint driver names, including raw packet access.

## HC-SR04 extension

The `Sonar_*` functions measure pulse width with Timer0 and implement floor-relative presence detection.

## Timer1 servo extension

The `Servo_*` functions and `SERVO_ISR()` schedule RC servo pulses independently of the CCP/PWM modules.

## DFPlayer Mini extension

The `DF_*` operations send DFPlayer UART commands, including both global-index and named MP3-folder playback.

## AT24C extension

The `AT24C_*` functions access external 16-bit-address EEPROMs through the MSSP I²C master.

## Framed link extension

The `Link_*` API provides application-neutral one-way messages over a software transmitter or UART1.
