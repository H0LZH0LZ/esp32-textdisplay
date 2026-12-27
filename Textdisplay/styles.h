// Stile neben den Segmenten (seg16.h): Punktmatrix und Klappanzeige.
// Beide rechnen in ganzen Pixeln und zeichnen in denselben Bildspeicher (RGB565, Byte-getauscht).
#pragma once
#include <Arduino.h>
#include "seg16.h"
#include "matrix5x7.h"
#include "flapfont.h"
#include "crtfont.h"
#include "neonfont.h"

// ---------------------------------------------------------------- Punktmatrix
// Die ganze Flaeche ist ein Raster aus runden Leuchtpunkten; unbeleuchtete Punkte glimmen schwach.
// Jedes Zeichen ist 5x7 Punkte gross, dazu eine Spalte Abstand. Lauftext wandert spaltenweise.
class MatrixRenderer {
public:
  int pitch = 4;              // Abstand der Punkte in Pixel
  int gx = 0, gy = 0;         // Punkte waagerecht und senkrecht
  int ox = 0, oy = 0;         // linke obere Ecke des Rasters

  ~MatrixRenderer() { free(dots_); free(cnt_); free(spOn_); }

  // Punktgroesse dot in % des Abstands; Raster so gross, dass chars Zeichen und rows Zeilen passen.
  // Form der Punkte wie bei der Retro-Uhr: 5x5-Leuchtpunkt mit hellem Kern, auf die Pixel verkleinert.
  bool build(int fbW, int fbH, int chars, int rows, int dot) {
    int cols = chars * 6 - 1, lines = rows > 1 ? 16 : 7;
    pitch = max(2, min((fbW - 2) / cols, (fbH - 4) / lines));
    gx = fbW / pitch; gy = fbH / pitch;
    ox = (fbW - gx * pitch) / 2; oy = (fbH - gy * pitch) / 2;
    rows_ = rows;
    free(dots_);
    dots_ = (uint8_t *)calloc(gx * gy, 1);
    static const uint8_t SHAPE[5][5] = {{0, 1, 1, 1, 0}, {1, 3, 4, 3, 1}, {1, 4, 5, 4, 1}, {1, 3, 4, 3, 1}, {0, 1, 1, 1, 0}};
    float sz = pitch * constrain(dot, 30, 100) / 100.0f, o = (pitch - sz) / 2;
    p_ = min(pitch, 16);
    free(cnt_); free(spOn_);
    cnt_ = (uint8_t (*)[6])calloc(p_ * p_, 6);
    spOn_ = (uint16_t *)malloc(p_ * p_ * 2 * sizeof(uint16_t));       // dahinter die Punkte im Aus
    if (!cnt_ || !spOn_) return false;
    for (int y = 0; y < p_; y++)
      for (int x = 0; x < p_; x++)
        for (int sy = 0; sy < 4; sy++)
          for (int sx = 0; sx < 4; sx++) {
            float u = (x + (sx + 0.5f) / 4 - o) / sz, v = (y + (sy + 0.5f) / 4 - o) / sz;
            if (u >= 0 && u < 1 && v >= 0 && v < 1) cnt_[y * p_ + x][SHAPE[(int)(v * 5)][(int)(u * 5)]]++;
            else cnt_[y * p_ + x][2]++;                      // Stufe 2: Hintergrund
          }
    makeSprites();
    return dots_ != nullptr;
  }

  void setColors(uint32_t on, uint32_t off, uint32_t bg) {
    on_ = on; off_ = off; bgc_ = bg;
    bg_ = blend565(bg, bg, 0);
    makeSprites();
  }
  uint16_t background() const { return bg_; }

  // oberste Punktzeile von Textzeile r (0 oder 1)
  int rowTop(int r) const { return rows_ > 1 ? (gy - 16) / 2 + r * 9 : (gy - 7) / 2; }
  // linke Punktspalte, damit n Zeichen mittig stehen
  int centerCol(int n) const { return (gx - (n * 6 - 1)) / 2; }

  void clear() { if (dots_) memset(dots_, 0, gx * gy); }

