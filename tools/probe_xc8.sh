#!/bin/bash
# Record the toolchain facts the library depends on (version, SFR names, config names).
source "$(dirname "$0")/xc8_env.sh" || exit 2
OUT="${1:-$EP_ROOT/build/probe}"; mkdir -p "$OUT"; R="$OUT/probe.txt"
{
  echo "date: $(date)"; echo "host: $(uname -a)"; echo "xc8: $XC8"; echo "dfp: ${DFP:-<none needed>}"
  echo "----- xc8-cc --version"; "$XC8" --version 2>&1 | head -5
  XROOT="$(cd "$(dirname "$XC8")/.." && pwd)"
  echo "----- pic16f877a.h candidates"
  H=$( { find "$XROOT" -iname 'pic16f877a.h' 2>/dev/null; [ -n "$DFP" ] && find "$DFP" -iname 'pic16f877a.h' 2>/dev/null; } )
  echo "$H"
  for f in $H; do
    echo "===== $f"
    grep -n -E '^#define (PORT[A-E]|TRIS[A-E]|ADCON1|CCP1CON|PORTBbits) |(PORTB|TRISB|PORTC)[ ]+__at|RB1 |TRISB1 |_LIB_BUILD|typedef union' "$f" | head -60
    echo "----- all absolute SFR declarations"
    grep -E '^extern volatile .* __at\(0x[0-9A-Fa-f]+\);' "$f"
    echo "----- bitfield member names for ports/tris"
    awk '/^typedef union/{b=""} /unsigned +(R[A-E][0-7]|TRIS[A-E][0-7]) +:1/{print}' "$f" | sort -u | head -80
    echo "----- PORTB block"; awk '/Register: PORTB/{p=1} p{print; n++} n>40{exit}' "$f"
  done
  echo "----- config data"
  for f in $(find "$XROOT" ${DFP:+"$DFP"} -iname '16f877a.cfgdata' 2>/dev/null); do echo "== $f"; cat "$f"; done
  echo "----- delay macros"
  grep -rn -E '__delay_ms|_delay\(' "$XROOT/pic/include/pic.h" ${DFP:+"$DFP/pic/include/pic.h"} 2>/dev/null | head -10
} > "$R" 2>&1
echo "wrote $R"
