# Prompt: make EasyPIC-XC8 a complete mikroC-style library (+ device extensions)

You are working in my repo **EasyPIC-XC8** (`~/MPLABXProjects/EasyPIC-XC8`, also used by `~/Desktop/section/embedded systems/SmartParking-XC8`). It is a header-only C library that gives Microchip **XC8** a **mikroC PRO for PIC**-style API on the **PIC16F877A** (20 MHz).

The goal has two parts:

- **(A)** Implement every mikroC PRO for PIC library that can work on a PIC16F877A.
- **(B)** Move the device drivers from my parking project into EasyPIC as reusable **extension modules**.

Read this whole prompt, then the repo (`README.md`, `CHANGELOG.md`, `docs/`, `include/`, `tools/`, `tests/`, `examples/`) before you write anything.

## 0. How I want you to work

1. **Ask me clarifying questions first.** This is a hard rule. Before designing or planning any module, list what is unclear (pin defaults, API choices, what to skip) and wait for my answers.
2. **Show me a plan.** Give the module order, the files per module, which mikroC functions each covers, and what you will skip and why. Wait for my OK.
3. **Work in phases on a branch** (`feature/full-library`). Make one commit per module, and only after its checks pass (section 4). Never mark something "verified" without evidence.
4. **Keep explanations short.** Prefer hints and reasoning over long text. Tell me when a choice has a real trade-off.

## 1. Library rules (already used in the repo; do not break them)

**User code and config**
- User code does `#define _XTAL_FREQ 20000000UL` and then `#include "EasyPIC.h"`. All config `#define`s go **above** the include.
- `EasyPIC.h` emits the config bits (HS/XT/LP from `_XTAL_FREQ`, WDT off, PWRT on, BOR on, LVP off, no protection). `EASYPIC_NO_CONFIG` turns that off.
- Pin and option settings use `#define`s above the include, like the LCD's `LCD_RS` / `LCD_RS_Direction` pairs. If a user defines one pin of a group, they must define all of them; enforce this with `#error`.

**Code style**
- **Header-only, all functions `static`,** used from one `.c` file.
- Library internals use the `EP_<SFR>` register objects and the `ep_` / `EP_` prefixes, never user-facing names like `PORTB`, so the library works in every pin-access mode (`RB1_bit`, `PORTB_F1`, `EASYPIC_DOT_SYNTAX`, the translator).
- **mikroC names and behaviour:** same function names, argument order, return values and constants, e.g. `Keypad_Key_Click()`, `Sound_Play(freq, ms)`, `Soft_I2C_Start()`, `Ow_Reset(&PORTB, 4)`. Where XC8 or the chip forces a difference, document it in `docs/mikroc-compatibility.md`.

**Clean room**
- **Never copy mikroC library source code or mikroC documentation text.**
- Implement from Microchip datasheets (PIC16F877A DS39582), device datasheets (Maxim 1-Wire, HD44780, KS0108, T6963C, PS/2 protocol, Manchester / IEEE 802.3) and your own understanding of the documented *behaviour*.

**Compile-time guards**
- Impossible settings must fail at compile time with a readable message. Use `EP_STATIC_CHECK(cond, name_that_explains)` (see `include/easypic/types.h`).
- Existing examples: baud error > 2 %, PWM out of range, I2C clock out of range, Soft UART baud mismatch.