  // Zeichen c mit linker oberer Ecke (Spalte col, Zeile row) setzen; Teile ausserhalb fallen weg
  void putChar(int col, int row, char c) {
    if (!dots_ || c == ' ') return;
    if (c >= 'a' && c <= 'z') c -= 32;
    if (c < 32 || c > 126) return;
    const uint8_t *g = MATRIX_FONT[c - 32];
    for (int y = 0; y < 7; y++) {
      int yy = row + y;
      if (yy < 0 || yy >= gy) continue;
      for (int x = 0; x < 5; x++) {
        int xx = col + x;
        if (xx >= 0 && xx < gx && (g[y] >> (4 - x) & 1)) dots_[yy * gx + xx] = 16;
      }
    }
  }

  // Alle Punkte zeichnen (Hintergrund muss schon gefuellt sein)
  void paint(uint16_t *fb, int fbW, int fbH) const {
    if (!dots_ || !spOn_) return;
    int p = p_;
    for (int j = 0; j < gy; j++)
      for (int i = 0; i < gx; i++) {
        const uint16_t *sp = spOn_ + (dots_[j * gx + i] ? 0 : p * p);
        int x0 = ox + i * pitch, y0 = oy + j * pitch;
        for (int y = 0; y < p && y0 + y < fbH; y++) {
          uint16_t *d = fb + (y0 + y) * fbW + x0;
          for (int x = 0; x < p && x0 + x < fbW; x++) d[x] = sp[y * p + x];
        }
      }
  }

private:
  uint8_t *dots_ = nullptr;
  uint8_t (*cnt_)[6] = nullptr;             // je Pixel: Abtastungen je Helligkeitsstufe der Punktform
  uint16_t *spOn_ = nullptr, bg_ = 0;        // Punkt an, dahinter Punkt aus (je p_ x p_ Pixel)
  int p_ = 0;
  uint32_t on_ = 0xFFA61A, off_ = 0x202020, bgc_ = 0;
  int rows_ = 1;

  // Farben der Stufen wie bei der Retro-Uhr: an vom Rand zur Mitte heller, Kern weisslich;
  // aus nur ein schwacher Schimmer (off = Farbe in der Mitte des ausgeschalteten Punkts)
  void makeSprites() {
    static const uint8_t LIT[6] = {2, 6, 0, 15, 16, 16}, DIM[6] = {1, 3, 0, 10, 13, 16};   // in 16teln
    uint32_t onC[6], offC[6];
    for (int i = 0; i < 6; i++) { onC[i] = mix888(bgc_, on_, LIT[i]); offC[i] = mix888(bgc_, off_, DIM[i]); }
    onC[5] = mix888(on_, 0xFFFFFF, 5);
    onC[2] = offC[2] = bgc_;
    if (!cnt_ || !spOn_) return;
    for (int i = 0; i < p_ * p_; i++) {
        int a[3] = {0, 0, 0}, b[3] = {0, 0, 0};
        for (int l = 0; l < 6; l++) {
          int n = cnt_[i][l];
          for (int k = 0; k < 3; k++) {
            int sh = 16 - k * 8;
            a[k] += n * (onC[l] >> sh & 255); b[k] += n * (offC[l] >> sh & 255);
          }
        }
        uint32_t ca = (uint32_t)(a[0] / 16) << 16 | (a[1] / 16) << 8 | (a[2] / 16);
        uint32_t cb = (uint32_t)(b[0] / 16) << 16 | (b[1] / 16) << 8 | (b[2] / 16);
        spOn_[i] = blend565(ca, ca, 0); spOn_[p_ * p_ + i] = blend565(cb, cb, 0);
    }
  }
};

// ---------------------------------------------------------------- Klappanzeige
// Je Zeichen eine dunkle Klappe mit Trennfuge in der Mitte, darauf das Zeichen in der Leuchtfarbe.
// Beim Wechsel faellt die obere Haelfte nach unten: erst zeigt sie das alte Zeichen und wird
// flacher, dann klappt die untere Haelfte mit dem neuen Zeichen herunter.
class FlapRenderer {
public:
  int cellW = 0, cellH = 0, advance = 0;

