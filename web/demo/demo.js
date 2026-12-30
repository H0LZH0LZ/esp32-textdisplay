// Textdisplay – Demo: das Gerät im Browser.
// Portierung der Anzeige aus Textdisplay.ino und seg16.h (gleiche Rechenwege, gleiche Pixel,
// Farben in RGB565 wie am LCD) und eine Ersatzschicht für die Schnittstellen /api/… der Firmware.
// Die Seite selbst ist die Einstellungsseite aus webpage.h (mit eingesetzter Vorschau); ihr fetch() landet hier.
// Zeichensatz, Standardwerte, Wertebereiche und Board-Daten setzt tools/gen_demo.py aus den
// Firmware-Quellen ein (TD_DATA).
'use strict';
(function () {
  const D = TD_DATA;
  const AP_IP = '192.168.4.1', STA_IP = '192.168.178.57';   // simulierte Adressen
  const SAVE_KEY = 'textdisplay.demo.';

  // ------------------------------------------------------------ Schrift (seg16.h)
  const S_DP = 1 << 16, SEG_COUNT = 17;
  const SEG_LED = 0, SEG_VFD = 1, SEG_LCD = 2;
  const ST_LED = 0, ST_VFD = 1, ST_LCD = 2, ST_MATRIX = 3, ST_FLAP = 4, ST_NEON = 5, ST_CRT = 6, ST_COUNT = 7,
    STYLE_KEYS = ['led', 'vfd', 'lcd', 'matrix', 'flap', 'neon', 'crt'];
  function segPattern(c) {
    let k = c.charCodeAt(0);
    if (k >= 97 && k <= 122) k -= 32;
    if (k < 32 || k > 126) k = 63;
    return D.font[k - 32];
  }
  function segDisplayable(c) {
    if (c === ' ') return true;
    const k = c.charCodeAt(0);
    if (k < 32 || k > 126) return false;
    return segPattern(c) !== 0;
  }
  const LATIN1 = 'AAAAAAACEEEEIIIIDNOOOOO.OUUUUYT.aaaaaaaceeeeiiiidnooooo.ouuuuyty';
  const SPECIAL = { 0xC4: 'Ae', 0xE4: 'ae', 0xD6: 'Oe', 0xF6: 'oe', 0xDC: 'Ue', 0xFC: 'ue', 0xDF: 'ss', 0x20AC: 'EUR', 0xA0: ' ' };
  // wie toDisplayText(): Umlaute ausschreiben, Nicht-Darstellbares weglassen, Leerzeichen zusammenfassen
  function toDisplayText(s, all) {
    let raw = '';
    for (const ch of s) {
      const cp = ch.codePointAt(0);
      if (cp < 0x80) { const c = cp < 32 ? ' ' : ch; if (all ? cp >= 32 && cp <= 126 : segDisplayable(c)) raw += c; continue; }
      if (SPECIAL[cp] !== undefined) { raw += SPECIAL[cp]; continue; }
      if (cp >= 0xC0 && cp <= 0xFF) { const c = LATIN1[cp - 0xC0]; if (c !== '.') raw += c; }
    }
    let out = '';
    for (const c of raw) { if (c === ' ' && (out === '' || out.endsWith(' '))) continue; out += c; }
    return out.replace(/ +$/, '');
  }
  // wie upperText(): a–z und à–þ groß, ß -> SS
  function upperText(s) {
    let o = '';
    for (const ch of s) {
      const cp = ch.codePointAt(0);
      if (cp >= 97 && cp <= 122) { o += String.fromCharCode(cp - 32); continue; }
      if (cp === 0xDF) { o += 'SS'; continue; }
      if (cp >= 0xE0 && cp <= 0xFE && cp !== 0xF7) { o += String.fromCharCode(cp - 0x20); continue; }
      o += ch;
    }
    return o;
  }
  // Länge wie in der Firmware in Bytes (UTF-8) begrenzen
  function limitBytes(s, n) {
    const b = new TextEncoder().encode(s);
    if (b.length <= n) return s;
    return new TextDecoder().decode(b.slice(0, n)).replace(/�+$/, '');
  }

  const f32 = Math.fround;
  function segTextWidth(g, n) {
    const sp = Math.max(g.t * 1.6, 4), adv = Math.round(g.w + sp), r = Math.min(g.t * 0.55, sp * 0.45);
    const right = Math.max(g.w + g.h * g.slant, g.w + sp * 0.5 + r);
    return (n - 1) * adv + right;
  }

  // ------------------------------------------------------------ Renderer (Seg16Renderer)
  class Seg16 {
    constructor() { this.map = null; this.halo = null; this.mode = SEG_LED; this.cellW = 0; this.cellH = 0; this.advance = 0; this.geo = null; this.lut = []; this.bg = 0; this.segs = []; this.sx = 1; this.sy = 1; }
    textWidth(n) { return n > 0 ? Math.ceil(segTextWidth(this.geo, n)) : 0; }
    build(g) {
      this.geo = g;
      const t = g.t, ht = t / 2, sp = Math.max(t * 1.6, 4);
      this.advance = Math.round(g.w + sp);
      this.cellW = Math.ceil(g.w + sp + g.h * g.slant) + 1;
      this.cellH = Math.ceil(g.h);
      this.defineSegments(g.w, g.h, t, ht, sp);
      const W = this.cellW, H = this.cellH, SS = 4, map = new Uint16Array(W * H), cnt = new Uint8Array(SEG_COUNT);
      for (let py = 0; py < H; py++) {
        for (let px = 0; px < W; px++) {
          cnt.fill(0);
          for (let sy = 0; sy < SS; sy++) {
            const y = py + (sy + 0.5) / SS;
            for (let sx = 0; sx < SS; sx++) {
              const x = px + (sx + 0.5) / SS - (g.h - y) * g.slant;
              for (let s = 0; s < SEG_COUNT; s++) if (this.inside(s, x, y)) { cnt[s]++; break; }
            }
          }
          let best = -1, bestCnt = 0;
          for (let s = 0; s < SEG_COUNT; s++) if (cnt[s] > bestCnt) { bestCnt = cnt[s]; best = s; }
          map[py * W + px] = best < 0 ? 0 : (((best + 1) << 5) | bestCnt);
        }
      }
      this.map = map;
      this.halo = this.mode === SEG_VFD ? this.buildHalo() : null;
      this.sx = Math.max(1, Math.round(f32(g.h * f32(0.03))));     // LCD: Schatten nach rechts unten
      this.sy = Math.max(1, Math.round(f32(g.h * f32(0.04))));
    }
    // VFD: Leuchthof wie buildHalo() in seg16.h
    buildHalo() {
      const W = this.cellW, H = this.cellH, map = this.map, halo = new Uint16Array(W * H);
      const g0 = this.geo, k = f32(g0.h / 94), nearL = Math.max(0.8, f32(3.2 * k)), farL = Math.max(2, f32(11 * k));
      const r = Math.max(2, Math.round(f32(g0.t * f32(1.2))));
      for (let y = 0; y < H; y++)
        for (let x = 0; x < W; x++) {
          if (map[y * W + x]) continue;
          let best = 1 << 30, seg = 0;
          for (let dy = -r; dy <= r; dy++) {
            const yy = y + dy;
            if (yy < 0 || yy >= H) continue;
            for (let dx = -r; dx <= r; dx++) {
              const xx = x + dx, d2 = dx * dx + dy * dy;
              if (xx < 0 || xx >= W || d2 >= best || d2 > r * r) continue;
              const v = map[yy * W + xx];
              if (v && (v & 31) >= 8) { best = d2; seg = v >> 5; }
            }
          }
          if (!seg) continue;
          const d = f32(Math.sqrt(best)) - 0.5, e = 1 - (d + 0.5) / (r + 1), g = (92 * Math.exp(-d / nearL) + 44 * Math.exp(-d / farL)) * e * e;
          const w = Math.trunc(f32(g * 16 / 136) + 0.5);
          if (w > 0) halo[y * W + x] = (seg << 5) | w;
        }
      return halo;
    }
    setColors(on, off, bg) {
      this.lut = [];
      for (let lv = 0; lv <= 16; lv++) {
        const c = mix888(off, on, lv), row = new Uint16Array(17);
        for (let i = 0; i <= 16; i++) row[i] = blend565(bg, c, i);
        this.lut.push(row);
      }
      this.bg = blend565(bg, bg, 0);
      if (this.mode === SEG_VFD) {            // VFD: Segmente leuchten weisslich im Kern
        const core = mix888(on, 0xFFFFFF, 9);
        for (let lv = 0; lv <= 16; lv++) { const c = mix888(off, core, lv); for (let i = 0; i <= 16; i++) this.lut[lv][i] = blend565(bg, c, i); }
      }
      this.wireBg = [blend565(bg, 0x5C3E32, 7), blend565(bg, 0x5C3E32, 4)];
      this.lutHalo = []; this.lutShadow = [];
      const sh = mix888(bg, 0, 5);
      for (let lv = 0; lv <= 16; lv++) {
        const a = new Uint16Array(17), b = new Uint16Array(17);
        for (let i = 0; i <= 16; i++) { a[i] = blend565(bg, on, Math.trunc(Math.trunc(lv * i * 9 / 16) / 16)); b[i] = blend565(bg, sh, Math.trunc(lv * i / 16)); }
        this.lutHalo.push(a); this.lutShadow.push(b);
      }
    }
    drawChar(fb, fbW, fbH, x0, y0, pattern) { this.drawCharFade(fb, fbW, fbH, x0, y0, pattern, pattern, 16); }
    drawCharFade(fb, fbW, fbH, x0, y0, from, to, mix) {
      if (!this.map) return;
      mix = Math.max(0, Math.min(16, mix));
      const W = this.cellW, xs = Math.max(0, -x0), xe = Math.min(W, fbW - x0), ys = Math.max(0, -y0), ye = Math.min(this.cellH, fbH - y0);
      if (xs >= xe || ys >= ye) return;
      const level = v => { const bit = 1 << ((v >> 5) - 1); return ((from & bit) ? 16 - mix : 0) + ((to & bit) ? mix : 0); };
      if (this.mode === SEG_LCD) {            // erst der Schatten, nur auf freien Hintergrund
        for (let y = ys; y < ye; y++) {
          const ty = y0 + y + this.sy;
          if (ty >= fbH) break;
          const mo = y * W, d = ty * fbW + x0 + this.sx;
          for (let x = xs; x < xe; x++) {
            const v = this.map[mo + x];
            if (!v || x0 + x + this.sx >= fbW) continue;
            const lv = level(v);
            if (lv && fb[d + x] === this.bg) fb[d + x] = this.lutShadow[lv][v & 31];
          }
        }
      }
      const halo = this.halo;
      for (let y = ys; y < ye; y++) {
        const mo = y * W, d = (y0 + y) * fbW + x0;
        for (let x = xs; x < xe; x++) {
          const v = this.map[mo + x];
          if (!v) {
            const h = halo ? halo[mo + x] : 0;
            if (h && fb[d + x] === this.bg) { const lv = level(h); if (lv) fb[d + x] = this.lutHalo[lv][h & 31]; }
            continue;
          }
          fb[d + x] = this.lut[level(v)][v & 31];
        }
      }
    }
    // VFD: Gitter und Heizdrähte wie vfdFinish() in seg16.h
    vfdFinish(fb, fbW, fbH) {
      const wire = Math.max(12, Math.trunc(fbH / 5)), wide = wire >= 24;
      for (let y = 0; y < fbH; y++) {
        const wy = (y + Math.trunc(wire / 2)) % wire, o = y * fbW;
        const w = wy === 0 ? (wide ? 1 : 0) : (wide && wy === wire - 1) ? 1 : -1;
        for (let x = 0; x < fbW; x++) {
          let c = fb[o + x];
          if (c === this.bg) { if (w >= 0) fb[o + x] = this.wireBg[w]; continue; }
          const g = ((x + y) % 4 === 0 ? 1 : 0) + ((x - y + 4096) % 4 === 0 ? 1 : 0);
          if (g) c = dim565(c, g === 2 ? 13 : 15);
          if (w >= 0) c = dim565(c, w ? 13 : 11);
          fb[o + x] = c;
        }
      }
    }
    inside(s, x, y) {
      const p = this.segs[s];
      if (!p || !p.length) return false;
      for (let i = 0; i < p.length; i++) if (p[i][0] * x + p[i][1] * y + p[i][2] < 0) return false;
      return true;
    }
    defineSegments(w, h, t, ht, sp) {
      const S = this.segs = [];
      for (let i = 0; i < SEG_COUNT; i++) S.push([]);
      const addPolygon = (sg, pt) => {
        let cx = 0, cy = 0;
        for (const q of pt) { cx += q[0]; cy += q[1]; }
        cx /= pt.length; cy /= pt.length;
        for (let i = 0; i < pt.length && sg.length < 8; i++) {
          const p0 = pt[i], p1 = pt[(i + 1) % pt.length];
          let a = -(p1[1] - p0[1]), b = p1[0] - p0[0], c = -(a * p0[0] + b * p0[1]);
          if (a * cx + b * cy + c < 0) { a = -a; b = -b; c = -c; }
          sg.push([a, b, c]);
        }
      };
      const hexH = (s, xa, xb, y) => addPolygon(S[s], [[xa, y], [xa + ht, y - ht], [xb - ht, y - ht], [xb, y], [xb - ht, y + ht], [xa + ht, y + ht]]);
      const hexV = (s, x, ya, yb) => addPolygon(S[s], [[x, ya], [x + ht, ya + ht], [x + ht, yb - ht], [x, yb], [x - ht, yb - ht], [x - ht, ya + ht]]);
      const diag = (s, x1, y1, x2, y2, hw) => {
        let dx = x2 - x1, dy = y2 - y1;
        const len = Math.sqrt(dx * dx + dy * dy);
        if (len < 1) return;
        dx /= len; dy /= len;
        const nx = -dy * hw, ny = dx * hw, ex = dx * hw * 2, ey = dy * hw * 2;
        addPolygon(S[s], [[x1 - ex + nx, y1 - ey + ny], [x2 + ex + nx, y2 + ey + ny], [x2 + ex - nx, y2 + ey - ny], [x1 - ex - nx, y1 - ey - ny]]);
        addPolygon(S[s], [[Math.min(x1, x2), Math.min(y1, y2)], [Math.max(x1, x2), Math.min(y1, y2)], [Math.max(x1, x2), Math.max(y1, y2)], [Math.min(x1, x2), Math.max(y1, y2)]]);
      };
      const g = Math.max(0.6, t * 0.15), Lx = ht, Rx = w - ht, Cx = w / 2, Ty = ht, By = h - ht, My = h / 2;
      hexH(0, Lx + g, Cx - g, Ty); hexH(1, Cx + g, Rx - g, Ty);          // A1 A2
      hexV(2, Rx, Ty + g, My - g); hexV(3, Rx, My + g, By - g);          // B C
      hexH(4, Cx + g, Rx - g, By); hexH(5, Lx + g, Cx - g, By);          // D2 D1
      hexV(6, Lx, My + g, By - g); hexV(7, Lx, Ty + g, My - g);          // E F
      hexH(8, Lx + g, Cx - g, My); hexH(9, Cx + g, Rx - g, My);          // G1 G2
      hexV(11, Cx, Ty + g, My - g); hexV(14, Cx, My + g, By - g);        // I L
      const hw = ht * 0.8;
      const xl1 = Lx + ht + g, xl2 = Cx - ht - g, xr1 = Cx + ht + g, xr2 = Rx - ht - g;
      const yt1 = Ty + ht + g, yt2 = My - ht - g, yb1 = My + ht + g, yb2 = By - ht - g;
      diag(10, xl1, yt1, xl2, yt2, hw); diag(12, xr2, yt1, xr1, yt2, hw);   // H J
      diag(13, xr1, yb1, xr2, yb2, hw); diag(15, xl2, yb1, xl1, yb2, hw);   // K M
      const dpx = w + sp * 0.5, r = Math.min(ht * 1.1, sp * 0.45), p = [];
      for (let i = 0; i < 8; i++) { const a = (i + 0.5) * Math.PI / 4; p.push([dpx + Math.cos(a) * r, h - r + Math.sin(a) * r]); }
      addPolygon(S[16], p);
    }
  }
  function mix888(a, b, lv) {
    let r = 0;
    for (let sh = 0; sh <= 16; sh += 8) {
      const ca = (a >> sh) & 0xFF, cb = (b >> sh) & 0xFF;
      r |= (ca + Math.trunc((cb - ca) * lv / 16)) << sh;
    }
    return r >>> 0;
  }
  // Farben im Bildspeicher der Demo: RGB565 ohne Byte-Tausch (der Bildspeicher der Firmware ist getauscht, die Werte sind gleich)
  function dim565(c, k) {
    const r = Math.trunc((c >> 11) * k / 16), g = Math.trunc(((c >> 5) & 63) * k / 16), b = Math.trunc((c & 31) * k / 16);
    return (r << 11) | (g << 5) | b;
  }
  function blend565(bg, fg, cov) {
    const ch = sh => { const b = (bg >> sh) & 0xFF, f = (fg >> sh) & 0xFF; return b + Math.trunc((f - b) * cov / 16); };
    const r = ch(16), g = ch(8), b = ch(0);
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
  }

  // ------------------------------------------------------------ Punktmatrix (styles.h)
  class Matrix {
    constructor() { this.pitch = 4; this.gx = 0; this.gy = 0; this.ox = 0; this.oy = 0; this.dots = null; this.cnt = null; this.on = 0xFFA61A; this.off = 0x202020; this.bgc = 0; this.bg = 0; this.rows = 1; this.spOn = []; this.spOff = []; }
    // Punktform wie bei der Retro-Uhr: 5x5-Leuchtpunkt mit hellem Kern (styles.h)
    build(fbW, fbH, chars, rows, dot) {
      const cols = chars * 6 - 1, lines = rows > 1 ? 16 : 7;
      this.pitch = Math.max(2, Math.min(Math.trunc((fbW - 2) / cols), Math.trunc((fbH - 4) / lines)));
      const P = this.pitch;
      this.gx = Math.trunc(fbW / P); this.gy = Math.trunc(fbH / P);
      this.ox = Math.trunc((fbW - this.gx * P) / 2); this.oy = Math.trunc((fbH - this.gy * P) / 2);
      this.rows = rows;
      this.dots = new Uint8Array(this.gx * this.gy);
      const SHAPE = [[0, 1, 1, 1, 0], [1, 3, 4, 3, 1], [1, 4, 5, 4, 1], [1, 3, 4, 3, 1], [0, 1, 1, 1, 0]];
      const sz = f32(P * Math.max(30, Math.min(100, dot)) / f32(100)), o = f32((P - sz) / 2);
      this.cnt = new Uint8Array(16 * 16 * 6);
      for (let y = 0; y < P && y < 16; y++)
        for (let x = 0; x < P && x < 16; x++)
          for (let sy = 0; sy < 4; sy++)
            for (let sx = 0; sx < 4; sx++) {
              const u = f32(f32(f32(x + f32((sx + 0.5) / 4)) - o) / sz), v = f32(f32(f32(y + f32((sy + 0.5) / 4)) - o) / sz);
              const l = u >= 0 && u < 1 && v >= 0 && v < 1 ? SHAPE[Math.trunc(v * 5)][Math.trunc(u * 5)] : 2;
              this.cnt[(y * 16 + x) * 6 + l]++;
            }
      this.makeSprites();
    }
    setColors(on, off, bg) { this.on = on; this.off = off; this.bgc = bg; this.bg = blend565(bg, bg, 0); this.makeSprites(); }
    makeSprites() {
      if (!this.cnt) return;
      const LIT = [2, 6, 0, 15, 16, 16], DIM = [1, 3, 0, 10, 13, 16], onC = [], offC = [];
      for (let i = 0; i < 6; i++) { onC.push(mix888(this.bgc, this.on, LIT[i])); offC.push(mix888(this.bgc, this.off, DIM[i])); }
      onC[5] = mix888(this.on, 0xFFFFFF, 5); onC[2] = offC[2] = this.bgc;
      this.spOn = []; this.spOff = [];
      for (let y = 0; y < 16; y++) {
        const ra = new Uint16Array(16), rb = new Uint16Array(16);
        for (let x = 0; x < 16; x++) {
          const a = [0, 0, 0], b = [0, 0, 0];
          for (let l = 0; l < 6; l++) {
            const n = this.cnt[(y * 16 + x) * 6 + l];
            for (let k = 0; k < 3; k++) { const sh = 16 - k * 8; a[k] += n * ((onC[l] >> sh) & 255); b[k] += n * ((offC[l] >> sh) & 255); }
          }
          const ca = (Math.trunc(a[0] / 16) << 16) | (Math.trunc(a[1] / 16) << 8) | Math.trunc(a[2] / 16);
          const cb = (Math.trunc(b[0] / 16) << 16) | (Math.trunc(b[1] / 16) << 8) | Math.trunc(b[2] / 16);
          ra[x] = blend565(ca, ca, 0); rb[x] = blend565(cb, cb, 0);
        }
        this.spOn.push(ra); this.spOff.push(rb);
      }
    }
    rowTop(r) { return this.rows > 1 ? Math.trunc((this.gy - 16) / 2) + r * 9 : Math.trunc((this.gy - 7) / 2); }
    centerCol(n) { return Math.trunc((this.gx - (n * 6 - 1)) / 2); }
    clear() { if (this.dots) this.dots.fill(0); }
    putChar(col, row, c) {
      if (!this.dots || c === ' ') return;
      let k = c.charCodeAt(0);
      if (k >= 97 && k <= 122) k -= 32;
      if (k < 32 || k > 126) return;
      const g = D.matrix[k - 32];
      for (let y = 0; y < 7; y++) {
        const yy = row + y;
        if (yy < 0 || yy >= this.gy) continue;
        for (let x = 0; x < 5; x++) {
          const xx = col + x;
          if (xx >= 0 && xx < this.gx && ((g[y] >> (4 - x)) & 1)) this.dots[yy * this.gx + xx] = 16;
        }
      }
    }
    paint(fb, fbW, fbH) {
      if (!this.dots) return;
      const p = Math.min(this.pitch, 16);
      for (let j = 0; j < this.gy; j++)
        for (let i = 0; i < this.gx; i++) {
          const S = this.dots[j * this.gx + i] ? this.spOn : this.spOff, x0 = this.ox + i * this.pitch, y0 = this.oy + j * this.pitch;
          for (let y = 0; y < p && y0 + y < fbH; y++) {
            const d = (y0 + y) * fbW + x0, sp = S[y];
            for (let x = 0; x < p && x0 + x < fbW; x++) fb[d + x] = sp[x];
          }
        }
    }
  }

  // ------------------------------------------------------------ Klappanzeige (styles.h)
  function bitmapFont(d) {
    const f = { cap: d.cap, bits: Uint8Array.from(atob(d.bits), c => c.charCodeAt(0)), glyphs: {} };
    for (const g of d.glyphs) f.glyphs[g[0]] = { w: g[1], h: g[2], x: g[3], y: g[4], offset: g[5] };
    return f;
  }
  const FLAP = bitmapFont(D.flap), CRT = bitmapFont(D.crt), NEON = bitmapFont(D.neon);
  class Flap {
    constructor() { this.cellW = 0; this.cellH = 0; this.advance = 0; this.bg = 0; this.fugeCol = 0; this.lut = []; this.edge = []; }
    build(h, w, sp) {
      this.cellH = h; this.cellW = w; this.advance = w + sp;
      this.cap = f32(h * f32(0.6));
      this.scale = f32(FLAP.cap / this.cap);
      this.ss = Math.max(2, Math.min(4, Math.ceil(this.scale)));
      this.radius = Math.max(1, Math.round(f32(h * f32(0.07))));
      this.fuge = Math.max(1, Math.round(f32(h / 60)));
    }
    textWidth(n) { return n > 0 ? n * this.cellW + (n - 1) * (this.advance - this.cellW) : 0; }
    setColors(on, card, bg) {
      this.lut = []; this.edge = [];
      for (let s = 0; s <= 8; s++) {
        const L = [], E = [];
        for (let half = 0; half < 2; half++) {
          const c = mix888(0, card, 16 - (8 - s) - half * 2), t = mix888(0, on, 16 - (8 - s));
          const a = new Uint16Array(17), b = new Uint16Array(17);
          for (let i = 0; i <= 16; i++) { a[i] = blend565(c, t, i); b[i] = blend565(bg, c, i); }
          L.push(a); E.push(b);
        }
        this.lut.push(L); this.edge.push(E);
      }
      this.bg = blend565(bg, bg, 0); this.fugeCol = this.bg;
    }
    glyph(c) {
      let k = c.charCodeAt(0);
      if (k >= 97 && k <= 122) k -= 32;
      const g = FLAP.glyphs[k];
      return g && g.w ? g : null;
    }
    corner(x, y) {
      const r = this.radius, W = this.cellW, H = this.cellH;
      const cx = x < r ? r : x >= W - r ? W - r - 1 : -1, cy = y < r ? r : y >= H - r ? H - r - 1 : -1;
      if (cx < 0 || cy < 0) return 16;
      const dx = f32(f32(x + 0.5) - f32(cx + 0.5)), dy = f32(f32(y + 0.5) - f32(cy + 0.5));
      const d = f32(f32(Math.sqrt(f32(f32(dx * dx) + f32(dy * dy)))) - r);
      if (d <= -0.5) return 16;
      if (d >= 0.5) return 0;
      return Math.trunc(f32(f32(0.5 - d) * 16));
    }
    coverage(g, x, sy) {
      const capTop = f32(f32(this.cellH - this.cap) / 2), sc = this.scale;
      const bx = f32(f32(f32(x - f32(this.cellW / 2)) * sc) - g.x), by = f32(f32(f32(sy - capTop) * sc) - g.y);
      if (by + sc < 0 || by >= g.h || bx + sc < 0 || bx >= g.w) return 0;
      let sum = 0;
      const n = this.ss, rowBytes = (g.w + 1) >> 1, bits = FLAP.bits;
      for (let j = 0; j < n; j++) {
        const yy = Math.floor(f32(by + f32(f32((j + 0.5) * sc) / n)));
        if (yy < 0 || yy >= g.h) continue;
        const o = g.offset + yy * rowBytes;
        for (let i = 0; i < n; i++) {
          const xx = Math.floor(f32(bx + f32(f32((i + 0.5) * sc) / n)));
          if (xx < 0 || xx >= g.w) continue;
          const b = bits[o + (xx >> 1)];
          sum += (xx & 1) ? (b & 15) : (b >> 4);
        }
      }
      return Math.min(16, Math.trunc(sum * 16 / (15 * n * n)));
    }
    drawChar(fb, fbW, fbH, x0, y0, c) { this.drawCharFade(fb, fbW, fbH, x0, y0, c, c, 16); }
    drawCharFade(fb, fbW, fbH, x0, y0, from, to, mix) {
      const gf = this.glyph(from), gt = this.glyph(to);
      if (from === to) mix = 16;
      const p = f32(Math.max(0, Math.min(16, mix)) / 16), H = this.cellH, mid = Math.trunc(H / 2);
      for (let y = 0; y < H; y++) {
        const fy = y0 + y;
        if (fy < 0 || fy >= fbH) continue;
        let g = null, sy = y, light = 8;
        if (y < mid) {
          const fh = f32(f32(1 - 2 * p) * mid);
          if (p < 0.5 && y >= mid - fh) { g = gf; sy = f32(mid - f32(f32((mid - y) * mid) / fh)); light = 4 + Math.trunc(f32(4 * f32(1 - 2 * p))); }
          else g = gt;
        } else {
          const fh = f32(f32(2 * p - 1) * (H - mid));
          if (p >= 0.5 && y < mid + fh) { g = gt; sy = f32(mid + f32(f32((y - mid) * (H - mid)) / fh)); light = 4 + Math.trunc(f32(4 * f32(2 * p - 1))); }
          else g = gf;
        }
        const row = Math.trunc(sy), half = row >= mid ? 1 : 0, d = fy * fbW;
        const fuge = row >= mid - Math.trunc(this.fuge / 2) && row < mid - Math.trunc(this.fuge / 2) + this.fuge;
        const lut = this.lut[light][half], edge = this.edge[light][half];
        for (let x = 0; x < this.cellW; x++) {
          const fx = x0 + x;
          if (fx < 0 || fx >= fbW) continue;
          const cov = this.corner(x, row);
          if (!cov) continue;
          if (fuge) { fb[d + fx] = this.fugeCol; continue; }
          fb[d + fx] = cov < 16 ? edge[cov] : lut[g ? this.coverage(g, x, sy) : 0];
        }
      }
    }
  }

  // ------------------------------------------------------------ Neon und Röhrenmonitor (styles.h, GlowRenderer)
  const GLOW_NEON = 0, GLOW_CRT = 1;
  class Glow {
    constructor() { this.cellW = 0; this.cellH = 0; this.advance = 0; this.bg = 0; this.ink = null; }
    build(m, fbW, fbH, h, w, sp) {
      this.mode = m; this.W = fbW; this.H = fbH;
      this.cellH = h; this.cellW = w; this.advance = w + sp;
      this.font = m === GLOW_NEON ? NEON : CRT;
      this.cap = f32(h * f32(0.7));
      this.scale = f32(this.font.cap / this.cap);
      this.ss = Math.max(2, Math.min(4, Math.ceil(this.scale)));
      this.r = Math.max(1, Math.round(f32(this.cap * f32(m === GLOW_NEON ? 0.12 : 0.05))));
      this.ink = new Uint8Array(fbW * fbH); this.tmp = new Uint8Array(fbW * fbH); this.glow = new Uint8Array(fbW * fbH);
      this.sum = -1;
      this.rowK = new Uint16Array(fbH); this.colK = new Uint16Array(fbW);
      const cy = (fbH - 1) ** 3, cx = (fbW - 1) ** 3;
      for (let y = 0; y < fbH; y++) {
        const d = Math.abs(2 * y - (fbH - 1)), k = 256 - Math.trunc(80 * d * d * d / cy);
        this.rowK[y] = y % 3 === 2 ? Math.trunc(k * 13 / 16) : k;
      }
      for (let x = 0; x < fbW; x++) { const d = Math.abs(2 * x - (fbW - 1)); this.colK[x] = 256 - Math.trunc(80 * d * d * d / cx); }
      this.brickH = Math.max(5, Math.trunc(fbH / 12)); this.brickW = Math.trunc(this.brickH * 5 / 2);
    }
    textWidth(n) { return n > 0 ? n * this.cellW + (n - 1) * (this.advance - this.cellW) : 0; }
    setColors(on, bg) {
      this.on = on; this.bgc = bg;
      this.core = mix888(on, 0xFFFFFF, this.mode === GLOW_NEON ? 7 : 4);
      this.mortar = mix888(bg, 0, 8);
      this.bg = blend565(bg, bg, 0);
    }
    clear() { if (this.ink) this.ink.fill(0); }
    glyph(c) {
      let k = c.charCodeAt(0);
      if (k >= 97 && k <= 122) k -= 32;
      const g = this.font.glyphs[k];
      return g && g.w ? g : null;
    }
    coverage(g, x, y) {
      const capTop = f32(f32(this.cellH - this.cap) / 2), sc = this.scale;
      const bx = f32(f32(f32(x - f32(this.cellW / 2)) * sc) - g.x), by = f32(f32(f32(y - capTop) * sc) - g.y);
      if (by + sc < 0 || by >= g.h || bx + sc < 0 || bx >= g.w) return 0;
      let sum = 0;
      const n = this.ss, rowBytes = (g.w + 1) >> 1, bits = this.font.bits;
      for (let j = 0; j < n; j++) {
        const yy = Math.floor(f32(by + f32(f32((j + 0.5) * sc) / n)));
        if (yy < 0 || yy >= g.h) continue;
        const o = g.offset + yy * rowBytes;
        for (let i = 0; i < n; i++) {
          const xx = Math.floor(f32(bx + f32(f32((i + 0.5) * sc) / n)));
          if (xx < 0 || xx >= g.w) continue;
          const b = bits[o + (xx >> 1)];
          sum += (xx & 1) ? (b & 15) : (b >> 4);
        }
      }
      return Math.min(16, Math.trunc(sum * 16 / (15 * n * n)));
    }
    drawCharFade(x0, y0, from, to, mix) {
      if (!this.ink) return;
      const gf = this.glyph(from), gt = this.glyph(to);
      mix = Math.max(0, Math.min(16, mix));
      const mx = Math.trunc(this.cellW / 3), my = Math.trunc(this.cellH / 6), W = this.W;
      for (let y = -my; y < this.cellH + my; y++) {
        const fy = y0 + y;
        if (fy < 0 || fy >= this.H) continue;
        for (let x = -mx; x < this.cellW + mx; x++) {
          const fx = x0 + x;
          if (fx < 0 || fx >= W) continue;
          const a = gf && mix < 16 ? this.coverage(gf, x, y) : 0;
          const b = gt && mix > 0 ? this.coverage(gt, x, y) : 0;
          const v = Math.min(255, a * (16 - mix) + b * mix);
          if (v > this.ink[fy * W + fx]) this.ink[fy * W + fx] = v;
        }
      }
    }
    boxH(src, dst) {
      const r = this.r, n = 2 * r + 1, W = this.W;
      for (let y = 0; y < this.H; y++) {
        const o = y * W;
        let acc = 0;
        for (let x = 0; x < r && x < W; x++) acc += src[o + x];
        for (let x = 0; x < W; x++) {
          if (x + r < W) acc += src[o + x + r];
          dst[o + x] = Math.trunc(acc / n);
          if (x - r >= 0) acc -= src[o + x - r];
        }
      }
    }
    boxV(src, dst) {
      const r = this.r, n = 2 * r + 1, W = this.W, H = this.H;
      for (let x = 0; x < W; x++) {
        let acc = 0;
        for (let y = 0; y < r && y < H; y++) acc += src[y * W + x];
        for (let y = 0; y < H; y++) {
          if (y + r < H) acc += src[(y + r) * W + x];
          dst[y * W + x] = Math.trunc(acc / n);
          if (y - r >= 0) acc -= src[(y - r) * W + x];
        }
      }
    }
    // fb: RGB565 ohne Byte-Tausch (anders als in der Firmware)
    finish(fb) {
      if (!this.ink) return;
      const W = this.W, H = this.H, N = W * H, ink = this.ink, glow = this.glow;
      let s = 0;
      for (let i = 0; i < N; i++) s = (Math.imul(s, 31) + ink[i]) >>> 0;
      if (s !== this.sum) {
        this.sum = s;
        this.boxH(ink, this.tmp); this.boxV(this.tmp, glow);
        this.boxH(glow, this.tmp); this.boxV(this.tmp, glow);
      }
      const neon = this.mode === GLOW_NEON, gain = neon ? 56 : 40;
      const oR = this.on >> 16 & 255, oG = this.on >> 8 & 255, oB = this.on & 255;
      const cR = this.core >> 16 & 255, cG = this.core >> 8 & 255, cB = this.core & 255;
      for (let y = 0; y < H; y++) {
        const mrow = y % this.brickH === 0, shift = (Math.trunc(y / this.brickH) & 1) * Math.trunc(this.brickW / 2);
        for (let x = 0; x < W; x++) {
          const i = y * W + x;
          const base = neon && (mrow || (x + shift) % this.brickW === 0) ? this.mortar : this.bgc;
          const g = Math.min(255, Math.trunc(glow[i] * gain / 16));
          let r = Math.min(255, (base >> 16 & 255) + (oR * g >> 8));
          let gg = Math.min(255, (base >> 8 & 255) + (oG * g >> 8));
          let b = Math.min(255, (base & 255) + (oB * g >> 8));
          const v = ink[i];
          if (v) { r += Math.trunc((cR - r) * v / 255); gg += Math.trunc((cG - gg) * v / 255); b += Math.trunc((cB - b) * v / 255); }
          if (!neon) { const k = this.rowK[y] * this.colK[x] >> 8; r = r * k >> 8; gg = gg * k >> 8; b = b * k >> 8; }
          fb[i] = ((r & 0xF8) << 8) | ((gg & 0xFC) << 3) | (b >> 3);
        }
      }
    }
  }

  // ------------------------------------------------------------ Gerätezustand (Textdisplay.ino)
  const BOARDS = D.boards;
  // ?vorschau: Die Übersichtsseite zeigt die Demo im Auslieferungszustand, eigene gespeicherte Werte bleiben unberührt
  const store = /[?&]vorschau/.test(location.search) ? { getItem: () => null, setItem() {}, removeItem() {} } : localStorage;
  let boardKey = 's2';
  try { const b = store.getItem(SAVE_KEY + 'board'); if (BOARDS[b]) boardKey = b; } catch (e) {}
  const wish = /[?&]board=(\w+)/.exec(location.search);     // ?board=s3: nur für diesen Aufruf, z. B. auf der Übersichtsseite
  if (wish && BOARDS[wish[1]]) boardKey = wish[1];
  let LCD_W, LCD_H, fb, img, cv, cx2d;
  const seg = new Seg16(), mat = new Matrix(), flap = new Flap(), glow = new Glow();
  const segStyle = () => cfg.style <= ST_LCD;
  const glowStyle = () => cfg.style === ST_NEON || cfg.style === ST_CRT;
  const toShown = s => toDisplayText(s, !segStyle());
  let cfg = loadSaved();
  let rowText = ['', ''], rowGapPx = 0, scrollPos = 0;
  let overlayText = '', overlayUntil = 0, countdownSec = 0;
  let hint = '', hintAt = 0;
  let bootAt = performance.now(), poweredAt = 0, offUntil = 0;
  let online = false, onlineAt = 0;                 // mit dem WLAN verbunden, bzw. wann es so weit ist
  const millis = () => Math.floor(performance.now() - bootAt);

  // Sprache des Geräts (Display-Meldungen) wie in der Firmware: leer = noch nicht gewählt = Deutsch
  const L = (de, en) => cfg.lang === 'en' ? en : de;
  function defaults() { return JSON.parse(JSON.stringify(D.defaults)); }
  function loadSaved() {
    let c = defaults();
    try { const s = JSON.parse(store.getItem(SAVE_KEY + 'cfg') || 'null'); if (s && typeof s === 'object') Object.assign(c, s); } catch (e) {}
    return c;
  }
  let saved = JSON.parse(JSON.stringify(cfg));
  function saveConfig() {
    saved = JSON.parse(JSON.stringify(cfg));
    try { store.setItem(SAVE_KEY + 'cfg', JSON.stringify(saved)); } catch (e) {}
  }
  const charsMax = () => BOARDS[boardKey].charsMax;
  function constrain(v, lo, hi) { return Math.max(lo, Math.min(hi, v)); }
  function rng(k) { const r = D.ranges[k]; return [r[0], r[1] === 'CHARS_MAX' ? charsMax() : r[1]]; }
  function clampConfig() {
    cfg.text = upperText(cfg.text); cfg.text2 = upperText(cfg.text2);
    for (const k in D.ranges) { const [lo, hi] = rng(k); cfg[k] = constrain(cfg[k] | 0, lo, hi); }
    for (const k of ['c1', 'c2']) if (!Array.isArray(cfg[k]) || cfg[k].length !== ST_COUNT) cfg[k] = D.defaults[k].slice();
    for (let i = 0; i < ST_COUNT; i++) { cfg.c1[i] = (cfg.c1[i] | 0) & 0xFFFFFF; cfg.c2[i] = cfg.c2[i] < 0 ? -1 : (cfg.c2[i] | 0) & 0xFFFFFF; }
    delete cfg.on; delete cfg.bg;
    cfg.styles = (cfg.styles === undefined ? D.defaults.styles : cfg.styles | 0) & ((1 << ST_COUNT) - 1);
    cfg.styles |= 1 << constrain(cfg.style | 0, 0, ST_COUNT - 1);
    cfg.text = limitBytes(cfg.text, D.maxLen); cfg.text2 = limitBytes(cfg.text2, D.maxLen);
  }
  function ghostColor(on, bg) {
    let r = 0;
    for (let sh = 0; sh <= 16; sh += 8) {
      const b = (bg >> sh) & 0xFF, o = (on >> sh) & 0xFF;
      r |= (b + Math.trunc((o - b) * cfg.ghost / 100)) << sh;
    }
    return r >>> 0;
  }
  // Primär- und Sekundärfarbe (luma, readable, autoSecond, styleColors der Firmware)
  const luma = c => (77 * (c >> 16 & 255) + 151 * (c >> 8 & 255) + 28 * (c & 255)) >> 8;
  function readable(c, back, dist) {
    const away = luma(back) > 127 ? 0 : 0xFFFFFF;
    for (let k = 0; k <= 16; k += 2) { const m = mix888(c, away, k); if (Math.abs(luma(m) - luma(back)) >= dist) return m; }
    return away;
  }
  function autoSecond(st, p) {
    switch (st) {
      case ST_LED: return 0x000000;
      case ST_VFD: return 0x050809;
      case ST_LCD: return luma(p) < 128 ? 0xB4BCA8 : 0x0C100E;
      case ST_MATRIX: return luma(p) < 60 ? 0xB4BCA8 : 0x060606;
      case ST_FLAP: return luma(p) > 125 ? 0x1A1918 : 0xF4F4F0;
      case ST_NEON: return 0x1C1418;
      default: return mix888(0, p, 1);
    }
  }
  const styleColors = st => [cfg.c1[st], cfg.c2[st] < 0 ? autoSecond(st, cfg.c1[st]) : cfg.c2[st]];
  const hexColor = c => '#' + (c & 0xFFFFFF).toString(16).toUpperCase().padStart(6, '0');
  const rowGapFor = h => Math.max(3, Math.round(h * 0.18));
  const cellHeight = () => cfg.style === ST_FLAP ? flap.cellH : glowStyle() ? glow.cellH : seg.cellH;
  function rowY(r) {
    const block = cfg.rows * cellHeight() + (cfg.rows - 1) * rowGapPx;
    return Math.trunc((LCD_H - block) / 2) + r * (cellHeight() + rowGapPx);
  }
  function layoutRows() {
    rowText[0] = toShown(cfg.text);
    rowText[1] = cfg.rows > 1 ? toShown(cfg.text2) : '';
  }
  const noText = () => !rowText[0] && !rowText[1];
  function applyConfig(geometryChanged) {
    clampConfig();
    if (geometryChanged) {
      if (cfg.style === ST_MATRIX) mat.build(LCD_W, LCD_H, cfg.chars, cfg.rows, Math.min(100, 55 + cfg.thick * 5));
      else if (cfg.style === ST_FLAP || glowStyle()) {
        let h = LCD_H - 8;
        const spFor = h => Math.max(2, Math.round(f32(h * f32(0.06))));
        for (; h > 12; h--) {
          const w = Math.trunc(h * cfg.width / 100), fitsH = cfg.rows * h + (cfg.rows - 1) * rowGapFor(h) <= LCD_H - 8;
          if (fitsH && cfg.chars * w + (cfg.chars - 1) * spFor(h) <= LCD_W - 2) break;
        }
        if (cfg.style === ST_FLAP) flap.build(h, Math.trunc(h * cfg.width / 100), spFor(h));
        else glow.build(cfg.style === ST_NEON ? GLOW_NEON : GLOW_CRT, LCD_W, LCD_H, h, Math.trunc(h * cfg.width / 100), spFor(h));
        rowGapPx = cfg.rows > 1 ? rowGapFor(h) : 0;
      } else {
        let g = null;
        for (let h = LCD_H - 8; h >= 12; h--) {
          g = { h: h, w: f32(h * cfg.width / 100), t: Math.max(2, f32(h * cfg.thick / 100)), slant: f32(cfg.slant / 100) };
          const fitsH = cfg.rows * h + (cfg.rows - 1) * rowGapFor(h) <= LCD_H - 8;
          if (fitsH && segTextWidth(g, cfg.chars) <= LCD_W - 2) break;
        }
        seg.mode = cfg.style === ST_VFD ? SEG_VFD : cfg.style === ST_LCD ? SEG_LCD : SEG_LED;
        seg.build(g);
        rowGapPx = cfg.rows > 1 ? rowGapFor(g.h) : 0;
      }
    }
    const [c1, c2] = styleColors(cfg.style);
    if (cfg.style === ST_MATRIX) mat.setColors(c1, ghostColor(c1, c2), c2);
    else if (cfg.style === ST_FLAP) {
      let card = c1;
      for (let k = 1; luma(card) < 40 && k <= 16; k++) card = mix888(c1, 0xFFFFFF, k);
      const ink = cfg.c2[ST_FLAP] < 0 ? autoSecond(ST_FLAP, card) : readable(c2, card, 75);
      flap.setColors(ink, card, 0x0E1014);
    }
    else if (glowStyle()) glow.setColors(c1, c2);
    else seg.setColors(c1, ghostColor(c1, c2), c2);
    const r0 = rowText[0], r1 = rowText[1];
    layoutRows();
    if (r0 !== rowText[0] || r1 !== rowText[1] || geometryChanged) scrollPos = 0;
    look();
  }

  function fadeMix(f) {
    if (f >= 1) return 16;
    if (f <= 0) return 0;
    return Math.trunc(f * f * (3 - 2 * f) * 16 + 0.5);
  }
  function drawRowMatrix(txt, r) {
    const n = txt.length, top = mat.rowTop(r);
    if (n <= cfg.chars) {
      const c0 = mat.centerCol(n);
      for (let i = 0; i < n; i++) mat.putChar(c0 + i * 6, top, txt[i]);
      return;
    }
    const Lc = (n + cfg.gap) * 6, off = Math.trunc((scrollPos * cfg.speed * 6) % Lc), c0 = mat.centerCol(cfg.chars) - off;
    for (let k = 0; k < 2; k++) for (let i = 0; i < n; i++) mat.putChar(c0 + k * Lc + i * 6, top, txt[i]);
  }
  function drawCell(x, y, from, to, mix) {
    if (cfg.style === ST_FLAP) flap.drawCharFade(fb, LCD_W, LCD_H, x, y, from, to, mix);
    else if (glowStyle()) glow.drawCharFade(x, y, from, to, mix);
    else seg.drawCharFade(fb, LCD_W, LCD_H, x, y, segPattern(from), segPattern(to), mix);
  }
  const cellAdvance = () => cfg.style === ST_FLAP ? flap.advance : glowStyle() ? glow.advance : seg.advance;
  const cellsWidth = n => cfg.style === ST_FLAP ? flap.textWidth(n) : glowStyle() ? glow.textWidth(n) : seg.textWidth(n);
  // cursor: Röhrenmonitor, letzte Zeile: blinkender Strich hinter dem Text, wenn er Platz hat
  function drawRow(txt, y0, cursor) {
    const n = txt.length, chars = cfg.chars;
    if (n <= chars) {
      const cur = cursor && cfg.style === ST_CRT && n < chars;
      const x = Math.trunc((LCD_W - cellsWidth(n + (cur ? 1 : 0))) / 2);
      for (let i = 0; i < n; i++) drawCell(x + i * cellAdvance(), y0, txt[i], txt[i], 16);
      if (cur && Math.trunc(millis() / 530) % 2 === 0) drawCell(x + n * cellAdvance(), y0, '_', '_', 16);
      return;
    }
    const L = n + cfg.gap, period = 1 / cfg.speed, pos = scrollPos % (L * period);
    const start = Math.min(L - 1, Math.floor(pos / period));
    const fade = Math.min(cfg.fade / 1000, period * 0.5);
    const mix = fade > 0 ? fadeMix((pos - start * period) / fade) : 16;
    const at = i => { const idx = ((i % L) + L) % L; return idx < n ? txt[idx] : ' '; };
    const x0 = Math.trunc((LCD_W - cellsWidth(chars)) / 2);
    for (let p = 0; p < chars; p++) drawCell(x0 + p * cellAdvance(), y0, at(start + p - 1), at(start + p), mix);
  }
  function networkInfo() {
    let s = L('WLAN ', 'WIFI ') + cfg.apSsid;
    if (cfg.apPass) s += ' PW ' + cfg.apPass;
    s += ' IP ' + AP_IP;
    if (cfg.ssid && online) s += ' ' + cfg.ssid + ' ' + (cfg.host || 'textdisplay') + '-1.local IP ' + STA_IP;
    return s + ' FIRMWARE ' + D.version;
  }
  function showOverlay(text, ms) { overlayText = toShown(text); overlayUntil = millis() + ms; scrollPos = 0; }
  function renderFrame(dt) {
    if (noText() && (!hint || millis() - hintAt > 5000)) {
      const h = toShown(networkInfo());
      if (h !== hint) { hint = h; scrollPos = 0; }
      hintAt = millis();
    }
    const ovl = overlayUntil && millis() < overlayUntil;
    const txt = ovl ? overlayText : (noText() ? hint : rowText[0]);
    if (overlayUntil && millis() >= overlayUntil) { overlayUntil = 0; scrollPos = 0; }
    const matrix = cfg.style === ST_MATRIX;
    fb.fill(matrix ? mat.bg : cfg.style === ST_FLAP ? flap.bg : glowStyle() ? glow.bg : seg.bg);
    if (matrix) mat.clear();
    if (glowStyle()) glow.clear();
    if (countdownSec > 0) {
      const c = String(countdownSec);
      if (matrix) { mat.putChar(mat.centerCol(1), Math.trunc((mat.gy - 7) / 2), c); mat.paint(fb, LCD_W, LCD_H); }
      else {
        drawCell(Math.trunc((LCD_W - cellsWidth(1)) / 2), Math.trunc((LCD_H - cellHeight()) / 2), c, c, 16);
        if (cfg.style === ST_VFD) seg.vfdFinish(fb, LCD_W, LCD_H);
        if (glowStyle()) glow.finish(fb);
      }
      return;
    }
    scrollPos += dt;
    const special = overlayUntil || noText();
    const ip = txt.indexOf(' IP ');
    const row = (t, r) => { if (matrix) drawRowMatrix(t, r < 0 ? 0 : r); else drawRow(t, r < 0 ? Math.trunc((LCD_H - cellHeight()) / 2) : rowY(r), r < 0 || r === cfg.rows - 1); };
    if (cfg.rows > 1 && !special) { for (let r = 0; r < 2; r++) row(rowText[r], r); }
    else if (cfg.rows > 1 && ip > 0) { row(txt.slice(0, ip), 0); row(txt.slice(ip + 1), 1); }   // WLAN-Hinweis zweizeilig
    else row(txt, matrix ? 0 : -1);
    if (matrix) mat.paint(fb, LCD_W, LCD_H);
    if (cfg.style === ST_VFD) seg.vfdFinish(fb, LCD_W, LCD_H);
    if (glowStyle()) glow.finish(fb);
  }

  // ------------------------------------------------------------ BOOT-Taste (pollButton)
  const BT = { CLICK_MAX_MS: 500, DOUBLECLICK_MS: 400, ROTATE_MS: 1000, LONGPRESS_MS: 5000, COUNTDOWN_MS: 3000 };
  for (const k in BT) if (D.defines[k]) BT[k] = D.defines[k];
  const btn = { down: false, pressStart: 0, longFired: false, clicks: 0, firstRelease: 0 };
  function bootPress(down) {
    if (offUntil) return;
    const now = millis();
    if (down === btn.down) return;
    btn.down = down;
    if (down) { btn.pressStart = now; btn.longFired = false; return; }
    countdownSec = 0;
    const held = now - btn.pressStart;
    if (!btn.longFired && held <= BT.CLICK_MAX_MS) {
      btn.clicks++; btn.firstRelease = now;
      if (btn.clicks >= 2) { btn.clicks = 0; onDoubleClick(); }
    } else {
      btn.clicks = 0;
      if (!btn.longFired && held >= BT.ROTATE_MS && held < BT.LONGPRESS_MS - BT.COUNTDOWN_MS) onRotate();
    }
  }
  function pollButton() {
    const now = millis();
    if (btn.down && !btn.longFired) {
      const held = now - btn.pressStart;
      if (held >= BT.LONGPRESS_MS) { btn.longFired = true; countdownSec = 0; btn.clicks = 0; onLongPress(); }
      else if (held >= BT.LONGPRESS_MS - BT.COUNTDOWN_MS) countdownSec = Math.trunc((BT.LONGPRESS_MS - held + 999) / 1000);
    }
    if (btn.clicks === 1 && !btn.down && now - btn.firstRelease > BT.DOUBLECLICK_MS) { btn.clicks = 0; onSingleClick(); }
  }
  // Namen der Stile (Index wie ST_...); Reihenfolge der Geschichte: D.styleOrder (STYLE_ORDER der Firmware)
  const STYLE_NAMES = { de: ['LED', 'VFD', 'LCD', 'Punktmatrix', 'Klappen', 'Neon', 'Röhrenmonitor'], en: ['LED', 'VFD', 'LCD', 'dot matrix', 'split-flap', 'neon', 'CRT monitor'] };
  // "flap,vfd" <-> Bits, nächster eingeschalteter Stil (parseStyles/stylesList/nextStyle der Firmware)
  const parseStyles = l => { const w = String(l).split(/[ ,]+/); let m = 0; STYLE_KEYS.forEach((k, i) => { if (w.includes(k)) m |= 1 << i; }); return m; };
  const stylesList = () => D.styleOrder.filter(st => (cfg.styles >> st) & 1).map(st => STYLE_KEYS[st]).join(',');
  function nextStyle() {
    const i = D.styleOrder.indexOf(cfg.style), n = D.styleOrder.length;
    for (let k = 1; k <= n; k++) { const st = D.styleOrder[(i + k) % n]; if ((cfg.styles >> st) & 1) { cfg.style = st; break; } }
  }
  function onSingleClick() {
    nextStyle();
    const st = cfg.style;
    applyConfig(true); saveConfig(); loadPage();
    log(T('BOOT 1×: Stil ' + STYLE_NAMES.de[st], 'BOOT 1×: style ' + STYLE_NAMES.en[st]));
  }
  function onRotate() { cfg.flip = !cfg.flip; applyConfig(false); saveConfig(); loadPage(); log(T('BOOT 1 s: Anzeige gedreht', 'BOOT 1 s: display rotated')); }
  function onDoubleClick() {
    if (overlayUntil) { overlayUntil = 0; scrollPos = 0; }
    else showOverlay(networkInfo(), 30000);
    log(T('BOOT 2×: WLAN-Info', 'BOOT 2×: Wi-Fi info'));
  }
  function onLongPress() {
    cfg.apPass = ''; saveConfig();
    showOverlay(L('WLAN-Passwort zurueckgesetzt - Hotspot ', 'Wi-Fi password reset - hotspot ') + cfg.apSsid + L(' ohne Passwort', ' without password'), 20000);
    log(T('BOOT 5 s: Hotspot-Passwort gelöscht', 'BOOT 5 s: hotspot password cleared'));
  }

  // ------------------------------------------------------------ Start / Neustart
  // initial: Seite wurde geöffnet, das Gerät läuft schon eine Weile (also schon im WLAN)
  function boot(initial) {
    const b = BOARDS[boardKey];
    LCD_W = b.w; LCD_H = b.h;
    fb = new Uint16Array(LCD_W * LCD_H);
    cv.width = LCD_W; cv.height = LCD_H;
    img = cx2d.createImageData(LCD_W, LCD_H);
    cfg = JSON.parse(JSON.stringify(saved));    // nicht gespeicherte Vorschau geht beim Neustart verloren
    overlayUntil = 0; countdownSec = 0; hint = ''; scrollPos = 0; rowText = ['', ''];
    Object.assign(btn, { down: false, clicks: 0, longFired: false });
    bootAt = performance.now();
    online = false;
    onlineAt = cfg.ssid ? (initial ? 1 : millis() + 2500) : 0;
    applyConfig(true);
  }
  function restart(delay) {
    offUntil = performance.now() + delay + 1200;
    setTimeout(() => { boot(); }, delay + 1200);
    dark(true);
  }
  function dark(on) { cv.style.visibility = on ? 'hidden' : ''; }

  // ------------------------------------------------------------ Bild ausgeben
  function look() {
    if (!cv) return;
    cv.style.transform = cfg.flip === D.defaults.flip ? '' : 'rotate(180deg)';
    cv.style.filter = 'brightness(' + (cfg.bright / 100) + ')';
  }
  function push() {
    const p = img.data;
    for (let i = 0, j = 0; i < fb.length; i++, j += 4) {
      const c = fb[i], r = c >> 11, g = (c >> 5) & 63, b = c & 31;
      p[j] = (r << 3) | (r >> 2); p[j + 1] = (g << 2) | (g >> 4); p[j + 2] = (b << 3) | (b >> 2); p[j + 3] = 255;
    }
    cx2d.putImageData(img, 0, 0);
  }
  let last = 0;
  function frame(ts) {
    const dt = last ? Math.min(0.25, (ts - last) / 1000) : 0;
    last = ts;
    if (offUntil && ts >= offUntil) { offUntil = 0; dark(false); }
    if (!offUntil) {
      if (onlineAt && millis() >= onlineAt) { onlineAt = 0; online = true; hint = ''; }
      pollButton();
      renderFrame(dt);
      push();
    }
    requestAnimationFrame(frame);
  }

  // ------------------------------------------------------------ Schnittstellen (/api/…)
  const toInt = v => { const n = parseInt(v, 10); return isNaN(n) ? 0 : n; };
  const parseColor = s => (parseInt(String(s).trim().replace(/^#/, ''), 16) || 0) & 0xFFFFFF;
  const reply = (status, body, type) => new Response(body, { status: status, headers: { 'Content-Type': type || 'text/plain' } });
  function getConfig() {
    const b = BOARDS[boardKey];
    return JSON.stringify({
      text: cfg.text, text2: cfg.text2, style: STYLE_KEYS[cfg.style] || 'led', styles: stylesList(),
      c1: hexColor(cfg.c1[cfg.style]), c2: cfg.c2[cfg.style] < 0 ? 'auto' : hexColor(cfg.c2[cfg.style]), on: styleColors(cfg.style)[0], bg: styleColors(cfg.style)[1], ghost: cfg.ghost, chars: cfg.chars, charsmax: b.charsMax, rows: cfg.rows,
      width: cfg.width, thick: cfg.thick, slant: cfg.slant, bright: cfg.bright, speed: cfg.speed, gap: cfg.gap, fade: cfg.fade,
      flip: cfg.flip, board: b.name,
      apssid: cfg.apSsid, apopen: !cfg.apPass, apip: AP_IP, lang: cfg.lang || '', staip: cfg.ssid && online ? STA_IP : ''
    });
  }
  const NUM = ['ghost', 'chars', 'rows', 'width', 'thick', 'slant', 'bright', 'speed', 'gap', 'fade'];
  function postConfig(a) {
    const o = { chars: cfg.chars, rows: cfg.rows, width: cfg.width, thick: cfg.thick, slant: cfg.slant, style: cfg.style };
    if (a.has('style') && STYLE_KEYS.includes(a.get('style'))) { cfg.style = STYLE_KEYS.indexOf(a.get('style')); cfg.styles |= 1 << cfg.style; }
    if (a.has('styles')) { const m = parseStyles(a.get('styles')); if (m) { cfg.styles = m; if (!((m >> cfg.style) & 1)) nextStyle(); } }
    if (a.has('text')) cfg.text = a.get('text');
    if (a.has('text2')) cfg.text2 = a.get('text2');
    const a1 = a.get('c1') || a.get('on') || '', a2 = a.get('c2') || a.get('bg') || '';
    if (a1) cfg.c1[cfg.style] = parseColor(a1);
    if (a2) cfg.c2[cfg.style] = a2 === 'auto' ? -1 : parseColor(a2);
    for (const k of NUM) if (a.has(k)) cfg[k] = toInt(a.get(k));
    if (a.has('flip')) cfg.flip = a.get('flip') === '1';
    clampConfig();
    const geo = Object.keys(o).some(k => o[k] !== cfg[k]);
    applyConfig(geo);
    if (!a.has('live')) saveConfig();   // Meldung zeigt die Einstellungsseite selbst
    return reply(200, 'OK');
  }
  function postDefaults() {
    const d = defaults();
    for (const k of ['text', 'text2', 'ssid', 'nets', 'host', 'apSsid', 'apPass', 'lang']) d[k] = cfg[k];
    cfg = d; applyConfig(true); saveConfig();
    log(T('Darstellung auf Standard zurückgesetzt', 'Look reset to defaults'));
    return reply(200, 'OK');
  }
  // WLAN: gespeicherte Netze, Name im Netz und Hotspot wie in der Firmware, verbunden wird nur scheinbar
  const nets = () => Array.isArray(cfg.nets) ? cfg.nets : (cfg.nets = cfg.ssid ? [cfg.ssid] : []);
  const code = c => reply(200, JSON.stringify({ r: c }), 'application/json');
  let scanAt = 0;
  const FOUND = [['FRITZ!Box Demo', -52, 0], ['Werkstatt', -67, 0], ['Gast', -74, 1]];
  function getStatus() {
    const on = nets().length > 0, host = cfg.host || 'textdisplay';
    return JSON.stringify({ base: host, host: host + '-1', boards: [], online: +on, ssid: cfg.ssid, ip: on ? STA_IP : '', rssi: on ? -52 : 0, nets: nets(),
      board: BOARDS[boardKey].name, v: 'Demo', apssid: cfg.apSsid, apip: AP_IP, heap: 176, up: Math.floor(millis() / 1000) });
  }
  function scan(poll) {
    if (!poll) scanAt = Date.now();
    return Date.now() - scanAt < 1200 ? '{"running":1}' : JSON.stringify({ running: 0, networks: FOUND.map(f => ({ ssid: f[0], rssi: f[1], open: f[2] })) });
  }
  function postWifi(a) {
    const n = (a.get('ssid') || '').trim(), pw = a.get('pw') || '';
    if (!n || n.length > 32 || (pw && (pw.length < 8 || pw.length > 63))) return code('invalid');
    if (!nets().includes(n)) { if (nets().length >= 8) return code('full'); nets().push(n); }
    cfg.ssid = n; saveConfig();
    onlineAt = millis() + 2500;
    log(T('WLAN gespeichert, verbinde', 'Wi-Fi saved, connecting'));
    return code('ok');
  }
  function deleteWifi(a) {
    cfg.nets = nets().filter(n => n !== a.get('ssid')); cfg.ssid = cfg.nets[0] || ''; saveConfig();
    return code('ok');
  }
  function postHost(a) {
    if (!/^[a-z0-9]([a-z0-9-]{0,30}[a-z0-9])?$/i.test(a.get('name') || '')) return code('badname');
    cfg.host = a.get('name').toLowerCase(); saveConfig();
    return code('ok');
  }
  function postHotspot(a) {
    const n = (a.get('apssid') || '').trim(), pw = a.get('appass') || '', open = a.get('apopen') === '1';
    if (!n || n.length > 32) return code('invalid');
    if (!open && pw && (pw.length < 8 || pw.length > 63)) return code('pw_short');
    if (!open && !pw && !cfg.apPass) return code('pw_missing');
    cfg.apSsid = n; if (open) cfg.apPass = ''; else if (pw) cfg.apPass = pw;
    saveConfig();
    log(T('Hotspot gespeichert', 'Hotspot saved'));
    return code('ok');
  }
  function postLang(a) {
    const l = a.get('lang');
    if (l !== 'de' && l !== 'en') return reply(400, 'lang');
    // wie die Firmware: nur die Sprache speichern, ungespeicherte Vorschau bleibt ungespeichert
    cfg.lang = l; saved.lang = l;
    try { store.setItem(SAVE_KEY + 'cfg', JSON.stringify(saved)); } catch (e) {}
    return reply(200, 'OK');
  }
  // Wird von der Einstellungsseite im Rahmen aufgerufen (statt fetch)
  function api(url, opt) {
    opt = opt || {};
    const method = (opt.method || 'GET').toUpperCase(), path = String(url).replace(/^https?:\/\/[^/]+/, '').split('?')[0];
    const a = new URLSearchParams(opt.body ? String(opt.body) : '');
    return new Promise((resolve, reject) => {
      setTimeout(() => {
        if (offUntil) { reject(new TypeError('Failed to fetch')); return; }   // Gerät startet gerade neu
        if (path === '/api/config' && method === 'GET') resolve(reply(200, getConfig(), 'application/json'));
        else if (path === '/api/config' && method === 'POST') resolve(postConfig(a));
        else if (path === '/api/defaults' && method === 'POST') resolve(postDefaults());
        else if (path === '/api/status') resolve(reply(200, getStatus(), 'application/json'));
        else if (path === '/api/log') resolve(reply(200, lines.join('\n') + '\n'));
        else if (path === '/api/restart') { restart(800); resolve(code('ok')); }
        else if (path === '/api/reset') {
          try { store.removeItem(SAVE_KEY + 'cfg'); } catch (e) {}
          saved = defaults(); clampSaved(); restart(800); setTimeout(loadPage, 2600); resolve(code('ok'));
        }
        else if (path === '/api/scan') resolve(reply(200, scan(/\?poll/.test(url)), 'application/json'));
        else if (path === '/api/wifi' && method === 'POST') resolve(postWifi(a));
        else if (path === '/api/wifi/delete' && method === 'POST') resolve(deleteWifi(a));
        else if (path === '/api/host' && method === 'POST') resolve(postHost(a));
        else if (path === '/api/hotspot' && method === 'POST') resolve(postHotspot(a));
        else if (path === '/api/lang' && method === 'POST') resolve(postLang(a));
        else resolve(reply(404, 'Nicht gefunden'));
      }, 40 + Math.random() * 60);
    });
  }

  // ------------------------------------------------------------ Seite
  const $ = id => document.getElementById(id);
  const T = (de, en) => document.documentElement.lang === 'en' ? en : de;
  const lines = ['+0 s  Textdisplay (Demo)'];         // für den Abschnitt Protokoll
  function log(msg) {
    lines.push('+' + Math.floor(millis() / 1000) + ' s  ' + msg); if (lines.length > 40) lines.shift();
    const el = $('evt');
    if (!el) return;
    el.textContent = msg;
    el.classList.remove('show'); void el.offsetWidth; el.classList.add('show');
  }
  // Werte der Einstellungsseite neu holen (wie neu öffnen): load() der Seite aus webpage.h
  function loadPage() { if (typeof window.load === 'function') window.load(); }
  function setBoard(k, initial) {
    boardKey = k;
    if (!initial) { try { store.setItem(SAVE_KEY + 'board', k); } catch (e) {} }
    $('boardBtn').innerHTML = boardItem(k);
    document.querySelectorAll('#boardList li').forEach(li => li.setAttribute('aria-selected', li.dataset.v === k ? 'true' : 'false'));
    document.documentElement.dataset.board = k;
    clampSaved();
    boot(initial);
    if (initial && cfg.ssid) { onlineAt = 0; online = true; }
    if (!initial) loadPage();   // beim Öffnen holt sich die Seite ihre Werte selbst
  }
  // Zweizeiliger Eintrag: Board-Name, darunter Auflösung und Zeichen je Zeile
  function boardItem(k) {
    const B = BOARDS[k], px = B.w + ' × ' + B.h;
    return '<span class="ddn">' + B.name + '</span><span class="ddi"><span data-l="de">' + px + ' Pixel, bis zu ' + B.charsMax +
      ' Zeichen je Zeile' + '</span><span data-l="en">' + px + ' pixels, up to ' + B.charsMax +
      ' characters per row' + '</span></span>';
  }
  // Auswahlliste (listbox) statt <select>: dort kann ein Eintrag nur einzeilig sein
  function boardDropdown() {
    const btn = $('boardBtn'), list = $('boardList'), keys = Object.keys(BOARDS);
    keys.forEach(k => {
      const li = document.createElement('li');
      li.id = 'board_' + k; li.dataset.v = k; li.setAttribute('role', 'option'); li.innerHTML = boardItem(k);
      li.addEventListener('click', () => pick(k));
      list.appendChild(li);
    });
    let act = 0;
    const items = () => [...list.children];
    function mark(i) {
      act = (i + keys.length) % keys.length;
      items().forEach((li, j) => li.classList.toggle('hi', j === act));
      list.setAttribute('aria-activedescendant', items()[act].id);
    }
    function open(o) {
      list.hidden = !o; btn.setAttribute('aria-expanded', o);
      if (o) { mark(Math.max(0, keys.indexOf(boardKey))); list.focus(); }
    }
    function pick(k) { open(false); btn.focus(); if (k !== boardKey) setBoard(k); }
    btn.addEventListener('click', () => open(list.hidden));
    btn.addEventListener('keydown', e => { if (e.key === 'ArrowDown' || e.key === 'ArrowUp') { e.preventDefault(); open(true); } });
    list.addEventListener('keydown', e => {
      if (e.key === 'ArrowDown' || e.key === 'ArrowUp') { e.preventDefault(); mark(act + (e.key === 'ArrowDown' ? 1 : -1)); }
      else if (e.key === 'Home' || e.key === 'End') { e.preventDefault(); mark(e.key === 'Home' ? 0 : keys.length - 1); }
      else if (e.key === 'Enter' || e.key === ' ') { e.preventDefault(); pick(keys[act]); }
      else if (e.key === 'Escape') { e.preventDefault(); open(false); btn.focus(); }
      else if (e.key === 'Tab') open(false);
    });
    document.addEventListener('pointerdown', e => { if (!list.hidden && !$('boardDd').contains(e.target)) open(false); });
  }
  function clampSaved() {
    const [lo, hi] = rng('chars');
    saved.chars = constrain(saved.chars, lo, hi);
  }

  window.TD = { api: api };
  document.addEventListener('DOMContentLoaded', () => {
    cv = $('lcd'); cx2d = cv.getContext('2d');
    // Board-Auswahl aus den Board-Daten der Firmware (weitere Boards kommen so von selbst dazu)
    boardDropdown();
    const bb = $('bootBtn');
    const up = e => { if (e) e.preventDefault(); bootPress(false); bb.classList.remove('down'); };
    bb.addEventListener('pointerdown', e => { e.preventDefault(); bb.setPointerCapture && bb.setPointerCapture(e.pointerId); bootPress(true); bb.classList.add('down'); });
    bb.addEventListener('pointerup', up); bb.addEventListener('pointercancel', up);
    bb.addEventListener('keydown', e => { if ((e.key === ' ' || e.key === 'Enter') && !e.repeat) { e.preventDefault(); bootPress(true); bb.classList.add('down'); } });
    bb.addEventListener('keyup', e => { if (e.key === ' ' || e.key === 'Enter') up(e); });
    bb.addEventListener('contextmenu', e => e.preventDefault());
    $('rstBtn').addEventListener('click', () => { log(T('RESET: Neustart', 'RESET: restart')); restart(0); });
    $('wipeBtn').addEventListener('click', () => {
      if (!confirm(T('Demo zurücksetzen? Alle hier gespeicherten Einstellungen werden gelöscht.', 'Reset the demo? All settings saved here are deleted.'))) return;
      try { store.removeItem(SAVE_KEY + 'cfg'); } catch (e) {}
      saved = defaults(); clampSaved(); boot(); loadPage();
    });
    setBoard(boardKey, true);
    requestAnimationFrame(frame);
  });
})();
