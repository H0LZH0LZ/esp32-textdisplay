# CLAUDE.md – esp32-textdisplay

Text oder Uhrzeit als 16-Segment-Anzeige auf kleinen ESP32-Boards. Aufbau, Bedienung und Technik stehen in [`README.md`](README.md).

## Zusammenarbeit
- Antworte auf Deutsch und eher knapp. Commit-Texte auf Deutsch.
- Jede inhaltliche Änderung in beiden Sprachen: `README.md` und `README.en.md`, Projektseite, Demo.
- Schreibe nie „am Gerät getestet“, bevor der Nutzer es bestätigt hat.

## Projektseite (gilt für alle ESP-Projekte)
- **Links & Dokumente** in fester Reihenfolge: Demo, GitHub, Schnellstart (PDF), „Installieren“ (Im Browser, Arduino IDE, PlatformIO), „Vorbilder und Quellen“. Die Demo steht nur dort als Kachel, kein eigener Knopf.
- **Querformat ist Standard** (Wunsch des Nutzers): Grundeinstellung, Demo, Bilder und Anleitungen zeigen das Display quer, USB-Buchse rechts, KEY oben, BOOT unten.
- **Board in Demo und README:** Die Demo bekommt es über `web/board.css` (nur dort, nicht in der Firmware). README-Bilder liegen mit Board in `docs/readme/`: Bild in `web/` ändern, dann `python3 tools/make_board_images.py`.
- **Menü der Einstellungsseite in allen Projekten gleich** (Wunsch des Nutzers, nur die Oszi-Uhr darf abweichen): Sprache, Darstellung, dann „Abschnitte“ mit dem Eigenen des Projekts, danach WLAN, Status, Protokoll, Zurücksetzen, zuletzt „Hilfe“ mit dem Link zur Projektseite.
- **WLAN in allen Projekten gleich:** bis zu 8 Netze, das stärkste zuerst; der eigene Hotspot bleibt hier immer an. Kein Neustart nach Änderungen.
- **Mehrere Boards im selben Netz nummerieren sich** (Wunsch des Nutzers). `names.h/.cpp` ist in allen Projekten dieselbe Datei: `<Name>-1.local`, `-2.local` …, auf `<Name>.local` hört das erste. Änderungen daran in alle Projekte übernehmen; der Test liegt in `esp32-DigitalRain-Matrix/tests/names/`.
- **Board zeichnen:** T-Display-S3 wie auf den Produktfotos: Platine schwarz, blau ist nur der Streifen am Display. Die Zeichnung steckt als SVG in `docs/anleitung-a4/*.html` (PDF: `node tools/make_anleitung.js`) und als CSS-Hintergrund der Anzeige auf der Projektseite, von dort kopieren.
- **Schnellstart ohne Installationswege:** Schritt 1 verweist nur auf die Links der Projektseite.
- **Links**, die von der Seite wegführen, öffnen einen neuen Tab, Sprünge innerhalb der Seite nicht.
- **Drei Lademöglichkeiten** immer anbieten, in README und Projektseite: im Browser, Arduino IDE, PlatformIO.

## Version (gilt für alle ESP-Projekte)
- `tools/version.py` zählt die letzte Stelle mit jedem Commit an Code oder Webseite selbst hoch. **Nicht von Hand erhöhen.**
- Nur für größere Schritte die Grundversion `FIRMWARE_VERSION` in `Textdisplay/Textdisplay.ino` setzen, letzte Stelle dabei `0` (neue Funktion: `1.3.0`, großer Umbau: `2.0.0`).
- Commits des automatischen Baus enthalten „neu gebaut“ und zählen nicht. Diese Worte sonst in keiner Commit-Nachricht verwenden.
