"""Read program words, data bytes and call paths from a linked PIC16F877A image."""
import argparse
import re
from functools import lru_cache
from pathlib import Path


def map_usage(path):
    text = path.read_text(errors="replace")
    table = text.split("\nTOTAL ", 1)[1].split("\nSEGMENTS", 1)[0]
    used = [set(), set()]
    for name, start, size, space in re.findall(
            r"^\s+(\w+)\s+([\dA-F]+)\s+[\dA-F]+\s+([\dA-F]+)\s+([01])\s*$", table, re.M):
        address, length = int(start, 16), int(size, 16)
        for location in range(address, address + length):
            if space == "0" and location < 8192:
                used[0].add(location)
            if space == "1" and (0x20 <= location < 0x80 or 0xa0 <= location < 0xf0
                                 or 0x110 <= location < 0x170 or 0x190 <= location < 0x1f0):
                used[1].add(location)
    if not used[0]:
        raise ValueError(f"{path}: no program sections")
    return tuple(map(len, used))


def call_paths(path):
    listing = path.read_text(errors="replace")
    table = listing.split("Call Graph Tables:", 1)[1].split("Call Graph Graphs:", 1)[0]
    edges = {}
    node = None
    for line in table.splitlines():
        definition = re.match(r"\s*\(\d+\)\s+(\S+)", line)
        if definition:
            node = definition[1]
            edges.setdefault(node, set())
        elif node and (callee := re.fullmatch(r"\s+([_a-zA-Z][\w$@]*)(?:\s+\*)?\s*", line)):
            # XC8 marks possible function-pointer targets with a trailing star.
            # NULL * is a sentinel for an unset callback, with no linked body.
            if callee[1] != "NULL":
                edges[node].add(callee[1])
        elif line.strip().startswith("-----"):
            node = None

    # XC8 omits the RETLW table dispatch from its call graph. A CALL to
    # stringdir/stringtab still pushes the PIC hardware stack. Match emitted
    # instructions only, ignoring interleaved source text and listing comments.
    label = re.compile(r"^\s*\d+\s+[0-9A-F]{4}\s+([\w$]+):")
    rom_call = re.compile(r"^\s*\d+\s+[0-9A-F]{4}(?:\s+[0-9A-F]{4})+\s+"
                          r"f?call\s+(stringdir|stringtab)\b", re.I)
    node = None
    for line in listing.split("Call Graph Tables:", 1)[0].splitlines():
        symbol = label.match(line)
        if symbol:
            if symbol[1] in edges:
                node = symbol[1]
            elif symbol[1].startswith("__end_of_"):
                node = None
        jump = rom_call.match(line)
        if node and jump:
            edges[node].add(jump[1])
    for target in ("stringdir", "stringtab"):
        if any(target in children for children in edges.values()):
            edges.setdefault(target, set())

    @lru_cache(None)
    def longest(name):
        return (name,) + max((longest(child) for child in sorted(edges[name])),
                             key=len, default=())

    return {name: longest(name) for name in edges}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("listing", type=Path, nargs="+")
    parser.add_argument("--function", help="XC8 symbol, such as _main or _isr")
    args = parser.parse_args()
    for path in args.listing:
        words, ram = map_usage(path.with_suffix(".map"))
        print(f"{path}: {words} program words, {ram} bytes RAM")
        for name, chain in call_paths(path).items():
            if args.function is None or name == args.function:
                print(f"{len(chain)-1:2}  {' -> '.join(chain)}")
