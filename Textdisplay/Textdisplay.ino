// Textdisplay
// Text im Stil einer 16-Segment-Anzeige, einstellbar per Weboberflaeche
// oder serieller Konsole (USB). Unterstuetzte Boards (Auswahl automatisch ueber den Chip):
//   - Waveshare ESP32-S2-LCD-0.96 (Standard)
//       Arduino IDE: Board "ESP32S2 Dev Module", "USB CDC On Boot: Enabled"
//   - LILYGO T-Display-S3
//       Arduino IDE: Board "LilyGo T-Display-S3" (oder "ESP32S3 Dev Module"), "USB CDC On Boot: Enabled"
// PlatformIO: siehe platformio.ini im Projektordner.

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>

#include "display.h"
#include "seg16.h"
#include "styles.h"     // Punktmatrix und Klappen
#include "log.h"
#include "names.h"
#include "net.h"
#include "webpage.h"
#include "font.h"      // Raleway (verkleinert) fuer die Einstellungsseite, auch ohne Internet

#define FIRMWARE_VERSION "1.4.0"
// Grundversion, die letzte Stelle zählt der Bau selbst hoch: tools/version.py
#ifdef BUILD_VERSION
#define VERSION_TEXT_(x) #x
#define VERSION_TEXT(x) VERSION_TEXT_(x)
#undef FIRMWARE_VERSION
#define FIRMWARE_VERSION VERSION_TEXT(BUILD_VERSION)
#endif

#define DEFAULT_TEXT    ""          // leer: Display zeigt WLAN-Name und Adresse an
#define DEFAULT_AP_SSID "Textdisplay"
#define DEFAULT_AP_PASS ""          // leer = offener Hotspot ohne Passwort
#define BUTTON_PIN      0      // BOOT-Taste
#define MAX_TEXT_LEN    200
#define STR_(x) #x
#define STR(x) STR_(x)
#define CHARS_MAX_STR STR(CHARS_MAX)

// Stile; die Nummern sind gespeichert, neue Stile kommen ans Ende
enum { ST_LED, ST_VFD, ST_LCD, ST_MATRIX, ST_FLAP, ST_NEON, ST_CRT, ST_COUNT };

struct Config {
  String text = DEFAULT_TEXT;  // Text (zweizeilig: obere Zeile)
  String text2;                // zweizeilig: Text der unteren Zeile
  int style = 3;               // Stil: 0 LED, 1 VFD, 2 LCD, 3 Punktmatrix, 4 Klappen, 5 Neon, 6 Roehrenmonitor
  int styles = 8;              // eingeschaltete Stile, ein Bit je Stil (Bit wie style), anfangs nur Punktmatrix; BOOT wechselt nur zwischen ihnen
  // Farben je Stil (Index wie ST_...), wie bei der Retro-Uhr. Primaer: was leuchtet bzw. die Klappen.
  // Sekundaer: Hintergrund bzw. bei den Klappen die Schrift; -1 = automatisch passend zur Primaerfarbe
  uint32_t c1[ST_COUNT] = {0xFF3010, 0x28E2C4, 0x1E2620, 0xFFA61A, 0x141416, 0xFF3CAA, 0x46FF78};
  int32_t c2[ST_COUNT] = {-1, -1, -1, -1, -1, -1, -1};
  int ghost = 10;              // Helligkeit unbeleuchteter Segmente in % der Leuchtfarbe (0 = aus)
  int chars = 4;               // so viele Zeichen passen genau in eine Zeile (3 bis CHARS_MAX)
  int rows = 1;                // 1 oder 2 Zeilen, beide gleich gross
  int width = 66;              // % der Hoehe
  int thick = 9;               // % der Hoehe
  int slant = 8;               // %
  int bright = 80;             // %
  int speed = 3;               // Lauftext: Schritte (Zeichen) pro Sekunde
  int gap = 3;                 // Lauftext: Leerstellen vor dem Neustart
  int fade = 150;              // Lauftext: Ueberblendung je Schritt in ms (0 = aus)
  bool flip = true;            // Anzeige um 180 Grad gedreht
  String apSsid = DEFAULT_AP_SSID, apPass = DEFAULT_AP_PASS;
  String lang;                 // Sprache fuer Display-Meldungen und Konsole: "de", "en" oder leer (noch nicht gewaehlt = Deutsch)
};

static Config cfg;
// Text in der eingestellten Sprache (Display-Meldungen und Konsole)
static inline bool langEn() { return cfg.lang == "en"; }
static inline const char *L(const char *de, const char *en) { return langEn() ? en : de; }
static Preferences prefs;
static Display lcd;
static Seg16Renderer seg;
static MatrixRenderer mat;
static FlapRenderer flap;
static GlowRenderer glow;
static const char *const STYLE_KEYS[ST_COUNT] = {"led", "vfd", "lcd", "matrix", "flap", "neon", "crt"};
static inline bool segStyle() { return cfg.style <= ST_LCD; }
static inline bool glowStyle() { return cfg.style == ST_NEON || cfg.style == ST_CRT; }

// Stile in der Reihenfolge ihrer Geschichte (wie die Auswahl der Einstellungsseite)
static const uint8_t STYLE_ORDER[ST_COUNT] = {ST_NEON, ST_FLAP, ST_CRT, ST_VFD, ST_LED, ST_LCD, ST_MATRIX};

// "flap,vfd,led" <-> Bits; unbekannte Namen zaehlen nicht
static int parseStyles(const String &list) {
  int m = 0;
  for (int i = 0; i < ST_COUNT; i++) {
    String k = STYLE_KEYS[i];
    int p = list.indexOf(k);
    while (p >= 0) {
      bool start = p == 0 || list[p - 1] == ',' || list[p - 1] == ' ';
      bool end = p + (int)k.length() >= (int)list.length() || list[p + k.length()] == ',' || list[p + k.length()] == ' ';
      if (start && end) { m |= 1 << i; break; }
      p = list.indexOf(k, p + 1);
    }
  }
  return m;
}
static String stylesList() {          // in der Reihenfolge der Geschichte
  String r;
  for (int i = 0; i < ST_COUNT; i++)
    if (cfg.styles >> STYLE_ORDER[i] & 1) { if (r.length()) r += ','; r += STYLE_KEYS[STYLE_ORDER[i]]; }
  return r;
}
// naechster eingeschalteter Stil nach dem aktuellen (jeder Stil hat seine eigenen Farben)
static void nextStyle() {
  int i = 0;
  while (i < ST_COUNT && STYLE_ORDER[i] != cfg.style) i++;
  for (int n = 1; n <= ST_COUNT; n++) {
    int st = STYLE_ORDER[(i + n) % ST_COUNT];
    if (cfg.styles >> st & 1) { cfg.style = st; break; }
  }
}
static WebServer server(80);
static uint16_t fb[LCD_W * LCD_H];

static String shownText;       // bereits umgewandelter Text (nur ASCII)
static String overlayText;     // temporaerer Text (z.B. WLAN-Info)
static uint32_t overlayUntil = 0;
static int countdownSec = 0;    // >0: Countdown-Ziffer anzeigen (BOOT-Taste lang gedrueckt)
static double scrollPos = 0;   // Laufzeit des aktuellen Inhalts in Sekunden
static String rowText[2];      // zweizeilig: umgewandelter Text je Zeile
static int rowGapPx = 0;       // Abstand zwischen den beiden Zeilen
static uint32_t lastFrame = 0;

// ---------------------------------------------------------------- Einstellungen

