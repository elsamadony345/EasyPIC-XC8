"""Check actual XC8 flash reservation and silicon unlock instructions."""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
for opt in ("O0", "O2"):
    image = ROOT / "build" / ("xc8-" + opt) / "compile/t_flash/t_flash"
    placement = re.search(r"^\s*_ep_flash_reservation_text\s+1FF8\s+1FF8\s+8\s+3FF0\s+0\s*$",
                          image.with_suffix(".map").read_text(), re.M)
    listing = image.with_suffix(".lst").read_text()
    body = listing.split("_FLASH_Write:", 1)[1].split("__end_of_FLASH_Write:", 1)[0]
    # Flatten just the actual emitted opcodes. 0x008D = MOVWF EECON2 in bank 3.
    words = re.findall(r"^\s*\d+\s+[\dA-F]{4}\s+([\dA-F]{4})\s+", body, re.M)
    sequence = r"\b3055 (?:1683 |1703 )*008D 30AA 008D 148C 0000 0000\b"
    if not placement or not re.search(sequence, " ".join(words)):
        raise SystemExit(f"{opt}: flash reserve or PIC16F877A unlock/NOP sequence missing")
print("Flash map reservation and write sequence passed at -O0 and -O2")
