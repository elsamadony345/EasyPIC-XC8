#!/usr/bin/env python3
"""Cross-check include/devices/pic16f877a_sfrs.txt against the XC8/DFP header dump
written by tools/probe_xc8.sh (build/probe/probe.txt).

    python3 -I tests/host/check_device_table.py build/probe/probe.txt
Exit 0 when every EasyPIC SFR exists in the Microchip header at the same address and
every Rxn / TRISxn bit name used by the Rxn_bit macros exists.
"""
import pathlib, re, sys

root = pathlib.Path(__file__).resolve().parents[2]
ours = {l.split()[0]: int(l.split()[1], 16)
        for l in (root / "include/devices/pic16f877a_sfrs.txt").read_text().splitlines() if l.strip()}
probe = pathlib.Path(sys.argv[1]).read_text(errors="replace")
theirs = {}
for m in re.finditer(r"extern volatile unsigned char\s+(\w+)\s+__at\(0x([0-9A-Fa-f]+)\);", probe):
    theirs.setdefault(m.group(1), int(m.group(2), 16))
bits = set(re.findall(r"unsigned\s+((?:R|TRIS)[A-E][0-7])\s*:1", probe))
bad = 0
for n, a in ours.items():
    if n not in theirs:
        print(f"MISSING  {n} not declared in Microchip header"); bad += 1
    elif theirs[n] != a:
        print(f"ADDRESS  {n}: EasyPIC 0x{a:03X} vs header 0x{theirs[n]:03X}"); bad += 1
need = {f"R{p}{i}" for p, n in zip("ABCDE", (6, 8, 8, 8, 3)) for i in range(n)}
need |= {f"TRIS{p}{i}" for p, n in zip("ABCDE", (6, 8, 8, 8, 3)) for i in range(n)}
for b in sorted(need - bits):
    print(f"BITNAME  {b} not found in header bit-fields"); bad += 1
print(f"{len(ours)} SFR addresses and {len(need)} bit names checked against the header: "
      f"{'OK' if not bad else str(bad) + ' problem(s)'}")
sys.exit(1 if bad else 0)
