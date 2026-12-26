// Stile neben den Segmenten (seg16.h): Punktmatrix und Klappanzeige.
// Beide rechnen in ganzen Pixeln und zeichnen in denselben Bildspeicher (RGB565, Byte-getauscht).
#pragma once
#include <Arduino.h>
#include "seg16.h"
#include "matrix5x7.h"
#include "flapfont.h"

// ---------------------------------------------------------------- Punktmatrix
// Die ganze Flaeche ist ein Raster aus runden Leuchtpunkten; unbeleuchtete Punkte glimmen schwach.
// Jedes Zeichen ist 5x7 Punkte gross, dazu eine Spalte Abstand. Lauftext wandert spaltenweise.
class MatrixRenderer {
public:
  int pitch = 4;              // Abstand der Punkte in Pixel
  int gx = 0, gy = 0;         // Punkte waagerecht und senkrecht
  int ox = 0, oy = 0;         // linke obere Ecke des Rasters

  ~MatrixRenderer() { free(dots_); }

  // Punktgroesse dot in % des Abstands; Raster so gross, dass chars Zeichen und rows Zeilen passen
  bool build(int fbW, int fbH, int chars, int rows, int dot) {
    int cols = chars * 6 - 1, lines = rows > 1 ? 16 : 7;
    pitch = max(2, min((fbW - 2) / cols, (fbH - 4) / lines));
    gx = fbW / pitch; gy = fbH / pitch;
    ox = (fbW - gx * pitch) / 2; oy = (fbH - gy * pitch) / 2;
    rows_ = rows;
    free(dots_);
    dots_ = (uint8_t *)calloc(gx * gy, 1);
    // ein Punkt mit weichem Rand, 4x4 Abtastungen je Pixel
    float r = pitch * dot / 200.0f, c = pitch / 2.0f;
    for (int y = 0; y < pitch && y < 16; y++)
      for (int x = 0; x < pitch && x < 16; x++) {
        int n = 0;
        for (int sy = 0; sy < 4; sy++)
          for (int sx = 0; sx < 4; sx++) {
            float dx = x + (sx + 0.5f) / 4 - c, dy = y + (sy + 0.5f) / 4 - c;
            if (dx * dx + dy * dy <= r * r) n++;
          }
        sprite_[y][x] = (uint8_t)n;
      }
    return dots_ != nullptr;
  }

  void setColors(uint32_t on, uint32_t off, uint32_t bg) {
    for (int lv = 0; lv <= 16; lv++) {
      uint32_t c = mix888(off, on, lv);
      for (int i = 0; i <= 16; i++) lut_[lv][i] = blend565(bg, c, i);
    }
    bg_ = blend565(bg, bg, 0);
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
    if (!dots_) return;
    int p = min(pitch, 16);
    for (int j = 0; j < gy; j++)
      for (int i = 0; i < gx; i++) {
        const uint16_t *lut = lut_[dots_[j * gx + i]];
        int x0 = ox + i * pitch, y0 = oy + j * pitch;
        for (int y = 0; y < p && y0 + y < fbH; y++) {
          uint16_t *d = fb + (y0 + y) * fbW + x0;
          for (int x = 0; x < p && x0 + x < fbW; x++) {
            uint8_t cov = sprite_[y][x];
            if (cov) d[x] = lut[cov];
          }
        }
      }
  }

private:
  uint8_t *dots_ = nullptr;
  uint8_t sprite_[16][16] = {};
  uint16_t lut_[17][17], bg_ = 0;
  int rows_ = 1;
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
