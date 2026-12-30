#!/usr/bin/env python3
"""Erzeugt die Demo-Seite des Textdisplays: eine einzelne HTML-Datei, die ohne Gerät im Browser läuft.

Grundlage ist die echte Einstellungsseite aus Textdisplay/webpage.h (es gibt nur diese eine Seite).
Eingesetzt werden
  - web/demo/demo.html   Bausteine: BOOT/RESET neben der Vorschau, Demo-Hinweis darunter, Abschnitt „Board und Tasten“,
                         Hinweise (DE/EN)
  - web/demo/demo.js     Anzeige wie in der Firmware (Portierung aus Textdisplay.ino und seg16.h)
                         und Ersatz für die Schnittstellen /api/… des Geräts; fetch() der Seite geht dorthin.
Zeichensatz, Standardwerte, Wertebereiche, Tasten-Zeiten und Board-Daten liest das Skript aus den
Firmware-Quellen. So passt die Demo immer zur Firmware.

Aufruf:  python3 tools/gen_demo.py [ausgabe]      (Standard: site/demo/index.html)
"""
import base64
import json
import os
import re
import shutil
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FW = os.path.join(ROOT, 'Textdisplay')
DEMO = os.path.join(ROOT, 'web', 'demo')


def read(*p):
    with open(os.path.join(*p), encoding='utf-8') as f:
        return f.read()


def fail(msg):
    sys.exit('gen_demo: ' + msg)


def font(seg16):
    """SEG_FONT[95] aus seg16.h als Liste von Bitmasken."""
    bits = {m.group(1): 1 << int(m.group(2)) for m in re.finditer(r'(S_\w+)\s*=\s*1u\s*<<\s*(\d+)', seg16)}
    m = re.search(r'SEG_FONT\[95\]\s*=\s*\{(.*?)\n\};', seg16, re.S)
    if not m or len(bits) != 17:
        fail('SEG_FONT oder Segmentnamen in seg16.h nicht gefunden')
    body = re.sub(r'//[^\n]*', '', m.group(1))
    out = []
    for e in (x.strip() for x in body.split(',')):
        if not e:
            continue
        v = 0
        for part in e.split('|'):
            part = part.strip()
            v |= bits[part] if part in bits else int(part, 0)
        out.append(v)
    if len(out) != 95:
        fail('SEG_FONT hat %d statt 95 Einträge' % len(out))
    return out


def matrix_font(h):
    """MATRIX_FONT[95][7] aus matrix5x7.h."""
    rows = [[int(v, 16) for v in re.findall(r'0x([0-9A-F]{2})', m)] for m in re.findall(r'\{(0x[^}]*)\}', h)]
    if len(rows) != 95 or any(len(r) != 7 for r in rows):
        fail('MATRIX_FONT in matrix5x7.h unvollständig')
    return rows


def bitmap_font(h, pre):
    """Schrift aus flapfont.h, crtfont.h oder neonfont.h (Kürzel pre): Versalhöhe, 4-Bit-Punkte (Base64) und Zeichentabelle."""
    cap = int(re.search(r'#define\s+%s_CAP\s+(\d+)' % pre, h).group(1))
    m = re.search(r'%s_BITS\[\] PROGMEM = \{(.*?)\};' % pre, h, re.S)
    data = bytes(int(x) for x in re.findall(r'\d+', m.group(1)))
    g = re.search(r'%s_GLYPHS\[\] = \{(.*?)\n\};' % pre, h, re.S)
    glyphs = [[int(v) for v in t.split(',')] for t in re.findall(r'\{([-\d, ]+)\}', g.group(1))]
    if not glyphs or any(len(x) != 6 for x in glyphs):
        fail('%s_GLYPHS unvollständig' % pre)
    return {'cap': cap, 'bits': base64.b64encode(data).decode(), 'glyphs': glyphs}


def style_order(ino):
    """STYLE_ORDER (Stile in der Reihenfolge ihrer Geschichte) als Indizes."""
    names = re.search(r'enum \{ (ST_\w+(?:, ST_\w+)*) \}', ino).group(1).split(', ')
    m = re.search(r'STYLE_ORDER\[ST_COUNT\] = \{([^}]*)\}', ino)
    if not m:
        fail('STYLE_ORDER nicht gefunden')
    return [names.index(n.strip()) for n in m.group(1).split(',')]


