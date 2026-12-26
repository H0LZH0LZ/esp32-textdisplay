// WLAN: Der Hotspot läuft immer. Zusätzlich verbindet sich das Display mit dem stärksten gespeicherten
// Netz (bis zu 8), auch ohne Neustart. Alles läuft neben der Anzeige her, nichts blockiert.
#pragma once
#include <Arduino.h>

namespace net {
constexpr int MAX_NETS = 8;

void begin(const String& apName, const String& apPass, const String& oldSsid, const String& oldPass);   // old*: Netz einer früheren Version
void setEnglish(bool on);        // Sprache der Meldungen auf der seriellen Konsole
void setHotspot(const String& name, const String& pass);   // sofort, wer verbunden ist, fliegt hinaus
void loop(uint32_t now);
bool online();                   // mit einem gespeicherten Netz verbunden

int    count();
String ssid(int i);
bool   validNet(const String& ssid, const String& pw);
bool   add(const String& ssid, const String& pw);   // false = Liste voll
bool   remove(const String& ssid);
void   clear();
void   reconnect();

struct Found { String ssid; int rssi; bool open; };
void         startScan();
bool         scanning();
int          foundCount();
const Found& found(int i);
}
