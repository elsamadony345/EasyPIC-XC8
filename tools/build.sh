#!/bin/bash
# Build one or more single-file programs with XC8.
# usage: tools/build.sh <out_dir> <opt: -O0|-O1|-O2> file.c [file.c ...]
# For each file writes <out>/<name>.{hex,elf,map,lst,log} and a line in <out>/summary.tsv:
#   name  exit_code  program_words  data_bytes  warnings  errors
source "$(dirname "$0")/xc8_env.sh" || exit 2
OUT="$1"; OPT="$2"; shift 2
set -e
[ "$#" -gt 0 ] || { echo "no input files" >&2; exit 2; }
mkdir -p "$OUT"
# Same flags MPLAB X v6.35 passes for an XC8 v4.00 PIC16F877A project (from nbproject/Makefile-default.mk)
MPLABX_FLAGS="-mdebugger=none -fasmfile -maddrqual=ignore -xassembler-with-cpp -mwarn=-3 -Wa,-a -msummary=-psect,-class,+mem,-hex,-file -ginhx32 -Wl,--data-init -mno-keep-startup -mno-osccal -mno-resetbits -mno-save-resetbits -mno-download -mno-stackcall -mno-default-config-bits -std=c99 -mstack=compiled:auto:auto"
[ -f "$OUT/summary.tsv" ] || printf 'name\texit\tprogram\tdata\twarnings\terrors\n' > "$OUT/summary.tsv"
for SRC in "$@"; do
  SRC="$(cd "$(dirname "$SRC")" && pwd)/$(basename "$SRC")"
  # examples/<name>/main.c -> <name>; otherwise the file stem
  if [ "$(basename "$SRC")" = "main.c" ]; then NAME="$(basename "$(dirname "$SRC")")"; else NAME="$(basename "$SRC" .c)"; fi
  D="$OUT/$NAME"; mkdir -p "$D"
  RC=0
  ( cd "$D" && "$XC8" "-mcpu=$MCU" "${DFP_ARGS[@]}" "$OPT" $MPLABX_FLAGS -Wl,-Map="$NAME.map" \
      -I"$EP_ROOT/include" -o "$NAME.elf" "$SRC" ) > "$D/$NAME.log" 2>&1 || RC=$?
  PROG=$(grep -i -m1 "Program space" "$D/$NAME.log" | sed -E 's/.*used +([0-9A-Fa-f]+)h.*/0x\1/')
  DATA=$(grep -i -m1 "Data space" "$D/$NAME.log" | sed -E 's/.*used +([0-9A-Fa-f]+)h.*/0x\1/')
  W=$(grep -Eic "(^|: )warning:|^warning " "$D/$NAME.log" || :)
  E=$(grep -Eic "(^|: )(fatal )?error:|^error " "$D/$NAME.log" || :)
  printf '%s\t%s\t%s\t%s\t%s\t%s\n' "$NAME" "$RC" "${PROG:--}" "${DATA:--}" "$W" "$E" >> "$OUT/summary.tsv"
  if [ $RC -eq 0 ]; then echo "  OK    $NAME"; else echo "  FAIL  $NAME (see $D/$NAME.log)"; fi
done
