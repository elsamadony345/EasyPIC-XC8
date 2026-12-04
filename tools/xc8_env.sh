#!/bin/bash
# Shared XC8 discovery for EasyPIC-XC8 scripts (macOS bash 3.2 compatible).
# Override with:  XC8=/path/to/xc8-cc  DFP=/path/to/PIC16Fxxx_DFP/<ver>/xc8
EP_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
XC8="${XC8:-}"; MCU="${MCU:-16F877A}"
if [ -z "$XC8" ]; then
  for c in /Applications/microchip/xc8/v4.00/bin/xc8-cc \
           $(ls -d /Applications/microchip/xc8/v*/bin/xc8-cc /opt/microchip/xc8/v*/bin/xc8-cc 2>/dev/null | sort -r); do
    if [ -x "$c" ]; then XC8="$c"; break; fi
  done
fi
if [ -z "$XC8" ] || [ ! -x "$XC8" ]; then
  echo "ERROR: xc8-cc not found. Set XC8=/path/to/xc8-cc" >&2; exit 2
fi
MCU="${MCU:-16F877A}"
find_dfp() {
  for base in "$HOME/.mchp_packs/Microchip/PIC16Fxxx_DFP" \
              /Applications/microchip/mplabx/v*/packs/Microchip/PIC16Fxxx_DFP \
              /opt/microchip/mplabx/v*/packs/Microchip/PIC16Fxxx_DFP; do
    [ -d "$base" ] && ls -d "$base"/*/xc8 2>/dev/null
  done | sort | tail -1
}
# Decide whether a DFP is needed: try a 3-line program without one first.
if [ -z "${DFP+x}" ]; then
  _t="$(mktemp -d)"; printf '#include <xc.h>\nvoid main(void){ TRISB = 0; while(1){} }\n' > "$_t/t.c"
  if "$XC8" -mcpu=$MCU -o "$_t/t.elf" "$_t/t.c" >"$_t/log" 2>&1; then DFP=""
  else DFP="$(find_dfp)"; fi
  rm -rf "$_t"
fi
DFP_ARG=""; [ -n "$DFP" ] && DFP_ARG="-mdfp=$DFP"
export XC8 DFP DFP_ARG MCU EP_ROOT
