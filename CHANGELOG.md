# Changelog

## After 0.6.0

* Replaced machine-specific paths in the installation guide and project brief before public release.

## 0.6.0 - 2026-12-04

* Added selective module inclusion, aligned two-channel servo pulses and a configurable sonar echo timeout and rounding mode. SmartParking-XC8 uses all seven extensions on two PIC16F877As. [Release measurements and bench procedures](docs/part-b-drivers.md)

* Added a four-byte framed link with software or hardware UART transmission, interrupt-driven UART1 reception and checksum resynchronization.

* Added page-aware reads and writes for the 24C32–24C512 I²C EEPROM family.

* Added the DFPlayer Mini transmit queue and numbered MP3-folder playback (command 0x12).

* Added a Timer1 servo scheduler with two configurable outputs and a zero-call ISR.

* Added one- to four-channel HC-SR04 ranging, floor calibration and presence filtering.

* Added the R307 UART1 fingerprint driver with two-touch enrolment, identification, template management and bounded ACK parsing.

* Added an MFRC522 reader for four-byte ISO 14443A UIDs with selectable pins and SPI clock.

## 0.5.0 - 2026-12-04

* Applied the HD44780 Return Home execution time to both instruction encodings on parallel and SPI displays.

* Restored the upper PWM frequency range and preserved fractional duty across stop/start.

* Checked I²C transfer completion at the ninth clock and prevented bus strobes after timeouts. Added EEPROM and I²C board examples.

* Measured the 21 XC8 floating-point math equivalents individually on PIC16F877A.

* Mapped the PIC character predicates and case conversions to XC8.

* Mapped byte strings and memory operations to the XC8 runtime.

* Added signed min/max and hexadecimal parsing and mapped the standard utilities.

* Added whole-degree sine and cosine scaled by 1000.

* Added a software I²C master with clock stretching and receive cancellation.

* Added a full-duplex software SPI master.

* Added standard-speed 1-Wire transfers and a DS18B20 thermometer example.

* Added Manchester transmit, receive, synchronization and ISR cancellation.

* Added scan-set-2 PS/2 keyboard reception.

* Added addressed half-duplex RS-485 master and slave messaging.

* Added guarded four-word program flash writes with linker-reserved storage.

* Added MCP23S17 register and paired-port operations.

* Added a framebuffer-free KS0108 graphic LCD driver.

* Added T6963C controller, graphic and text panels and streamed bitmap drawing.

* Added the Epson S1D13700 indirect display interface and graphics operations.

* Added SPI HD44780 (4-bit) commands and positioned text over MCP23S17.

* Added SPI HD44780 (8-bit) commands and positioned text over MCP23S17.

* Added KS0108 graphics through an MCP23S17.

* Added T6963C controller text and graphics over MCP23S17.

* Added two-axis resistive touch sensing and corner calibration.

* Added MCP2515 CAN frames, masks, filters and timing over hardware SPI.

* Added chunked 512-byte SD/MMC sector transfers and card identification.

* Added a bounded, coalescing PIC memory allocator.

* Added streaming integer PrintOut with a character callback.

* Completed active-port selection and the unnumbered SPI operations.

* Mapped the remaining byte, clock and variable-delay PIC built-ins.

* Added a timer-free square-wave generator for passive piezo drivers.

* Added selectable 4×4 matrix keypad scanning and debounced clicks.

* Added UTC calendar conversion across the signed 32-bit Unix epoch.

* Added integer sprintf, sprinti and sprintl with decimal width and zero-padding.

* Completed decimal, hex, BCD and single-precision conversions, with 16-bit decimal parsing.

* Added interrupt-driven cancellation of a pending software UART receive.

* Added delimiter-based UART1 text input and fixed-port UART aliases.

* Reduced motor stack use and reset both channel directions when reinitializing.

* Reduced the deepest LCD output path to three internal calls.

* Added ADC_Get_Sample for applications that initialize the converter separately.

* Button now rejects a sampled contact bounce between the first and final readings.

* XC8 verification now rejects warnings, unexpected diagnostics, and over-budget examples.
* The compiler checks peripheral, timer, and GPIO ownership at public call sites.

## 0.4.0 - 2026-12-03

* SPI1_Write and the I2C idle wait no longer call another library function, saving one hardware stack level (the PIC16 stack is 8 deep).
* New drivers (mikroC names): internal `EEPROM_Read/Write`, hardware `SPI1_*` (mode 0 default),
  hardware `I2C1_*` master with timeouts + `I2C1_Error()`, software UART `Soft_UART_*` on any pin.
* Host tests 49 -> 66; compile tests `t_comm_modules`, `xfail_i2c_bad_clock`,
  `xfail_soft_uart_baud_mismatch`.
* Status: host-tested only. Run `bash tools/mac_verify.sh` (XC8) and the gpsim harness before
  marking them verified; Soft UART bit timing assumes 12 cycles of loop overhead per bit.

## 0.3.0 - 2026-11-22 (first public cut)
* Phase 0: register-syntax spike on XC8 v4.00, ADR 0001 (three tiers: default, dot mode, translator).
* Core: generated PIC16F877A map (51 SFRs), `Rxn_bit`/`TRISxn_bit`, `REG_Fn`, opt-in `REG.Fn`,
  default config bits from `_XTAL_FREQ`, delays, `Button`, conversions.
* Drivers: HD44780 LCD (4-bit), UART1, ADC, PWM1/2, DC motor (H-bridge and single transistor).
* Tools: `mikroc2xc8.py` translator, `build.sh` (MPLAB X flags), `mac_verify.sh`, gpsim harness.
* 12 examples; 74 XC8 build checks (0 warnings), 24 simulation runs, 63 host tests.