static void loadConfig() {
  prefs.begin("textdisplay", true);
  cfg.text   = prefs.getString("text", cfg.text);
  cfg.text2  = prefs.getString("text2", cfg.text2);
  cfg.style  = prefs.getInt("style", cfg.style);
  cfg.styles = prefs.getInt("styles", cfg.styles);
  for (int i = 0; i < ST_COUNT; i++) {
    String k = STYLE_KEYS[i];
    cfg.c1[i] = prefs.getUInt(("c1" + k).c_str(), cfg.c1[i]);
    cfg.c2[i] = prefs.getInt(("c2" + k).c_str(), cfg.c2[i]);
  }
  if (prefs.isKey("on") && !prefs.isKey(("c1" + String(STYLE_KEYS[cfg.style])).c_str())) {
    cfg.c1[cfg.style] = prefs.getUInt("on", cfg.c1[cfg.style]);   // aeltere Version: eine Farbe fuer alle
    cfg.c2[cfg.style] = (int32_t)prefs.getUInt("bg", 0);
  }
  cfg.ghost  = prefs.getInt("ghostp", cfg.ghost);
  cfg.chars  = prefs.getInt("chars", cfg.chars);
  cfg.rows   = prefs.getInt("rows", cfg.rows);
  cfg.width  = prefs.getInt("width", cfg.width);
  cfg.thick  = prefs.getInt("thick", cfg.thick);
  cfg.slant  = prefs.getInt("slant", cfg.slant);
  cfg.bright = prefs.getInt("bright", cfg.bright);
  cfg.speed  = prefs.getInt("cps", cfg.speed);
  cfg.gap    = prefs.getInt("gapc", cfg.gap);
  cfg.fade   = prefs.getInt("fade", cfg.fade);
  cfg.flip   = prefs.getBool("flip", cfg.flip);
  cfg.apSsid = prefs.getString("apssid", cfg.apSsid);
  cfg.apPass = prefs.getString("appass", cfg.apPass);
  cfg.lang   = prefs.getString("lang", cfg.lang);
  prefs.end();
}

static void saveConfig() {
  prefs.begin("textdisplay", false);
  prefs.putString("text", cfg.text);
  prefs.putString("text2", cfg.text2);
  prefs.putInt("style", cfg.style);
  prefs.putInt("styles", cfg.styles);
  for (int i = 0; i < ST_COUNT; i++) {
    String k = STYLE_KEYS[i];
    prefs.putUInt(("c1" + k).c_str(), cfg.c1[i]);
    prefs.putInt(("c2" + k).c_str(), cfg.c2[i]);
  }
  prefs.remove("on"); prefs.remove("bg");
  prefs.putInt("ghostp", cfg.ghost);
  prefs.putInt("chars", cfg.chars);
  prefs.putInt("rows", cfg.rows);
  prefs.putInt("width", cfg.width);
  prefs.putInt("thick", cfg.thick);
  prefs.putInt("slant", cfg.slant);
  prefs.putInt("bright", cfg.bright);
  prefs.putInt("cps", cfg.speed);
  prefs.putInt("gapc", cfg.gap);
  prefs.putInt("fade", cfg.fade);
  prefs.putBool("flip", cfg.flip);
  prefs.putString("apssid", cfg.apSsid);
  prefs.putString("appass", cfg.apPass);
  prefs.putString("lang", cfg.lang);
  prefs.end();
}

// Text in Grossbuchstaben umwandeln (ASCII und Umlaute/Akzente aus Latin-1, ss statt sz).
static String upperText(const String &s) {
  String o;
  o.reserve(s.length() + 4);
  for (size_t i = 0; i < s.length(); i++) {
    uint8_t c = s[i];
    if (c >= 'a' && c <= 'z') { o += (char)(c - 32); continue; }
    if (c == 0xC3 && i + 1 < s.length()) {
      uint8_t d = s[i + 1];
      if (d == 0x9F) { o += "SS"; i++; continue; }                 // sz -> SS
      if (d >= 0xA0 && d <= 0xBE && d != 0xB7) {                   // a-grave .. thorn (ohne Geteilt-Zeichen)
        o += (char)0xC3; o += (char)(d - 0x20); i++; continue;
      }
    }
    o += (char)c;
  }
  return o;
}

// Farbe der unbeleuchteten Segmente: Leuchtfarbe mit cfg.ghost Prozent Helligkeit
// ueber dem Hintergrund (0 % = wie Hintergrund, also unsichtbar).
static uint32_t ghostColor(uint32_t on, uint32_t bg) {
  uint32_t r = 0;
  for (int sh = 0; sh <= 16; sh += 8) {
    int b = (bg >> sh) & 0xFF, o = (on >> sh) & 0xFF;
    r |= (uint32_t)(b + (o - b) * cfg.ghost / 100) << sh;
  }
  return r;
}

// Helligkeit, wie das Auge sie sieht (0..255)
static int luma(uint32_t c) { return (77 * (int)(c >> 16 & 255) + 151 * (int)(c >> 8 & 255) + 28 * (int)(c & 255)) >> 8; }
// c, notfalls heller oder dunkler, damit es sich um mindestens dist von back abhebt
static uint32_t readable(uint32_t c, uint32_t back, int dist) {
  uint32_t away = luma(back) > 127 ? 0x000000 : 0xFFFFFF;
  for (int k = 0; k <= 16; k += 2) {
    uint32_t m = mix888(c, away, k);
    if (abs(luma(m) - luma(back)) >= dist) return m;
  }
  return away;
}
// Sekundaerfarbe "automatisch": was zum Stil und zur Primaerfarbe passt
static uint32_t autoSecond(int st, uint32_t p) {
  switch (st) {
    case ST_LED:    return 0x000000;
    case ST_VFD:    return 0x050809;
    case ST_LCD:    return luma(p) < 128 ? 0xB4BCA8 : 0x0C100E;     // dunkle Segmente: heller Grund
    case ST_MATRIX: return luma(p) < 60 ? 0xB4BCA8 : 0x060606;
    case ST_FLAP:   return luma(p) > 125 ? 0x1A1918 : 0xF4F4F0;     // Schrift: schwarz auf hellen Klappen
    case ST_NEON:   return 0x1C1418;
    default:        return mix888(0, p, 1);                         // Roehrenmonitor: dunkel in der Schriftfarbe
  }
}
// Primaer- und Sekundaerfarbe des Stils st, automatisch aufgeloest
static void styleColors(int st, uint32_t &c1, uint32_t &c2) {
  c1 = cfg.c1[st];
  c2 = cfg.c2[st] < 0 ? autoSecond(st, c1) : (uint32_t)cfg.c2[st];
}
static String hexColor(uint32_t c) { char b[8]; snprintf(b, sizeof b, "#%06X", (unsigned)(c & 0xFFFFFF)); return b; }

static void clampConfig() {
  cfg.text = upperText(cfg.text);
  cfg.text2 = upperText(cfg.text2);
  cfg.style  = constrain(cfg.style, 0, ST_COUNT - 1);
  cfg.styles &= (1 << ST_COUNT) - 1;
  cfg.styles |= 1 << cfg.style;         // der gezeigte Stil ist immer eingeschaltet
  cfg.chars  = constrain(cfg.chars, 3, CHARS_MAX);
  cfg.rows   = constrain(cfg.rows, 1, 2);
  cfg.width  = constrain(cfg.width, 30, 90);
  cfg.thick  = constrain(cfg.thick, 5, 20);
  cfg.slant  = constrain(cfg.slant, 0, 30);
  cfg.bright = constrain(cfg.bright, 5, 100);
  cfg.speed  = constrain(cfg.speed, 1, 10);
  cfg.gap    = constrain(cfg.gap, 0, 10);
  cfg.fade   = constrain(cfg.fade, 0, 500);
  cfg.ghost  = constrain(cfg.ghost, 0, 30);
  for (int i = 0; i < ST_COUNT; i++) {
    cfg.c1[i] &= 0xFFFFFF;
    if (cfg.c2[i] < 0) cfg.c2[i] = -1; else cfg.c2[i] &= 0xFFFFFF;
  }
  if (cfg.text.length() > MAX_TEXT_LEN) cfg.text = cfg.text.substring(0, MAX_TEXT_LEN);
  if (cfg.text2.length() > MAX_TEXT_LEN) cfg.text2 = cfg.text2.substring(0, MAX_TEXT_LEN);
}

