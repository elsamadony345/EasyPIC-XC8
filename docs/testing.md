# Testing

Four layers. Every number below was produced by the commands shown; nothing is estimated.

| Layer | Command | Where it runs | What it proves |
|---|---|---|---|
| 1. XC8 build | `bash tools/mac_verify.sh` | developer Mac (XC8 v4.00) | every example/test builds at -O0 and -O2 with MPLAB X's flags; 7 misuse cases fail with the intended message |
| 2. Device table | `python3 -I tests/host/check_device_table.py build/probe/probe.txt` | anywhere | all 51 SFR addresses + 66 pin bit names match Microchip's DFP header |
| 3. Host unit tests | `make -C tests/host` · `python3 -I tests/host/test_translator.py` | any gcc / Python 3 | number formatting, baud/PWM math, motor state machine, Button; translator (14 cases) |
| 4. Simulation | `python3 -I tests/simulation/gpsim_check.py build/xc8-O0/examples` | Linux with gpsim 0.32 | the **XC8-built HEX files** run cycle-accurately: timing, sequences, LCD protocol, UART, ADC, PWM, config word |

## Results - 2026-11-22

Environment: XC8 V4.00 (Jun 14 2026) · PIC16Fxxx_DFP 1.8.167 · MPLAB X v6.35 flags ·
macOS 15 arm64 (build) · gpsim 0.32.1 on Linux x86-64 (simulation) · gcc 13 / Python 3.13 (host).

### 1. XC8 builds: 74 / 74 as expected, 0 warnings

| Group | -O0 | -O2 |
|---|---|---|
| Feasibility spikes s1-s9d (s4, s7 must fail) | 12/12 | 12/12 |
| Examples (12) | 12/12 build | 12/12 build |
| API + documentation compile tests (6) | 6/6 | 6/6 |
| Must-fail tests (7) | 7/7 fail, correct message | 7/7 |

Program memory (words, -O2): blink 0x30 · led_chase 0x31 · led_bounce 0x5B · button 0x98 ·
uart_echo 0xAB · motor_single 0x1A6 · mikroc_style 0x19D · motor_hbridge 0x206 · lcd_hello 0x2AC ·
adc_lcd 0x39F · t_all_api (every function) 0x9EE = 2542 of 8192 words. Including EasyPIC.h and calling
nothing (`t_include_only`: two port writes + loop): 0x13 words - unused library functions are not in the program.

Warnings: run 1 had up to 115 per program (66 `Rxn_bit` redefinitions vs. the DFP, 48 x (520)
unused function, 2 x (768)/(759) from `PWM1_Init`). Final run: **0 warnings in every example and test**.

### 2. Device table: 51 SFRs + 66 bit names OK

### 3. Host: 49/49 logic checks, 14/14 translator tests

### 4. gpsim: 12/12 examples pass at -O0 and at -O2 (24/24) - on the final build

| Example | Evidence (from the -O0 HEX) |
|---|---|
| blink_rb1 / blink_rb1_dot | RB1 toggles every 200.001 ms (1,000,005 cycles); TRISB1 cleared; config 0x3F72 |
| led_chase | PORTB 01 02 04 .. 80 01 02, 1000.005 ms per step, never 0 |
| led_bounce | 01 .. 80 40 .. 01 02 (endpoints not repeated), 1000.001 ms per step, never 0 |
| led_chase_portc | same on PORTC |
| lcd_hello | decoded display "Hello EasyPIC" / "Count:      5"; first E pulse at 50.0 ms; 0 busy-time violations |
| mikroc_style (translated) | "mikroC style" on LCD; PORTD FF then FE (whole port then `.F0 = 0` in one file); RD7 every 250 ms |
| uart_echo | SPBRG 129, TXSTA TXEN+BRGH, RCSTA 0x90; TX "EasyPIC UART ready\r\n" then echo of "Hi!" injected on RC7 |
| adc_lcd | 2.5 V -> 511 / 2497 mV; 1.0 V -> 205 / 1001 mV; 4.0 V -> 818 / 3998 mV |
| motor_hbridge | PR2 249, prescaler 4 (5 kHz); duty ramp CCPR1L 0 49 99 149 199 250; IN1/IN2 forward, brake (both low, EN 100 %), reverse 60 % (149), coast |
| motor_single | 2 kHz (PR2 155, prescaler 16); pot 2.5 V -> 49 % -> CCPR1L 75 |
| button_led | RB0 pressed at 1.000 s -> RB1 toggles once, 20.07 ms later (20 ms debounce + polling) |

Every HEX: config word **0x3F72**, and gpsim reports *Disabling WDT*.

Simulator notes: gpsim frees TXREG ~9.1 bit-times into a character (real silicon: after the stop
bit); the UART check therefore requires >= 9 bit-times between bytes, which proves
`UART1_Write` waits for TXIF. Analog inputs use gpsim's `pullup` module as a 1 k voltage source.

### NOT VERIFIED


* SimulIDE - steps in `simulide-guide.md`, not executed by the maintainers.
* Real hardware (PIC16F877A + HD44780 + L298N).
* `PWM` output waveform on the pin (registers verified; pin waveform not sampled).
* `UART1_Tx_Idle`, `Lcd_Custom_Char`, `Delay_Cyc`, 20x4 LCD rows 3-4: build only.

## Local verification from 0.4.0 onward

The verifier rebuilds the source matrix at both optimization levels. A normal build
must emit a HEX, map, and listing with zero warnings. Each negative fixture carries
an `EXPECT-ERROR` marker matched against compiler error diagnostics. The historical
warning probes in `tests/feasibility` have narrowly named diagnostic exceptions.
Warning 1393 always fails the run. Each standalone example has a ceiling of
4,096 program words and 184 RAM bytes. The machine-readable inputs and per-build
logs are under `build/xc8-O0` and `build/xc8-O2`. A failure exits nonzero.

On macOS run `brew install gpsim`. The simulation script links Homebrew's static
device-module archive into a temporary loadable library for the UART and analog
scenarios. A custom installation can set `GPSIM_MODULE_LIBRARY` to its device library.
