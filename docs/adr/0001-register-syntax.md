# ADR 0001 - Register syntax: `PORTB.F1` versus `PORTB = 0xFF`

* Status: **Accepted** (2026-11-22)
* Toolchain evidence: MPLAB XC8 **V4.00** (build date Jun 14 2026), PIC16Fxxx_DFP **1.8.167**,
  MPLAB X v6.35 flags, macOS 15 (Darwin 24.6) arm64, `-O0` and `-O2`.
* Evidence files: `tests/feasibility/s*.c`, built by `tools/mac_verify.sh` into
  `build/xc8-O*/feasibility/<name>/<name>.{log,lst,hex}`.

## Question

mikroC lets one program write both `PORTB.F1 = 1;` and `PORTB = 0xFF;`. XC8 compiles C (not
C++), and in `<xc.h>` `PORTB` is `extern volatile unsigned char PORTB __at(0x006);`.
How much of the mikroC form can coexist with whole-register access, without a translator?

## Experiments (all compiled with the real XC8 v4.00, identical results at -O0 and -O2)

| Spike | Idea | Result | Generated code (from .lst, -O2) |
|---|---|---|---|
| s1_native | coursework baseline | builds | `clrf 6`/`movwf 6`, `rlf 6,f` |
| s2_union_at | `#undef PORTB`; `#define PORTB EP_PORTB`, where `EP_PORTB` is a union `{value; F0..F7}` declared `__at(0x006)` (same trick as Microchip's `PORTBbits`) | builds, **correct** | `TRISB.F1=0` -> `bsf 3,5` + `bcf 6,1` (bank 1 = 0x86); `PORTB.F0..F7=1` -> `bsf 6,0` .. `bsf 6,7`; read `.F3` -> `rrf`x3 + `andlw 1`; `.value=0xA5` -> `movlw 165; movwf 6` |
| s3_union_cast | `#define PORTB (*(volatile ep_reg8_t *)0x006)` | builds, correct | instruction-for-instruction the same as s2 |
| s4_dot_and_scalar | dot syntax **and** `PORTB = 0xFF` on the same name | **fails** (expected) | `error: assigning to 'volatile ep_reg8_t' from incompatible type 'int'` |
| s5_bit_aliases | keep `PORTB` a byte; `RB1_bit` -> `PORTBbits.RB1`, `PORTB_F1` macro | builds, correct | same `bsf/bcf 6,1` as s2 |
| s6_static_unused | header-only `static` functions | builds; unused functions take **0 words** but XC8 prints warning (520) per function | - |
| s7_delay_variable | `__delay_ms(variable)` | **fails** (expected) | `error: (1387) inline delay argument must be constant` |
| s8_delay_1000 | largest delay in the demos | builds; gpsim: exactly 5,000,000 cycles per second | - |
| s9a-d | ways to silence warning 520 | see "Follow-up" below | - |

Config word in every spike HEX: `2007 3F72` (HS, WDT off, PWRT on, BOR on, LVP off) - checked in the
listing and by parsing the HEX.

Also observed: **PIC16Fxxx_DFP 1.8.167 already defines mikroC names** `RB1_bit`, `TRISB1_bit`
(as `_BIT_ACCESS(PORTB,1)`), confirming those spellings are the natural XC8 bridge.

## Conclusion

1. In plain C a name is either an integer lvalue (`PORTB = 0xFF`, `PORTB <<= 1`) or an aggregate
   (`PORTB.F1`). s4 proves no header can make one identifier be both. **Exact source parity
   for mixed code needs source translation.**
2. Dot syntax itself is safe: XC8 maps our union's bit-fields LSB-first exactly like
   Microchip's own `PORTBbits`, selects banks correctly for TRIS registers (0x8x), and keeps
   `volatile` semantics (single BSF/BCF per write, real reads).
3. Absolute-address union objects (`__at`) and pointer casts produce identical code; `__at`
   is chosen because it is the mechanism Microchip's headers use and needs no casts.

## Decision - three tiers

| Tier | How | Single bit | Whole register | Use when |
|---|---|---|---|---|
| **A0 Default** (Option C+) | nothing to define | `RB1_bit = 1;` (exact mikroC) · `PORTB_F1 = 1;` | `PORTB = 0xFF;` (unchanged) | coursework, existing XC8 code - recommended |
| **A1 Dot mode** (Option A) | `#define EASYPIC_DOT_SYNTAX` | `PORTB.F1 = 1;` (exact mikroC) | `PORTB.value = 0xFF;` | porting mikroC code that rarely writes whole ports |
| **B Translator** (Option B) | `tools/mikroc2xc8.py` | `PORTB.F1 = 1;` | `PORTB = 0xFF;` | exact mikroC source, both forms |

Disallowed approaches and why:
* C++ classes / operator overloading - XC8 for PIC16 is a C compiler.
* `#define PORTB ...` without `#undef` / without an object at the SFR address - collides with
  `<xc.h>` (`#define PORTB PORTB`) or creates RAM variables that are not the port.
* Regex rewriting of `.F` in sources - breaks strings, comments and unrelated identifiers; the
  translator is token-based and tested against those cases.
* Aliasing STATUS, PCL, PCLATH, FSR, INDF - the compiler uses them for banking/paging.

## Consequences

* Default users keep every line of their XC8 coursework; mikroC bit names work as-is.
* Dot-mode users get a clear compile error (shown above) on `PORTB = x` and must write
  `PORTB.value = x`; this is documented in `mikroc-compatibility.md`.
* Library code never uses the user-facing names; it uses `EP_<SFR>` objects and Microchip
  bit-fields, so it behaves identically in all three tiers (t_dot_mode compile test + the
  `blink_rb1_dot` gpsim run).
* Header-only `static` functions keep MPLAB X setup to one include path and cost nothing
  when unused; warning 520 must be silenced for the library only (follow-up below).

## Follow-up: warning 520

Run 1 (no suppression) showed 48 x warning (520) for a program that uses nothing, plus 66
"macro redefined" warnings because DFP 1.8.167 defines `Rxn_bit` itself.
* Redefinitions: fixed by `#undef` before each EasyPIC definition (generator change).
* 520: results of s9a-d on XC8 v4.00 - `static inline`: 0 warnings but larger code when called
  twice (0x1D vs 0x18 words); push/disable/pop: 0 warnings; `__attribute__((unused))`: still warns;
  file-wide disable: 0 warnings. **Caveat found by s9b:** the user's own unused function placed
  *after* `#pragma warning pop` did not warn either - warning 520 comes from the code generator,
  which sees the whole file, so the push/pop scope is effectively file-wide.
  Decision: keep push/disable/pop in `EasyPIC.h` (correct intent, and correct if a later XC8
  scopes it), document that 520 is silenced for the whole file, and offer
  `#define EASYPIC_SHOW_UNUSED_WARNINGS` to get it back. **Verified: 0 warnings in all builds.**
* 768/759 from `PWM1_Init`: compile-time PR2/prescaler folded into `enum` constants. Verified.