  // h: Hoehe der Klappe, w: Breite, sp: Abstand zwischen den Klappen
  void build(int h, int w, int sp) {
    cellH = h; cellW = w; advance = w + sp;
    cap_ = h * 0.6f;
    scale_ = FLAP_CAP / cap_;                                // Bezugspixel je Bildpixel
    ss_ = constrain((int)ceilf(scale_), 2, 4);              // Abtastungen je Achse
    radius_ = max(1, (int)lroundf(h * 0.07f));
    fuge_ = max(1, (int)lroundf(h / 60.0f));               // Trennfuge zwischen oberer und unterer Haelfte
  }
  int textWidth(int n) const { return n > 0 ? n * cellW + (n - 1) * (advance - cellW) : 0; }

  // on: Zeichenfarbe, card: Klappe, bg: Hintergrund
  void setColors(uint32_t on, uint32_t card, uint32_t bg) {
    for (int s = 0; s <= 8; s++) {                           // s: Licht auf der Klappe (8 = voll)
      for (int half = 0; half < 2; half++) {
        uint32_t c = mix888(0, card, 16 - (8 - s) - half * 2); // untere Haelfte etwas dunkler
        uint32_t t = mix888(0, on, 16 - (8 - s));
        for (int i = 0; i <= 16; i++) lut_[s][half][i] = blend565(c, t, i);
        for (int i = 0; i <= 16; i++) edge_[s][half][i] = blend565(bg, c, i);
      }
    }
    bg_ = blend565(bg, bg, 0);
    fugeCol_ = blend565(bg, bg, 0);
  }
  uint16_t background() const { return bg_; }

  void drawChar(uint16_t *fb, int fbW, int fbH, int x0, int y0, char c) const {
    drawCharFade(fb, fbW, fbH, x0, y0, c, c, 16);
  }

  void drawCharFade(uint16_t *fb, int fbW, int fbH, int x0, int y0, char from, char to, int mix) const {
    const FlapGlyph *gf = glyph(from), *gt = glyph(to);
    if (from == to) mix = 16;
    float p = constrain(mix, 0, 16) / 16.0f;
    int mid = cellH / 2;
    for (int y = 0; y < cellH; y++) {
      int fy = y0 + y;
      if (fy < 0 || fy >= fbH) continue;
      // welches Zeichen, welche Zeile der Klappe und wie viel Licht
      const FlapGlyph *g = nullptr;
      float sy = y;
      int light = 8;
      if (y < mid) {
        float fh = (1 - 2 * p) * mid;                         // Hoehe der fallenden oberen Klappe
        if (p < 0.5f && y >= mid - fh) { g = gf; sy = mid - (mid - y) * mid / fh; light = 4 + (int)(4 * (1 - 2 * p)); }
        else g = gt;
      } else {
        float fh = (2 * p - 1) * (cellH - mid);               // untere Klappe kommt herunter
        if (p >= 0.5f && y < mid + fh) { g = gt; sy = mid + (y - mid) * (cellH - mid) / fh; light = 4 + (int)(4 * (2 * p - 1)); }
        else g = gf;
      }
      int row = (int)sy;
      int half = row >= mid ? 1 : 0;
      uint16_t *d = fb + fy * fbW;
      bool fuge = row >= mid - fuge_ / 2 && row < mid - fuge_ / 2 + fuge_;
      for (int x = 0; x < cellW; x++) {
        int fx = x0 + x;
        if (fx < 0 || fx >= fbW) continue;
        int cov = corner(x, row);                              // runde Ecken
        if (!cov) continue;
        if (fuge) { d[fx] = fugeCol_; continue; }
        int ink = g ? coverage(g, x, sy) : 0;
        d[fx] = cov < 16 ? edge_[light][half][cov] : lut_[light][half][ink];
      }
    }
  }

private:
  float cap_ = 40, scale_ = 1;
  int ss_ = 2, radius_ = 2, fuge_ = 1;
  uint16_t lut_[9][2][17], edge_[9][2][17], bg_ = 0, fugeCol_ = 0;

  static const FlapGlyph *glyph(char c) {
    if (c >= 'a' && c <= 'z') c -= 32;
    for (int i = 0; i < FLAP_COUNT; i++)
      if (FLAP_GLYPHS[i].code == (uint8_t)c) return FLAP_GLYPHS[i].w ? &FLAP_GLYPHS[i] : nullptr;
    return nullptr;
  }

