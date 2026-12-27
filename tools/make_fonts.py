#!/usr/bin/env python3
"""Erzeugt die Schriften der Stile Punktmatrix und Klappen:

  Textdisplay/matrix5x7.h   5x7-Punktschrift (eigene Zeichnung, unten als Bild)
  Textdisplay/crtfont.h     Röhrenmonitor: JetBrains Mono Bold, Textdisplay/neonfont.h Neon: Inter Thin
  Textdisplay/flapfont.h    Klappanzeige: Barlow Condensed SemiBold (SIL OFL, tools/fonts/) als
                            4-Bit-Graustufen in einer großen Bezugsgröße; Firmware und Demo verkleinern

  pip install pillow
  python3 tools/make_fonts.py

Nur nötig, wenn sich Zeichen ändern; das Ergebnis liegt im Repository. tools/gen_demo.py liest
beide Dateien für die Demo.
"""
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent

# 5x7-Punktschrift, ASCII 32..126; Ziffern und die Buchstaben der Retro-Uhr wie dort gezeichnet (Kleinbuchstaben zeigt die Anzeige groß). Je Zeichen 7 Zeilen zu 5 Punkten.
MATRIX = r"""
 |.....|.....|.....|.....|.....|.....|.....
!|..#..|..#..|..#..|..#..|..#..|.....|..#..
"|.#.#.|.#.#.|.#.#.|.....|.....|.....|.....
#|.#.#.|.#.#.|#####|.#.#.|#####|.#.#.|.#.#.
$|..#..|.####|#.#..|.###.|..#.#|####.|..#..
%|##...|##..#|...#.|..#..|.#...|#..##|...##
&|.##..|#..#.|#.#..|.#...|#.#.#|#..#.|.##.#
'|..#..|..#..|.#...|.....|.....|.....|.....
(|...#.|..#..|.#...|.#...|.#...|..#..|...#.
)|.#...|..#..|...#.|...#.|...#.|..#..|.#...
*|.....|..#..|#.#.#|.###.|#.#.#|..#..|.....
+|.....|..#..|..#..|#####|..#..|..#..|.....
,|.....|.....|.....|.....|.##..|..#..|.#...
-|.....|.....|.....|#####|.....|.....|.....
.|.....|.....|.....|.....|.....|.##..|.##..
/|.....|....#|...#.|..#..|.#...|#....|.....
0|.###.|#...#|#...#|#...#|#...#|#...#|.###.
1|..#..|.##..|..#..|..#..|..#..|..#..|.###.
2|.###.|#...#|....#|...#.|..#..|.#...|#####
3|.###.|#...#|....#|..##.|....#|#...#|.###.
4|...#.|..##.|.#.#.|#..#.|#####|...#.|...#.
5|#####|#....|####.|....#|....#|#...#|.###.
6|..##.|.#...|#....|####.|#...#|#...#|.###.
7|#####|....#|...#.|..#..|.#...|.#...|.#...
8|.###.|#...#|#...#|.###.|#...#|#...#|.###.
9|.###.|#...#|#...#|.####|....#|...#.|.##..
:|.....|.##..|.##..|.....|.##..|.##..|.....
;|.....|.##..|.##..|.....|.##..|..#..|.#...
<|...#.|..#..|.#...|#....|.#...|..#..|...#.
=|.....|.....|#####|.....|#####|.....|.....
>|.#...|..#..|...#.|....#|...#.|..#..|.#...
?|.###.|#...#|....#|...#.|..#..|.....|..#..
@|.###.|#...#|....#|.##.#|#.#.#|#.#.#|.###.
A|.###.|#...#|#...#|#####|#...#|#...#|#...#
B|####.|#...#|#...#|####.|#...#|#...#|####.
C|.###.|#...#|#....|#....|#....|#...#|.###.
D|####.|#...#|#...#|#...#|#...#|#...#|####.
E|#####|#....|#....|####.|#....|#....|#####
F|#####|#....|#....|####.|#....|#....|#....
G|.###.|#...#|#....|#.###|#...#|#...#|.####
H|#...#|#...#|#...#|#####|#...#|#...#|#...#
I|.###.|..#..|..#..|..#..|..#..|..#..|.###.
J|..###|...#.|...#.|...#.|...#.|#..#.|.##..
K|#...#|#..#.|#.#..|##...|#.#..|#..#.|#...#
L|#....|#....|#....|#....|#....|#....|#####
M|#...#|##.##|#.#.#|#.#.#|#...#|#...#|#...#
N|#...#|##..#|#.#.#|#..##|#...#|#...#|#...#
O|.###.|#...#|#...#|#...#|#...#|#...#|.###.
P|####.|#...#|#...#|####.|#....|#....|#....
Q|.###.|#...#|#...#|#...#|#.#.#|#..#.|.##.#
R|####.|#...#|#...#|####.|#.#..|#..#.|#...#
S|.####|#....|#....|.###.|....#|....#|####.
T|#####|..#..|..#..|..#..|..#..|..#..|..#..
U|#...#|#...#|#...#|#...#|#...#|#...#|.###.
V|#...#|#...#|#...#|#...#|#...#|.#.#.|..#..
W|#...#|#...#|#...#|#.#.#|#.#.#|##.##|#...#
X|#...#|#...#|.#.#.|..#..|.#.#.|#...#|#...#
Y|#...#|#...#|.#.#.|..#..|..#..|..#..|..#..
Z|#####|....#|...#.|..#..|.#...|#....|#####
[|.###.|.#...|.#...|.#...|.#...|.#...|.###.
\|.....|#....|.#...|..#..|...#.|....#|.....
]|.###.|...#.|...#.|...#.|...#.|...#.|.###.
^|..#..|.#.#.|#...#|.....|.....|.....|.....
_|.....|.....|.....|.....|.....|.....|#####
`|.#...|..#..|...#.|.....|.....|.....|.....
{|...##|..#..|..#..|.#...|..#..|..#..|...##
}|##...|..#..|..#..|...#.|..#..|..#..|##...
~|.....|.....|.#...|#.#.#|...#.|.....|.....
"""
# '|' steht in der Liste schon als Trennzeichen
MATRIX_EXTRA = {'|': ['..#..'] * 7}

