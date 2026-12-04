#!/usr/bin/env python3
"""mikroc2xc8 - translate a mikroC-style C file into plain XC8 C for EasyPIC-XC8.

    python3 tools/mikroc2xc8.py app.c -o main.c --xtal 20000000

Supported input subset (everything else passes through unchanged):
  * REG.Fn / REG.Bn on a PIC16F877A SFR (n = 0..7)  ->  REG_Fn     (REG stays a byte,
    so PORTB.F1 = 1; and PORTB = 0xFF; can be mixed in the same file)
  * sbit NAME at TARGET;                            ->  #define NAME TARGET
    (hoisted above #include "EasyPIC.h" so LCD_RS & co. configure the library)
  * extern sfr sbit NAME;  (mikroC library pin externs) -> removed
  * short / unsigned short / signed short (8-bit in mikroC) -> signed char / unsigned char
  * bit (mikroC type) -> __bit
Never touches comments, string or character literals, #include lines, or identifiers
that merely contain a register name. Unknown NAME.Fn (e.g. on a variable) is left as
is and reported, because XC8 has no bit access on ordinary variables.
#line directives keep XC8 error messages pointing at the ORIGINAL file and line.
"""
import argparse, pathlib, re, sys

HERE = pathlib.Path(__file__).resolve().parent
SFR_FILE = HERE.parent / "include" / "devices" / "pic16f877a_sfrs.txt"

TOKEN_RE = re.compile(r"""
   (?P<nl>\r?\n)
 | (?P<ws>[ \t\f\v]+|\\\r?\n)
 | (?P<lcom>//[^\n]*)
 | (?P<bcom>/\*.*?\*/)
 | (?P<str>"(?:\\.|[^"\\\n])*")
 | (?P<chr>'(?:\\.|[^'\\\n])*')
 | (?P<num>\.?[0-9](?:[eEpP][+-]|[0-9A-Za-z_.])*)
 | (?P<id>[A-Za-z_][A-Za-z_0-9]*)
 | (?P<punct>->|\+\+|--|<<=|>>=|<<|>>|[<>=!+\-*/%&|^]=|&&|\|\||\#\#|.)
""", re.S | re.X)


class Tok:
    __slots__ = ("kind", "text", "line")
    def __init__(self, kind, text, line):
        self.kind, self.text, self.line = kind, text, line
    def __repr__(self):
        return f"{self.kind}:{self.text!r}@{self.line}"


def tokenize(src):
    toks, line, pos = [], 1, 0
    while pos < len(src):
        m = TOKEN_RE.match(src, pos)
        if src.startswith("/*", pos) and m.lastgroup != "bcom":
            raise SyntaxError(f"line {line}: unterminated /* comment")
        text = m.group(0)
        toks.append(Tok(m.lastgroup, text, line))
        line += text.count("\n")
        pos = m.end()
    return toks


def load_sfrs():
    return {l.split()[0] for l in SFR_FILE.read_text().split("\n") if l.strip()}