// Abstand zwischen den Zeilen bei zweizeiliger Anzeige
static int rowGapFor(int h) { return max(3, (int)lroundf(h * 0.18f)); }

// Obere Kante von Zeile r (0 oder 1); einzeilig: vertikal mittig
static int cellHeight() { return cfg.style == ST_FLAP ? flap.cellH : glowStyle() ? glow.cellH : seg.cellH; }
static int rowY(int r) {
  int block = cfg.rows * cellHeight() + (cfg.rows - 1) * rowGapPx;
  return (LCD_H - block) / 2 + r * (cellHeight() + rowGapPx);
}

// Text fuer die Anzeige: Segmente koennen weniger Zeichen als Punktmatrix und Klappen
static String toShown(const String &s) { return toDisplayText(s, !segStyle()); }

// Zweizeilig: jede Zeile hat ihren eigenen Text
static void layoutRows() {
  rowText[0] = toShown(cfg.text);
  rowText[1] = cfg.rows > 1 ? toShown(cfg.text2) : String();
}

// true, wenn nichts zum Anzeigen da ist (dann erscheint der WLAN-Hinweis)
static bool noText() { return rowText[0].isEmpty() && rowText[1].isEmpty(); }

// Uebernimmt die aktuellen Einstellungen in Renderer und Display.
static void applyConfig(bool geometryChanged) {
  clampConfig();
  if (geometryChanged) {
    if (cfg.style == ST_MATRIX) {
      mat.build(LCD_W, LCD_H, cfg.chars, cfg.rows, min(100, 55 + cfg.thick * 5));   // Strichstaerke = Punktgroesse
    } else if (cfg.style == ST_FLAP || glowStyle()) {
      // groesste Klappe bzw. groesstes Zeichenfeld, bei dem alle Zeichen und Zeilen passen
      int h = LCD_H - 8;
      for (; h > 12; h--) {
        int w = h * cfg.width / 100, sp = max(2, (int)lroundf(h * 0.06f));
        bool fitsH = cfg.rows * h + (cfg.rows - 1) * rowGapFor(h) <= LCD_H - 8;
        if (fitsH && cfg.chars * w + (cfg.chars - 1) * sp <= LCD_W - 2) break;
      }
      if (cfg.style == ST_FLAP) flap.build(h, h * cfg.width / 100, max(2, (int)lroundf(h * 0.06f)));
      else glow.build(cfg.style == ST_NEON ? GLOW_NEON : GLOW_CRT, LCD_W, LCD_H, h, h * cfg.width / 100, max(2, (int)lroundf(h * 0.06f)));
      rowGapPx = cfg.rows > 1 ? rowGapFor(h) : 0;
    } else {
      // groesste Zeichenhoehe, bei der die breiteste Zeile und alle Zeilen aufs Display passen
      SegGeometry g;
      for (int h = LCD_H - 8; h >= 12; h--) {
        g.h = h;
        g.w = h * cfg.width / 100.0f;
        g.t = max(2.0f, h * cfg.thick / 100.0f);
        g.slant = cfg.slant / 100.0f;
        bool fitsH = cfg.rows * h + (cfg.rows - 1) * rowGapFor(h) <= LCD_H - 8;
        if (fitsH && segTextWidth(g, cfg.chars) <= LCD_W - 2) break;
      }
      seg.setMode(cfg.style == ST_VFD ? SEG_VFD : cfg.style == ST_LCD ? SEG_LCD : SEG_LED);
      seg.build(g);
      rowGapPx = cfg.rows > 1 ? rowGapFor((int)g.h) : 0;
    }
  }
  uint32_t c1, c2;
  styleColors(cfg.style, c1, c2);
  if (cfg.style == ST_MATRIX) mat.setColors(c1, ghostColor(c1, c2), c2);
  else if (cfg.style == ST_FLAP) {
    // Klappen: Primaerfarbe = Klappen (nicht zu dunkel, sonst verschwinden sie), Sekundaerfarbe = Schrift
    uint32_t card = c1;
    for (int k = 1; luma(card) < 40 && k <= 16; k++) card = mix888(c1, 0xFFFFFF, k);
    uint32_t ink = cfg.c2[ST_FLAP] < 0 ? autoSecond(ST_FLAP, card) : readable(c2, card, 75);
    flap.setColors(ink, card, 0x0E1014);
  }
  else if (glowStyle()) glow.setColors(c1, c2);
  else seg.setColors(c1, ghostColor(c1, c2), c2);
  lcd.setOrientation(cfg.flip);
  lcd.setBacklight((uint8_t)(cfg.bright * 255 / 100));
  String r0 = rowText[0], r1 = rowText[1];
  layoutRows();
  shownText = rowText[0];
  if (r0 != rowText[0] || r1 != rowText[1] || geometryChanged) scrollPos = 0;
}

static uint32_t parseColor(String s) {
  s.trim();
  if (s.startsWith("#")) s = s.substring(1);
  return strtoul(s.c_str(), nullptr, 16) & 0xFFFFFF;
}

// ---------------------------------------------------------------- Anzeige

static String networkInfo();

// Weicher Verlauf fuer Ueberblendungen: Anteil 0..1 -> Mischstufe 0..16
static int fadeMix(float f) {
  if (f >= 1.0f) return 16;
  if (f <= 0.0f) return 0;
  return (int)(f * f * (3.0f - 2.0f * f) * 16.0f + 0.5f);
}

// Eine Zeile Text an Hoehe y: passt sie, zentriert; sonst Lauftext wie bei echten
// Segmentanzeigen (feste Zeichenplaetze, zeichenweise weiter, nach dem Text cfg.gap
// Leerstellen, jeder Schritt kurz ueberblendet).
// Punktmatrix: Zeile r; ein zu langer Text wandert Punktspalte fuer Punktspalte durch
static void drawRowMatrix(const String &txt, int r) {
  int n = txt.length(), top = mat.rowTop(r);
  if (n <= cfg.chars) {
    int c0 = mat.centerCol(n);
    for (int i = 0; i < n; i++) mat.putChar(c0 + i * 6, top, txt[i]);
    return;
  }
  int Lc = (n + cfg.gap) * 6;                                // Spalten bis zur Wiederholung
  int off = (int)fmod(scrollPos * cfg.speed * 6, (double)Lc);
  int c0 = mat.centerCol(cfg.chars) - off;
  for (int k = 0; k < 2; k++)
    for (int i = 0; i < n; i++) mat.putChar(c0 + k * Lc + i * 6, top, txt[i]);
}

// Ein Zeichen in Segmenten, auf einer Klappe oder leuchtend, zwischen from und to ueberblendet (mix 0..16)
static void drawCell(int x, int y, char from, char to, int mix) {
  if (cfg.style == ST_FLAP) flap.drawCharFade(fb, LCD_W, LCD_H, x, y, from, to, mix);
  else if (glowStyle()) glow.drawCharFade(x, y, from, to, mix);
  else seg.drawCharFade(fb, LCD_W, LCD_H, x, y, segPattern(from), segPattern(to), mix);
}
static int cellAdvance() { return cfg.style == ST_FLAP ? flap.advance : glowStyle() ? glow.advance : seg.advance; }
static int cellsWidth(int n) { return cfg.style == ST_FLAP ? flap.textWidth(n) : glowStyle() ? glow.textWidth(n) : seg.textWidth(n); }

