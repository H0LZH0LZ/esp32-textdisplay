# CLAUDE.md – esp32-textdisplay

Text als 16-Segment-Anzeige auf kleinen ESP32-Boards. Aufbau, Bedienung und Technik stehen in [`README.md`](README.md).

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
- **Tasten am gezeichneten Board** (Wunsch des Nutzers): Auf Projektseite und Demo bedient man BOOT und KEY direkt am gemalten Board, darunter stehen nur zwei Textzeilen und keine Knöpfe. Das macht `tasten.js`, in allen Projekten dieselbe Datei; Änderungen in alle übernehmen. Auf dem Gerät selbst bleiben die Knöpfe, dort ist kein Board gezeichnet.
- **Schnellstart ohne Installationswege:** Schritt 1 verweist nur auf die Links der Projektseite.
- **Links**, die von der Seite wegführen, öffnen einen neuen Tab, Sprünge innerhalb der Seite nicht.
- **Drei Lademöglichkeiten** immer anbieten, in README und Projektseite: im Browser, Arduino IDE, PlatformIO.

## Version (gilt für alle ESP-Projekte)
- **Vorne:** `0` = noch nie am Board getestet. Nach dem Test `1` = eigenes Projekt oder `2` = baut auf einem fremden Projekt auf. Umstellen nur, wenn der Nutzer den Test bestätigt hat, die beiden anderen Stellen bleiben dabei. Die Zahl fällt nie zurück, auch wenn später Ungetestetes dazukommt. **Dieses Projekt: `1`** (eigenes Projekt).
- **Mitte:** größere Änderung, also etwas Neues, das man bemerkt (neuer Stil, neue Ansicht, neue Einstellung). Dafür in der Grundversion `FIRMWARE_VERSION` in `Textdisplay/Textdisplay.ino` die mittlere Stelle um eins erhöhen und die letzte auf `0` setzen. Mehrere Neuerungen, die zusammen hochgeladen werden, zählen einmal.
- **Hinten:** kleinere Änderung (Fehler, Aussehen, Texte). `tools/version.py` zählt sie mit jedem Commit an Code oder Webseite selbst hoch. **Nicht von Hand erhöhen.**
- Im Zweifel ist es eine kleinere Änderung.
- **Nummer sichtbar** (Wunsch des Nutzers): Jede Firmware zeigt ihre Nummer an, auf der Webseite des Geräts unter „Status“ und auf dem Display in der WLAN-Info oder beim Einschalten. Immer `FIRMWARE_VERSION` benutzen, nie eine Zahl von Hand eintragen.
- Commits des automatischen Baus enthalten „neu gebaut“ und zählen nicht. Diese Worte sonst in keiner Commit-Nachricht verwenden.