FLAP_CHARS = [chr(c) for c in range(32, 97)] + list("{|}~")
FLAP_SIZE = 160          # Schriftgröße der Bezugsschrift in Pixel (Versalhöhe etwa 112)


def matrix():
    rows = {}
    for line in MATRIX.strip('\n').split('\n'):
        ch, rest = line[0], line[2:]
        rows[ch] = rest.split('|')
    rows.update(MATRIX_EXTRA)
    out = []
    for c in range(32, 127):
        ch = chr(c)
        if 'a' <= ch <= 'z':
            ch = ch.upper()
        r = rows.get(ch)
        if not r or len(r) != 7 or any(len(x) != 5 for x in r):
            raise SystemExit('Punktschrift: Zeichen %r fehlt oder ist falsch' % ch)
        out.append([int(x.replace('#', '1').replace('.', '0'), 2) for x in r])   # Bit 4 = linke Spalte
    body = '\n'.join('  {%s},   // %r' % (', '.join('0x%02X' % v for v in g), chr(32 + i)) for i, g in enumerate(out))
    text = ('// ERZEUGT von tools/make_fonts.py, nicht von Hand ändern.\n'
            '// 5x7-Punktschrift für ASCII 32..126 (Kleinbuchstaben wie Großbuchstaben); je Zeile Bit 4 = linke Spalte.\n'
            '#pragma once\n#include <stdint.h>\n\n'
            'static const uint8_t MATRIX_FONT[95][7] = {\n' + body + '\n};\n')
    (ROOT / 'Textdisplay/matrix5x7.h').write_text(text, encoding='utf-8')
    print('matrix5x7.h: 95 Zeichen')