// cursor: Roehrenmonitor, letzte Zeile: blinkender Strich hinter dem Text, wenn er Platz hat
static void drawRow(const String &txt, int y0, bool cursor = false) {
  int n = txt.length();
  int chars = cfg.chars;
  if (n <= chars) {
    bool cur = cursor && cfg.style == ST_CRT && n < chars;
    int x = (LCD_W - cellsWidth(n + (cur ? 1 : 0))) / 2;
    for (int i = 0; i < n; i++) drawCell(x + i * cellAdvance(), y0, txt[i], txt[i], 16);
    if (cur && millis() / 530 % 2 == 0) drawCell(x + n * cellAdvance(), y0, '_', '_', 16);
    return;
  }
  int L = n + cfg.gap;                                       // Text + Leerstellen
  double period = 1.0 / cfg.speed;
  double pos = fmod(scrollPos, L * period);
  int start = min(L - 1, (int)(pos / period));
  float fade = min(cfg.fade / 1000.0f, (float)period * 0.5f);  // hoechstens halbe Schrittdauer
  int mix = fade > 0 ? fadeMix((float)(pos - start * period) / fade) : 16;
  auto charAt = [&](int i) -> char {
    int idx = ((i % L) + L) % L;
    return idx < n ? txt[idx] : ' ';
  };
  int x0 = (LCD_W - cellsWidth(chars)) / 2;
  for (int p = 0; p < chars; p++)
    drawCell(x0 + p * cellAdvance(), y0, charAt(start + p - 1), charAt(start + p), mix);
}

static void renderFrame(float dt) {
  // Ohne gespeicherten Text: WLAN-Name und Adresse als Einrichtungshinweis zeigen
  static String hint;
  static uint32_t hintAt = 0;
  if (noText() && (hint.isEmpty() || millis() - hintAt > 5000)) {
    String h = toShown(networkInfo());
    if (h != hint) { hint = h; scrollPos = 0; }
    hintAt = millis();
  }
  const String &txt = (overlayUntil && millis() < overlayUntil) ? overlayText
                    : (noText() ? hint : shownText);
  if (overlayUntil && millis() >= overlayUntil) { overlayUntil = 0; scrollPos = 0; }

  uint16_t bg = cfg.style == ST_MATRIX ? mat.background() : cfg.style == ST_FLAP ? flap.background()
              : glowStyle() ? glow.background() : seg.background();
  for (int i = 0; i < LCD_W * LCD_H; i++) fb[i] = bg;
  bool matrix = cfg.style == ST_MATRIX;
  if (matrix) mat.clear();
  if (glowStyle()) glow.clear();

  if (countdownSec > 0) {                   // Reset-Countdown: nur die Ziffer, zentriert
    if (matrix) {
      mat.putChar(mat.centerCol(1), (mat.gy - 7) / 2, '0' + countdownSec);
      mat.paint(fb, LCD_W, LCD_H);
    } else {
      drawCell((LCD_W - cellsWidth(1)) / 2, (LCD_H - cellHeight()) / 2, '0' + countdownSec, '0' + countdownSec, 16);
      if (cfg.style == ST_VFD) seg.vfdFinish(fb, LCD_W, LCD_H);
      if (glowStyle()) glow.finish(fb);
    }
    lcd.push(fb);
    return;
  }

  scrollPos += dt;
  bool special = overlayUntil || noText();                  // Info/Hinweis statt Text
  int ip = txt.indexOf(" IP ");
  // Zeile r (zweizeilig) bzw. die einzige Zeile (r = -1)
  auto row = [&](const String &t, int r) {
    if (matrix) drawRowMatrix(t, r < 0 ? 0 : r);
    else drawRow(t, r < 0 ? (LCD_H - cellHeight()) / 2 : rowY(r), r < 0 || r == cfg.rows - 1);
  };
  if (cfg.rows > 1 && !special) {
    for (int r = 0; r < 2; r++) row(rowText[r], r);         // jede Zeile fuer sich, ggf. Lauftext
  } else if (cfg.rows > 1 && ip > 0) {                      // WLAN-Hinweis zweizeilig: oben WLAN, unten IP
    row(txt.substring(0, ip), 0);
    row(txt.substring(ip + 1), 1);
  } else {
    row(txt, matrix ? 0 : -1);
  }
  if (matrix) mat.paint(fb, LCD_W, LCD_H);
  if (cfg.style == ST_VFD) seg.vfdFinish(fb, LCD_W, LCD_H);
  if (glowStyle()) glow.finish(fb);
  lcd.push(fb);
}

static void showOverlay(const String &text, uint32_t ms) {
  overlayText = toShown(text);
  overlayUntil = millis() + ms;
  scrollPos = 0;
}

static String networkInfo() {
  String s = String(L("WLAN ", "WIFI ")) + cfg.apSsid;
  if (cfg.apPass.length()) s += " PW " + cfg.apPass;
  s += " IP " + WiFi.softAPIP().toString();
  if (WiFi.status() == WL_CONNECTED) s += " " + WiFi.SSID() + " " + names::host() + ".local IP " + WiFi.localIP().toString();   // verbundenes WLAN: Name und Adresse
  return s + " FIRMWARE " FIRMWARE_VERSION;
}

// ---------------------------------------------------------------- Weboberflaeche

static String jsonEscape(const String &s) {
  String o;
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if ((uint8_t)c < 0x20) { char b[8]; snprintf(b, sizeof b, "\\u%04x", c); o += b; }
    else o += c;
  }
  return o;
}

// Anleitung als PDF (DE/EN). Mit PlatformIO in die Firmware eingebettet (board_build.embed_files),
// sonst (Arduino IDE) Weiterleitung auf die PDFs der Projektseite.
#ifdef WITH_MANUAL
extern const uint8_t manualDe[] asm("_binary_docs_Anleitung_A4_pdf_start");
extern const uint8_t manualDeEnd[] asm("_binary_docs_Anleitung_A4_pdf_end");
extern const uint8_t manualEn[] asm("_binary_docs_Anleitung_A4_EN_pdf_start");
extern const uint8_t manualEnEnd[] asm("_binary_docs_Anleitung_A4_EN_pdf_end");
#endif
static void sendManual(bool en) {
#ifdef WITH_MANUAL
  const uint8_t *p = en ? manualEn : manualDe, *e = en ? manualEnEnd : manualDeEnd;
  size_t len = e - p;
  server.sendHeader("Content-Disposition", en ? "inline; filename=\"Textdisplay-Manual.pdf\"" : "inline; filename=\"Textdisplay-Anleitung.pdf\"");
  server.send_P(200, "application/pdf", (const char *)p, len);
#else
  server.sendHeader("Location", en ? "https://h0lzh0lz.github.io/esp32-textdisplay/Anleitung-A4-EN.pdf"
                                   : "https://h0lzh0lz.github.io/esp32-textdisplay/Anleitung-A4.pdf");
  server.send(302, "text/plain", "");
#endif
}

// Bild des Displays fuer die Vorschau der Einstellungsseite: Breite, Hoehe, Merker (je uint16;
// Bit 0: Anzeige gedreht, Bit 1-3: Stil, beides z. B. per BOOT-Taste),
// dann Laeufe gleicher Pixel als Paare Anzahl (uint16) / Farbe (RGB565 wie im Bildspeicher, High-Byte zuerst)
static void handleScreen() {
  const int N = LCD_W * LCD_H;
  size_t runs = 0;
  for (int i = 0; i < N; runs++) { int k = 1; while (i + k < N && fb[i + k] == fb[i] && k < 65535) k++; i += k; }
  server.sendHeader("Cache-Control", "no-store");
  server.setContentLength(6 + 4 * runs);
  server.send(200, "application/octet-stream", "");
  uint8_t buf[1024];
  uint16_t hd[3] = {LCD_W, LCD_H, (uint16_t)((cfg.flip ? 1 : 0) | cfg.style << 1)};
  memcpy(buf, hd, 6);
  size_t n = 6;
  for (int i = 0; i < N;) {
    int k = 1;
    while (i + k < N && fb[i + k] == fb[i] && k < 65535) k++;
    if (n + 4 > sizeof(buf)) { server.sendContent((const char *)buf, n); n = 0; }   // erst senden, dann weiterschreiben
    uint16_t run[2] = {(uint16_t)k, fb[i]};
    memcpy(buf + n, run, 4);
    n += 4;
    i += k;
  }
  if (n) server.sendContent((const char *)buf, n);
}

