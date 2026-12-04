"""Grade fresh XC8 matrix summaries against the source tree and actual diagnostics."""
import csv
import re
import sys
from pathlib import Path

# Historical experiments deliberately exercise these specific compiler warnings.
PROBE_WARNINGS = {
    "s5_bit_aliases": ("macro redefined",),
    "s6_static_unused": ("(520) function",),
    "s9a_unused_static_inline": ("(2053) function", "(520) function"),
    "s9c_unused_attribute": ("(520) function",),
}


def grade(source, row, directory, group):
    name = row["name"]
    folder = directory / name
    log = (folder / f"{name}.log").read_text(errors="replace").splitlines()
    errors = [line for line in log if re.search(r"(?:^|: )(?:fatal )?error:", line, re.I)]
    warnings = [line for line in log if re.search(r"(?:^|: )warning:", line, re.I)]
    allowed = PROBE_WARNINGS.get(name, ()) if group == "feasibility" else ()
    for line in warnings:
        if "(1393)" in line or not any(msg in line for msg in allowed):
            return line
    mark = re.search(r"/\* EXPECT-ERROR: (.+?) \*/", source.read_text())
    if name.startswith("xfail_") or mark:
        if not mark:
            return "missing EXPECT-ERROR marker"
        if row["exit"] == "0" or not any(mark[1] in ln for ln in errors):
            return "expected diagnostic: " + mark[1]
        return ""
    if row["exit"] != "0" or errors:
        return errors[0] if errors else "compiler failed"
    for suffix in (".hex", ".lst", ".map"):
        if not (folder / (name + suffix)).is_file():
            return "missing artifact " + suffix
    words, ram = int(row["program"], 0), int(row["data"], 0)
    if group == "examples" and (words > 4096 or ram > 184):
        return f"example exceeds 4096 words / 184 B: {words} words / {ram} B"
    return ""


def main(root):
    results = []
    sources = {"examples": root / "examples", "compile": root / "tests/compile",
               "feasibility": root / "tests/feasibility"}
    for opt in ("-O0", "-O2"):
        for group, src in sources.items():
            directory = root / "build" / ("xc8" + opt) / group
            with (directory / "summary.tsv").open() as fp:
                rows = list(csv.DictReader(fp, delimiter="\t"))
            files = sorted(src.glob("*/main.c" if group == "examples" else "*.c"))
            expected = {p.parent.name if group == "examples" else p.stem: p for p in files}
            if not expected or sorted(expected) != sorted(row["name"] for row in rows):
                raise ValueError(f"{directory}: incomplete or duplicate build results")
            for row in rows:
                name = row["name"]
                msg = grade(expected[name], row, directory, group)
                label = "UNEXPECTED" if msg else "OK"
                results.append(f"{label} {opt}/{group}/{name} words={row['program']} "
                               f"ram={row['data']} warnings={row['warnings']} {msg}".rstrip())
    (root / "build/report.txt").write_text("\n".join(results) + "\n")
    failures = [line for line in results if line.startswith("UNEXPECTED")]
    print(f"checks OK: {len(results) - len(failures)}/{len(results)}")
    for line in failures:
        print(line)
    print("SOME XC8 CHECKS UNEXPECTED" if failures else "ALL XC8 CHECKS AS EXPECTED")
    return bool(failures)


if __name__ == "__main__":
    sys.exit(main(Path(sys.argv[1])))
