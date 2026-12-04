# Installation (macOS, MPLAB X + XC8)

EasyPIC-XC8 is **header-only**: you add one include folder to your project. There are
no `.c` library files to add and nothing to install system-wide.

## 1. Check the toolchain

| Tool | Tested version | Where on macOS |
|---|---|---|
| MPLAB X IDE | v6.35 | `/Applications/microchip/mplabx/v6.35` |
| MPLAB XC8 | v4.00 (Free) | `/Applications/microchip/xc8/v4.00/bin/xc8-cc` |
| PIC16Fxxx_DFP | 1.8.167 | installed by MPLAB X under `mplabx/v6.35/packs/Microchip/` |

In MPLAB X: **Tools > Options > Embedded > Build Tools** must list XC8 v4.00.
Terminal check: `/Applications/microchip/xc8/v4.00/bin/xc8-cc --version`

## 2. Get the library

Clone or download this repository anywhere, for example `~/MPLABXProjects/EasyPIC-XC8`.

## 3. Create a project

1. **File > New Project > Microchip Embedded > Standalone Project**
2. Device: **PIC16F877A** (not PIC16F877). Tool: *Simulator* (or your programmer).
3. Compiler: **XC8 (v4.00)**. Name it, e.g. `Blink.X`.
4. Right-click *Source Files* > **New > main.c** (or C Main File).

## 4. Add the include path (the only setup step)

**Project Properties** (right-click the project) > **XC8 Global Options > XC8 Compiler** >
option category **Preprocessing and messages** > **Include directories** > `...` >
add the library's `include` folder, e.g. `/Users/<you>/MPLABXProjects/EasyPIC-XC8/include`.
A relative path such as `../EasyPIC-XC8/include` also works and keeps the project portable.

## 5. Write the program

```c
#define _XTAL_FREQ 20000000UL     /* must match the crystal / SimulIDE clock */
#include "EasyPIC.h"

void main(void) {
    TRISB1_bit = 0;
    while (1) { RB1_bit = 1; Delay_ms(200); RB1_bit = 0; Delay_ms(200); }
}
```

Build with the hammer icon (**Build Main Project**). The output window must end with
`BUILD SUCCESSFUL`. The HEX is at `<project>.X/dist/default/production/<project>.X.production.hex`.

**Do not add your own `#pragma config` lines** unless you also add `#define EASYPIC_NO_CONFIG`
before the include. EasyPIC.h already sets the oscillator from `_XTAL_FREQ` and turns the
watchdog off (see [hardware-notes.md](hardware-notes.md#configuration-bits)).

## 6. Command-line build (optional)

```bash
bash tools/build.sh build/mine -O0 path/to/main.c       # same flags MPLAB X uses
bash tools/mac_verify.sh                                # every example + all tests
```