static void handleGetConfig() {
  String j = "{";
  j += "\"text\":\"" + jsonEscape(cfg.text) + "\",\"text2\":\"" + jsonEscape(cfg.text2) + "\",";
  j += "\"style\":\"" + String(STYLE_KEYS[cfg.style]) + "\",";
  j += "\"styles\":\"" + stylesList() + "\",";
  uint32_t c1, c2;
  styleColors(cfg.style, c1, c2);
  j += "\"c1\":\"" + hexColor(cfg.c1[cfg.style]) + "\",\"c2\":\"" + (cfg.c2[cfg.style] < 0 ? String("auto") : hexColor(cfg.c2[cfg.style])) + "\",";
  j += "\"on\":" + String(c1) + ",\"bg\":" + String(c2) + ",";
  j += "\"ghost\":" + String(cfg.ghost) + ",";
  j += "\"chars\":" + String(cfg.chars) + ",\"charsmax\":" + String(CHARS_MAX) + ",\"rows\":" + String(cfg.rows) + ",";
  j += "\"width\":" + String(cfg.width) + ",";
  j += "\"thick\":" + String(cfg.thick) + ",\"slant\":" + String(cfg.slant) + ",";
  j += "\"bright\":" + String(cfg.bright) + ",\"speed\":" + String(cfg.speed) + ",";
  j += "\"gap\":" + String(cfg.gap) + ",\"fade\":" + String(cfg.fade) + ",\"flip\":" + String(cfg.flip ? "true" : "false") + ",";
  j += "\"flip0\":" + String(Config().flip ? "true" : "false") + ",";   // Standardlage (Vorschau dreht nur bei Abweichung)
  j += "\"board\":\"" BOARD_NAME "\",";
  j += "\"apssid\":\"" + jsonEscape(cfg.apSsid) + "\",";
  j += "\"apopen\":" + String(cfg.apPass.isEmpty() ? "true" : "false") + ",";
  j += "\"apip\":\"" + WiFi.softAPIP().toString() + "\",";
  j += "\"lang\":\"" + cfg.lang + "\",";
  j += "\"staip\":\"" + (WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : String()) + "\"}";
  server.send(200, "application/json", j);
}

static void handlePostConfig() {
  int oc = cfg.chars, orw = cfg.rows, ow = cfg.width, ot = cfg.thick, os = cfg.slant, ost = cfg.style;
  if (server.hasArg("style"))
    for (int i = 0; i < ST_COUNT; i++) if (server.arg("style") == STYLE_KEYS[i]) { cfg.style = i; cfg.styles |= 1 << i; }
  if (server.hasArg("styles")) {           // Stile ein- und ausschalten; der aktuelle aus -> naechster an
    int m = parseStyles(server.arg("styles"));
    if (m) { cfg.styles = m; if (!(m >> cfg.style & 1)) nextStyle(); }
  }
  if (server.hasArg("text"))   cfg.text = server.arg("text");
  if (server.hasArg("text2"))  cfg.text2 = server.arg("text2");
  // Farben des (ggf. eben gewaehlten) Stils; on/bg wie in aelteren Versionen
  String a1 = server.hasArg("c1") ? server.arg("c1") : server.arg("on");
  String a2 = server.hasArg("c2") ? server.arg("c2") : server.arg("bg");
  if (a1.length()) cfg.c1[cfg.style] = parseColor(a1);
  if (a2.length()) cfg.c2[cfg.style] = a2 == "auto" ? -1 : (int32_t)parseColor(a2);
  if (server.hasArg("ghost"))  cfg.ghost = server.arg("ghost").toInt();
  if (server.hasArg("chars"))  cfg.chars = server.arg("chars").toInt();
  if (server.hasArg("rows"))   cfg.rows = server.arg("rows").toInt();
  if (server.hasArg("width"))  cfg.width = server.arg("width").toInt();
  if (server.hasArg("thick"))  cfg.thick = server.arg("thick").toInt();
  if (server.hasArg("slant"))  cfg.slant = server.arg("slant").toInt();
  if (server.hasArg("bright")) cfg.bright = server.arg("bright").toInt();
  if (server.hasArg("speed"))  cfg.speed = server.arg("speed").toInt();
  if (server.hasArg("gap"))    cfg.gap = server.arg("gap").toInt();
  if (server.hasArg("fade"))   cfg.fade = server.arg("fade").toInt();
  if (server.hasArg("flip"))   cfg.flip = server.arg("flip") == "1";
  clampConfig();
  bool geo = oc != cfg.chars || orw != cfg.rows || ow != cfg.width || ot != cfg.thick || os != cfg.slant || ost != cfg.style;
  applyConfig(geo);
  if (!server.hasArg("live")) saveConfig();   // "live" = nur Vorschau beim Schieben
  server.send(200, "text/plain", "OK");
}

// Darstellung auf Standardwerte zuruecksetzen; Text und WLAN bleiben erhalten.
static void resetLookToDefaults() {
  Config d;
  d.text = cfg.text; d.text2 = cfg.text2;
  d.apSsid = cfg.apSsid; d.apPass = cfg.apPass;
  d.lang = cfg.lang;
  cfg = d;
  applyConfig(true);
  saveConfig();
  logbook::add(L("Darstellung auf Standard zurueckgesetzt (Text und WLAN unveraendert)", "Look reset to defaults (text and Wi-Fi unchanged)"));
}

// Alles vergessen: Text, Darstellung, WLANs, Hotspot und Namen. Danach neu starten.
static void factoryErase() {
  prefs.begin("textdisplay", false); prefs.clear(); prefs.end();
  net::clear();
  names::erase();
}

static void handlePostDefaults() {
  resetLookToDefaults();
  server.send(200, "text/plain", "OK");
}

static uint32_t restartAt = 0;                   // Neustart über die Seite
static bool eraseAll = false;
static uint32_t reconnectAt = 0, hotspotAt = 0;   // erst antworten, dann verbinden bzw. den Hotspot neu starten

static void sendJson(const String &j) {
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", j);
}
static void result(const char *code) { sendJson(String("{\"r\":\"") + code + "\"}"); }   // Text dazu hat die Seite

static void handleStatus() {
  const bool on = net::online();
  String j = "{" + names::json() + ",\"online\":" + (on ? 1 : 0) + ",\"ssid\":\"" + jsonEscape(on ? WiFi.SSID() : String()) +
             "\",\"ip\":\"" + (on ? WiFi.localIP().toString() : String()) + "\",\"rssi\":" + (on ? int(WiFi.RSSI()) : 0) +
             ",\"board\":\"" BOARD_NAME "\",\"v\":\"" FIRMWARE_VERSION "\",\"apssid\":\"" + jsonEscape(cfg.apSsid) + "\",\"apip\":\"" + WiFi.softAPIP().toString() +
             "\",\"heap\":" + ESP.getFreeHeap() / 1024 + ",\"up\":" + millis() / 1000 + ",\"nets\":[";
  for (int i = 0; i < net::count(); i++) j += (i ? ",\"" : "\"") + jsonEscape(net::ssid(i)) + "\"";
  sendJson(j + "]}");
}

// Erster Aufruf startet die Suche, weitere (mit ?poll) holen das Ergebnis ab
static void handleScan() {
  if (!server.hasArg("poll")) net::startScan();
  if (net::scanning()) { sendJson("{\"running\":1}"); return; }
  String j = "{\"running\":0,\"networks\":[";
  for (int i = 0; i < net::foundCount(); i++) {
    const net::Found &f = net::found(i);
    j += String(i ? "," : "") + "{\"ssid\":\"" + jsonEscape(f.ssid) + "\",\"rssi\":" + f.rssi + ",\"open\":" + (f.open ? 1 : 0) + "}";
  }
  sendJson(j + "]}");
}

static void handlePostWifi() {
  String ssid = server.arg("ssid");
  ssid.trim();
  if (!net::validNet(ssid, server.arg("pw"))) { result("invalid"); return; }
  if (!net::add(ssid, server.arg("pw"))) { result("full"); return; }
  result("ok");
  reconnectAt = (millis() + 500) | 1;
}

