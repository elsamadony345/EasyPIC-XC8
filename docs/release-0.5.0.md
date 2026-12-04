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

## Public function stack measurements

A fresh detached checkout of tag `v0.5.0` (commit `75f8049`) started
without a build directory. Running `bash tools/mac_verify.sh` rebuilt and
graded all 388 targets at -O0 and -O2, including the flash reservation,
unlock sequence and driver RAM checks. All passed. The 52 examples built
without warnings at both levels. The clean checkout also passed 275 host checks,
14 translator tests and all 104 gpsim runs.

The table covers 427 public names, including aliases and the documented XC8
character, string and standard-utility mappings. The 21 floating-point
routines have separate per-routine measurements, including link failures.
[XC8 floating-point measurements](mikroc-compatibility.md#xc8-floating-point-math-on-pic16f877a)

Each pair is -O0/-O2. **Internal** counts the deepest chain below the linked
implementation. **Caller slots** includes entry into that implementation and
is the figure to use when budgeting an application. For example, calling
`Lcd_Out` consumes four slots, including its own return address. A macro
that only emits instructions consumes zero. For an initializer or another
macro that calls a helper directly, that helper is the entry. The numbers
exclude work done by the caller to evaluate arguments.

Public macros and aliases were expanded to their underlying routines and
matched to the call graphs in the tag’s linked example and all-API test
listings. The counts include XC8 arithmetic helpers and ROM string lookups.
Separate no-inline probes checked the 28 inline-only entries. These results
cover the callbacks and pointer types exercised by the fixtures. An application
that supplies a deeper callback must include its actual call chain.

| Module | Public function or macro | Internal | Caller slots |
|---|---|---:|---:|
| adc | `ADC_Get_Sample`, `ADC_Init_Advanced` | 0/0 | 1/1 |
| adc | `ADC_Init` | 1/1 | 2/2 |
| adc | `ADC_Read` | 2/2 | 3/3 |
| builtins | `Clock_MHz`, `Clock_kHz`, `Get_Fosc_kHz`, `Hi`, `HiWord`, `Higher`, `Highest`, `Lo`, `LoWord` | 0/0 | 0/0 |
| builtins | `Swap`, `swap` | 0/0 | 1/1 |
| builtins | `VDelay_Advanced_ms`, `Vdelay_Advanced_ms` | 1/1 | 2/2 |
| canspi | `CANSPIGetOperationMode` | 0/0 | 1/1 |
| canspi | `CANSPIRead`, `CANSPISetBaudRate`, `CANSPISetFilter`, `CANSPISetMask`, `CANSPISetOperationMode`, `CANSPIWrite` | 1/1 | 2/2 |
| canspi | `CANSPIInitialize` | 2/2 | 3/3 |
| conversions | `Ltrim`, `Rtrim` | 0/0 | 1/1 |
| conversions | `Bcd2Dec`, `Bcd2Dec16`, `ByteToHex`, `Dec2Bcd`, `Dec2Bcd16`, `FloatToStr`, `IntToHex`, `LongIntToHex`, `LongWordToHex`, `ShortToHex`, `WordToHex` | 1/1 | 2/2 |
| conversions | `ByteToStr`, `IntToStr`, `IntToStrWithZeros`, `LongIntToStrWithZeros`, `LongToStr`, `LongToStrWithZeros`, `LongWordToStr`, `LongWordToStrWithZeros`, `ShortToStr`, `StrToInt`, `StrToWord`, `WordToStr`, `WordToStrWithZeros` | 2/2 | 3/3 |
| ctype | `isalnum`, `isalpha`, `iscntrl`, `isdigit`, `isgraph`, `islower`, `isprint`, `ispunct`, `isspace`, `isupper`, `isxdigit`, `tolower`, `toupper` | 0/0 | 0/0 |
| delay | `Delay_100ms`, `Delay_10ms`, `Delay_10us`, `Delay_1ms`, `Delay_1sec`, `Delay_1us`, `Delay_22us`, `Delay_500us`, `Delay_50us`, `Delay_5500us`, `Delay_5ms`, `Delay_80us`, `Delay_8ms`, `Delay_Cyc`, `Delay_ms`, `Delay_us` | 0/0 | 0/0 |
| delay | `Vdelay_ms` | 0/0 | 1/1 |
| eeprom | `EEPROM_Read`, `EEPROM_Write` | 1/1 | 2/2 |
| expander | `Expander_Read_Byte`, `Expander_Read_PortA`, `Expander_Read_PortB`, `Expander_Set_DirectionPortA`, `Expander_Set_DirectionPortB`, `Expander_Set_Direction_PortA`, `Expander_Set_Direction_PortB`, `Expander_Set_PullUpsPortA`, `Expander_Set_PullUpsPortB`, `Expander_Write_Byte`, `Expander_Write_PortA`, `Expander_Write_PortB` | 0/0 | 1/1 |
| expander | `Expander_Read_PortAB`, `Expander_Set_DirectionPortAB`, `Expander_Set_Direction_PortAB`, `Expander_Set_PullUpsPortAB`, `Expander_Write_PortAB` | 1/1 | 2/2 |
| expander | `Expander_Init`, `Expander_Init_Advanced` | 2/2 | 3/3 |
| flash | `FLASH_Read` | 0/0 | 1/1 |
| flash | `FLASH_Write` | 1/1 | 2/2 |
| glcd | `Glcd_Set_Ext_Buffer`, `Glcd_Set_Font`, `Glcd_Set_Side` | 0/0 | 1/1 |
| glcd | `Glcd_Dot`, `Glcd_Fill`, `Glcd_Image`, `Glcd_Read_Data`, `Glcd_Set_Page`, `Glcd_Set_X`, `Glcd_Write_Char`, `Glcd_Write_Data`, `Glcd_Write_Text` | 1/1 | 2/2 |
| glcd | `Glcd_Box`, `Glcd_Circle`, `Glcd_Circle_Fill`, `Glcd_Ext_Image`, `Glcd_Ext_PartialImage`, `Glcd_H_Line`, `Glcd_Init`, `Glcd_Line`, `Glcd_PartialImage`, `Glcd_Rectangle`, `Glcd_Rectangle_Round_Edges`, `Glcd_Rectangle_Round_Edges_Fill`, `Glcd_V_Line` | 2/2 | 3/3 |
| gpio | `Button`, `EasyPIC_AllDigital` | 0/0 | 1/1 |
| i2c | `I2C1_Error`, `I2C1_Init`, `I2C1_Is_Idle` | 0/0 | 1/1 |
| i2c | `I2C1_Rd`, `I2C1_Repeated_Start`, `I2C1_Start`, `I2C1_Stop`, `I2C1_Wr` | 1/1 | 2/2 |
| keypad | `Keypad_Init`, `Keypad_Key_Press` | 0/0 | 1/1 |
| keypad | `Keypad_Key_Click` | 1/1 | 2/2 |
| lcd | `Lcd_Chr_Cp`, `Lcd_Cmd` | 1/1 | 2/2 |
| lcd | `Lcd_Custom_Char`, `Lcd_Init`, `Lcd_Out_Cp` | 2/2 | 3/3 |
| lcd | `Lcd_Chr`, `Lcd_Out` | 3/3 | 4/4 |
| manchester | `Man_Break` | 0/0 | 0/0 |
| manchester | `Man_Send`, `Man_Send_Init` | 0/0 | 1/1 |
| manchester | `Man_Receive`, `Man_Receive_Init`, `Man_Synchro` | 1/1 | 2/2 |
| memory_manager | `FreeMem`, `MM_Init`, `MM_LargestFreeMemBlock`, `MM_TotalFreeMemSize`, `Malloc` | 0/0 | 1/1 |
| mmc | `Mmc_Read_Chunk`, `Mmc_Read_End`, `Mmc_Write_Chunk` | 0/0 | 1/1 |
| mmc | `Mmc_Write_End` | 1/1 | 2/2 |
| mmc | `Mmc_Init`, `Mmc_Read_Cid`, `Mmc_Read_Csd`, `Mmc_Read_Start`, `Mmc_Write_Start` | 2/2 | 3/3 |
| motor | `Motor1_Stop`, `Motor2_Stop`, `Motor_Init` | 0/0 | 1/1 |
| motor | `Motor1_Brake`, `Motor1_Forward`, `Motor1_Reverse`, `Motor1_Set`, `Motor2_Brake`, `Motor2_Forward`, `Motor2_Reverse`, `Motor2_Set` | 3/3 | 4/4 |
| onewire | `Ow_Read`, `Ow_Reset`, `Ow_Write` | 1/1 | 2/2 |
| printout | `PrintOut` | 2/2 | 3/3 |
| ps2 | `Ps2_Config` | 0/0 | 1/1 |
| ps2 | `Ps2_Key_Read` | 2/2 | 3/3 |
| pwm | `PWM1_Init`, `PWM1_Start`, `PWM1_Stop`, `PWM2_Init`, `PWM2_Start`, `PWM2_Stop` | 0/0 | 1/1 |
| pwm | `PWM1_Set_Duty`, `PWM2_Set_Duty` | 2/2 | 3/3 |
| rs485 | `RS485Master_Init`, `RS485Slave_Init` | 0/0 | 1/1 |
| rs485 | `RS485Master_Receive`, `RS485Master_Send`, `RS485Slave_Receive`, `RS485Slave_Send` | 2/2 | 3/3 |
| s1d13700 | `S1D13700_Read_Parameter`, `S1D13700_Write_Command`, `S1D13700_Write_Parameter` | 0/0 | 1/1 |
| s1d13700 | `S1D13700_Display_Cursor`, `S1D13700_Display_GrLayer`, `S1D13700_Display_TxtLayer`, `S1D13700_Dot`, `S1D13700_Fill`, `S1D13700_GrFill`, `S1D13700_Image`, `S1D13700_Init`, `S1D13700_Set_Cursor`, `S1D13700_TxtFill`, `S1D13700_Write_Char`, `S1D13700_Write_Text` | 1/1 | 2/2 |
| s1d13700 | `S1D13700_Box`, `S1D13700_Circle`, `S1D13700_Circle_Fill`, `S1D13700_H_Line`, `S1D13700_Line`, `S1D13700_PartialImage`, `S1D13700_Rectangle`, `S1D13700_Rectangle_Round_Edges`, `S1D13700_Rectangle_Round_Edges_Fill`, `S1D13700_V_Line` | 2/2 | 3/3 |
| soft_i2c | `Soft_I2C_Break` | 0/0 | 0/0 |
| soft_i2c | `Soft_I2C_Init`, `Soft_I2C_Read`, `Soft_I2C_Start`, `Soft_I2C_Stop`, `Soft_I2C_Write` | 1/1 | 2/2 |
| soft_spi | `Soft_SPI_Init`, `Soft_SPI_Read` | 0/0 | 1/1 |
| soft_spi | `Soft_SPI_Write` | 1/1 | 2/2 |
| soft_uart | `Soft_UART_Break` | 0/0 | 0/0 |
| soft_uart | `Soft_UART_Init`, `Soft_UART_Read`, `Soft_UART_Write` | 0/0 | 1/1 |
| soft_uart | `Soft_UART_Write_Text` | 1/1 | 2/2 |
| sound | `Sound_Init`, `Sound_Play` | 1/1 | 2/2 |
| spi | `SPI1_Init`, `SPI1_Init_Advanced`, `SPI1_Read`, `SPI1_Write`, `SPI_Set_Active` | 0/0 | 1/1 |
| spi | `SPI_Read` | 1/1 | 2/2 |
| spi | `SPI_Write` | 2/2 | 3/3 |
| spi_glcd | `SPI_Glcd_Set_Ext_Buffer`, `SPI_Glcd_Set_Font` | 0/0 | 1/1 |
| spi_glcd | `SPI_Glcd_Set_Side` | 1/1 | 2/2 |
| spi_glcd | `SPI_Glcd_Dot`, `SPI_Glcd_Fill`, `SPI_Glcd_Image`, `SPI_Glcd_Read_Data`, `SPI_Glcd_Set_Page`, `SPI_Glcd_Set_X`, `SPI_Glcd_Write_Char`, `SPI_Glcd_Write_Data`, `SPI_Glcd_Write_Text` | 2/2 | 3/3 |
| spi_glcd | `SPI_Glcd_Box`, `SPI_Glcd_Circle`, `SPI_Glcd_Circle_Fill`, `SPI_Glcd_Ext_Image`, `SPI_Glcd_Ext_PartialImage`, `SPI_Glcd_H_Line`, `SPI_Glcd_Init`, `SPI_Glcd_Line`, `SPI_Glcd_PartialImage`, `SPI_Glcd_Rectangle`, `SPI_Glcd_Rectangle_Round_Edges`, `SPI_Glcd_Rectangle_Round_Edges_Fill`, `SPI_Glcd_V_Line` | 3/3 | 4/4 |
| spi_lcd | `SPI_Lcd_Chr_CP`, `SPI_Lcd_Chr_Cp`, `SPI_Lcd_Cmd` | 1/1 | 2/2 |
| spi_lcd | `SPI_Lcd_Chr`, `SPI_Lcd_Out`, `SPI_Lcd_Out_CP`, `SPI_Lcd_Out_Cp` | 2/2 | 3/3 |
| spi_lcd | `SPI_Lcd_Config` | 3/3 | 4/4 |
| spi_lcd8 | `SPI_Lcd8_Chr_CP`, `SPI_Lcd8_Chr_Cp`, `SPI_Lcd8_Cmd` | 1/1 | 2/2 |
| spi_lcd8 | `SPI_Lcd8_Chr`, `SPI_Lcd8_Out`, `SPI_Lcd8_Out_CP`, `SPI_Lcd8_Out_Cp` | 2/2 | 3/3 |
| spi_lcd8 | `SPI_Lcd8_Config` | 3/3 | 4/4 |
| spi_t6963c | `SPI_T6963C_Set_Ext_Buffer` | 0/0 | 1/1 |
| spi_t6963c | `SPI_T6963C_cursor_height`, `SPI_T6963C_waitReady`, `SPI_T6963C_writeCommand`, `SPI_T6963C_writeData` | 1/1 | 2/2 |
| spi_t6963c | `SPI_T6963C_Ext_Image`, `SPI_T6963C_clearBit`, `SPI_T6963C_cursor`, `SPI_T6963C_cursor_blink`, `SPI_T6963C_displayGrPanel`, `SPI_T6963C_displayTxtPanel`, `SPI_T6963C_dot`, `SPI_T6963C_fill`, `SPI_T6963C_grFill`, `SPI_T6963C_graphics`, `SPI_T6963C_image`, `SPI_T6963C_negBit`, `SPI_T6963C_setBit`, `SPI_T6963C_setGrPanel`, `SPI_T6963C_setPtr`, `SPI_T6963C_setTxtPanel`, `SPI_T6963C_set_cursor`, `SPI_T6963C_text`, `SPI_T6963C_txtFill`, `SPI_T6963C_write_char`, `SPI_T6963C_write_text` | 2/2 | 3/3 |
| spi_t6963c | `SPI_T6963C_Config`, `SPI_T6963C_Ext_PartialImage`, `SPI_T6963C_PartialImage`, `SPI_T6963C_box`, `SPI_T6963C_circle`, `SPI_T6963C_circle_fill`, `SPI_T6963C_line`, `SPI_T6963C_panelFill`, `SPI_T6963C_rectangle`, `SPI_T6963C_rectangle_round_edges`, `SPI_T6963C_rectangle_round_edges_fill`, `SPI_T6963C_sprite` | 3/3 | 4/4 |
| sprint | `sprintf`, `sprinti`, `sprintl` | 1/1 | 2/2 |
| stdlib | `abs`, `labs`, `max`, `min`, `srand` | 0/0 | 1/1 |
| stdlib | `atoi`, `atol`, `div`, `ldiv`, `rand`, `uldiv`, `xtoi` | 1/1 | 2/2 |
| stdlib | `atof` | 2/2 | 3/3 |
| string | `memset` | 0/0 | 1/1 |
| string | `memchr`, `memcmp`, `memcpy`, `memmove`, `strcat`, `strchr`, `strcmp`, `strcpy`, `strlen`, `strncat`, `strncmp`, `strncpy` | 1/1 | 2/2 |
| string | `strcspn`, `strpbrk`, `strrchr`, `strspn`, `strstr` | 2/2 | 3/3 |
| string | `strtok` | 3/3 | 4/4 |
| t6963c | `T6963C_Set_Ext_Buffer`, `T6963C_cursor_height`, `T6963C_waitReady`, `T6963C_writeCommand`, `T6963C_writeData` | 0/0 | 1/1 |
| t6963c | `T6963C_Ext_Image`, `T6963C_clearBit`, `T6963C_cursor`, `T6963C_cursor_blink`, `T6963C_displayGrPanel`, `T6963C_displayTxtPanel`, `T6963C_dot`, `T6963C_fill`, `T6963C_grFill`, `T6963C_graphics`, `T6963C_image`, `T6963C_negBit`, `T6963C_setBit`, `T6963C_setGrPanel`, `T6963C_setPtr`, `T6963C_setTxtPanel`, `T6963C_set_cursor`, `T6963C_text`, `T6963C_txtFill`, `T6963C_write_char`, `T6963C_write_text` | 1/1 | 2/2 |
| t6963c | `T6963C_Ext_PartialImage`, `T6963C_Init`, `T6963C_PartialImage`, `T6963C_box`, `T6963C_circle`, `T6963C_circle_fill`, `T6963C_init`, `T6963C_line`, `T6963C_panelFill`, `T6963C_rectangle`, `T6963C_rectangle_round_edges`, `T6963C_rectangle_round_edges_fill`, `T6963C_sprite` | 2/2 | 3/3 |
| time | `Time_dateToEpoch`, `Time_epochToDate` | 1/1 | 2/2 |
| time | `Time_dateDiff` | 2/2 | 3/3 |
| touch_panel | `TP_Get_Calibration_Consts`, `TP_Set_ADC_Threshold`, `TP_Set_Calibration_Consts` | 0/0 | 1/1 |
| touch_panel | `TP_Init`, `TP_Press_Detect` | 1/1 | 2/2 |
| touch_panel | `TP_Calibrate_Bottom_Left`, `TP_Calibrate_Upper_Right`, `TP_Get_Coordinates` | 2/2 | 3/3 |
| trigonometry | `cosE3`, `sinE3` | 2/2 | 3/3 |
| uart | `UART1_Data_Ready`, `UART1_Init`, `UART1_Read`, `UART1_Tx_Idle`, `UART1_Write`, `UART_Data_Ready`, `UART_Read`, `UART_Tx_Idle`, `UART_Write` | 0/0 | 1/1 |
| uart | `UART1_Read_Text`, `UART1_Write_Text`, `UART_Read_Text`, `UART_Write_Text` | 1/1 | 2/2 |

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
