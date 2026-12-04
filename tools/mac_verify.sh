#!/bin/bash
# Run every XC8 check in this repo on the developer's machine:
#     bash tools/mac_verify.sh
# Writes only inside build/ (and regenerates examples/mikroc_style/main.c).
# Programs named xfail_* (and spikes s4_, s7_) are EXPECTED to fail to compile.
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"; ROOT="$(cd "$HERE/.." && pwd)"
source "$HERE/xc8_env.sh" || exit 2
echo "XC8: $XC8"; echo "DFP: ${DFP:-none needed}"
mkdir -p "$ROOT/build"
bash "$HERE/probe_xc8.sh" "$ROOT/build/probe"

if command -v python3 >/dev/null 2>&1; then
  python3 "$HERE/mikroc2xc8.py" "$ROOT/examples/mikroc_style/app_mikroc.c" \
          -o "$ROOT/examples/mikroc_style/main.c" --xtal 20000000 && echo "translator: OK"
else
  echo "translator: python3 not found - using committed examples/mikroc_style/main.c"
fi

for OPT in -O0 -O2; do
  T="$ROOT/build/xc8${OPT}"
  for g in feasibility examples compile; do rm -f "$T/$g/summary.tsv"; done
  echo "== feasibility spikes $OPT"; bash "$HERE/build.sh" "$T/feasibility" "$OPT" "$ROOT"/tests/feasibility/*.c
  echo "== examples $OPT";          bash "$HERE/build.sh" "$T/examples" "$OPT" "$ROOT"/examples/*/main.c
  echo "== compile tests $OPT";     bash "$HERE/build.sh" "$T/compile" "$OPT" "$ROOT"/tests/compile/*.c
done

# Grade: normal programs must build, expected failures must not.
REPORT="$ROOT/build/report.txt"; : > "$REPORT"; BAD=0
for S in "$ROOT"/build/xc8-O*/*/summary.tsv; do
  tail -n +2 "$S" | while IFS=$'\t' read -r name rc prog data w e; do
    case "$name" in xfail_*|s4_*|s7_*) want=fail ;; *) want=pass ;; esac
    if { [ "$want" = pass ] && [ "$rc" = 0 ]; } || { [ "$want" = fail ] && [ "$rc" != 0 ]; }; then st=OK; else st=UNEXPECTED; fi
    printf '%-11s %-40s want=%-4s exit=%-3s prog=%-6s data=%-6s %s\n' "$st" "${S#$ROOT/build/}:$name" "$want" "$rc" "$prog" "$data" "warn=$w" >> "$REPORT"
  done
done
grep -c '^OK' "$REPORT" | xargs echo "checks OK:"; grep '^UNEXPECTED' "$REPORT" && BAD=1
[ $BAD = 0 ] && echo "ALL XC8 CHECKS AS EXPECTED" || echo "SOME CHECKS UNEXPECTED - see build/report.txt"
echo "Full report: build/report.txt"
