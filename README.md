# Textdisplay

🇩🇪 **Deutsch** · 🇬🇧 [English](README.en.md)

Kleines Display, das einen frei einstellbaren Text im Stil alter Anzeigen zeigt (Neon, Klappen, Röhrenmonitor, VFD, LED, LCD oder Punktmatrix), für das
**Waveshare ESP32-S2-LCD-0.96** und das **LILYGO T-Display-S3**.

![Vorschau](docs/readme/display.png)

**[Projektseite mit Installation im Browser](https://h0lzh0lz.github.io/esp32-textdisplay/?lang=de)** · **[Demo](https://h0lzh0lz.github.io/esp32-textdisplay/demo/)**

> **Stand:** am Board getestet. Die Stile Klappen, VFD, LCD und Punktmatrix (ab 1.2) sowie Neon, Röhrenmonitor und die Primär- und Sekundärfarbe (ab 1.4) sind nur am PC und in der Demo geprüft.

## Funktionen

Firmware für das **Waveshare ESP32-S2-LCD-0.96** (ESP32-S2, 0,96″ IPS-LCD 160×80, ST7735S, Standard)
und alternativ für das **LILYGO T-Display-S3** (ESP32-S3, 1,9″ IPS-LCD 320×170, ST7789).
Sie zeigt einen frei einstellbaren Text im Stil einer alten Anzeige. Zur Wahl stehen sieben **Stile**,
in der Reihenfolge ihrer Geschichte:

- **Neon:** Leuchtröhren mit Schein vor einer Ziegelwand, wie bei Leuchtreklamen
- **Klappen:** Fallblattanzeige wie am Bahnhof, bei jedem Wechsel fallen die Blätter um
- **Röhrenmonitor:** Leuchtschrift auf einem alten Bildschirm, mit Bildzeilen, dunklerem Rand und blinkendem Cursor
- **VFD:** blaugrün leuchtende 16-Segment-Zeichen mit Gitter und Heizdrähten, wie im Videorekorder
- **LED:** leuchtende 16-Segment-Zeichen
- **LCD:** dunkle Segmente mit Schatten auf hellem Grund, wie bei Taschenrechner und Digitaluhr
- **Punktmatrix:** Leuchtpunkte, 5 × 7 je Zeichen; Lauftext wandert Punkt für Punkt (Standard: anfangs ist nur sie eingeschaltet)

Jeder Stil hat zwei Farben, wie bei der Retro-Uhr: die **Primärfarbe** (was leuchtet, bei den Klappen die Klappen)
und die **Sekundärfarbe** (der Hintergrund, bei Neon die Wand, bei den Klappen die Schrift). Zur Wahl stehen acht
Farben oder eine eigene; die Sekundärfarbe kann auch „Automatisch“ bleiben und passt sich dann der Primärfarbe an.
Jeder Stil merkt sich seine Farben, ab Werk die seines Vorbilds. Unter **Eingeschaltete Stile** lässt sich jeder Stil an- und abwählen (mindestens einer
bleibt an): Ausgeschaltete fehlen in der Auswahl, und die BOOT-Taste überspringt sie. Der Text wird dauerhaft
gespeichert. Ist er zu lang für das Display, läuft er wie bei einer echten Segmentanzeige zeichenweise und ohne Pause durch; nach einigen
einstellbaren Leerstellen (Standard 3) folgt wieder der Textanfang. Jeder Schritt wird kurz überblendet
(einstellbar, auch abschaltbar). Solange noch kein Text gespeichert ist, zeigt das Display den
WLAN-Namen und die Adresse der Einstellungsseite an.

Wahlweise ist die Anzeige **zweizeilig** (beide Zeilen gleich groß, gleich viele Zeichen je Zeile).
Jede Zeile bekommt dann ihren eigenen Text (Weboberfläche: Felder „Zeile 1“ und „Zeile 2“, Konsole:
`/text2` für die untere Zeile); ist eine Zeile zu lang, läuft sie für sich als Lauftext durch. Das
T-Display-S3 schafft bis zu 8 Zeichen je Zeile, das kleine Display bis zu 6.

## Installation

Ausführlich in **[FLASHEN.md](FLASHEN.md)**. Kurz zusammengefasst:
- **Webbrowser** (Chrome/Edge): aus **Releases → latest** die passende Datei mit dem
  [Espressif Web-Flasher](https://espressif.github.io/esptool-js/) an Adresse `0x0` schreiben:
  `textdisplay.bin` für das Waveshare ESP32-S2-LCD-0.96 (Standard),
  `textdisplay-t-display-s3.bin` für das LILYGO T-Display-S3.
  Oder die Projektseite https://h0lzh0lz.github.io/esp32-textdisplay/ nutzen (Board dort auswählen, Chrome oder Edge).
- **Arduino IDE:** ZIP herunterladen (Release `Textdisplay-Arduino.zip` oder *Code → Download ZIP*),
  `Textdisplay/Textdisplay.ino` öffnen, Board **ESP32S2 Dev Module** bzw. **LilyGo T-Display-S3**,
  *USB CDC On Boot*: **Enabled**. Das passende Display wird automatisch am Chip erkannt.
- **PlatformIO:** `pio run -e esp32s2-lcd -t upload` bzw. `pio run -e t-display-s3 -t upload`

**Beim ersten Flashen:** **BOOT** gedrückt halten, kurz **RESET** drücken, dann BOOT loslassen.
Nach dem Flashen einmal **RESET** drücken (beim T-Display-S3 heißt die Taste **RST**).

## Bedienung

> **Nur den Text ändern?** Dafür gibt es die einfache Schritt-für-Schritt-[ANLEITUNG](ANLEITUNG.md)
> und eine **Kurzanleitung zum Ausdrucken** (ein DIN-A4-Blatt, beidseitig, mit Bildern): [docs/Anleitung-A4.pdf](docs/Anleitung-A4.pdf),
> auf Englisch: [docs/Anleitung-A4-EN.pdf](docs/Anleitung-A4-EN.pdf).

### Weboberfläche (empfohlen)
1. Das Display startet einen eigenen WLAN-Hotspot:
   **SSID `Textdisplay`**, in der **Standardeinstellung ohne Passwort**.
   Ein Passwort (min. 8 Zeichen) lässt sich im Abschnitt *WLAN* der Weboberfläche festlegen:
   Haken bei „Hotspot ohne Passwort“ entfernen, Passwort eingeben, „Hotspot speichern“.
   Haken wieder setzen = zurück zum offenen Hotspot. Auch `/reset` in der Konsole stellt den
   Standard (offen) wieder her.
2. Mit dem Handy verbinden. Die Einstellungsseite öffnet sich meist automatisch (Captive Portal),
   sonst im Browser **http://192.168.4.1** aufrufen.
3. Dort lassen sich Text, Farben, Zeichengröße, Breite, Strichstärke, Schrägstellung, Helligkeit,
   Lauftext-Tempo, Abstand, Überblendung und Drehung einstellen. Änderungen wirken sofort und werden
   automatisch gespeichert.
4. Optional kann im Abschnitt *WLAN* ein vorhandenes WLAN (z. B. zu Hause) eingetragen werden. Das Display ist dann
   zusätzlich unter **http://textdisplay.local** (bzw. seiner IP-Adresse) erreichbar.
   Mehrere Boards im selben Netz nummerieren sich selbst: Das erste heißt `textdisplay-1.local`, das zweite `textdisplay-2.local`. Auf `textdisplay.local` hört das erste. Unter **Status**, **Protokoll** und **Zurücksetzen** siehst du Verbindung und Meldungen des Boards, startest es neu oder löschst alles.

Die Einstellungsseite gibt es auf Deutsch und Englisch (Menü **☰** oben links: Sprache, Darstellung hell/dunkel und die Abschnitte, die sich einzeln oder alle zusammen einklappen lassen); bis zur Auswahl folgt sie der Sprache des Handys. Oben steht eine Live-Vorschau des Displays, die beim Scrollen stehen bleibt. Im Menü unter **Hilfe** lässt sich die Kurzanleitung als PDF herunterladen; sie ist in der Firmware enthalten und klappt daher auch ohne Internet (beim Bauen mit der Arduino IDE verweist der Link auf die Projektseite).
Die Umschaltung gilt fürs ganze Gerät: Meldungen auf dem Display (z. B. WLAN-Info) und die serielle Konsole wechseln mit (in der Konsole: `/lang de` bzw. `/lang en`).

**BOOT-Taste:**
- **einmal kurz drücken:** nächster eingeschalteter Stil (Neon → Klappen → Röhrenmonitor → VFD → LED → LCD → Punktmatrix → Neon), jeweils mit seinen Farben; bleibt gespeichert
- **etwa 1 Sekunde halten und loslassen:** Schrift um 180° drehen (bleibt gespeichert)
- **zweimal schnell drücken (Doppelklick):** Hotspot-Name, ggf. Passwort und IP-Adressen als Lauftext anzeigen. Ein erneuter Doppelklick blendet die Info wieder aus, sonst verschwindet sie nach 30 Sekunden.
- **5 Sekunden gedrückt halten:** WLAN-Passwort des Hotspots zurücksetzen (Hotspot wieder ohne Passwort).
  In den letzten 3 Sekunden zählt das Display 3 – 2 – 1 herunter, Loslassen vorher bricht ab. Name des Hotspots
  und alle anderen Einstellungen bleiben erhalten.

### Serielle Konsole (USB, 115200 Baud)
z. B. Arduino Serial Monitor oder `pio device monitor`.

**Text ändern:** einfach den Text eintippen und Enter drücken, z. B. `Hallo Welt`. Er wird sofort
angezeigt und gespeichert.

**Befehle beginnen mit `/`**, z. B. `/brightness 50`. Groß-/Kleinschreibung ist bei Befehlen egal.
Ein unbekannter Befehl oder eine falsche Angabe ergibt eine Fehlermeldung, der Text bleibt
unverändert. `/help` zeigt alle Befehle.

| Eingabe | Wirkung | Werte | Standard |
|---|---|---|---|
| `Hallo Welt` | Text setzen (alles ohne `/` am Anfang) | max. 200 Zeichen | – |
| `/text <Text>` | Text setzen, der selbst mit `/` beginnt; `/text` allein löscht den Text | max. 200 Zeichen | – |
| `/text2 <Text>` | Text der unteren Zeile (bei `/rows 2`); `/text2` allein löscht ihn | max. 200 Zeichen | – |
| `/style <Name>` | Stil: `neon`, `flap` (Klappen), `crt` (Röhrenmonitor), `vfd`, `led`, `lcd` oder `matrix` (Punktmatrix); schaltet ihn auch ein | | `matrix` |
| `/styles <Liste>` | eingeschaltete Stile, z. B. `/styles flap,vfd,led`; die BOOT-Taste wechselt nur zwischen ihnen | mind. einer | `matrix` |
| `/color <RRGGBB>` | Primärfarbe des gezeigten Stils (was leuchtet; Klappen: die Klappen), z. B. `/color 2060FF` | Hex-Farbe | je Stil, Punktmatrix `FFA61A` |
| `/background <RRGGBB>` | Sekundärfarbe des gezeigten Stils (Hintergrund; Neon: Wand; Klappen: Schrift), `auto` = automatisch | Hex-Farbe oder `auto` | `auto` |
| `/ghost <n>` | Helligkeit der unbeleuchteten Segmente bzw. Punkte in % der Primärfarbe (Farbe folgt immer der Primärfarbe), `0` = ausgeblendet; nur bei Segmenten und Punktmatrix | 0 – 30 | `10` |
| `/chars <n>` | Zeichen je Zeile (bestimmt die Schriftgröße) | 3 – 6, T-Display-S3: 3 – 8 | `4` |
| `/rows <1\|2>` | ein- oder zweizeilig, beide Zeilen gleich groß, jede mit eigenem Text | 1 / 2 | `1` |
| `/width <n>` | Zeichenbreite in % der Höhe | 30 – 90 | `66` |
| `/thickness <n>` | Strichstärke in % der Höhe (Punktmatrix: Punktgröße) | 5 – 20 | `9` |
| `/slant <n>` | Schrägstellung in % | 0 – 30 | `8` |
| `/brightness <n>` | Helligkeit in % | 5 – 100 | `80` |
| `/speed <n>` | Lauftext-Geschwindigkeit in Zeichen pro Sekunde | 1 – 10 | `3` |
| `/gap <n>` | Leerstellen, bevor der Lauftext neu beginnt | 0 – 10 | `3` |
| `/fade <n>` | Überblendung je Lauftext-Schritt in ms, `0` = aus (höchstens die halbe Schrittdauer) | 0 – 500 | `150` |
| `/flip <0\|1>` | Anzeige um 180° drehen | 0 / 1 | `1` |
| `/wifi <SSID> [Passwort]` | WLAN speichern und verbinden, bis zu 8 Netze; `/wifi` allein vergisst alle | | – |
| `/hotspot <SSID> [Passwort]` | eigenen Hotspot einstellen; ohne Passwort offen | Passwort min. 8 Zeichen | `Textdisplay`, offen |
| `/lang <de\|en>` | Sprache der Konsole und der Meldungen auf dem Display (z. B. WLAN-Info); die Einstellungsseite stellt sie beim Umschalten der Sprache mit um | de / en | beim ersten Öffnen der Einstellungsseite deren Sprache, bis dahin Deutsch |
| `/info` | aktuelle Einstellungen und Netzwerk anzeigen | | |
| `/defaults` | Darstellung auf Standard zurücksetzen; Text und WLAN bleiben | | |
| `/reset` | Werkseinstellungen (alles, auch Text und WLAN), danach Neustart | | |
| `/restart` | Controller neu starten | | |
| `/help` oder `/?` | alle Befehle anzeigen | | |

Zahlen außerhalb des Bereichs werden auf den nächsten erlaubten Wert gesetzt. Alle Änderungen
werden sofort angezeigt und gespeichert.

**Welche Zeichen gehen?** Der Text wird in Großbuchstaben gespeichert (auch Ä/Ö/Ü; ß wird zu SS).
Neon, Klappen, Röhrenmonitor und Punktmatrix zeigen alle Zeichen der Tastatur. Bei den Segment-Stilen (VFD, LED, LCD)
werden Buchstaben, Ziffern, Leerzeichen und
`! " # $ % & ' ( ) * + , - . / < = > ? [ \ ] ^ _ { | }`.
- Umlaute werden als ae/oe/ue geschrieben, ß als ss und € als EUR, weil eine 16-Segment-Anzeige
  keine Punkte über Buchstaben hat. Bei Buchstaben mit Akzent fällt der Akzent einfach weg (é → e).
- Alle anderen Zeichen (z. B. Emojis, bei den Segmenten auch `:` `;` `@` `~`) werden **aus dem Text entfernt**, dabei
  entstehende doppelte Leerzeichen werden zusammengefasst.

## Hardware

**Waveshare ESP32-S2-LCD-0.96** (SPI):

| Signal | GPIO |
|---|---|
| LCD SCK | 10 |
| LCD MOSI | 11 |
| LCD CS | 9 |
| LCD DC | 18 |
| LCD RST | 21 |
| LCD Hintergrundbeleuchtung | 45 |
| BOOT-Taste | 0 |

**LILYGO T-Display-S3** (8-Bit-Parallelbus):

| Signal | GPIO |
|---|---|
| LCD D0 – D7 | 39, 40, 41, 42, 45, 46, 47, 48 |
| LCD WR / RD | 8 / 9 |
| LCD CS / DC / RST | 6 / 7 / 5 |
| LCD Hintergrundbeleuchtung | 38 |
| LCD-Versorgung (Power on) | 15 |
| BOOT-Taste | 0 (die zweite Taste, GPIO 14, wird nicht benutzt) |

## Selbst bauen

- `Textdisplay/Textdisplay.ino`: Hauptprogramm (WLAN, Webserver, Konsole, Lauftext)
- `Textdisplay/seg16.h`: 16-Segment-Zeichensatz und Renderer mit Kantenglättung (LED, VFD, LCD)
- `Textdisplay/styles.h`: Punktmatrix, Klappen, Neon und Röhrenmonitor; `matrix5x7.h`, `flapfont.h`, `neonfont.h` und `crtfont.h` sind deren Schriften, erzeugt mit `python3 tools/make_fonts.py` (braucht `pip install pillow`)
- `Textdisplay/display.h`: wählt den Display-Treiber passend zum Chip (ESP32-S2 oder ESP32-S3)
- `Textdisplay/st7735.h`: schlanker Treiber für das Waveshare-Display (ohne externe Bibliotheken)
- `Textdisplay/st7789_tdisplay_s3.h`: Treiber für das T-Display-S3 (über `esp_lcd` aus dem ESP-IDF)
- `Textdisplay/webpage.h`: Weboberfläche
- `Textdisplay/font.h` und `tools/gen_font.py`: Schrift der Einstellungsseite, eine verkleinerte Raleway (Light und SemiBold als WOFF2, „Textdisplay Sans“). Sie liegt in der Firmware, damit die Seite auch im Hotspot ohne Internet in Raleway erscheint. Neu erzeugen mit `python3 tools/gen_font.py > Textdisplay/font.h` (braucht `pip install fonttools brotli`).
- `platformio.ini`: Build für beide Boards (`esp32s2-lcd` und `t-display-s3`)
- `merge_bin.py`: erzeugt beim Build die Komplett-Firmware `textdisplay.bin` (je Board)
- `web/`: Projektseite für GitHub Pages (DE/EN, hell/dunkel) mit Installieren im Browser per ESP Web Tools mit Board-Auswahl (`manifest.json`, `manifest-s3.json`) und serieller Konsole (Web Serial)
- `web/demo/` und `tools/gen_demo.py`: Demo-Seite (https://h0lzh0lz.github.io/esp32-textdisplay/demo/): die echte Einstellungsseite aus `webpage.h`, deren Vorschau das Skript simuliert und um BOOT/RESET-Tasten und eine Board-Auswahl (Dropdown aus den Board-Daten der Firmware) ergänzt (eine Seite, ganz ohne Gerät; Bausteine in `web/demo/demo.html`). Die Anzeige ist aus der Firmware portiert (gleiche Pixel); Zeichensatz, Standardwerte, Wertebereiche und Board-Daten liest das Skript aus den Quellen. CI erzeugt sie bei jedem Push (`python3 tools/gen_demo.py site/demo/index.html`).
- `docs/Anleitung-A4.pdf`: Anleitung zum Ausdrucken (2 Seiten, beidseitig) (Quelle: `docs/anleitung-a4/anleitung.html`; englisch: `docs/Anleitung-A4-EN.pdf` aus `anleitung-en.html`;
  im Browser öffnen und als PDF drucken: A4, Ränder „Keine“, Hintergrundgrafiken an)
- `fonts/Raleway-VF.ttf`: Quelle für `font.h` (SIL Open Font License, siehe `fonts/OFL.txt`)
- `docs/anleitung-a4/fonts/`: Schrift Raleway für die Anleitung (SIL Open Font License, siehe `OFL.txt`)
- `.github/workflows/firmware.yml`: automatischer Build und Release

### Version

Die erste Stelle zeigt den Stand: `0` noch nicht am Board getestet, `1` getestet, `2` getestet und auf einem fremden Projekt aufgebaut. Die mittlere zählt größere Änderungen, die letzte kleinere. Diese zählt von selbst: Jeder Commit mit einer Änderung an Code oder Webseite erhöht sie um eins, reine Text- und Doku-Änderungen nicht. Für eine größere Änderung setzt man die Grundversion `FIRMWARE_VERSION` in `Textdisplay/Textdisplay.ino` von Hand, zum Beispiel auf `1.3.0`. `python3 tools/version.py` zeigt die aktuelle Nummer. Auf dem Gerät steht sie unter „Status“ auf der Einstellungsseite und am Ende der WLAN-Info auf dem Display (Doppelklick auf `BOOT`).

## Herkunft und Lizenzen

MIT, © 2026 Christian Holz ([LICENSE](LICENSE)). Darin enthalten oder verwendet:

| Was | Woher | Lizenz |
|---|---|---|
| Schrift der Webseiten und der Anleitung | [Raleway](https://github.com/impallari/Raleway), in der Firmware verkleinert als „Textdisplay Sans“ | [SIL OFL 1.1](fonts/OFL.txt) |
| Schrift der Klappen | [Barlow Condensed](https://github.com/jpt/barlow) SemiBold, in der Firmware als Bitmap | [SIL OFL 1.1](tools/fonts/OFL.txt) |
| Schrift von Neon | [Inter](https://github.com/rsms/inter) Thin, nachgezogen, in der Firmware als Bitmap | [SIL OFL 1.1](tools/fonts/OFL-Inter.txt) |
| Schrift des Röhrenmonitors | [JetBrains Mono](https://github.com/JetBrains/JetBrainsMono) Bold, in der Firmware als Bitmap | [SIL OFL 1.1](tools/fonts/OFL-JetBrainsMono.txt) |
| Installation im Browser | [ESP Web Tools](https://github.com/esphome/esp-web-tools) mit deutschen Texten | [Apache 2.0](web/ewt/LICENSE) |
| Arduino | [arduino-esp32](https://github.com/espressif/arduino-esp32) | LGPL 2.1 |