static void handleDeleteWifi() {
  const String ssid = server.arg("ssid");
  const bool current = net::online() && WiFi.SSID() == ssid;
  if (!net::remove(ssid)) { result("notfound"); return; }
  result("ok");
  if (current) reconnectAt = (millis() + 500) | 1;
}

static void handlePostHotspot() {
  String name = server.arg("apssid"), pw = server.arg("appass");
  const bool open = server.arg("apopen") == "1";
  name.trim();
  if (name.length() < 1 || name.length() > 32) { result("invalid"); return; }
  if (!open && pw.length() && (pw.length() < 8 || pw.length() > 63)) { result("pw_short"); return; }
  if (!open && pw.isEmpty() && cfg.apPass.isEmpty()) { result("pw_missing"); return; }
  cfg.apSsid = name;
  if (open) cfg.apPass = "";
  else if (pw.length()) cfg.apPass = pw;
  saveConfig();
  result("ok");
  hotspotAt = (millis() + 1000) | 1;
}

// Sprache fuer Display-Meldungen und Konsole (die Einstellungsseite schickt sie beim Umschalten mit)
static void handlePostLang() {
  String l = server.arg("lang");
  if (l != "de" && l != "en") { server.send(400, "text/plain", "lang"); return; }
  if (cfg.lang != l) {
    cfg.lang = l;
    // nur die Sprache speichern: noch nicht gespeicherte Vorschau-Werte bleiben ungespeichert
    prefs.begin("textdisplay", false); prefs.putString("lang", cfg.lang); prefs.end();
    net::setEnglish(langEn());
    Serial.println(L("Sprache: Deutsch", "Language: English"));
  }
  server.send(200, "text/plain", "OK");
}

static void handleNotFound() {
  // Captive Portal: alle unbekannten Anfragen auf die Startseite umleiten
  server.sendHeader("Location", String("http://") + WiFi.softAPIP().toString() + "/", true);
  server.send(302, "text/plain", "");
}

static void setupNetwork() {
  prefs.begin("textdisplay", false);        // Netz einer früheren Version übernehmen
  const String oldSsid = prefs.getString("ssid", ""), oldPass = prefs.getString("pass", "");
  if (oldSsid.length()) { prefs.remove("ssid"); prefs.remove("pass"); }
  prefs.end();
  net::setEnglish(langEn());
  net::begin(cfg.apSsid, cfg.apPass, oldSsid, oldPass);

  server.on("/", HTTP_GET, [] { server.send_P(200, "text/html", INDEX_HTML); });
  // Schrift liegt in der Firmware, damit die Seite auch im Hotspot ohne Internet gleich aussieht.
  // Aendert sich nur mit einer neuen Firmware, darf also lange im Browser bleiben.
  server.on("/font.woff2", HTTP_GET, [] {
    server.sendHeader("Cache-Control", "max-age=31536000");
    server.send_P(200, "font/woff2", (const char *)FONT_WOFF2, sizeof(FONT_WOFF2));
  });
  server.on("/font-600.woff2", HTTP_GET, [] {
    server.sendHeader("Cache-Control", "max-age=31536000");
    server.send_P(200, "font/woff2", (const char *)FONT_WOFF2_600, sizeof(FONT_WOFF2_600));
  });
  server.on("/api/config", HTTP_GET, handleGetConfig);
  server.on("/api/screen", HTTP_GET, handleScreen);
  server.on("/Anleitung-A4.pdf", HTTP_GET, [] { sendManual(false); });
  server.on("/Anleitung-A4-EN.pdf", HTTP_GET, [] { sendManual(true); });
  server.on("/api/config", HTTP_POST, handlePostConfig);
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/scan", HTTP_GET, handleScan);
  server.on("/api/log", HTTP_GET, [] {
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "text/plain; charset=utf-8", logbook::text());
  });
  server.on("/api/restart", HTTP_POST, [] { result("ok"); restartAt = (millis() + 800) | 1; });
  server.on("/api/reset", HTTP_POST, [] { result("ok"); eraseAll = true; restartAt = (millis() + 800) | 1; });
  server.on("/api/wifi", HTTP_POST, handlePostWifi);
  server.on("/api/wifi/delete", HTTP_POST, handleDeleteWifi);
  server.on("/api/hotspot", HTTP_POST, handlePostHotspot);
  server.on("/api/host", HTTP_POST, [] { result(names::set(server.arg("name")) ? "ok" : "badname"); });
  server.on("/api/defaults", HTTP_POST, handlePostDefaults);
  server.on("/api/lang", HTTP_POST, handlePostLang);
  server.onNotFound(handleNotFound);
  server.begin();
}

// ---------------------------------------------------------------- Konsole

static void printHelp() {
  if (langEn()) Serial.println(F(
    "\nTextdisplay - just type the text and press Enter.\n"
    "Commands start with / :\n"
    "  /text <text>          set a text that itself starts with / (two rows: upper row)\n"
    "  /text2 <text>         text of the lower row (with /rows 2)\n"
    "  /style <name>         neon, flap (split-flap), crt (monitor), vfd, led, lcd or matrix (dot matrix)\n"
    "  /styles <list>        switched-on styles, e.g. /styles flap,vfd,led (BOOT only cycles these)\n"
    "  /color <RRGGBB>       primary color of the style (e.g. /color 2060FF)\n"
    "  /background <RRGGBB>  secondary color of the style, auto = automatic\n"
    "  /ghost <0-30>         brightness of unlit segments in % (0 = off)\n"
    "  /chars <3-" CHARS_MAX_STR ">         characters per row\n"
    "  /rows <1|2>           one or two rows\n"
    "  /width <30-90>        character width in % of the height\n"
    "  /thickness <5-20>     stroke thickness in % of the height\n"
    "  /slant <0-30>         slant in %\n"
    "  /brightness <5-100>   brightness in %\n"
    "  /speed <1-10>         scroll speed (characters/s)\n"
    "  /gap <0-10>           blanks before the scrolling text restarts\n"
    "  /fade <0-500>         cross-fade per scroll step in ms (0 = off)\n"
    "  /flip <0|1>           rotate the display by 180 degrees\n"
    "  /wifi <SSID> [pass]   connect to a Wi-Fi network (without SSID: forget all networks)\n"
    "  /hotspot <SSID> [PW]  set up the own hotspot (without PW = open, else min. 8 characters)\n"
    "  /lang <de|en>         language of console and display messages (Sprache)\n"
    "  /info                 show settings and network\n"
    "  /defaults             look to defaults (text and Wi-Fi stay)\n"
    "  /reset                factory reset (everything, including text and Wi-Fi)\n"
    "  /restart              restart the controller\n"
    "  /help                 this help"));
  else Serial.println(F(
    "\nTextdisplay - Text einfach eintippen und Enter druecken.\n"
    "Befehle beginnen mit / :\n"
    "  /text <Text>          Text setzen, der selbst mit / beginnt (zweizeilig: obere Zeile)\n"
    "  /text2 <Text>         Text der unteren Zeile (bei /rows 2)\n"
    "  /style <Name>         neon, flap (Klappen), crt (Monitor), vfd, led, lcd oder matrix (Punktmatrix)\n"
    "  /styles <Liste>       eingeschaltete Stile, z. B. /styles flap,vfd,led (BOOT wechselt nur zwischen ihnen)\n"
    "  /color <RRGGBB>       Primaerfarbe des Stils (z.B. /color 2060FF)\n"
    "  /background <RRGGBB>  Sekundaerfarbe des Stils, auto = automatisch\n"
    "  /ghost <0-30>         Helligkeit unbeleuchteter Segmente in % (0 = aus)\n"
    "  /chars <3-" CHARS_MAX_STR ">         Zeichen je Zeile\n"
    "  /rows <1|2>           ein- oder zweizeilig\n"
    "  /width <30-90>        Zeichenbreite in % der Hoehe\n"
    "  /thickness <5-20>     Strichstaerke in % der Hoehe\n"
    "  /slant <0-30>         Schraegstellung in %\n"
    "  /brightness <5-100>   Helligkeit in %\n"
    "  /speed <1-10>         Lauftext-Geschwindigkeit (Zeichen/s)\n"
    "  /gap <0-10>           Leerstellen vor Neustart des Lauftexts\n"
    "  /fade <0-500>         Ueberblendung je Lauftext-Schritt in ms (0 = aus)\n"
    "  /flip <0|1>           Anzeige um 180 Grad drehen\n"
    "  /wifi <SSID> [Passw]  mit WLAN verbinden (ohne SSID: alle vergessen)\n"
    "  /hotspot <SSID> [PW]  eigenen Hotspot einstellen (ohne PW = offen, sonst min. 8 Zeichen)\n"
    "  /lang <de|en>         Sprache von Konsole und Display-Meldungen (language)\n"
    "  /info                 Einstellungen und Netzwerk anzeigen\n"
    "  /defaults             Darstellung auf Standard (Text und WLAN bleiben)\n"
    "  /reset                Werkseinstellungen (alles, auch Text und WLAN)\n"
    "  /restart              Controller neu starten\n"
    "  /help                 diese Hilfe"));
}

