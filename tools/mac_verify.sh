#!/bin/bash
# Run every XC8 check in this repo on the developer's machine:
#     bash tools/mac_verify.sh
# Writes only inside build/ (and regenerates examples/mikroc_style/main.c).
# Programs named xfail_* (and spikes s4_, s7_) are EXPECTED to fail to compile.
set -eu
HERE="$(cd "$(dirname "$0")" && pwd)"; ROOT="$(cd "$HERE/.." && pwd)"
source "$HERE/xc8_env.sh" || exit 2
echo "XC8: $XC8"; echo "DFP: ${DFP:-none needed}"
mkdir -p "$ROOT/build"
bash "$HERE/probe_xc8.sh" "$ROOT/build/probe"

python3 -I "$ROOT/tests/host/check_device_table.py" "$ROOT/build/probe/probe.txt"
python3 "$HERE/mikroc2xc8.py" "$ROOT/examples/mikroc_style/app_mikroc.c" \
    -o "$ROOT/examples/mikroc_style/main.c" --xtal 20000000
for OPT in -O0 -O2; do
  T="$ROOT/build/xc8${OPT}"
  for g in feasibility examples compile; do rm -f "$T/$g/summary.tsv"; done
  echo "== feasibility spikes $OPT"; bash "$HERE/build.sh" "$T/feasibility" "$OPT" "$ROOT"/tests/feasibility/*.c
  echo "== examples $OPT";          bash "$HERE/build.sh" "$T/examples" "$OPT" "$ROOT"/examples/*/main.c
  echo "== compile tests $OPT";     bash "$HERE/build.sh" "$T/compile" "$OPT" "$ROOT"/tests/compile/*.c
done

python3 -I "$ROOT/tests/feasibility/flash_check.py"
python3 -I "$ROOT/tests/feasibility/driver_state_check.py"
exec python3 -I "$HERE/grade_xc8.py" "$ROOT"