def defaults(ino):
    """Standardwerte aus struct Config und den #defines."""
    defs = dict(re.findall(r'#define\s+(\w+)\s+"([^"]*)"', ino))
    m = re.search(r'struct Config \{(.*?)\n\};', ino, re.S)
    if not m:
        fail('struct Config nicht gefunden')
    d = {'text': '', 'text2': '', 'ssid': ''}
    # Strings ohne Startwert sind leer (z. B. lang: noch nicht gewählt)
    for name in re.findall(r'^\s*String\s+(\w+)\s*;', m.group(1), re.M):
        d.setdefault(name, '')
    for typ, name, val in re.findall(r'^\s*(int|bool|uint32_t)\s+(\w+)\s*=\s*([^;]+);', m.group(1), re.M):
        val = val.strip()
        d[name] = (val == 'true') if typ == 'bool' else int(val, 0)
    for name, macro in re.findall(r'(\w+)\s*=\s*(DEFAULT_\w+)', m.group(1)):
        d[name] = defs.get(macro, '')
    # Farben je Stil: c1 (Primär) und c2 (Sekundär, -1 = automatisch)
    for name in ('c1', 'c2'):
        c = re.search(r'\b%s\[ST_COUNT\]\s*=\s*\{([^}]*)\}' % name, m.group(1))
        if not c:
            fail('Standardfarben %s fehlen' % name)
        d[name] = [int(v, 0) for v in c.group(1).split(',')]
    for k in ('c1', 'c2', 'chars', 'rows', 'width', 'thick', 'slant', 'bright', 'speed', 'gap', 'fade', 'ghost', 'flip', 'apSsid', 'apPass'):
        if k not in d:
            fail('Standardwert %s fehlt' % k)
    return d


def ranges(ino):
    """Wertebereiche aus clampConfig()."""
    r = {}
    for k, lo, hi in re.findall(r'cfg\.(\w+)\s*=\s*constrain\(cfg\.\1,\s*(\w+),\s*(\w+)\)', ino):
        r[k] = [int(lo), hi if hi == 'CHARS_MAX' else int(hi)]
    if len(r) < 10:
        fail('Wertebereiche in clampConfig() nicht gefunden')
    return r


def board(header):
    h = read(FW, header)
    v = dict(re.findall(r'#define\s+(LCD_W|LCD_H|CHARS_MAX)\s+(\d+)', h))
    name = re.search(r'#define\s+BOARD_NAME\s+"([^"]+)"', h)
    if len(v) != 3 or not name:
        fail('Board-Daten in %s unvollständig' % header)
    return {'w': int(v['LCD_W']), 'h': int(v['LCD_H']), 'charsMax': int(v['CHARS_MAX']), 'name': name.group(1)}


def parts():
    """Bausteine aus web/demo/demo.html (jeder beginnt mit <!--@name-->)."""
    src = read(DEMO, 'demo.html')
    return {m.group(1): m.group(2).strip() for m in re.finditer(r'<!--@(\w+)-->\n(.*?)(?=<!--@\w+-->|\Z)', src, re.S)}


def demo_page(data_js, demo_js):
    """Die echte Einstellungsseite aus webpage.h mit eingesetzter Vorschau. Ihr fetch() geht an die
    Ersatzschicht (TD.api), sonst bleibt sie unverändert."""
    m = re.search(r'R"HTML\((.*)\)HTML"', read(FW, 'webpage.h'), re.S)
    if not m:
        fail('INDEX_HTML in webpage.h nicht gefunden')
    page, P = m.group(1), parts()
    head = (P['head'] + '\n<script>const TD_DATA = ' + data_js + ';</script>\n<script>\n' + demo_js +
            '\n</script>\n<script>window.fetch = function (u, o) { return TD.api(u, o); };</script>\n')
    # (Stelle in der Seite, eingesetzter Baustein, vor oder nach der Stelle)
    spots = [
        ('<title>Textdisplay</title>', '<title>Textdisplay – Demo</title>', None),
        ('<span>Textdisplay</span>', P['badge'], 'after'),
        ('<a href="#s_text"', P['navtop'], 'before'),
        ('</canvas></div>', P['hw'], 'after'),
        ('<form id="f">', P['banner'] + '\n', 'before'),
        ('<form id="f">', P['board'] + '\n', 'before'),
        ('<button type="submit" class="sec" data-i="wsave"', P['wifi'] + '\n', 'before'),
        ('</head>', head, 'before'),          # zuletzt: das Skript enthält selbst Zeichenfolgen
    ]
    for spot, text, where in spots:
        if page.count(spot) != 1:
            fail('Stelle %r kommt in der Einstellungsseite nicht genau einmal vor' % spot)
        new = text if where is None else (text + spot if where == 'before' else spot + text)
        page = page.replace(spot, new, 1)
    return page