def translate(src, filename, xtal=None, sfrs=None):
    sfrs = sfrs or load_sfrs()
    toks = tokenize(src)
    warnings, hoisted = [], []
    has_easypic = re.search(r'#\s*include\s*[<"]EasyPIC\.h[">]', src) is not None
    defines_xtal = re.search(r'#\s*define\s+_XTAL_FREQ\b', src) is not None

    def sig(i, step):  # next significant token index (skips whitespace/comments/newlines)
        j = i + step
        while 0 <= j < len(toks) and toks[j].kind in ("ws", "nl", "lcom", "bcom"):
            j += step
        return j if 0 <= j < len(toks) else None

    # mark tokens that belong to a preprocessor line and whether it is #include
    in_pp = [False] * len(toks)
    pp_include = [False] * len(toks)
    at_line_start, cur_pp, cur_inc = True, False, False
    for i, t in enumerate(toks):
        if t.kind == "nl":
            at_line_start, cur_pp, cur_inc = True, False, False
            continue
        if t.kind in ("ws", "bcom", "lcom"):
            in_pp[i], pp_include[i] = cur_pp, cur_inc
            continue
        if at_line_start and t.text == "#":
            cur_pp = True
            j = sig(i, 1)
            cur_inc = j is not None and toks[j].text in ("include", "include_next")
        at_line_start = False
        in_pp[i], pp_include[i] = cur_pp, cur_inc

    out = [t.text for t in toks]
    i = 0
    while i < len(toks):
        t = toks[i]
        if t.kind != "id" or pp_include[i]:
            i += 1
            continue
        # ---- sbit NAME at TARGET ;  (file-scope declaration, not inside #define) ----
        if t.text == "sbit" and not in_pp[i]:
            prev = sig(i, -1)
            if prev is not None and toks[prev].text == "sfr":           # extern sfr sbit X;
                p2 = sig(prev, -1)
                start = p2 if p2 is not None and toks[p2].text == "extern" else prev
                end = i
                while end < len(toks) and toks[end].text != ";":
                    end += 1
                for k in range(start, end + 1):
                    if toks[k].kind != "nl":
                        out[k] = ""
                i = end + 1
                continue
            j_name = sig(i, 1); j_at = sig(j_name, 1) if j_name is not None else None
            if j_name is not None and j_at is not None and toks[j_name].kind == "id" and toks[j_at].text == "at":
                end = j_at
                while end < len(toks) and toks[end].text != ";":
                    end += 1
                target_toks = [k for k in range(j_at + 1, end) if toks[k].kind not in ("ws", "nl", "lcom", "bcom")]
                target = "".join(toks[k].text for k in target_toks)
                target = re.sub(r"\b([A-Z][A-Z0-9_]*)\.([FB])([0-7])\b",
                                lambda m: f"{m.group(1)}_F{m.group(3)}" if m.group(1) in sfrs else m.group(0), target)
                hoisted.append((t.line, f"#define {toks[j_name].text} {target}"))
                for k in range(i, end + 1):
                    if toks[k].kind != "nl":
                        out[k] = ""
                i = end + 1
                continue
        # ---- REG.Fn / REG.Bn ----
        if t.text in sfrs:
            prev = sig(i, -1)
            is_member = prev is not None and toks[prev].text in (".", "->")
            j_dot = sig(i, 1)
            if not is_member and j_dot is not None and toks[j_dot].text == ".":
                j_bit = sig(j_dot, 1)
                if j_bit is not None and re.fullmatch(r"[FB][0-7]", toks[j_bit].text):
                    out[i] = f"{t.text}_F{toks[j_bit].text[1]}"
                    for k in range(i + 1, j_bit + 1):
                        if toks[k].kind != "nl":
                            out[k] = ""
                    i = j_bit + 1
                    continue
        # ---- NAME.Fn on something that is not an SFR: report ----
        j_dot = sig(i, 1)
        if j_dot is not None and toks[j_dot].text == ".":
            j_bit = sig(j_dot, 1)
            prev = sig(i, -1)
            if (j_bit is not None and re.fullmatch(r"[FB][0-7]", toks[j_bit].text)
                    and t.text not in sfrs and not (prev is not None and toks[prev].text in (".", "->"))):
                warnings.append(f"{filename}:{t.line}: warning: '{t.text}.{toks[j_bit].text}' is not a known "
                                f"PIC16F877A register; left unchanged (XC8 has no bit access on variables - use a mask)")
        # ---- 8-bit 'short' and 'bit' ----
        if t.text == "short" and not in_pp[i]:
            prev = sig(i, -1)
            nxt = sig(i, 1)
            if prev is not None and toks[prev].text in ("unsigned", "signed"):
                out[i] = "char"
            else:
                out[i] = "signed char"
            if nxt is not None and toks[nxt].text == "int":
                out[nxt] = ""
        elif t.text == "bit" and not in_pp[i]:
            nxt = sig(i, 1)
            if nxt is not None and toks[nxt].kind == "id":
                out[i] = "__bit"
        i += 1

    body = "".join(out)
    hdr = [f"/* GENERATED by tools/mikroc2xc8.py from {filename} - edit that file, not this one. */"]
    if not defines_xtal:
        if xtal is None:
            warnings.append(f"{filename}:1: warning: no _XTAL_FREQ in source and no --xtal given; assuming 20000000")
            xtal = 20000000
        hdr.append(f"#define _XTAL_FREQ {int(xtal)}UL")
    if defines_xtal and not has_easypic:
        warnings.append(f"{filename}:1: note: _XTAL_FREQ is defined in the source; it must come before the "
                        f"sbit block for the inserted #include \"EasyPIC.h\" to see it - add --xtal instead")
    for line, d in hoisted:
        hdr.append(f'#line {line} "{filename}"')
        hdr.append(d)
    if not has_easypic:
        hdr.append('#include "EasyPIC.h"')
    hdr.append(f'#line 1 "{filename}"')
    return "\n".join(hdr) + "\n" + body, warnings


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("input")
    ap.add_argument("-o", "--output", required=True)
    ap.add_argument("--xtal", type=int, help="clock in Hz if the source has no _XTAL_FREQ (mikroC keeps it in project settings)")
    a = ap.parse_args(argv)
    src = pathlib.Path(a.input).read_text()
    try:
        res, warns = translate(src, pathlib.Path(a.input).name, a.xtal)
    except SyntaxError as e:
        print(f"{a.input}: error: {e}", file=sys.stderr)
        return 1
    for w in warns:
        print(w, file=sys.stderr)
    pathlib.Path(a.output).write_text(res)
    return 0


if __name__ == "__main__":
    sys.exit(main())
