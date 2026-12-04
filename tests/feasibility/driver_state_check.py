"""Check XC8's RAM reservation for a driver in used and unused programs."""
import re
from pathlib import Path


def check(image, symbol, size):
    memory_map = image.read_text()
    sections = memory_map.split("\nTOTAL ", 1)[1].split("\nSEGMENTS", 1)[0]
    section = "ram_" + symbol
    row = re.search(rf"^\s+{section}\s+([0-9A-F]+)\s+\w+\s+([0-9A-F]+)", sections, re.M)
    allocated = int(row[2], 16) if row else 0
    if allocated != size:
        raise SystemExit(f"{image}: expected {size} bytes for {section}, found {allocated}")
    if size:
        label = re.search(rf"^_{symbol}\s+{section}\s+([0-9A-F]+)$", memory_map, re.M)
        if not label or int(label[1], 16) != int(row[1], 16):
            raise SystemExit(f"{image}: {symbol} does not address the allocated RAM")


build = Path(__file__).resolve().parents[2] / "build"
for opt in ("O0", "O2"):
    root = build / ("xc8-" + opt)
    check(root / "compile/t_include_only/t_include_only.map", "ep_s1_state", 0)
    check(root / "examples/s1d13700/s1d13700.map", "ep_s1_state", 9)
    check(root / "compile/t_include_only/t_include_only.map", "ep_rc522_state", 0)
    check(root / "compile/t_include_only/t_include_only.map", "ep_fp_state", 0)
    check(root / "compile/t_include_only/t_include_only.map", "ep_sonar_state", 0)
    check(root / "compile/t_include_only/t_include_only.map", "ep_servo_state", 0)
    check(root / "compile/t_include_only/t_include_only.map", "ep_df_state", 0)
    check(root / "compile/t_include_only/t_include_only.map", "ep_link_state", 0)
    check(root / "examples/link/link.map", "ep_link_state", 22)
    check(root / "examples/link_tx/link_tx.map", "ep_link_state", 0)
    check(root / "examples/dfplayer/dfplayer.map", "ep_df_state", 67)
    check(root / "compile/t_dfplayer/t_dfplayer.map", "ep_df_state", 35)
    check(root / "examples/servo/servo.map", "ep_servo_state", 8)
    check(root / "compile/t_servo/t_servo.map", "ep_servo_state", 6)
    check(root / "examples/hcsr04/hcsr04.map", "ep_sonar_state", 5)
    check(root / "compile/t_hcsr04/t_hcsr04.map", "ep_sonar_state", 17)
    check(root / "examples/r307/r307.map", "ep_fp_state", 19)
    check(root / "examples/rc522/rc522.map", "ep_rc522_state", 7)
print("Driver RAM allocations checked at -O0 and -O2")
