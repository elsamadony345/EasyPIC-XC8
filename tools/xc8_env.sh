#!/bin/bash
# Source from bash. XC8 and DFP may be overridden, including paths with spaces.
EP_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
MCU="${MCU:-16F877A}"
if [ -z "${XC8:-}" ]; then
  XC8=/Applications/microchip/xc8/v4.00/bin/xc8-cc
  if [ ! -x "$XC8" ]; then
    XC8=$(find /Applications/microchip /opt/microchip -type f -name xc8-cc 2>/dev/null | sort | tail -1)
  fi
fi
if [ ! -x "$XC8" ]; then
  echo "ERROR: set XC8 to the path of xc8-cc" >&2
  return 2
fi
if [ -z "${DFP+x}" ]; then
  DFP=$(find "$HOME/.mchp_packs" /Applications/microchip/mplabx /opt/microchip/mplabx \
    -type d -path '*/PIC16Fxxx_DFP/*/xc8' -prune -print 2>/dev/null |
    python3 -c 'import sys; from pathlib import Path
paths = [Path(s.rstrip("\n")) for s in sys.stdin]
print(max(paths, key=lambda p: tuple(int(x) for x in p.parent.name.split(".")), default=""))')
fi
DFP_ARGS=()
if [ -n "$DFP" ]; then
  [ -d "$DFP" ] || { echo "ERROR: DFP directory missing: $DFP" >&2; return 2; }
  DFP_ARGS=("-mdfp=$DFP")
fi
export XC8 DFP MCU EP_ROOT