  // Abdeckung der Klappe an (x, y): 16 innen, an den runden Ecken weniger
  int corner(int x, int y) const {
    int r = radius_;
    int cx = x < r ? r : x >= cellW - r ? cellW - r - 1 : -1;
    int cy = y < r ? r : y >= cellH - r ? cellH - r - 1 : -1;
    if (cx < 0 || cy < 0) return 16;
    float dx = x + 0.5f - (cx + 0.5f), dy = y + 0.5f - (cy + 0.5f);
    float d = sqrtf(dx * dx + dy * dy) - r;
    if (d <= -0.5f) return 16;
    if (d >= 0.5f) return 0;
    return (int)((0.5f - d) * 16);
  }

  // Deckung des Zeichens am Bildpunkt (x, Zeile sy der Klappe): Mittelwert von ss x ss Abtastungen
  int coverage(const FlapGlyph *g, int x, float sy) const {
    float capTop = (cellH - cap_) / 2;
    float bx = (x - cellW / 2.0f) * scale_ - g->x, by = (sy - capTop) * scale_ - g->y;
    if (by + scale_ < 0 || by >= g->h || bx + scale_ < 0 || bx >= g->w) return 0;
    int sum = 0, n = ss_;
    for (int j = 0; j < n; j++) {
      int yy = (int)floorf(by + (j + 0.5f) * scale_ / n);
      if (yy < 0 || yy >= g->h) continue;
      const uint8_t *rowp = FLAP_BITS + g->offset + yy * ((g->w + 1) / 2);
      for (int i = 0; i < n; i++) {
        int xx = (int)floorf(bx + (i + 0.5f) * scale_ / n);
        if (xx < 0 || xx >= g->w) continue;
        uint8_t b = pgm_read_byte(rowp + xx / 2);
        sum += (xx & 1) ? (b & 15) : (b >> 4);
      }
    }
    return min(16, sum * 16 / (15 * n * n));
  }
};

// ---------------------------------------------------------------- Neon und Roehrenmonitor
// Beide leuchten mit Schein: Die Zeichen kommen als Helligkeit 0..255 in ein Bild so gross wie
// das Display, daraus entsteht mit zweimal waagerechter und senkrechter Kastenunschaerfe der
// Leuchtschein. Neon: Roehren aus gleich dicken Linien vor einer Ziegelwand. Roehrenmonitor:
// Festbreitenschrift mit Bildzeilen und zum Rand hin dunkler. Ueberblenden = Nachleuchten.
enum GlowMode { GLOW_NEON, GLOW_CRT };

class GlowRenderer {
public:
  int cellW = 0, cellH = 0, advance = 0;

  ~GlowRenderer() { free(ink_); free(rowK_); }

  // h: Hoehe des Zeichenfelds, w: Breite, sp: Abstand zwischen den Feldern
  bool build(GlowMode m, int fbW, int fbH, int h, int w, int sp) {
    mode_ = m; W_ = fbW; H_ = fbH;
    cellH = h; cellW = w; advance = w + sp;
    bits_ = m == GLOW_NEON ? NEON_BITS : CRT_BITS;
    glyphs_ = m == GLOW_NEON ? NEON_GLYPHS : CRT_GLYPHS;
    count_ = m == GLOW_NEON ? NEON_COUNT : CRT_COUNT;
    cap_ = h * 0.7f;
    scale_ = (m == GLOW_NEON ? NEON_CAP : CRT_CAP) / cap_;   // Bezugspixel je Bildpixel
    ss_ = constrain((int)ceilf(scale_), 2, 4);
    r_ = max(1, (int)lroundf(cap_ * (m == GLOW_NEON ? 0.12f : 0.05f)));   // Reichweite des Scheins
    free(ink_); free(rowK_);
    ink_ = (uint8_t *)malloc(fbW * fbH * 3);                // Zeichen, Zwischenschritt, Schein
    rowK_ = (uint16_t *)malloc((fbW + fbH) * sizeof(uint16_t));
    if (!ink_ || !rowK_) return false;
    tmp_ = ink_ + fbW * fbH; glow_ = tmp_ + fbW * fbH;
    memset(ink_, 0, fbW * fbH * 3);
    sum_ = 0xFFFFFFFF;
    colK_ = rowK_ + fbH;
    // Roehrenmonitor: jede dritte Bildzeile etwas dunkler, zum Rand hin dunkler
    int scan = 3;
    int64_t cx = (int64_t)(fbW - 1) * (fbW - 1) * (fbW - 1), cy = (int64_t)(fbH - 1) * (fbH - 1) * (fbH - 1);
    for (int y = 0; y < fbH; y++) {
      int64_t d = abs(2 * y - (fbH - 1));
      int k = 256 - (int)(80 * d * d * d / cy);
      rowK_[y] = (uint16_t)(y % scan == scan - 1 ? k * 13 / 16 : k);
    }
    for (int x = 0; x < fbW; x++) {
      int64_t d = abs(2 * x - (fbW - 1));
      colK_[x] = (uint16_t)(256 - (int)(80 * d * d * d / cx));
    }
    brickH_ = max(5, fbH / 12);                              // Neon: Ziegelwand
    brickW_ = brickH_ * 5 / 2;
    return true;
  }
  int textWidth(int n) const { return n > 0 ? n * cellW + (n - 1) * (advance - cellW) : 0; }