**Hardware conflicts** (enforce them; don't just document them)
- **MSSP:** SPI and I2C share it, so only one can be used per program. Already guarded.
- **Timer2:** PWM1 and PWM2 share it. The motor module owns PWM1/PWM2.
- **Timers:** any library that needs Timer0/1/2 must say so, and guard against two users of the same timer.
- **Pins:** UART1 uses RC6/RC7; MSSP uses RC3–RC5. RA4 is open-drain, and PORTA/PORTE are analog after reset. Defaults must not collide silently with other modules' defaults.

**8-level hardware stack (very important)**
- The PIC16F877A return stack is **8 levels** and overflows silently.
- Every public function's deepest internal chain, **including XC8's hidden `*` `/` `%` helper calls**, must be **≤ 3 levels** so applications keep room.
- Write the depth in a comment above each public function. Flatten with macros or inline code where needed.
- No library function may be required inside an ISR. If an ISR part is needed (e.g. servo, link RX), provide it as a **macro** that uses no stack.

**Memory:** 368 B RAM and 8K words of flash. Avoid large buffers. State the RAM and flash cost of each module in the docs, measured from the XC8 build (the map file).

**Delays:** use `Delay_ms` / `Delay_us` / `Vdelay_ms` from EasyPIC. A constant-only delay must stay constant (XC8 error 1387).

## 2. Part A: mikroC libraries to add or finish

For each item: implement it, test it, and add a row to `docs/mikroc-compatibility.md` (done / partial / not possible + why) and a section to `docs/api-reference.md`.

**Finish what exists**
- **UART1:**
  - `UART1_Read_Text(output, delimiter, attempts)`.
  - Also `UART1_Init_Advanced`, if it can be done with compile-time checks.
- **Conversions:**
  - `FloatToStr`, `LongToStrWithZeros`, `IntToStrWithZeros`, `WordToStrWithZeros`.
  - Hex versions: `ByteToHex`, `ShortToHex`, `WordToHex`, `IntToHex`, `LongWordToHex`, `LongIntToHex`.
  - `Rtrim`, `StrToInt`, `StrToWord`.
- **Sprint:** `sprinti`, `sprintl` and `sprintf` (small, integer-first). Document the size cost and the formats you support.
- **Button:** check it matches mikroC exactly.
- **Soft UART:** add `Soft_UART_Break` if it makes sense.

**New hardware libraries that fit the 16F877A**

| Library | Notes |
|---|---|
| **Keypad 4x4** | `Keypad_Init`, `Keypad_Key_Press`, `Keypad_Key_Click`; port selectable with `#define KEYPAD_PORT` |
| **Sound** | `Sound_Init(&port, pin)`, `Sound_Play(freq_hz, duration_ms)` on any pin (software timing) |
| **Software I2C** | `Soft_I2C_Init/Start/Write/Read/Stop/Break`, pins selectable, frees MSSP for SPI |
| **Software SPI** | `Soft_SPI_Init/Read/Write`, pins selectable |
| **OneWire** | `Ow_Reset`, `Ow_Read`, `Ow_Write` (+ a DS18B20 example). Interrupts off during time slots |
| **Manchester** | `Man_Receive_Init`, `Man_Receive`, `Man_Send_Init`, `Man_Send`, `Man_Synchro`, `Man_Break` |
| **PS/2 keyboard** | `Ps2_Config`, `Ps2_Key_Read` |
| **RS-485** | `RS485Master_*`, `RS485Slave_*` on UART1 + a direction pin |
| **Flash memory (self-write)** | `FLASH_Read`, `FLASH_Write` (EECON1.EEPGD, 4-word blocks on the 877A) |
| **Graphic LCD KS0108** | `Glcd_Init`, `Glcd_Fill`, `Glcd_Dot`, `Glcd_Line`, `Glcd_Rectangle`, `Glcd_Circle`, `Glcd_Write_Char/Text`, `Glcd_Image`; uses many pins, document a default map |
| **T6963C graphic LCD** | Only if it fits in flash and RAM; otherwise mark "not possible" with numbers |
| **SPI LCD / SPI LCD8 / SPI Glcd / SPI T6963C** | Through an MCP23S17 expander: `SPI_Lcd_*`, `Expander_*` (Port Expander library) |
| **Port Expander** | `Expander_Init`, `Expander_Read_Byte`, `Expander_Write_Byte`, `Expander_Set_Direction_Port*` (MCP23S17) |
| **Touch panel (resistive, ADC)** | `TP_Init`, `TP_Press_Detect`, `TP_Get_Coordinates`, calibration |
| **CANSPI (MCP2515 over SPI)** | Only if it fits; the 877A has no CAN of its own |
| **ADC** | Add `ADC_Get_Sample` and `ADC_Init` aliases to match mikroC |

**Probably impossible on the 16F877A:** check, then document why with numbers.
- **MMC/SD with FAT:** needs a 512-byte sector buffer; the chip has 368 B of RAM. Raw sector read/write without FAT might still be possible, so check and tell me.
- **USB HID:** no USB peripheral.
- **Ethernet (ENC28J60):** RAM and flash.
- **TFT, Compact Flash.**

**C standard libraries** (C_Ctype, C_Math, C_Stdlib, C_String, Trigonometry, Time, Setjmp):
- **XC8 already provides most of these.** Map each mikroC function to its XC8 equivalent in `docs/mikroc-compatibility.md`.
- **Write wrappers only for mikroC-only names,** e.g. `Time_dateToEpoch`, `Time_epochToDate`, `Time_dateDiff`, and mikroC's sine/cosine helpers (`sinE3`, `cosE3`).

## 3. Part B: device extensions from my parking project

The drivers live in `~/Desktop/section/embedded systems/SmartParking-XC8/`. Move them into EasyPIC as **extensions**, in the same way `include/easypic/motor.h` is an EasyPIC extension and not mikroC.

| New module | From | Keep these names (teammates' code calls them) |
|---|---|---|
| `rc522.h`: MFRC522 RFID over hardware SPI (CS/RST pins selectable) | `board1/rfid.h` | `RFID_Init`, `RFID_GetCard`, `RC522_*` |
| `r307.h`: R307 / ZFM fingerprint over UART1 at 57600 | `board1/fingerprint.h` | all `fp_*` names (`fp_init`, `fp_identify`, `fp_capture`, `fp_delete`, `fp_delete_all`, …) |
| `hcsr04.h`: HC-SR04, Timer0-based, N sensors, pins selectable, mm result, floor calibration, on/off filter | `board2/ultrasonic.h` | `Sonar_*`, `carAtEntry` / `carAtExit` become app-level helpers |
| `servo.h`: 1–2 Timer1 servos, 50 Hz, ISR part as a macro, pulses in timer ticks | `board2/servo.h` | `entry_open/close`, `exit_open/close` become app-level; the library API is `Servo_Init`, `Servo_Set_us(ch, us)`, `SERVO_ISR()` |
| `dfplayer.h`: DFPlayer Mini over UART1, non-blocking queue | `board2/dfplayer.h` | `DF_*`. **Also fix:** add `DF_PlayMp3Folder(n)` (command **0x12**, files `/MP3/0001.mp3`…). Command 0x03 plays by copy order, not by name |
| `at24c.h`: 24C32…24C512 I2C EEPROM, page-aware write, ACK polling | logic from `board2/logbook.h` | the log record format stays in the app (`Log_*`) |
| `link.h` (optional, ask me): 4-byte framed one-way link over Soft UART / UART1 with a resync parser and an ISR macro | `common/link_protocol.h`, `board1/link_tx.h`, `board2/link_rx.h` | `Link_*` |

Then update **SmartParking-XC8** to include these modules instead of its local copies:
- Teammates' function names must still work, using thin wrappers or `#define` aliases.
- Its host tests must still pass (Board 1 10/10, Board 2 22/22).
- Its call-stack budget must hold: **Board 1 ≤ 7/8, Board 2 ≤ 6 + 1 ISR**. Re-measure it (see section 4) and update its README table.

## 4. Checks every module must pass before its commit

1. **Host tests:** add cases to `tests/host/test_logic.c` (mock in `tests/host/mock/`), then run `make -C tests/host`. Also run `python3 -I tests/host/test_translator.py`.
2. **Compile tests:**
   - Add a `tests/compile/t_<module>.c` that uses every public function.
   - Add a `tests/compile/xfail_<guard>.c` for **every** compile-time guard you add.
3. **Real XC8 build:** `bash tools/mac_verify.sh` must print `ALL XC8 CHECKS AS EXPECTED` with **0 warnings** at -O0 and -O2.
   - XC8 is at `/Applications/microchip/xc8/v4.00/bin/xc8-cc`. v4.00 needs `-mdfp=`: `tools/xc8_env.sh` finds the PIC16Fxxx_DFP. Use `find`, not zsh globs.
   - Treat **warning 1393 ("possible hardware stack overflow")** as an error.
4. **Stack depth:** measure each public function's deepest chain. Use the XC8 call graph in the `.map`/`.lst` files, or gcc `-fcallgraph-info` on the host as a cross-check. Record the depth in the comment.
5. **Example:** `examples/<module>/main.c`, a minimal working program that builds under `mac_verify.sh`.
6. **Simulation** (where it applies and where gpsim is installed, e.g. `brew install gpsim`): add a scenario to `tests/simulation/gpsim_check.py` that checks a timing or pin result (pulse widths, I2C/SPI bit order, OneWire slot times). Otherwise say "not simulated".
7. **Docs:** `README.md` status table, `docs/api-reference.md`, `docs/mikroc-compatibility.md`, `docs/hardware-notes.md` (pins, timers, RAM/flash cost, stack depth), `CHANGELOG.md`.
8. **Version:** bump to **0.5.0** when Part A is done and **0.6.0** for Part B, or propose another scheme and ask me.

## 5. Hardware testing (optional, with me)

I can flash examples with my K150 programmer on the Mac:
```
~/picpro-env/bin/picpro program -p /dev/cu.usbserial-XXXX -t 16F877A -i build/xc8-O2/examples/<name>/<name>.hex
```
(the port comes from `ls /dev/cu.usbserial-*`; a skill `k150-pic-programmer` documents the flow).

For each module, tell me the wiring and what I should see. Then wait for my result before marking it "hardware-tested".

## 6. Done means

- Every mikroC library is in `docs/mikroc-compatibility.md` as done / partial / not possible (with the reason).
- Every extension module is in EasyPIC, and SmartParking-XC8 builds against it.
- `mac_verify.sh`: all pass, 0 warnings. Host tests pass. Every guard has an xfail test.
- A final short report with:
  - modules added,
  - flash/RAM per module,
  - stack depth per public function,
  - what is simulated and what is hardware-tested,
  - open questions.

Start with step 0: your questions for me.