def bitmap_font(ttf, size, prefix, out, note, stroke=0):
    """Schrift als 4-Bit-Bitmaps in einer großen Bezugsgröße; Firmware und Demo verkleinern.
    stroke: Linien um so viele Pixel verbreitern (Neon: gleichmäßig dicke Röhren)."""
    font = ImageFont.truetype(str(ROOT / 'tools/fonts' / ttf), size)
    cap = font.getbbox('H')
    capTop, capH = cap[1] - stroke, cap[3] - cap[1] + 2 * stroke
    glyphs, bits = [], bytearray()
    for ch in FLAP_CHARS:
        x0, y0, x1, y1 = font.getbbox(ch, stroke_width=stroke)
        w, h = max(1, x1 - x0), max(1, y1 - y0)
        img = Image.new('L', (w, h))
        ImageDraw.Draw(img).text((-x0, -y0), ch, 255, font=font, stroke_width=stroke, stroke_fill=255)
        ink = img.getbbox()
        if not ink:
            glyphs.append((ord(ch), 0, 0, 0, 0, len(bits)))
            continue
        img = img.crop(ink)
        w, h = ink[2] - ink[0], ink[3] - ink[1]
        top = y0 + ink[1] - capTop                     # Oberkante relativ zur Versaloberkante
        px = img.load()
        # waagerechte Lage: Mitte der Tinte, so stehen die Zeichen mittig in ihrem Feld
        glyphs.append((ord(ch), w, h, -(w // 2), top, len(bits)))
        for y in range(h):
            for x in range(0, w, 2):
                a = (px[x, y] + 8) // 17
                b = (px[x + 1, y] + 8) // 17 if x + 1 < w else 0
                bits.append(a << 4 | b)
    rows = '\n'.join('  ' + ','.join(map(str, bits[i:i + 40])) + ',' for i in range(0, len(bits), 40))
    table = '\n'.join('  {%d, %d, %d, %d, %d, %d},' % g for g in glyphs)
    struct = ('struct FlapGlyph { uint16_t code; uint8_t w, h; int8_t x; int16_t y; uint32_t offset; };\n'
              if prefix == 'FLAP' else '#include "flapfont.h"   // struct FlapGlyph\n')
    text = ('// ERZEUGT von tools/make_fonts.py, nicht von Hand ändern.\n' + note +
            '// 4 Bit je Punkt, zwei Punkte je Byte.\n'
            '#pragma once\n#include <Arduino.h>\n\n' + struct +
            '#define %s_CAP %d   // Versalhöhe der Bezugsschrift in Pixel\n\n' % (prefix, capH) +
            'static const uint8_t %s_BITS[] PROGMEM = {\n' % prefix + rows + '\n};\n'
            'static const FlapGlyph %s_GLYPHS[] = {\n' % prefix + table + '\n};\n'
            'static const int %s_COUNT = %d;\n' % (prefix, len(glyphs)))
    (ROOT / 'Textdisplay' / out).write_text(text, encoding='utf-8')
    print('%s: %d Zeichen, %d Byte, Versalhöhe %d' % (out, len(glyphs), len(bits), capH))


def flap():
    bitmap_font('BarlowCondensed-SemiBold.ttf', FLAP_SIZE, 'FLAP', 'flapfont.h',
                '// Schrift: Barlow Condensed SemiBold, Copyright 2017 The Barlow Project Authors,\n'
                '// SIL Open Font License 1.1 (tools/fonts/OFL.txt).\n')


def crt():
    bitmap_font('JetBrainsMono-Bold.ttf', 112, 'CRT', 'crtfont.h',
                '// Röhrenmonitor: JetBrains Mono Bold, Copyright 2020 The JetBrains Mono Project Authors,\n'
                '// SIL Open Font License 1.1 (tools/fonts/OFL-JetBrainsMono.txt).\n')


def neon():
    bitmap_font('Inter-Thin.otf', 120, 'NEON', 'neonfont.h',
                '// Neonschrift: Inter Thin, zu gleich dicken Röhren verbreitert. Copyright 2016 The Inter\n'
                '// Project Authors, SIL Open Font License 1.1 (tools/fonts/OFL-Inter.txt).\n', stroke=2)


if __name__ == '__main__':
    matrix()
    flap()
    crt()
    neon()