  void setColors(uint32_t on, uint32_t bg) {
    on_ = on; bg_ = bg;
    core_ = mix888(on, 0xFFFFFF, mode_ == GLOW_NEON ? 7 : 4);   // Kern der Roehre weisslicher
    mortar_ = mix888(bg, 0, 8);
    bgc_ = blend565(bg, bg, 0);
  }
  uint16_t background() const { return bgc_; }

  void clear() { if (ink_) memset(ink_, 0, W_ * H_); }

  // Zeichen in das Leuchtbild, zwischen from und to ueberblendet (mix 0..16)
  void drawCharFade(int x0, int y0, char from, char to, int mix) {
    if (!ink_) return;
    const FlapGlyph *gf = glyph(from), *gt = glyph(to);
    mix = constrain(mix, 0, 16);
    int mx = cellW / 3, my = cellH / 6;                      // breite Zeichen duerfen ueberstehen
    for (int y = -my; y < cellH + my; y++) {
      int fy = y0 + y;
      if (fy < 0 || fy >= H_) continue;
      uint8_t *d = ink_ + fy * W_;
      for (int x = -mx; x < cellW + mx; x++) {
        int fx = x0 + x;
        if (fx < 0 || fx >= W_) continue;
        int a = gf && mix < 16 ? coverage(gf, x, y) : 0;
        int b = gt && mix > 0 ? coverage(gt, x, y) : 0;
        int v = min(255, a * (16 - mix) + b * mix);
        if (v > d[fx]) d[fx] = (uint8_t)v;
      }
    }
  }