static void printInfo() {
  Serial.println(F("Textdisplay " FIRMWARE_VERSION));
  Serial.printf("Board: %s\n", BOARD_NAME);
  Serial.printf(L("Stil: %s (eingeschaltet: %s), Text: %s\n", "Style: %s (switched on: %s), text: %s\n"), STYLE_KEYS[cfg.style], stylesList().c_str(), cfg.text.c_str());
  if (cfg.rows > 1) Serial.printf(L("Text Zeile 2: %s\n", "Text row 2: %s\n"), cfg.text2.c_str());
  Serial.printf(L("Primaerfarbe %06X, Sekundaerfarbe %s, unbeleuchtet %d%%\n", "Primary color %06X, secondary color %s, unlit %d%%\n"), (unsigned)cfg.c1[cfg.style],
                cfg.c2[cfg.style] < 0 ? L("automatisch", "automatic") : hexColor(cfg.c2[cfg.style]).c_str(), cfg.ghost);
  Serial.printf(L("Zeilen %d, Zeichen je Zeile %d (max. %d), Breite %d%%, Staerke %d%%, Schraeg %d%%, Hell %d%%\n",
                  "Rows %d, characters per row %d (max. %d), width %d%%, thickness %d%%, slant %d%%, brightness %d%%\n"),
                cfg.rows, cfg.chars, CHARS_MAX, cfg.width, cfg.thick, cfg.slant, cfg.bright);
  Serial.printf(L("Tempo %d Zeichen/s, Abstand %d Leerstellen, Ueberblendung %d ms, gedreht %d\n",
                  "Speed %d characters/s, gap %d blanks, cross-fade %d ms, rotated %d\n"), cfg.speed, cfg.gap, cfg.fade, cfg.flip);
  Serial.printf(L("Hotspot: %s (Passwort: %s) -> http://%s/\n", "Hotspot: %s (password: %s) -> http://%s/\n"), cfg.apSsid.c_str(),
                cfg.apPass.length() ? cfg.apPass.c_str() : L("(offen)", "(open)"), WiFi.softAPIP().toString().c_str());
  for (int i = 0; i < net::count(); i++) Serial.printf(L("Gespeichertes WLAN: %s\n", "Saved Wi-Fi: %s\n"), net::ssid(i).c_str());
  if (net::online())
    Serial.printf(L("WLAN: %s, http://%s/ bzw. http://%s.local/\n", "Wi-Fi: %s, http://%s/ or http://%s.local/\n"),
                  WiFi.SSID().c_str(), WiFi.localIP().toString().c_str(), names::host().c_str());
  Serial.printf(L("Sprache: %s (/lang de|en)\n", "Language: %s (/lang de|en)\n"), langEn() ? "English" : "Deutsch");
}

static bool isNumber(const String &s) {
  if (s.isEmpty()) return false;
  for (size_t i = 0; i < s.length(); i++) if (!isdigit((uint8_t)s[i])) return false;
  return true;
}

static bool isColor(String s) {
  if (s.startsWith("#")) s = s.substring(1);
  if (s.length() != 6) return false;
  for (size_t i = 0; i < s.length(); i++) if (!isxdigit((uint8_t)s[i])) return false;
  return true;
}

static void setText(const String &t, int row = 1) {
  (row == 2 ? cfg.text2 : cfg.text) = t;
  applyConfig(false);
  saveConfig();
  if (row == 2) Serial.printf(L("Text Zeile 2 gespeichert: %s\n", "Text row 2 saved: %s\n"), cfg.text2.c_str());
  else Serial.printf(L("Text gespeichert: %s\n", "Text saved: %s\n"), cfg.text.c_str());
  if (row == 2 && cfg.rows < 2) Serial.println(L("Hinweis: Zeile 2 erscheint erst mit /rows 2", "Note: row 2 only appears with /rows 2"));
}

// Zeilen, die mit "/" beginnen, sind Befehle (z.B. "/brightness 50").
// Alles andere wird direkt als neuer Text uebernommen und gespeichert.
static void handleCommand(String line) {
  line.trim();
  if (line.isEmpty()) return;
  if (!line.startsWith("/")) { setText(line); return; }
  line = line.substring(1);
  int sp = line.indexOf(' ');
  String cmd = sp < 0 ? line : line.substring(0, sp);
  String arg = sp < 0 ? "" : line.substring(sp + 1);
  cmd.toLowerCase();
  arg.trim();
  bool num = isNumber(arg), col = isColor(arg), none = arg.isEmpty();
  bool flag = arg == "0" || arg == "1";
  bool geo = false;

  if (cmd == "text") { setText(arg); return; }
  if (cmd == "text2") { setText(arg, 2); return; }
  else if (cmd == "style" && !none) {
    int st = -1;
    for (int i = 0; i < ST_COUNT; i++) if (arg == STYLE_KEYS[i]) st = i;
    if (st < 0) { Serial.println(L("Fehler: /style neon|flap|crt|vfd|led|lcd|matrix", "Error: /style neon|flap|crt|vfd|led|lcd|matrix")); return; }
    cfg.style = st; cfg.styles |= 1 << st; geo = true;
  }
  else if (cmd == "styles" && !none) {
    int m = parseStyles(arg);
    if (!m) { Serial.println(L("Fehler: /styles neon,flap,crt,vfd,led,lcd,matrix (mindestens einer)", "Error: /styles neon,flap,crt,vfd,led,lcd,matrix (at least one)")); return; }
    cfg.styles = m;
    if (!(m >> cfg.style & 1)) nextStyle();
    geo = true;
  }
  else if (cmd == "color" && col) cfg.c1[cfg.style] = parseColor(arg);
  else if (cmd == "background" && (col || arg == "auto")) cfg.c2[cfg.style] = arg == "auto" ? -1 : (int32_t)parseColor(arg);
  else if (cmd == "ghost" && num) cfg.ghost = arg.toInt();
  else if (cmd == "chars" && num) { cfg.chars = arg.toInt(); geo = true; }
  else if (cmd == "rows" && num) { cfg.rows = arg.toInt(); geo = true; }
  else if (cmd == "width" && num) { cfg.width = arg.toInt(); geo = true; }
  else if (cmd == "thickness" && num) { cfg.thick = arg.toInt(); geo = true; }
  else if (cmd == "slant" && num) { cfg.slant = arg.toInt(); geo = true; }
  else if (cmd == "brightness" && num) cfg.bright = arg.toInt();
  else if (cmd == "speed" && num) cfg.speed = arg.toInt();
  else if (cmd == "gap" && num) cfg.gap = arg.toInt();
  else if (cmd == "fade" && num) cfg.fade = arg.toInt();
  else if (cmd == "flip" && flag) cfg.flip = arg == "1";
  else if ((cmd == "wifi" || cmd == "hotspot") && !none) {
    int s2 = arg.indexOf(' ');
    String ssid = s2 < 0 ? arg : arg.substring(0, s2);
    String pw = s2 < 0 ? "" : arg.substring(s2 + 1);
    if (cmd == "wifi") {
      if (!net::validNet(ssid, pw)) Serial.println(L("Fehler: /wifi <SSID> [Passwort mit 8 bis 63 Zeichen]", "Error: /wifi <SSID> [password with 8 to 63 characters]"));
      else if (!net::add(ssid, pw)) Serial.println(L("Schon 8 Netze gespeichert, /wifi allein loescht alle", "8 networks saved already, /wifi alone deletes them all"));
      else net::reconnect();
      return;
    }
    if (pw.length() && (pw.length() < 8 || pw.length() > 63)) {
      Serial.println(L("Fehler: /hotspot <SSID> [Passwort mit min. 8 Zeichen]", "Error: /hotspot <SSID> [password with min. 8 characters]"));
      return;
    }
    cfg.apSsid = ssid; cfg.apPass = pw;
    saveConfig();
    net::setHotspot(cfg.apSsid, cfg.apPass);
    Serial.println("OK");
    return;
  }
  else if (cmd == "wifi" && none) {          // "/wifi" allein: alle WLANs vergessen
    net::clear();
    net::reconnect();
    Serial.println(L("WLANs entfernt", "Wi-Fi networks removed"));
    return;
  }
  else if (cmd == "lang" && (arg == "de" || arg == "en")) {
    cfg.lang = arg;
    saveConfig();
    applyConfig(true);
    net::setEnglish(langEn());
    Serial.println(L("Sprache: Deutsch", "Language: English"));
    return;
  }
  else if (cmd == "info" && none) { printInfo(); return; }
  else if (cmd == "defaults" && none) { resetLookToDefaults(); return; }
  else if (cmd == "reset" && none) {
    factoryErase();
    Serial.println(L("Werkseinstellungen geladen, starte neu ...", "Factory settings loaded, restarting ..."));
    delay(300);
    ESP.restart();
  }
  else if (cmd == "restart" && none) ESP.restart();
  else if ((cmd == "help" || cmd == "?") && none) { printHelp(); return; }
  else {
    Serial.printf(L("Unbekannter Befehl oder falsche Angabe: /%s  (/help zeigt alle Befehle)\n", "Unknown command or invalid value: /%s  (/help lists all commands)\n"), line.c_str());
    return;
  }

  applyConfig(geo);
  saveConfig();
  Serial.println("OK");
}

