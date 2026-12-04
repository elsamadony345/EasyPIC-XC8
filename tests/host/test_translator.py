#!/usr/bin/env python3
"""Unit tests for tools/mikroc2xc8.py.  Run: python3 -I tests/host/test_translator.py"""
import pathlib, sys, unittest
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[2] / "tools"))
from mikroc2xc8 import translate  # noqa: E402

def tr(src, **kw):
    out, warns = translate(src, "app.c", xtal=20000000, **kw)
    body = out.rsplit('#line 1 "app.c"\n', 1)[1]
    return out, body, warns

class Translator(unittest.TestCase):
    def test_dot_and_scalar_coexist(self):
        _, b, _ = tr("void main(){ TRISB.F1 = 0; PORTB = 0xFF; PORTB.F1 = 1; PORTB <<= 1; }")
        self.assertEqual(b, "void main(){ TRISB_F1 = 0; PORTB = 0xFF; PORTB_F1 = 1; PORTB <<= 1; }")

    def test_b_alias_and_spaces(self):
        _, b, _ = tr("PORTC . B7 = PORTD.F0;")
        self.assertEqual(b, "PORTC_F7 = PORTD_F0;")

    def test_comments_strings_chars_untouched(self):
        src = '// PORTB.F1 = 1\n/* TRISB.F2 */ char *s = "PORTB.F3"; char c = \'.\'; PORTB.F4 = 1;'
        _, b, _ = tr(src)
        self.assertIn("// PORTB.F1 = 1", b); self.assertIn("/* TRISB.F2 */", b)
        self.assertIn('"PORTB.F3"', b); self.assertIn("'.'", b); self.assertIn("PORTB_F4 = 1;", b)

    def test_identifier_boundaries(self):
        _, b, w = tr("xPORTB.F1 = 1; PORTBX.F1 = 1; s.PORTB.F1 = 0; p->PORTB.F2 = 0;")
        self.assertEqual(b, "xPORTB.F1 = 1; PORTBX.F1 = 1; s.PORTB.F1 = 0; p->PORTB.F2 = 0;")
        self.assertTrue(any("xPORTB.F1" in x for x in w))

    def test_bit_index_range(self):
        _, b, _ = tr("PORTB.F8 = 1; PORTB.F10 = 1; PORTB.Flag = 1;")
        self.assertEqual(b, "PORTB.F8 = 1; PORTB.F10 = 1; PORTB.Flag = 1;")

    def test_variable_bit_access_warns(self):
        _, b, w = tr("unsigned char flags; void f(){ flags.F3 = 1; }")
        self.assertIn("flags.F3", b); self.assertTrue(any("flags.F3" in x for x in w))

    def test_sbit_hoisted_before_include(self):
        src = "sbit LCD_RS at RB4_bit;\nsbit LCD_RS_Direction at TRISB4_bit;\nsbit LED at PORTD.B2;\nvoid main(){ LED = 1; }\n"
        out, b, _ = tr(src)
        hdr = out.split('#include "EasyPIC.h"')[0]
        self.assertIn("#define LCD_RS RB4_bit", hdr)
        self.assertIn("#define LCD_RS_Direction TRISB4_bit", hdr)
        self.assertIn("#define LED PORTD_F2", hdr)
        self.assertEqual(b.count("\n"), src.count("\n"), "line count preserved")
        self.assertNotIn("sbit", b)

    def test_extern_sfr_sbit_removed(self):
        _, b, _ = tr("extern sfr sbit LCD_RS;\nint x;\n")
        self.assertEqual(b.strip(), "int x;")

    def test_short_is_8_bit(self):
        _, b, _ = tr("unsigned short a; short b; signed short c; short int d;")
        self.assertEqual(b, "unsigned char a; signed char b; signed char c; signed char  d;")

    def test_bit_type(self):
        _, b, _ = tr("bit flag; int bitmask;")
        self.assertEqual(b, "__bit flag; int bitmask;")

    def test_include_and_define_lines(self):
        _, b, _ = tr('#include "PORTB.F1.h"\n#define LED PORTB.F1\n')
        self.assertIn('#include "PORTB.F1.h"', b); self.assertIn("#define LED PORTB_F1", b)

    def test_line_mapping(self):
        out, _, _ = tr("sbit A at RB0_bit;\nvoid main(){}\n")
        self.assertIn('#line 1 "app.c"\n#define A RB0_bit', out)
        self.assertTrue(out.rstrip().endswith("void main(){}"))

    def test_no_duplicate_include_or_xtal(self):
        out, _, _ = tr('#define _XTAL_FREQ 8000000UL\n#include "EasyPIC.h"\nvoid main(){}\n')
        self.assertEqual(out.count('#include "EasyPIC.h"'), 1)
        self.assertEqual(out.count("_XTAL_FREQ"), 1)

    def test_unterminated_comment(self):
        with self.assertRaises(SyntaxError):
            translate("int x; /* oops", "app.c", 20000000)

if __name__ == "__main__":
    unittest.main(verbosity=1)
