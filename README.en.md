# Textdisplay

🇩🇪 [Deutsch](README.md) · 🇬🇧 **English**

A small display that shows any text in the style of old displays (neon, split-flap, CRT monitor, VFD, LED, LCD or dot matrix), for the
**Waveshare ESP32-S2-LCD-0.96** and the **LILYGO T-Display-S3**.

![Preview](docs/readme/display.png)

**[Project page with browser installation](https://h0lzh0lz.github.io/esp32-textdisplay/?lang=en)** · **[Demo](https://h0lzh0lz.github.io/esp32-textdisplay/demo/)**

> **Status:** tested on the board. The styles split-flap, VFD, LCD and dot matrix (from 1.2) as well as neon, CRT monitor and the primary and secondary color (from 1.4) have only been checked on the PC and in the demo.

## Features

Firmware for the **Waveshare ESP32-S2-LCD-0.96** (ESP32-S2, 0.96″ IPS LCD 160×80, ST7735S, default)
and alternatively for the **LILYGO T-Display-S3** (ESP32-S3, 1.9″ IPS LCD 320×170, ST7789).
It shows a freely configurable text in the style of an old display. There are seven **styles**, in the
order of their history:

- **Neon:** glowing tubes in front of a brick wall, as on neon signs
- **Split-flap:** as at the station, the flaps turn over with every change
- **CRT monitor:** glowing letters on an old screen, with scan lines, a darker edge and a blinking cursor
- **VFD:** blue-green glowing 16-segment characters with grid and filaments, as in a video recorder
- **LED:** glowing 16-segment characters
- **LCD:** dark segments with a shadow on a light background, as on calculators and digital watches
- **Dot matrix:** glowing dots, 5 × 7 per character; scrolling text moves dot by dot (default: at first only this one is switched on)

Each style has two colors, as on the retro clock: the **primary color** (what glows; for split-flap the flaps)
and the **secondary color** (the background, the wall for neon, the letters for split-flap). You can pick one of eight
colors or your own; the secondary color can also stay “Automatic” and then matches the primary color.
Each style keeps its own colors, from the factory those of its original. Under **Switched-on styles** each style can be switched on and off (at least one
stays on): switched-off styles are missing from the choice, and the BOOT button skips them. The text is stored
permanently. If it is too long for the display, it scrolls through character by character without
pausing, like on a real segment display; after a configurable number of blanks (default 3) the text
starts again. Each step is briefly cross-faded (adjustable, can be switched off). As long as no text
has been saved, the display shows the Wi-Fi name and the address of the settings page.

Optionally the display shows **two rows** (both the same size, the same number of characters per row).
Each row then gets its own text (web page: fields “Row 1” and “Row 2”, console: `/text2` for the
lower row); if a row is too long, it scrolls on its own. The T-Display-S3 fits up to 8 characters
per row, the small display up to 6.

## Installation

In detail in **[FLASHEN.md](FLASHEN.md)** (German). In short:
- **Web browser** (Chrome/Edge): use the project page https://h0lzh0lz.github.io/esp32-textdisplay/
  (choose the board there). Or write the matching file from **Releases → latest** with the
  [Espressif web flasher](https://espressif.github.io/esptool-js/) at address `0x0`:
  `textdisplay.bin` for the Waveshare ESP32-S2-LCD-0.96 (default),
  `textdisplay-t-display-s3.bin` for the LILYGO T-Display-S3.
- **Arduino IDE:** download the ZIP (release `Textdisplay-Arduino.zip` or *Code → Download ZIP*),
  open `Textdisplay/Textdisplay.ino`, board **ESP32S2 Dev Module** or **LilyGo T-Display-S3**,
  *USB CDC On Boot*: **Enabled**. The matching display is detected automatically from the chip.
- **PlatformIO:** `pio run -e esp32s2-lcd -t upload` or `pio run -e t-display-s3 -t upload`

**When flashing for the first time:** hold **BOOT**, briefly press **RESET**, then release BOOT.
After flashing press **RESET** once (on the T-Display-S3 the button is called **RST**).

## Operation

> **Only want to change the text?** There is a simple step-by-step [guide](ANLEITUNG.md) (German)
> and a **quick guide for printing** (one A4 sheet, double-sided, with pictures): [docs/Anleitung-A4-EN.pdf](docs/Anleitung-A4-EN.pdf),
> in German: [docs/Anleitung-A4.pdf](docs/Anleitung-A4.pdf).

### Web page (recommended)
1. The display opens its own Wi-Fi hotspot:
   **SSID `Textdisplay`**, **without a password by default**.
   A password (at least 8 characters) can be set in the *Wi-Fi* section of the web page:
   untick “Hotspot without password (open)”, enter a password, then
   “Save hotspot”. Ticking the box again returns to the open
   hotspot. `/reset` in the console also restores the default (open).
2. Connect your phone. The settings page usually opens automatically (captive portal),
   otherwise open **http://192.168.4.1** in the browser.
3. There you can set the text, colors, character size, width, stroke thickness, slant, brightness,
   scroll speed, gap, cross-fade and rotation. Changes take effect immediately and are
   saved automatically.
4. Optionally an existing Wi-Fi network (e.g. at home) can be entered in the *Wi-Fi* section. The display is then also
   reachable at **http://textdisplay.local** (or its IP address).
   Several boards on the same network number themselves: the first is called `textdisplay-1.local`, the second `textdisplay-2.local`. The first one also answers to `textdisplay.local`. Under **Status**, **Log** and **Reset** you see the connection and the messages of the board, restart it or delete everything.

The settings page is available in German and English (menu **☰** at the top left: language, light/dark appearance and the sections, which collapse one by one or all at once); until you choose, it follows the language of your phone. At the top a live preview of the display stays in place while scrolling. Under **Help** in the menu the quick guide can be downloaded as a PDF; it is part of the firmware, so this also works without internet (when built with the Arduino IDE the link points to the project page).
The switch applies to the whole device: messages on the display (e.g. Wi-Fi info) and the serial console follow (in the console: `/lang de` or `/lang en`).

**BOOT button:**
- **press once briefly:** next switched-on style (neon → split-flap → CRT monitor → VFD → LED → LCD → dot matrix → neon), each with its colors; stays saved
- **hold for about 1 second and release:** rotate the text by 180° (stays saved)
- **press twice quickly (double click):** show the hotspot name, the password if set, and the IP addresses as scrolling text. Another double click hides the info again, otherwise it disappears after 30 seconds.
- **hold for 5 seconds:** reset the hotspot's Wi-Fi password (hotspot without password again).
  During the last 3 seconds the display counts down 3 – 2 – 1; releasing earlier cancels. The hotspot
  name and all other settings are kept.

### Serial console (USB, 115200 baud)
e.g. Arduino Serial Monitor or `pio device monitor`.

**Change the text:** simply type the text and press Enter, e.g. `Hello world`. It is shown and saved
immediately.

**Commands start with `/`**, e.g. `/brightness 50`. Commands are not case-sensitive.
An unknown command or an invalid value gives an error message, the text stays unchanged.
`/help` lists all commands.

| Input | Effect | Values | Default |
|---|---|---|---|
| `Hello world` | set the text (anything not starting with `/`) | max. 200 characters | – |
| `/text <text>` | set a text that itself starts with `/`; `/text` alone clears the text | max. 200 characters | – |
| `/text2 <text>` | text of the lower row (with `/rows 2`); `/text2` alone clears it | max. 200 characters | – |
| `/style <name>` | style: `neon`, `flap` (split-flap), `crt` (CRT monitor), `vfd`, `led`, `lcd` or `matrix` (dot matrix); also switches it on | | `matrix` |
| `/styles <list>` | switched-on styles, e.g. `/styles flap,vfd,led`; the BOOT button only cycles through these | at least one | `matrix` |
| `/color <RRGGBB>` | primary color of the shown style (what glows; split-flap: the flaps), e.g. `/color 2060FF` | hex color | per style, dot matrix `FFA61A` |
| `/background <RRGGBB>` | secondary color of the shown style (background; neon: wall; split-flap: letters), `auto` = automatic | hex color or `auto` | `auto` |
| `/ghost <n>` | brightness of unlit segments or dots in % of the primary color (always follows the primary color), `0` = hidden; only for segments and dot matrix | 0 – 30 | `10` |
| `/chars <n>` | characters per row (sets the font size) | 3 – 6, T-Display-S3: 3 – 8 | `4` |
| `/rows <1\|2>` | one or two rows, both the same size, each with its own text | 1 / 2 | `1` |
| `/width <n>` | character width in % of the height | 30 – 90 | `66` |
| `/thickness <n>` | stroke thickness in % of the height (dot matrix: dot size) | 5 – 20 | `9` |
| `/slant <n>` | slant in % | 0 – 30 | `8` |
| `/brightness <n>` | brightness in % | 5 – 100 | `80` |
| `/speed <n>` | scroll speed in characters per second | 1 – 10 | `3` |
| `/gap <n>` | blanks before the scrolling text starts again | 0 – 10 | `3` |
| `/fade <n>` | cross-fade per scroll step in ms, `0` = off (at most half the step duration) | 0 – 500 | `150` |
| `/flip <0\|1>` | rotate the display by 180° | 0 / 1 | `1` |
| `/wifi <SSID> [password]` | save a Wi-Fi network and connect, up to 8 networks; `/wifi` alone forgets them all | | – |
| `/hotspot <SSID> [password]` | set up the own hotspot; open without a password | password min. 8 characters | `Textdisplay`, open |
| `/lang <de\|en>` | language of the console and of messages on the display (e.g. Wi-Fi info); the settings page switches it along with its language | de / en | the language of the settings page when it is first opened, German until then |
| `/info` | show the current settings and network | | |
| `/defaults` | reset the look to defaults; text and Wi-Fi stay | | |
| `/reset` | factory reset (everything, including text and Wi-Fi), then restart | | |
| `/restart` | restart the controller | | |
| `/help` or `/?` | list all commands | | |

Numbers outside the range are set to the nearest allowed value. All changes are shown and saved
immediately.

**Which characters work?** The text is stored in capital letters (also Ä/Ö/Ü; ß becomes SS).
Neon, split-flap, CRT monitor and dot matrix show all characters of the keyboard. With the segment styles (VFD, LED, LCD)
letters, digits, space and
`! " # $ % & ' ( ) * + , - . / < = > ? [ \ ] ^ _ { | }` are shown.
- Umlauts are written as ae/oe/ue, ß as ss and € as EUR, because a 16-segment display has no dots
  above letters. For letters with an accent the accent is simply dropped (é → e).
- All other characters (e.g. emojis, with segments also `:` `;` `@` `~`) are **removed from the text**; double spaces
  created this way are merged.

## Hardware

**Waveshare ESP32-S2-LCD-0.96** (SPI):

| Signal | GPIO |
|---|---|
| LCD SCK | 10 |
| LCD MOSI | 11 |
| LCD CS | 9 |
| LCD DC | 18 |
| LCD RST | 21 |
| LCD backlight | 45 |
| BOOT button | 0 |

**LILYGO T-Display-S3** (8-bit parallel bus):

| Signal | GPIO |
|---|---|
| LCD D0 – D7 | 39, 40, 41, 42, 45, 46, 47, 48 |
| LCD WR / RD | 8 / 9 |
| LCD CS / DC / RST | 6 / 7 / 5 |
| LCD backlight | 38 |
| LCD power (power on) | 15 |
| BOOT button | 0 (the second button, GPIO 14, is not used) |

## Building it yourself

- `Textdisplay/Textdisplay.ino`: main program (Wi-Fi, web server, console, scrolling text)
- `Textdisplay/seg16.h`: 16-segment character set and renderer with anti-aliasing (LED, VFD, LCD)
- `Textdisplay/styles.h`: dot matrix, split-flap, neon and CRT monitor; `matrix5x7.h`, `flapfont.h`, `neonfont.h` and `crtfont.h` are their fonts, generated with `python3 tools/make_fonts.py` (needs `pip install pillow`)
- `Textdisplay/display.h`: picks the display driver matching the chip (ESP32-S2 or ESP32-S3)
- `Textdisplay/st7735.h`: lean driver for the Waveshare display (no external libraries)
- `Textdisplay/st7789_tdisplay_s3.h`: driver for the T-Display-S3 (via `esp_lcd` from ESP-IDF)
- `Textdisplay/webpage.h`: web page
- `Textdisplay/font.h` and `tools/gen_font.py`: font of the settings page, a reduced Raleway (Light and SemiBold as WOFF2, “Textdisplay Sans”). It lives in the firmware so the page also appears in Raleway in the hotspot without internet. Regenerate with `python3 tools/gen_font.py > Textdisplay/font.h` (needs `pip install fonttools brotli`).
- `platformio.ini`: build for both boards (`esp32s2-lcd` and `t-display-s3`)
- `merge_bin.py`: creates the complete firmware `textdisplay.bin` (per board) during the build
- `web/`: project page for GitHub Pages (DE/EN, light/dark) with installing in the browser via ESP Web Tools with board selection (`manifest.json`, `manifest-s3.json`) and a serial console (Web Serial)
- `web/demo/` and `tools/gen_demo.py`: demo page (https://h0lzh0lz.github.io/esp32-textdisplay/demo/): the real settings page from `webpage.h`, whose preview the script simulates and extends with BOOT/RESET buttons and a board selection (dropdown built from the firmware board data) (one page, no device needed; building blocks in `web/demo/demo.html`). The display is ported from the firmware (same pixels); character set, defaults, value ranges and board data are read from the sources by the script. CI generates it on every push (`python3 tools/gen_demo.py site/demo/index.html`).
- `docs/Anleitung-A4.pdf`: guide for printing (2 pages, double-sided) (source: `docs/anleitung-a4/anleitung.html`; English: `docs/Anleitung-A4-EN.pdf` from `anleitung-en.html`;
  open in the browser and print as PDF: A4, margins “None”, background graphics on)
- `fonts/Raleway-VF.ttf`: source for `font.h` (SIL Open Font License, see `fonts/OFL.txt`)
- `docs/anleitung-a4/fonts/`: Raleway font for the guide (SIL Open Font License, see `OFL.txt`)
- `.github/workflows/firmware.yml`: automatic build and release

### Version

The first digit shows the status: `0` not yet tested on the board, `1` tested, `2` tested and based on someone else’s project. The middle one counts larger changes, the last one smaller ones. It counts by itself: every commit that changes code or web pages raises it by one, pure text and documentation changes do not. For a larger change, set the base version `FIRMWARE_VERSION` in `Textdisplay/Textdisplay.ino` by hand, for example to `1.3.0`. `python3 tools/version.py` shows the current number. On the device it is listed under “Status” on the settings page and at the end of the Wi-Fi info on the display (double-click `BOOT`).

## Origin and licenses

MIT, © 2026 Christian Holz ([LICENSE](LICENSE)). Included or used:

| What | Source | License |
|---|---|---|
| Font of the web pages and the guide | [Raleway](https://github.com/impallari/Raleway), reduced in the firmware as “Textdisplay Sans” | [SIL OFL 1.1](fonts/OFL.txt) |
| Split-flap font | [Barlow Condensed](https://github.com/jpt/barlow) SemiBold, as a bitmap in the firmware | [SIL OFL 1.1](tools/fonts/OFL.txt) |
| Neon font | [Inter](https://github.com/rsms/inter) Thin, thickened, as a bitmap in the firmware | [SIL OFL 1.1](tools/fonts/OFL-Inter.txt) |
| CRT monitor font | [JetBrains Mono](https://github.com/JetBrains/JetBrainsMono) Bold, as a bitmap in the firmware | [SIL OFL 1.1](tools/fonts/OFL-JetBrainsMono.txt) |
| Browser installation | [ESP Web Tools](https://github.com/esphome/esp-web-tools) with German texts added | [Apache 2.0](web/ewt/LICENSE) |
| Arduino | [arduino-esp32](https://github.com/espressif/arduino-esp32) | LGPL 2.1 |
