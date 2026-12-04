"""Compile each XC8 <math.h> equivalent with runtime input and report linked costs."""
import csv
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
from xc8_usage import call_paths, map_usage

ROUTINES = ('acos asin atan atan2 ceil cos cosh exp fabs floor frexp ldexp log '
            'log10 modf pow sin sinh sqrt tan tanh').split()
SPECIAL_ARGS = {
    'atan2': ('volatile double y;', 'x, y'),
    'pow': ('volatile double y;', 'x, y'),
    'frexp': ('int exponent;', 'x, &exponent'),
    'ldexp': ('volatile int exponent;', 'x, exponent'),
    'modf': ('float whole;', 'x, &whole'),
}


def measure():
    build = ROOT / 'build' / 'math-catalog'
    sources = build / 'src'
    sources.mkdir(parents=True, exist_ok=True)
    for name in ROUTINES:
        extra, args = SPECIAL_ARGS.get(name, ('', 'x'))
        (sources / (name + '.c')).write_text(
            f'#include <math.h>\nvolatile double x, output;\n{extra}\n'
            f'void main(void) {{ output = {name}({args}); while (1) {{ }} }}\n')
    for opt in ('-O0', '-O2'):
        out = build / opt
        out.mkdir(exist_ok=True)
        summary = out / 'summary.tsv'
        summary.unlink(missing_ok=True)
        subprocess.run(['bash', ROOT / 'tools/build.sh', out, opt, *sorted(sources.glob('*.c'))],
                       check=True)
        with summary.open() as f:
            for row in csv.DictReader(f, delimiter='\t'):
                name = row['name']
                prefix = out / name / name
                if int(row['warnings']):
                    raise ValueError(f'{opt} {name}: compiler warning in {prefix}.log')
                if int(row['exit']):
                    if '(1347)' not in prefix.with_suffix('.log').read_text():
                        raise ValueError(f'{opt} {name}: unexpected build failure')
                    print(opt, name, 'link failed (code space)')
                    continue
                words, ram = map_usage(prefix.with_suffix('.map'))
                calls = len(call_paths(prefix.with_suffix('.lst'))['_main']) - 2
                status = 'fits' if words <= 4096 and ram <= 184 and calls <= 3 else 'over budget'
                print(opt, name, words, 'words,', ram, 'bytes,', calls, 'internal calls,', status)


if __name__ == '__main__':
    measure()