LANG_JS = """<script>/* ?lang=de oder ?lang=en in der Adresse geht vor */try{const l=new URLSearchParams(location.search).get('lang');if(l==='de'||l==='en')localStorage.setItem('textdisplay.lang',l)}catch(e){}</script>"""


# Nur beim T-Display-S3 ist ein Board gezeichnet, dort sitzt BOOT auf der gemalten Taste
TASTEN = '''<style>html:not([data-board="s3"]) :is(.bk,.bk-text),html[data-board="s3"] #bootBtn{display:none!important}</style>
<script src="tasten.js"></script>
<script>boardKeys('.bezel',{boot:document.getElementById('bootBtn'),text:{boot:['kurz: Stil · 1 s halten: drehen','short: style · hold 1 s: rotate'],key:['ohne Funktion','not used']}})</script>
'''


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, 'site', 'demo', 'index.html')
    ino = read(FW, 'Textdisplay.ino')
    data = {
        'font': font(read(FW, 'seg16.h')),
        'matrix': matrix_font(read(FW, 'matrix5x7.h')),
        'flap': bitmap_font(read(FW, 'flapfont.h'), 'FLAP'),
        'crt': bitmap_font(read(FW, 'crtfont.h'), 'CRT'),
        'neon': bitmap_font(read(FW, 'neonfont.h'), 'NEON'),
        'defaults': defaults(ino),
        'ranges': ranges(ino),
        'styleOrder': style_order(ino),
        'version': subprocess.run([sys.executable, os.path.join(ROOT, 'tools', 'version.py')], capture_output=True, text=True, check=True).stdout.strip(),
        'maxLen': int(re.search(r'#define\s+MAX_TEXT_LEN\s+(\d+)', ino).group(1)),
        'defines': {k: int(v) for k, v in re.findall(r'#define\s+(\w+_MS)\s+(\d+)', ino)},
        'boards': {'s2': board('st7735.h'), 's3': board('st7789_tdisplay_s3.h')},
    }
    js_data = json.dumps(data, ensure_ascii=False, separators=(',', ':')).replace('</', '<\\/')
    html = demo_page(js_data, read(DEMO, 'demo.js').replace('</script', '<\\/script'))
    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    with open(out, 'w', encoding='utf-8') as f:
        f.write(html.replace('<meta charset="utf-8">', '<meta charset="utf-8">\n' + LANG_JS, 1).replace('</head>', '<style>\n' + read(os.path.join(os.path.dirname(DEMO), 'board.css')) + '</style></head>', 1).replace('</body>', TASTEN + '</body>', 1))
    print('%s: %d Byte' % (os.path.relpath(out, ROOT), len(html.encode('utf-8'))))
    # Anleitung (PDF): die Einstellungsseite verlinkt sie relativ, wie auf dem Gerät
    for fn in ('Anleitung-A4.pdf', 'Anleitung-A4-EN.pdf'):
        shutil.copyfile(os.path.join(ROOT, 'docs', fn), os.path.join(os.path.dirname(os.path.abspath(out)), fn))
    shutil.copyfile(os.path.join(ROOT, 'web', 'tasten.js'), os.path.join(os.path.dirname(os.path.abspath(out)), 'tasten.js'))   # Tasten am gezeichneten Board, auch für die Projektseite
    # Schrift der Einstellungsseite: dieselben WOFF2-Dateien, die das Gerät ausliefert (font.h).
    # Die Seite lädt sie relativ (font.woff2), also aus dem Ordner der Demo.
    fh = read('Textdisplay/font.h')
    for name, fn in (('FONT_WOFF2', 'font.woff2'), ('FONT_WOFF2_600', 'font-600.woff2')):
        m = re.search(r'\b%s\[(\d+)\] PROGMEM = \{(.*?)\};' % name, fh, re.S)
        if not m:
            sys.exit('gen_demo.py: %s fehlt in font.h' % name)
        data = bytes(int(x, 16) for x in re.findall(r'0x([0-9a-f]{2})', m.group(2)))
        if len(data) != int(m.group(1)):
            sys.exit('gen_demo.py: %s hat %d statt %s Byte' % (name, len(data), m.group(1)))
        with open(os.path.join(os.path.dirname(out), fn), 'wb') as f:
            f.write(data)
        print('%s: %d Byte' % (fn, len(data)))


if __name__ == '__main__':
    main()