  // Schein berechnen (nur wenn sich die Zeichen geaendert haben) und alles ins Bild
  void finish(uint16_t *fb) {
    if (!ink_) return;
    int N = W_ * H_;
    uint32_t s = 0;
    for (int i = 0; i < N; i++) s = s * 31 + ink_[i];
    if (s != sum_) {
      sum_ = s;
      boxH(ink_, tmp_); boxV(tmp_, glow_);
      boxH(glow_, tmp_); boxV(tmp_, glow_);
    }
    int gain = mode_ == GLOW_NEON ? 56 : 40;                 // Verstaerkung des Scheins in 16teln
    int oR = on_ >> 16 & 255, oG = on_ >> 8 & 255, oB = on_ & 255;
    int cR = core_ >> 16 & 255, cG = core_ >> 8 & 255, cB = core_ & 255;
    for (int y = 0; y < H_; y++) {
      bool mrow = y % brickH_ == 0;
      int shift = (y / brickH_ & 1) * (brickW_ / 2);
      for (int x = 0; x < W_; x++) {
        int i = y * W_ + x;
        uint32_t base = bg_;
        if (mode_ == GLOW_NEON && (mrow || (x + shift) % brickW_ == 0)) base = mortar_;
        int g = min(255, glow_[i] * gain / 16);
        int r = min(255, (int)(base >> 16 & 255) + (oR * g >> 8));
        int gg = min(255, (int)(base >> 8 & 255) + (oG * g >> 8));
        int b = min(255, (int)(base & 255) + (oB * g >> 8));
        int v = ink_[i];
        if (v) { r += (cR - r) * v / 255; gg += (cG - gg) * v / 255; b += (cB - b) * v / 255; }
        if (mode_ == GLOW_CRT) {
          int k = rowK_[y] * colK_[x] >> 8;
          r = r * k >> 8; gg = gg * k >> 8; b = b * k >> 8;
        }
        uint16_t c = (uint16_t)(((r & 0xF8) << 8) | ((gg & 0xFC) << 3) | (b >> 3));
        fb[i] = (uint16_t)((c >> 8) | (c << 8));
      }
    }
  }

private:
  GlowMode mode_ = GLOW_NEON;
  const uint8_t *bits_ = NEON_BITS;
  const FlapGlyph *glyphs_ = NEON_GLYPHS;
  int count_ = 0, W_ = 0, H_ = 0, ss_ = 2, r_ = 2, brickH_ = 8, brickW_ = 20;
  float cap_ = 40, scale_ = 1;
  uint8_t *ink_ = nullptr, *tmp_ = nullptr, *glow_ = nullptr;
  uint16_t *rowK_ = nullptr, *colK_ = nullptr, bgc_ = 0;
  uint32_t on_ = 0xFF3CAA, bg_ = 0, core_ = 0xFFFFFF, mortar_ = 0, sum_ = 0;

  const FlapGlyph *glyph(char c) const {
    if (c >= 'a' && c <= 'z') c -= 32;
    for (int i = 0; i < count_; i++)
      if (glyphs_[i].code == (uint8_t)c) return glyphs_[i].w ? &glyphs_[i] : nullptr;
    return nullptr;
  }

  // Deckung 0..16 am Punkt (x, y) des Zeichenfelds, Mittelwert von ss x ss Abtastungen
  int coverage(const FlapGlyph *g, int x, int y) const {
    float capTop = (cellH - cap_) / 2;
    float bx = (x - cellW / 2.0f) * scale_ - g->x, by = (y - capTop) * scale_ - g->y;
    if (by + scale_ < 0 || by >= g->h || bx + scale_ < 0 || bx >= g->w) return 0;
    int sum = 0, n = ss_;
    for (int j = 0; j < n; j++) {
      int yy = (int)floorf(by + (j + 0.5f) * scale_ / n);
      if (yy < 0 || yy >= g->h) continue;
      const uint8_t *rowp = bits_ + g->offset + yy * ((g->w + 1) / 2);
      for (int i = 0; i < n; i++) {
        int xx = (int)floorf(bx + (i + 0.5f) * scale_ / n);
        if (xx < 0 || xx >= g->w) continue;
        uint8_t b = pgm_read_byte(rowp + xx / 2);
        sum += (xx & 1) ? (b & 15) : (b >> 4);
      }
    }
    return min(16, sum * 16 / (15 * n * n));
  }

  // Kastenunschaerfe mit Radius r_, ausserhalb des Bildes dunkel
  void boxH(const uint8_t *src, uint8_t *dst) const {
    int r = r_, n = 2 * r + 1;
    for (int y = 0; y < H_; y++) {
      const uint8_t *s = src + y * W_;
      uint8_t *d = dst + y * W_;
      int acc = 0;
      for (int x = 0; x < r && x < W_; x++) acc += s[x];
      for (int x = 0; x < W_; x++) {
        if (x + r < W_) acc += s[x + r];
        d[x] = (uint8_t)(acc / n);
        if (x - r >= 0) acc -= s[x - r];
      }
    }
  }
  void boxV(const uint8_t *src, uint8_t *dst) const {
    int r = r_, n = 2 * r + 1;
    for (int x = 0; x < W_; x++) {
      int acc = 0;
      for (int y = 0; y < r && y < H_; y++) acc += src[y * W_ + x];
      for (int y = 0; y < H_; y++) {
        if (y + r < H_) acc += src[(y + r) * W_ + x];
        dst[y * W_ + x] = (uint8_t)(acc / n);
        if (y - r >= 0) acc -= src[(y - r) * W_ + x];
      }
    }
  }
};