static void pollSerial() {
  static String buf;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r' || c == '\n') {
      if (buf.length()) handleCommand(buf);
      buf = "";
    } else if (buf.length() < MAX_TEXT_LEN + 20) {
      buf += c;
    }
  }
}

// ---------------------------------------------------------------- BOOT-Taste
// Einfacher Klick:   naechster Stil (mit seinen typischen Farben, wird gespeichert).
// Doppelklick:       WLAN-Informationen als Lauftext ein-/ausblenden.
// 1 s halten:        beim Loslassen Anzeige um 180 Grad drehen (wird gespeichert).
// Lang halten (5 s): WLAN-Passwort des Hotspots zuruecksetzen (Hotspot wieder offen).
//                  In den letzten 3 s zeigt das Display "3", "2", "1".

#define DEBOUNCE_MS     30
#define DOUBLECLICK_MS  400
#define CLICK_MAX_MS    500      // laenger gedrueckt = kein Klick
#define ROTATE_MS       1000     // so lange halten fuer die Drehung (bis der Countdown beginnt)
#define LONGPRESS_MS    5000     // so lange halten fuer Passwort-Reset
#define COUNTDOWN_MS    3000     // Countdown in den letzten 3 Sekunden

static void onSingleClick() {
  nextStyle();
  applyConfig(true);
  saveConfig();
  Serial.printf(L("Taste: Stil %s\n", "Button: style %s\n"), STYLE_KEYS[cfg.style]);
}

static void onRotate() {
  cfg.flip = !cfg.flip;
  applyConfig(false);
  saveConfig();
  Serial.printf(L("Taste: Anzeige gedreht (%d)\n", "Button: display rotated (%d)\n"), cfg.flip);
}

static void onDoubleClick() {
  if (overlayUntil) {                     // Info laeuft schon -> ausblenden
    overlayUntil = 0;
    scrollPos = 0;
  } else {
    showOverlay(networkInfo(), 30000);
  }
  Serial.println(L("Taste: WLAN-Info", "Button: Wi-Fi info"));
}

static void onLongPress() {
  cfg.apPass = "";
  saveConfig();
  net::setHotspot(cfg.apSsid, "");        // Hotspot sofort ohne Passwort neu starten
  showOverlay(String(L("WLAN-Passwort zurueckgesetzt - Hotspot ", "Wi-Fi password reset - hotspot ")) + cfg.apSsid + L(" ohne Passwort", " without password"), 20000);
  Serial.println(L("Taste: WLAN-Passwort zurueckgesetzt, Hotspot ist offen", "Button: Wi-Fi password reset, hotspot is open"));
}

static void pollButton() {
  static bool stable = false, lastRaw = false, longFired = false;
  static uint32_t lastChange = 0, firstRelease = 0, pressStart = 0;
  static uint8_t clicks = 0;
  uint32_t now = millis();

  bool raw = digitalRead(BUTTON_PIN) == LOW;
  if (raw != lastRaw) { lastRaw = raw; lastChange = now; }
  if (now - lastChange >= DEBOUNCE_MS && raw != stable) {
    stable = raw;
    if (stable) {                         // Taste gedrueckt
      pressStart = now;
      longFired = false;
    } else {                              // Taste losgelassen
      countdownSec = 0;                   // Countdown (falls aktiv) abbrechen
      uint32_t held = now - pressStart;
      if (!longFired && held <= CLICK_MAX_MS) {
        clicks++;
        firstRelease = now;
        if (clicks >= 2) { clicks = 0; onDoubleClick(); }
      } else {
        clicks = 0;
        if (!longFired && held >= ROTATE_MS && held < LONGPRESS_MS - COUNTDOWN_MS) onRotate();
      }
    }
  }

  if (stable && !longFired) {
    uint32_t held = now - pressStart;
    if (held >= LONGPRESS_MS) {
      longFired = true;
      countdownSec = 0;
      clicks = 0;
      onLongPress();
    } else if (held >= LONGPRESS_MS - COUNTDOWN_MS) {
      countdownSec = (LONGPRESS_MS - held + 999) / 1000;   // 3, 2, 1
    }
  }

  if (clicks == 1 && !stable && now - firstRelease > DOUBLECLICK_MS) {
    clicks = 0;
    onSingleClick();
  }
}

// ---------------------------------------------------------------- Hauptprogramm

void setup() {
  Serial.begin(115200);
  logbook::begin();
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  loadConfig();
  lcd.begin();
  applyConfig(true);
  renderFrame(0);
  setupNetwork();
  delay(200);
  printHelp();
  printInfo();
  lastFrame = millis();
}

void loop() {
  net::loop(millis());
  server.handleClient();
  if (restartAt && int32_t(millis() - restartAt) >= 0) { if (eraseAll) factoryErase(); ESP.restart(); }
  if (reconnectAt && int32_t(millis() - reconnectAt) >= 0) { reconnectAt = 0; net::reconnect(); }
  if (hotspotAt && int32_t(millis() - hotspotAt) >= 0) { hotspotAt = 0; net::setHotspot(cfg.apSsid, cfg.apPass); }
  pollSerial();

  pollButton();


  uint32_t now = millis();
  if (now - lastFrame >= 20) {             // ca. 50 Bilder pro Sekunde
    renderFrame((now - lastFrame) / 1000.0f);
    lastFrame = now;
  }
  delay(1);
}
