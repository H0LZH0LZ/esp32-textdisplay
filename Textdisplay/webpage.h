// Weboberflaeche (wird vom Controller ausgeliefert)
#pragma once
#include <Arduino.h>

static const char INDEX_HTML[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="de"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Textdisplay</title>
<script>/* Hell/Dunkel: wie die Demo-/Projektseite, sonst nach Systemeinstellung */
function thm(t){var d=document.documentElement;t==="light"||t==="dark"?d.setAttribute("data-theme",t):d.removeAttribute("data-theme")}
try{thm(localStorage.getItem("textdisplay.theme"));if(localStorage.getItem("textdisplay.navoff")==="1")document.documentElement.classList.add("navoff")}catch(e){}</script>
<style>
@font-face{font-family:'Textdisplay Sans';src:url(font.woff2) format('woff2');font-weight:300 500;font-display:swap}
@font-face{font-family:'Textdisplay Sans';src:url(font-600.woff2) format('woff2');font-weight:600 900;font-display:swap}
/* Gestaltung wie Projektseite und Demo (Siemens-iX-Stil): Farben nur ueber Variablen, 4 px Radius, flache Karten */
:root{color-scheme:light dark;--rad:4px;--bg:#f2f2f5;--card:#fff;--card2:#f2f2f5;--fg:#000;--mute:#38383d;--line:#e3e3e8;--hov:#e9e9ee;--acc:#b23a26;--accfg:#fff;--ok:#1e7e34;--err:#c62828}
:root[data-theme=light]{color-scheme:light}
:root[data-theme=dark]{color-scheme:dark;--bg:#000;--card:#1c1c1e;--card2:#000;--fg:#fff;--mute:#d0d0d6;--line:#2c2c2e;--hov:#2c2c2e;--acc:#f0604a;--accfg:#0b0b0d;--ok:#30d158;--err:#ff6b6b}
@media(prefers-color-scheme:dark){:root:not([data-theme=light]){--bg:#000;--card:#1c1c1e;--card2:#000;--fg:#fff;--mute:#d0d0d6;--line:#2c2c2e;--hov:#2c2c2e;--acc:#f0604a;--accfg:#0b0b0d;--ok:#30d158;--err:#ff6b6b}}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--fg);font:300 16px/1.45 'Textdisplay Sans',system-ui,sans-serif;letter-spacing:.01em;
 font-variant-numeric:lining-nums;-webkit-font-smoothing:antialiased;-webkit-text-size-adjust:100%;
 padding:env(safe-area-inset-top,0) env(safe-area-inset-right,0) env(safe-area-inset-bottom,0) env(safe-area-inset-left,0)}
input,button{font-family:inherit;letter-spacing:inherit;color:inherit}
b,strong{font-weight:600}
:focus-visible{outline:2px solid var(--acc);outline-offset:1px}
h1{position:sticky;top:0;z-index:40;display:flex;align-items:center;gap:12px;height:64px;margin:0;padding:0 16px 0 10px;
 background:var(--card);border-bottom:1px solid var(--line);font-size:17px;font-weight:600}
main{max-width:640px;margin:0 auto;padding:8px 16px 16px}
h2{font-size:18px;font-weight:700;margin:24px 0 8px;scroll-margin-top:calc(72px + var(--stick,0px))}
.card{background:var(--card);border:1px solid var(--line);border-radius:var(--rad);padding:2px 16px 16px}
label{display:block;margin:14px 0 6px;font-size:14px;color:var(--mute)}
input[type=text],input[type=password]{width:100%;min-height:44px;padding:10px 12px;font-size:17px;font-weight:400;
 border:1px solid var(--line);border-bottom-color:var(--mute);border-radius:var(--rad);background:var(--card2)}
input[type=text]:focus,input[type=password]:focus{outline:2px solid var(--acc);outline-offset:-1px}
#text,#text2{text-transform:uppercase}
input[type=range]{width:100%;height:28px;margin:0;accent-color:var(--acc)}
input[type=checkbox]{accent-color:var(--acc);width:20px;height:20px;margin:0;flex:none}
input[type=color]{width:100%;height:44px;padding:4px;border:1px solid var(--line);border-radius:var(--rad);background:var(--card2)}
.row{display:flex;gap:12px;flex-wrap:wrap;align-items:flex-end}.row>div{flex:1;min-width:120px}
.sel{display:block;width:100%;min-height:44px;padding:0 10px;font:inherit;font-size:16px;color:var(--fg);background:var(--card2);border:1px solid var(--line);border-radius:var(--rad)}
.inl{display:flex;gap:8px;align-items:center}.inl .sel{flex:1}.inl input[type=color]{width:64px;flex:none}
button{display:block;width:100%;min-height:44px;margin-top:16px;padding:10px 16px;font-size:16px;font-weight:600;
 border:1px solid transparent;border-radius:var(--rad);background:var(--acc);color:var(--accfg);cursor:pointer}
button:hover{filter:brightness(1.08)}
button.sec{background:var(--card2);color:var(--fg);border-color:var(--line)}button.sec:hover{background:var(--hov);filter:none}
.seg{display:flex;border:1px solid var(--line);border-radius:var(--rad);overflow:hidden;background:var(--card2)}
.seg input{position:absolute;opacity:0;pointer-events:none}
.seg label{flex:1;display:flex;align-items:center;justify-content:center;min-height:44px;margin:0;font-size:16px;color:var(--fg);cursor:pointer}
.seg label+input+label{border-left:1px solid var(--line)}.seg input:checked+label{background:var(--acc);color:var(--accfg);font-weight:600}
.seg input:focus-visible+label{outline:2px solid var(--acc);outline-offset:-2px}
/* Wert rechts neben dem Regler, die Beschriftung bekommt die ganze Breite */
.rng{display:flex;align-items:center;gap:12px}.rng input{flex:1;min-width:0}
.val{flex:none;min-width:2.2em;text-align:right;color:var(--fg);font-weight:600;font-variant-numeric:tabular-nums}
.chk{display:flex;align-items:center;gap:10px;min-height:44px;margin-top:8px}.chk label{margin:0;font-size:16px;color:var(--fg)}
.fields{display:grid;grid-template-columns:repeat(auto-fit,minmax(140px,1fr));column-gap:12px}.fields .chk{margin-top:0}
small{display:block;margin-top:8px;font-size:14px;line-height:1.4;color:var(--mute)}
#msg{margin-top:8px;color:var(--ok);font-weight:400}#msg:empty{display:none}#msg.err{color:var(--err)}
/* Meldung zum automatischen Speichern: kurz unten eingeblendet */
#msg{position:fixed;left:50%;bottom:calc(16px + env(safe-area-inset-bottom,0px));z-index:30;max-width:calc(100% - 32px);margin:0;padding:8px 14px;transform:translateX(-50%);background:var(--card);border:1px solid var(--line);border-radius:var(--rad);box-shadow:0 2px 10px rgba(0,0,0,.18);font-size:15px;pointer-events:none;transition:opacity .3s}
#msg.gone{opacity:0}
.act{margin-top:24px}.act button{margin-top:0}#info{margin-top:16px}
footer{text-align:center;font-size:12px;color:var(--mute);opacity:.7;padding:8px 16px 24px}
#prog{position:fixed;top:0;left:0;right:0;z-index:50;height:3px;background:var(--acc);transform:scaleX(0);transform-origin:left;pointer-events:none}
#menuBtn{width:44px;min-height:44px;height:44px;margin:0;padding:0;border:0;background:transparent;color:var(--fg);font-size:22px;font-weight:400;flex:none}
#menuBtn:hover{background:var(--hov);filter:none}#menuBtn .x{display:none}
#nav{position:fixed;top:0;bottom:0;left:0;z-index:34;width:min(78vw,280px);padding:76px 12px 24px;background:var(--card);
 border-right:1px solid var(--line);overflow-y:auto;overscroll-behavior:contain;transform:translateX(-105%);visibility:hidden;transition:transform .25s,visibility .25s}
html.navopen #nav{transform:none;visibility:visible}html.navopen #menuBtn .m{display:none}html.navopen #menuBtn .x{display:inline}
#shade{position:fixed;inset:0;z-index:33;background:rgba(0,0,0,.35);opacity:0;visibility:hidden;transition:opacity .25s,visibility .25s}
html.navopen #shade{opacity:1;visibility:visible}
#nav label{margin:0 0 12px;font-size:13px}
#nav select{display:block;width:100%;min-height:44px;margin-top:4px;padding:0 10px;font:inherit;font-size:16px;color:var(--fg);
 background:var(--card2);border:1px solid var(--line);border-radius:var(--rad)}
#nav h3{margin:18px 0 6px;padding-top:14px;border-top:1px solid var(--line);font-size:13px;font-weight:600;letter-spacing:.06em;text-transform:uppercase;color:var(--mute)}
#nav a{display:flex;align-items:center;min-height:44px;padding:6px 10px;border-radius:var(--rad);color:var(--fg);text-decoration:none}
#nav a:hover{background:var(--hov)}#nav a.cur{background:var(--hov);color:var(--acc);font-weight:600}
@media(min-width:1100px){#nav{top:64px;width:280px;padding-top:16px;z-index:20;transform:none;visibility:visible}
 .navoff #nav{transform:translateX(-105%);visibility:hidden}#shade{display:none}
 main{margin-left:calc(280px + max(0px,(100vw - 920px) / 2))}footer{margin-left:280px}main,footer{transition:margin-left .25s}
 .navoff main{margin-left:calc((100vw - 640px) / 2)}.navoff footer{margin-left:0}}
/* Abschnitte auf- und zuklappen */
h2.coll{position:relative;display:flex;align-items:center;min-height:52px;margin:12px 0 4px;padding-right:44px;cursor:pointer;-webkit-user-select:none;user-select:none;-webkit-tap-highlight-color:transparent}
/* Pfeile im Kasten (32 px), Einzel- und Doppelpfeil gleich breit und gleich dick */
h2.coll::before,#allBtn{position:absolute;right:0;top:50%;transform:translateY(-50%);width:32px;height:32px;border:1px solid var(--line);border-radius:var(--rad);background:var(--card)}
h2.coll::before{content:''}h2.coll:hover::before,#allBtn:hover{background:var(--hov);filter:none}
h2.coll::after,#allBtn::after{content:'';position:absolute;top:calc(50% - 10px);right:6px;width:20px;height:20px;background:var(--acc);transition:transform .2s;-webkit-mask:url("data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 24 24' fill='none' stroke='black' stroke-width='3.4' stroke-linecap='round' stroke-linejoin='round'%3E%3Cpath d='M5 9l7 7 7-7'/%3E%3C/svg%3E") center/contain no-repeat;mask:url("data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 24 24' fill='none' stroke='black' stroke-width='3.4' stroke-linecap='round' stroke-linejoin='round'%3E%3Cpath d='M5 9l7 7 7-7'/%3E%3C/svg%3E") center/contain no-repeat}
h2.coll[aria-expanded=true]::after,#allBtn.open::after{transform:rotate(180deg)}
h2.coll[aria-expanded=false]+*{display:none}
/* Doppelpfeil in der Zeile des ersten Abschnitts, links neben dessen Pfeil */
h2.coll:has(#allBtn){padding-right:84px}h2.coll:has(#allBtn:hover)::before{background:var(--card)}
#allBtn{right:40px;min-height:0;margin:0;padding:0}#allBtn::after{top:5px;right:5px;-webkit-mask:url("data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 24 24' fill='none' stroke='black' stroke-width='3.4' stroke-linecap='round' stroke-linejoin='round'%3E%3Cpath d='M5 5l7 7 7-7M5 12l7 7 7-7'/%3E%3C/svg%3E") center/contain no-repeat;mask:url("data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 24 24' fill='none' stroke='black' stroke-width='3.4' stroke-linecap='round' stroke-linejoin='round'%3E%3Cpath d='M5 5l7 7 7-7M5 12l7 7 7-7'/%3E%3C/svg%3E") center/contain no-repeat}
/* Vorschau des Displays: bleibt beim Scrollen oben stehen */
.pcbbox{position:sticky;top:64px;z-index:6;margin:0 -16px;padding:8px 16px;background:var(--bg);border-bottom:1px solid var(--line)}
.pcb{display:flex;gap:8px;padding:8px;background:#15161a;border-radius:8px;box-shadow:inset 0 0 0 1px #2a2c33}
.bezel{flex:1;min-width:0;aspect-ratio:2/1;max-height:min(24vh,190px);padding:6px;background:#050505;border-radius:var(--rad);box-shadow:inset 0 0 0 1px #222}
#lcd{display:block;width:100%;height:100%;object-fit:contain;image-rendering:pixelated;image-rendering:crisp-edges;transition:filter .2s}
.srow{display:flex;justify-content:space-between;gap:12px;padding:10px 0;border-bottom:1px solid var(--line)}.srow:last-child{border-bottom:0}
.srow .v{max-width:60%;text-align:right;font-weight:600;overflow-wrap:anywhere}
#log{max-height:300px;overflow:auto;margin:14px 0 0;padding:10px 12px;border:1px solid var(--line);border-radius:var(--rad);background:var(--card2);font:12.5px/1.5 ui-monospace,Menlo,Consolas,monospace;white-space:pre-wrap;overflow-wrap:anywhere}
.nl{list-style:none;margin:0;padding:0}.nl li{display:flex;align-items:center;justify-content:space-between;gap:8px;min-height:48px;border-bottom:1px solid var(--line)}
.nl button{flex:none;width:auto;margin:0}.nl .tap{cursor:pointer}#wstat{margin:10px 0 0}form form,section>form{margin-top:18px;padding-top:6px;border-top:1px solid var(--line)}
</style></head><body>
<div id="prog"></div>
<h1><button type="button" id="menuBtn" aria-controls="nav" aria-expanded="false" aria-label="Menü / Menu"><span class="m">☰</span><span class="x">✕</span></button><span>Textdisplay</span></h1>
<nav id="nav" aria-hidden="true" aria-label="Menü / Menu">
<label>Sprache / Language<select id="langSel"><option value="de">Deutsch</option><option value="en">English</option></select></label>
<label>Darstellung / Appearance<select id="themeSel"><option value="auto">Automatisch</option><option value="light">Hell</option><option value="dark">Dunkel</option></select></label>
<h3 data-i="secs">Abschnitte</h3>
<a href="#s_text" data-i="txt">Text</a><a href="#s_look" data-i="look">Aussehen</a><a href="#s_scroll" data-i="scroll">Lauftext</a><a href="#s_wifi" data-i="wifi">WLAN</a><a href="#s_status">Status</a><a href="#s_logt" data-i="s_logt">Protokoll</a><a href="#s_reset" data-i="s_reset">Zurücksetzen</a>
<h3 data-i="help">Hilfe</h3>
<a id="manual" href="Anleitung-A4.pdf" target="_blank" data-i="manual">Anleitung (PDF) ↗</a>
<a id="proj" href="https://h0lzh0lz.github.io/esp32-textdisplay/" target="_blank" rel="noopener" data-i="proj">Projektseite ↗</a>
</nav>
<div id="shade"></div>
<main>
<div class="pcbbox" id="display"><div class="pcb"><div class="bezel"><canvas id="lcd" width="160" height="80" role="img" aria-label="Display"></canvas></div></div></div>
<button type="button" class="sec" id="allBtn"></button>
<form id="f">
<h2 id="s_text" data-i="txt">Text</h2>
<section class="card">
<label for="text" id="l_text">Angezeigter Text</label>
<input type="text" id="text" name="text" maxlength="200" placeholder="z. B. Hallo Welt" data-p="ex">
<div id="row2"><label for="text2" data-i="row2">Zeile 2</label>
<input type="text" id="text2" name="text2" maxlength="200"></div>
<small data-i="h_text">Zu lange Texte laufen automatisch als Lauftext durch, bei zwei Zeilen jede Zeile für sich.
Zwei Zeilen werden unten bei <b>Aussehen → Zeilen</b> eingestellt.</small>
</section>

<h2 id="s_look" data-i="look">Aussehen</h2>
<section class="card">
<label for="style" data-i="style" style="margin-top:0">Stil</label>
<select id="style" name="style" class="sel"></select>
<small id="h_style"></small>
<label for="c1Sel" data-i="c1">Primärfarbe</label>
<div class="inl"><select id="c1Sel" class="sel"></select><input type="color" id="c1" aria-label="Eigene Farbe"></div>
<label for="c2Sel" data-i="c2">Sekundärfarbe</label>
<div class="inl"><select id="c2Sel" class="sel"></select><input type="color" id="c2" aria-label="Eigene Farbe"></div>
<input type="hidden" name="c1" id="c1v"><input type="hidden" name="c2" id="c2v">
<small id="h_color"></small>
<label for="ghost" id="l_ghost">Helligkeit unbeleuchteter Segmente (%, 0 = aus)</label>
<div class="rng" id="b_ghost"><input type="range" name="ghost" id="ghost" min="0" max="30"><span class="val" id="v_ghost"></span></div>
<label data-i="styles">Eingeschaltete Stile</label>
<div class="fields" id="stylesOn">
<div class="chk"><input type="checkbox" id="so_neon" value="neon"><label for="so_neon">Neon</label></div>
<div class="chk"><input type="checkbox" id="so_flap" value="flap"><label for="so_flap" data-i="so_flap">Klappen</label></div>
<div class="chk"><input type="checkbox" id="so_crt" value="crt"><label for="so_crt" data-i="so_crt">Röhrenmonitor</label></div>
<div class="chk"><input type="checkbox" id="so_vfd" value="vfd"><label for="so_vfd">VFD</label></div>
<div class="chk"><input type="checkbox" id="so_led" value="led"><label for="so_led">LED</label></div>
<div class="chk"><input type="checkbox" id="so_lcd" value="lcd"><label for="so_lcd">LCD</label></div>
<div class="chk"><input type="checkbox" id="so_matrix" value="matrix"><label for="so_matrix" data-i="so_matrix">Punktmatrix</label></div>
</div>
<small data-i="h_styles">Nur eingeschaltete Stile stehen oben zur Wahl, und nur zwischen ihnen wechselt die BOOT-Taste.</small>
<label data-i="rows">Zeilen</label>
<div class="seg"><input type="radio" name="rows" id="r1" value="1"><label for="r1" data-i="r1">1 Zeile</label><input type="radio" name="rows" id="r2" value="2"><label for="r2" data-i="r2">2 Zeilen</label></div>
<label data-i="chars">Zeichen je Zeile (Größe der Schrift)</label>
<div class="seg" id="charsSeg"><input type="radio" name="chars" id="c3" value="3"><label for="c3">3</label><input type="radio" name="chars" id="c4" value="4"><label for="c4">4</label><input type="radio" name="chars" id="c5" value="5"><label for="c5">5</label><input type="radio" name="chars" id="c6" value="6"><label for="c6">6</label><input type="radio" name="chars" id="c7" value="7"><label for="c7">7</label><input type="radio" name="chars" id="c8" value="8"><label for="c8">8</label></div>
<label for="width" id="l_width">Zeichenbreite (% der Höhe)</label>
<div class="rng" id="b_width"><input type="range" name="width" id="width" min="30" max="90"><span class="val" id="v_width"></span></div>
<label for="thick" id="l_thick">Strichstärke (% der Höhe)</label>
<div class="rng"><input type="range" name="thick" id="thick" min="5" max="20"><span class="val" id="v_thick"></span></div>
<label for="slant" id="l_slant">Schrägstellung (%)</label>
<div class="rng" id="b_slant"><input type="range" name="slant" id="slant" min="0" max="30"><span class="val" id="v_slant"></span></div>
<label for="bright" data-i="bright">Helligkeit (%)</label>
<div class="rng"><input type="range" name="bright" id="bright" min="5" max="100"><span class="val" id="v_bright"></span></div>
</section>

<h2 id="s_scroll" data-i="scroll">Lauftext</h2>
<section class="card">
<label for="speed" data-i="speed">Geschwindigkeit (Zeichen pro Sekunde)</label>
<div class="rng"><input type="range" name="speed" id="speed" min="1" max="10"><span class="val" id="v_speed"></span></div>
<label for="gap" data-i="gap">Leerstellen bis zum Neustart</label>
<div class="rng"><input type="range" name="gap" id="gap" min="0" max="10"><span class="val" id="v_gap"></span></div>
<label for="fade" id="l_fade">Überblendung je Schritt (ms, 0 = aus)</label>
<div class="rng" id="b_fade"><input type="range" name="fade" id="fade" min="0" max="500" step="10"><span class="val" id="v_fade"></span></div>
<div class="chk"><input type="checkbox" id="flip" name="flip"><label for="flip" data-i="flip">Anzeige um 180° drehen</label></div>
</section>
</form>

<h2 id="s_wifi" data-i="wifi">WLAN</h2>
<section class="card">
<small data-i="h_wifi">Optional: vorhandene WLANs (z. B. zu Hause), mit denen sich das Display zusätzlich verbindet. Danach ist es dort unter <b>http://textdisplay.local</b> erreichbar. Der Hotspot bleibt an.</small>
<div id="wstat"></div>
<label data-i="nets">Gespeicherte Netze</label>
<ul class="nl" id="nets"></ul>
<button type="button" class="sec" id="scanBtn" data-i="scan">Netze suchen</button>
<ul class="nl" id="found"></ul>
<form id="w" autocomplete="off">
<label for="ssid" data-i="ssid">WLAN-Name (SSID)</label><input type="text" name="ssid" id="ssid" maxlength="32" autocapitalize="none" autocorrect="off" spellcheck="false" required>
<label for="wpw" data-i="pass">WLAN-Passwort</label><input type="password" name="pw" id="wpw" maxlength="63">
<small data-i="h_pass">Für offene Netze leer lassen. Bis zu 8 Netze, das Display nimmt das stärkste.</small>
<button type="submit" class="sec" data-i="wsave">Netz speichern und verbinden</button>
</form>
<form id="nf" autocomplete="off">
<label for="host" data-i="host">Name im Netz</label><input type="text" id="host" maxlength="32" autocapitalize="none" autocorrect="off" spellcheck="false" required>
<small data-i="h_host">Buchstaben, Ziffern und Bindestrich. Mehrere Boards im selben Netz nummerieren sich selbst: Das erste heißt …-1.local, das nächste -2. Auf den Namen ohne Nummer hört das erste.</small>
<button type="submit" class="sec" data-i="save">Speichern</button>
</form>
<form id="h" autocomplete="off">
<label for="apssid" data-i="apssid">Hotspot-Name</label><input type="text" name="apssid" id="apssid" maxlength="32" required>
<div class="chk"><input type="checkbox" id="apopen" name="apopen" value="1"><label for="apopen" data-i="apopen">Hotspot ohne Passwort (offen)</label></div>
<div id="appw"><label data-i="appass">Hotspot-Passwort (min. 8 Zeichen)</label><input type="password" name="appass" maxlength="63" autocomplete="new-password" placeholder="(unverändert)" data-p="unch"></div>
<button type="submit" class="sec" data-i="hsave">Hotspot speichern</button>
</form>
</section>
<h2 id="s_status">Status</h2>
<section class="card" id="status"></section>

<h2 id="s_logt" data-i="s_logt">Protokoll</h2>
<section class="card"><pre id="log" tabindex="0"></pre></section>

<h2 id="s_reset" data-i="s_reset">Zurücksetzen</h2>
<section class="card">
<button type="button" class="sec" id="defaults" data-i="defaults">Einstellungen auf Standard</button>
<small data-i="h_defaults">Setzt Farben, Schrift, Helligkeit, Lauftext und Drehung zurück. Text und WLAN bleiben erhalten.</small>
<button type="button" class="sec" id="restartBtn" data-i="rst">Neu starten</button>
<button type="button" class="sec" id="facBtn" data-i="fac">Alles löschen, auch das WLAN</button>
</section>
<div id="msg"></div>
</main>
<footer>© Christian Holz</footer>
<script>
// Sprache: Deutsch steht im HTML, Englisch kommt aus EN. Gewaehlte Sprache bleibt im Browser.
const EN={txt:'Text',secs:'Sections',help:'Help',manual:'Manual (PDF) ↗',ex:'e.g. Hello world',unch:'(unchanged)',row2:'Row 2',
h_text:'Texts that are too long scroll automatically, with two rows each row on its own. Two rows are set below under <b>Look → Rows</b>.',
look:'Look',style:'Style',styles:'Switched-on styles',so_flap:'Split-flap',so_matrix:'Dot matrix',so_crt:'CRT monitor',c1:'Primary color',c2:'Secondary color',h_styles:'Only switched-on styles can be chosen above, and the BOOT button only cycles through them.',bg:'Background',ghost:'Brightness of unlit segments (%, 0 = off)',
rows:'Rows',r1:'1 row',r2:'2 rows',chars:'Characters per row (font size)',
bright:'Brightness (%)',
scroll:'Scrolling text',speed:'Speed (characters per second)',gap:'Blanks before restarting',
flip:'Rotate the display by 180°',s_logt:'Log',s_reset:'Reset',proj:'Project page ↗',rst:'Restart',fac:'Delete everything, including Wi-Fi',defaults:'Settings to defaults',
h_defaults:'Resets colors, font, brightness, scrolling and rotation. Text and Wi-Fi are kept.',
wifi:'Wi-Fi',h_wifi:'Optional: existing Wi-Fi networks (e.g. at home) the display also connects to. It is then reachable there at <b>http://textdisplay.local</b>. The hotspot stays on.',nets:'Saved networks',scan:'Search networks',h_pass:'Leave empty for open networks. Up to 8 networks, the display uses the strongest.',
host:'Name in the network',h_host:'Letters, digits and hyphens. Several boards on the same network number themselves: the first is called …-1.local, the next -2. The first one also answers to the name without a number.',save:'Save',hsave:'Save hotspot',
ssid:'Wi-Fi name (SSID)',pass:'Wi-Fi password',apssid:'Hotspot name',apopen:'Hotspot without password (open)',
appass:'Hotspot password (min. 8 characters)',wsave:'Save network and connect'};
const ERR={invalid:['Name 1–32 Zeichen, Passwort leer oder 8–63 Zeichen','Name 1–32 characters, password empty or 8–63 characters'],full:['Schon 8 Netze gespeichert, bitte erst eins löschen','8 networks saved already, please delete one first'],badname:['Nur Buchstaben, Ziffern und Bindestrich','Letters, digits and hyphens only'],pw_short:['Hotspot-Passwort muss mindestens 8 Zeichen haben.','The hotspot password must have at least 8 characters.'],
pw_missing:['Bitte ein Hotspot-Passwort eingeben oder „ohne Passwort“ anhaken.','Please enter a hotspot password or tick “without password”.']};
const LK='textdisplay.lang',$=id=>document.getElementById(id),doc=document.documentElement;
const langSel=$('langSel'),themeSel=$('themeSel'),nav=$('nav'),menuBtn=$('menuBtn');
// Menue: schmal als Schublade, ab 1100 px fest links (einklappbar, gespeichert)
const wide=matchMedia('(min-width:1100px)'),isWide=()=>wide.matches;
function navState(){const o=isWide()?!doc.classList.contains('navoff'):doc.classList.contains('navopen');
 menuBtn.setAttribute('aria-expanded',o);nav.setAttribute('aria-hidden',!o)}
function closeNav(back){doc.classList.remove('navopen');navState();if(back)menuBtn.focus()}
menuBtn.addEventListener('click',()=>{if(isWide()){const off=doc.classList.toggle('navoff');try{localStorage.setItem('textdisplay.navoff',off?'1':'0')}catch(e){}navState()}
 else if(doc.classList.contains('navopen'))closeNav(false);else{doc.classList.add('navopen');navState();setTimeout(()=>langSel.focus(),50)}});
$('shade').addEventListener('click',()=>closeNav(true));
addEventListener('keydown',e=>{if(e.key==='Escape'&&doc.classList.contains('navopen'))closeNav(true)});
wide.addEventListener('change',()=>{doc.classList.remove('navopen');navState()});
// Abschnitte auf-/zuklappen (Klick, Enter, Leertaste) und alle auf einmal
const hs=[...document.querySelectorAll('main h2')],allBtn=$('allBtn');
function tog(h,o){h.setAttribute('aria-expanded',o===undefined?h.getAttribute('aria-expanded')!=='true':o);allLbl()}
function allLbl(){const any=hs.some(h=>h.getAttribute('aria-expanded')==='true'),t=any?T('Alle einklappen','Collapse all'):T('Alle aufklappen','Expand all');
 allBtn.classList.toggle('open',any);allBtn.title=t;allBtn.setAttribute('aria-label',t)}
hs.forEach(h=>{if(h.dataset.i){const t=document.createElement('span');t.dataset.i=h.dataset.i;t.innerHTML=h.innerHTML;h.textContent='';h.appendChild(t);h.removeAttribute('data-i')}
 h.classList.add('coll');h.tabIndex=0;h.setAttribute('role','button');h.setAttribute('aria-expanded','true');
 h.addEventListener('click',()=>tog(h));h.addEventListener('keydown',e=>{if(e.key==='Enter'||e.key===' '){e.preventDefault();tog(h)}})});
hs[0].appendChild(allBtn);allBtn.addEventListener('keydown',e=>e.stopPropagation());
allBtn.addEventListener('click',e=>{e.stopPropagation();const any=hs.some(h=>h.getAttribute('aria-expanded')==='true');hs.forEach(h=>tog(h,!any))});
if(location.hash){const h=document.getElementById(location.hash.slice(1));if(h&&hs.includes(h))tog(h,true)}
// Abschnitt anspringen (klappt ihn auf)
let hold=null;
nav.addEventListener('click',e=>{const a=e.target.closest('a[href^="#"]');if(!a)return;e.preventDefault();
 const t=$(a.getAttribute('href').slice(1));
 tog(t,true);
 t.scrollIntoView({behavior:'smooth',block:'start'});
 if(!isWide())closeNav(false);hold=a;mark(a);setTimeout(()=>{hold=null;spy()},800)});
function mark(a){nav.querySelectorAll('a[href^="#"]').forEach(x=>x.classList.toggle('cur',x===a))}
// Fortschrittsbalken und Menue-Markierung beim Scrollen
function spy(){let line=164,end;
 const se=document.scrollingElement,m=se.scrollHeight-se.clientHeight;end=se.scrollTop>=m-2;
 line+=parseFloat(getComputedStyle(doc).getPropertyValue('--stick'))||0;
 $('prog').style.transform='scaleX('+(m>0?Math.min(1,se.scrollTop/m):0)+')';
 if(hold)return;const as=[...nav.querySelectorAll('a[href^="#"]')];let cur=as[0];
 as.forEach(a=>{if($(a.getAttribute('href').slice(1)).getBoundingClientRect().top<=line)cur=a});
 if(end)cur=as[as.length-1];mark(cur)}
addEventListener('scroll',spy,{capture:true,passive:true});addEventListener('resize',spy);
addEventListener('click',()=>setTimeout(spy,350));
navState();
function msgCls(id,ok){$(id).classList.toggle('err',!ok)}
let lang='de';
try{lang=localStorage.getItem(LK)||''}catch(e){}
let chosen=lang==='de'||lang==='en';   // im Browser schon gewaehlt?
if(!chosen)lang=/^de/i.test(navigator.language||'')?'de':'en';
// Display-Meldungen und Konsole des Geraets in derselben Sprache
function devLang(){fetch('/api/lang',{method:'POST',body:new URLSearchParams({lang})}).catch(()=>{})}
const T=(de,en)=>lang==='en'?en:de;
function setLang(l,keep){lang=l==='en'?'en':'de';document.documentElement.lang=lang;
 if(!keep)try{localStorage.setItem(LK,lang)}catch(e){}
 document.querySelectorAll('[data-i]').forEach(e=>{if(e._de===undefined)e._de=e.innerHTML;e.innerHTML=lang==='en'?EN[e.dataset.i]:e._de});
 document.querySelectorAll('[data-p]').forEach(e=>{if(e._de===undefined)e._de=e.placeholder;e.placeholder=lang==='en'?EN[e.dataset.p]:e._de});
 $('manual').href=lang==='en'?'Anleitung-A4-EN.pdf':'Anleitung-A4.pdf';
 langSel.value=lang;const o=themeSel.options;o[0].text=T('Automatisch','Automatic');o[1].text=T('Hell','Light');o[2].text=T('Dunkel','Dark');
 allLbl();if(typeof f!=='undefined'){rowsVis();styleVis();wstatus();}if(window.uiReady){soVis();colorsAgain()}}
langSel.addEventListener('change',()=>{chosen=true;setLang(langSel.value);devLang()});
// Darstellung: Automatisch / Hell / Dunkel (gleicher Speicher wie Demo und Projektseite)
function thmSel(){let t='auto';try{t=localStorage.getItem('textdisplay.theme')||'auto'}catch(e){}themeSel.value=t==='light'||t==='dark'?t:'auto'}
themeSel.addEventListener('change',()=>{thm(themeSel.value);try{localStorage.setItem('textdisplay.theme',themeSel.value)}catch(e){}});
thmSel();
// andere Fenster derselben Seite (z. B. die Demo) wechseln mit
addEventListener('storage',e=>{if(e.key===LK&&e.newValue&&e.newValue!==lang){chosen=true;setLang(e.newValue,true);devLang()}
 if(e.key==='textdisplay.theme'){thm(e.newValue);thmSel()}});
const f=document.getElementById('f'),w=document.getElementById('w'),h=document.getElementById('h');
const ranges=['ghost','width','thick','slant','bright','speed','gap','fade'];
function hex(n){return '#'+n.toString(16).padStart(6,'0')}
function upd(){ranges.forEach(k=>document.getElementById('v_'+k).textContent=f[k].value)}
// Stile in der Reihenfolge ihrer Geschichte, Namen, typische Primärfarbe (wie Config.c1 der Firmware)
const ORDER=['neon','flap','crt','vfd','led','lcd','matrix'];
const SNAME={neon:['Neon','Neon'],flap:['Klappen','Split-flap'],crt:['Röhrenmonitor','CRT monitor'],vfd:['VFD','VFD'],led:['LED','LED'],lcd:['LCD','LCD'],matrix:['Punktmatrix','Dot matrix']};
const DEF={led:'#ff3010',vfd:'#28e2c4',lcd:'#1e2620',matrix:'#ffa61a',flap:'#141416',neon:'#ff3caa',crt:'#46ff78'};
// Farben wie bei der Retro-Uhr: acht feste oder eine eigene; die Sekundärfarbe auch automatisch
const PALETTE=[['Schwarz','Black','#141416'],['Weiß','White','#f6f6f6'],['Creme','Cream','#eee6d0'],['Bernstein','Amber','#ffa61a'],['Rot','Red','#d21e1e'],['Grün','Green','#00963c'],['Blau','Blue','#005adc'],['Magenta','Magenta','#dc00a0']],own={};
function fill(e,list,v){const k=JSON.stringify(list);if(e.dataset.k!==k){e.dataset.k=k;e.replaceChildren(...list.map(([a,b])=>new Option(a,b)))}e.value=v}
// Auswahl der Farbe e (c1 oder c2) mit Wert v ('#rrggbb' oder 'auto')
function color(e,v){v=String(v).toLowerCase();const st=f.style.value,typ=e==='c1'&&!PALETTE.some(p=>p[2]===DEF[st])?[[T('Typisch','Typical'),DEF[st]]]:[];
 const list=(e==='c2'?[[T('Automatisch','Automatic'),'auto']]:[]).concat(typ,PALETTE.map(p=>[T(p[0],p[1]),p[2]]),[[T('Eigene Farbe','Your own color'),'own']]);
 const mine=own[e+st]||!list.some(x=>x[1]===v);
 if(v!=='auto')$(e).value=v;fill($(e+'Sel'),list,mine?'own':v);$(e).style.display=mine?'':'none'}
// Listen in der neuen Sprache neu aufbauen, Auswahl bleibt
function colorsAgain(){['c1','c2'].forEach(e=>{const v=$(e+'Sel').value;if(v)color(e,v==='own'?$(e).value:v)})}
function styleVis(){const st=f.style.value||'led',m=st==='matrix',k=st==='flap',g=st==='neon'||st==='crt',seg=!m&&!k&&!g,lcdS=st==='lcd',show=(id,on)=>{$(id).style.display=on?'':'none'};
 const L=(id,de,en)=>{$(id).textContent=T(de,en)};
 L('h_style',{led:'Leuchtende Segmente wie bei LED-Anzeigen.',vfd:'Blaugrün leuchtende Segmente mit Gitter, wie im Videorekorder.',lcd:'Dunkle Segmente mit Schatten auf hellem Grund, wie bei Taschenrechner und Digitaluhr.',
  matrix:'Leuchtpunkte, je Zeichen 5 × 7; Lauftext wandert Punkt für Punkt.',flap:'Fallblattanzeige wie am Bahnhof: Bei jedem Wechsel klappen die Blätter um.',
  neon:'Leuchtröhren vor einer Ziegelwand, wie bei Leuchtreklamen.',crt:'Leuchtschrift auf einem Röhrenbildschirm mit Bildzeilen und blinkendem Cursor.'}[st],
  {led:'Glowing segments as on LED displays.',vfd:'Blue-green glowing segments with a grid, as in a video recorder.',lcd:'Dark segments with a shadow on a light background, as on calculators and digital watches.',
  matrix:'Glowing dots, 5 × 7 per character; scrolling text moves dot by dot.',flap:'Split-flap display as at the station: the flaps turn over with every change.',
  neon:'Glowing tubes in front of a brick wall, as on neon signs.',crt:'Glowing letters on a tube screen with scan lines and a blinking cursor.'}[st]);
 L('h_color',{led:'Primär: die leuchtenden Segmente. Sekundär: der Hintergrund.',vfd:'Primär: die leuchtenden Segmente. Sekundär: der Hintergrund.',lcd:'Primär: die Segmente. Sekundär: der Hintergrund.',
  matrix:'Primär: die leuchtenden Punkte. Sekundär: der Hintergrund.',flap:'Primär: die Klappen. Sekundär: die Schrift.',neon:'Primär: die Röhren. Sekundär: die Wand.',crt:'Primär: die Schrift. Sekundär: der Bildschirm.'}[st]+T(' Jeder Stil merkt sich seine Farben.',''),
  {led:'Primary: the lit segments. Secondary: the background.',vfd:'Primary: the lit segments. Secondary: the background.',lcd:'Primary: the segments. Secondary: the background.',
  matrix:'Primary: the lit dots. Secondary: the background.',flap:'Primary: the flaps. Secondary: the letters.',neon:'Primary: the tubes. Secondary: the wall.',crt:'Primary: the letters. Secondary: the screen.'}[st]+' Each style keeps its own colors.');
 L('l_ghost',m?'Helligkeit unbeleuchteter Punkte (%, 0 = aus)':lcdS?'Sichtbarkeit unbenutzter Segmente (%, 0 = aus)':'Helligkeit unbeleuchteter Segmente (%, 0 = aus)',
  m?'Brightness of unlit dots (%, 0 = off)':lcdS?'Visibility of unused segments (%, 0 = off)':'Brightness of unlit segments (%, 0 = off)');
 L('l_width',k?'Klappenbreite (% der Höhe)':'Zeichenbreite (% der Höhe)',k?'Flap width (% of height)':'Character width (% of height)');
 L('l_thick',m?'Punktgröße':'Strichstärke (% der Höhe)',m?'Dot size':'Stroke thickness (% of height)');
 L('l_slant','Schrägstellung (%)','Slant (%)');
 L('l_fade',k?'Klappdauer je Schritt (ms, 0 = sofort)':'Überblendung je Schritt (ms, 0 = aus)',k?'Flap time per step (ms, 0 = instant)':'Cross-fade per step (ms, 0 = off)');
 show('l_ghost',seg||m);show('b_ghost',seg||m);
 show('l_width',!m);show('b_width',!m);show('l_thick',seg||m);$('thick').parentNode.style.display=seg||m?'':'none';
 show('l_slant',seg);show('b_slant',seg);show('l_fade',!m);show('b_fade',!m);}
// zweite Textzeile nur bei zweizeiliger Anzeige zeigen
function rowsVis(){const two=f.rows.value==='2';document.getElementById('row2').style.display=two?'':'none';
 document.getElementById('l_text').textContent=two?T('Zeile 1','Row 1'):T('Angezeigter Text','Displayed text');}
let timer=null;
function pwVis(){document.getElementById('appw').style.display=h.apopen.checked?'none':''}
h.apopen.addEventListener('change',pwVis);
// Meldung unten, verschwindet nach ein paar Sekunden
let msgT=null;
function note(ok,t){const m=$('msg');msgCls('msg',ok);m.textContent=t;m.classList.remove('gone');clearTimeout(msgT);
 msgT=setTimeout(()=>{m.classList.add('gone');msgT=setTimeout(()=>{m.textContent=''},300)},ok?2000:5000)}
// Aenderungen: sofort auf dem Display (live), kurz danach automatisch dauerhaft gespeichert.
// Geschickt werden nur geaenderte Felder: so bleibt z. B. eine Drehung per BOOT-Taste erhalten.
const dirty=new Set();
async function send(live){
 const d=new URLSearchParams(),all=new FormData(f);
 dirty.forEach(k=>{if(k==='flip')d.set(k,f[k].checked?1:0);else if(all.has(k))d.set(k,all.get(k))});
 dirty.clear();
 if(live)d.set('live',1);else d.set('save',1);   // nie mit leerem Inhalt senden
 const r=await fetch('/api/config',{method:'POST',body:d}).catch(()=>({ok:false}));   // Geraet nicht erreichbar
 if(!live)note(r.ok,r.ok?T('Gespeichert ✓','Saved ✓'):T('Fehler beim Speichern','Error while saving'));
}
let saveT=null;
function saveSoon(ms){clearTimeout(saveT);saveT=setTimeout(()=>{clearTimeout(timer);send(false)},ms)}
f.addEventListener('input',e=>{
 if(e.target.name==='style')return;               // eigener Ablauf, siehe unten
 if(e.target.name)dirty.add(e.target.name);
 upd();rowsVis();later()});
function later(){clearTimeout(timer);timer=setTimeout(()=>send(true),250);saveSoon(1500)}
// Stil wechseln: das Gerät liefert danach dessen Farben
f.style.addEventListener('change',async()=>{if(cfgc)cfgc.style=f.style.value;styleVis();clearTimeout(timer);dirty.add('style');await send(true);saveSoon(1500);load()});
// Farben: Auswahl aus der Liste oder eigene Farbe
['c1','c2'].forEach(e=>{
 $(e+'Sel').addEventListener('change',()=>{const v=$(e+'Sel').value;own[e+f.style.value]=v==='own';
  if(v==='own'){$(e).style.display='';return}
  $(e).style.display='none';$(e+'v').value=v;dirty.add(e);later()});
 $(e).addEventListener('input',()=>{$(e+'v').value=$(e).value;dirty.add(e);later()})});
f.addEventListener('submit',e=>{e.preventDefault();saveSoon(0)});
// Stile ein- und ausschalten (mindestens einer); ist der aktuelle aus, nimmt das Geraet den naechsten
const SO=[...document.querySelectorAll('#stylesOn input')];
function soVis(){const on=SO.filter(x=>x.checked).map(x=>x.value),cur=f.style.value;
 fill(f.style,ORDER.filter(k=>on.includes(k)||k===cur).map(k=>[T(SNAME[k][0],SNAME[k][1]),k]),cur)}
SO.forEach(x=>x.addEventListener('change',async()=>{
 const v=SO.filter(y=>y.checked).map(y=>y.value);
 if(!v.length){x.checked=true;note(false,T('Mindestens ein Stil','At least one style'));return}
 soVis();clearTimeout(timer);clearTimeout(saveT);if(dirty.size)await send(true);
 await fetch('/api/config',{method:'POST',body:new URLSearchParams({styles:v.join(','),save:1})}).catch(()=>{});load()}));
// ---- WLAN: gespeicherte Netze, Suche, Name im Netz, Hotspot
const esc=s=>String(s).replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));
async function wpost(u,d){let r='';try{r=(await(await fetch(u,{method:'POST',body:new URLSearchParams(d)})).json()).r}catch(e){}
 const m=r==='ok'?['Gespeichert ✓','Saved ✓']:ERR[r]||['Keine Antwort vom Display','No answer from the display'];note(r==='ok',T(m[0],m[1]));wstatus();return r==='ok'}
async function wstatus(){let s;try{s=await(await fetch('/api/status')).json()}catch(e){return}
 $('wstat').innerHTML=(s.online?T('Verbunden mit ','Connected to ')+'<b>'+esc(s.ssid)+'</b> ('+s.rssi+' dBm)<br>http://'+esc(s.host)+'.local<br>http://'+esc(s.ip):T('Mit keinem Netz verbunden','Not connected to a network'))
  +(s.boards.length?'<br>'+T('Weitere Boards: ','Other boards: ')+s.boards.map(b=>'<a href="http://'+esc(b[1])+'/">'+esc(b[0])+'</a>').join(', '):'');
 if(document.activeElement!==$('host'))$('host').value=s.base;
 const R=[],row=(k,v)=>R.push('<div class="srow"><div>'+k+'</div><div class="v">'+v+'</div></div>'),d=Math.floor(s.up/86400),hh=Math.floor(s.up/3600)%24,mm=Math.floor(s.up/60)%60;
 row(T('Board','Board'),esc(s.board));row(T('Heimnetz','Home network'),s.online?esc(s.ssid)+' ('+s.rssi+' dBm)':T('nicht verbunden','not connected'));
 if(s.online)row(T('Adresse','Address'),esc(s.host)+'.local<br>'+esc(s.ip));row('Hotspot',esc(s.apssid)+'<br>'+esc(s.apip));
 row(T('Freier Speicher','Free memory'),s.heap+' KB');row(T('Laufzeit','Uptime'),(d?d+T(' T. ',' d '):'')+hh+T(' Std. ',' h ')+mm+T(' Min.',' min'));row('Firmware',esc(s.v));$('status').innerHTML=R.join('');
 try{const l=$('log'),end=l.scrollTop+l.clientHeight>=l.scrollHeight-4,t=await(await fetch('/api/log')).text();if(l.textContent!==t){l.textContent=t;if(end)l.scrollTop=l.scrollHeight}}catch(e){}
 const u=$('nets');u.innerHTML=s.nets.length?'':'<li>'+T('Noch keins','None yet')+'</li>';
 s.nets.forEach(n=>{const l=document.createElement('li'),b=document.createElement('button');l.append(n);b.type='button';b.className='sec';b.textContent=T('Löschen','Delete');
  b.onclick=()=>{if(confirm(T('„'+n+'“ löschen?','Delete “'+n+'”?')))wpost('/api/wifi/delete',{ssid:n})};l.append(b);u.append(l)})}
$('scanBtn').onclick=async()=>{const u=$('found');$('scanBtn').disabled=true;u.innerHTML='<li>'+T('Suche läuft …','Searching …')+'</li>';let r=null;
 try{r=await(await fetch('/api/scan')).json();for(let i=0;r.running&&i<25;i++){await new Promise(f=>setTimeout(f,700));r=await(await fetch('/api/scan?poll')).json()}}catch(e){}
 const a=(r&&r.networks||[]).sort((a,b)=>b.rssi-a.rssi);u.innerHTML=a.length?'':'<li>'+T('Keine Netze gefunden','No networks found')+'</li>';
 a.forEach(n=>{const l=document.createElement('li');l.className='tap';l.tabIndex=0;l.innerHTML=esc(n.ssid)+'<span>'+n.rssi+' dBm</span>';l.onclick=()=>{w.ssid.value=n.ssid;w.pw.focus()};
  l.onkeydown=e=>{if(e.key==='Enter')l.click()};u.append(l)});$('scanBtn').disabled=false};
w.addEventListener('submit',async e=>{e.preventDefault();if(await wpost('/api/wifi',{ssid:w.ssid.value.trim(),pw:w.pw.value})){w.ssid.value='';w.pw.value=''}});
$('nf').addEventListener('submit',e=>{e.preventDefault();$('host').blur();wpost('/api/host',{name:$('host').value.trim()})});
h.addEventListener('submit',async e=>{e.preventDefault();if(await wpost('/api/hotspot',new FormData(h))){h.appass.value='';load()}});
wstatus();setInterval(wstatus,5000);
$('restartBtn').addEventListener('click',async()=>{if(await wpost('/api/restart',{}))note(true,T('Startet neu …','Restarting …'))});
$('facBtn').addEventListener('click',async()=>{if(confirm(T('Wirklich alles löschen, auch Text und WLAN?','Really delete everything, including text and Wi-Fi?'))&&await wpost('/api/reset',{}))note(true,T('Gelöscht, startet neu …','Deleted, restarting …'))});
document.getElementById('defaults').addEventListener('click',async()=>{
 if(!confirm(T('Alle Darstellungs-Einstellungen auf Standard zurücksetzen?','Reset all display settings to defaults?')))return;
 clearTimeout(saveT);clearTimeout(timer);dirty.clear();   // ausstehendes Speichern wuerde den Standard ueberschreiben
 const r=await fetch('/api/defaults',{method:'POST'});
 note(r.ok,r.ok?T('Standardeinstellungen wiederhergestellt ✓','Default settings restored ✓'):T('Fehler beim Zurücksetzen','Error while resetting'));
 load();});
let cfgc=null;                                  // zuletzt gelesene Einstellungen, fuer die Drehung der Vorschau
function load(){fetch('/api/config').then(r=>r.json()).then(c=>{
 f.text.value=c.text;f.text2.value=c.text2||'';f.rows.value=c.rows;rowsVis();
 // nur so viele Zeichen anbieten, wie das Board kann (kleines Display: 6, T-Display-S3: 8)
 for(let n=3;n<=8;n++){const on=n<=(c.charsmax||6);document.getElementById('c'+n).disabled=!on;
  document.querySelector('label[for=c'+n+']').style.display=on?'':'none';}
 f.chars.value=c.chars;ranges.forEach(k=>f[k].value=c[k]);
 const on=(c.styles||ORDER.join(',')).split(',');SO.forEach(x=>x.checked=on.includes(x.value));
 fill(f.style,[[c.style,c.style]],c.style||'led');soVis();styleVis();
 if(!dirty.has('c1'))color('c1',c.c1||hex(c.on));if(!dirty.has('c2'))color('c2',c.c2||'auto');
 f.flip.checked=c.flip;
 if(document.activeElement!==h.apssid)h.apssid.value=c.apssid;h.apopen.checked=c.apopen;pwVis();
  cfgc=c;
 // Geraet ohne Sprache: Sprache dieser Seite uebernehmen; sonst ohne eigene Wahl die des Geraets zeigen
 if(!c.lang)devLang();else if(!chosen&&c.lang!==lang)setLang(c.lang,true);
 upd();});}
// Vorschau: Bild des Displays vom Geraet (/api/screen: Breite, Hoehe, Drehung, dann Paare Anzahl/Farbe RGB565)
const lcd=$('lcd'),lx=lcd.getContext('2d'),pcb=$('display');
if(window.ResizeObserver)new ResizeObserver(()=>doc.style.setProperty('--stick',pcb.offsetHeight+'px')).observe(pcb);
function scr(){if(document.hidden){setTimeout(scr,1000);return}
 fetch('/api/screen').then(r=>{if(r.status===404)throw 0;if(!r.ok)throw 1;return r.arrayBuffer()}).then(b=>{
  const v=new DataView(b),W=v.getUint16(0,true),H=v.getUint16(2,true),fl=!!(v.getUint16(4,true)&1);if(lcd.width!==W||lcd.height!==H){lcd.width=W;lcd.height=H}
  const im=lx.createImageData(W,H),d=im.data;let p=0;
  for(let o=6;o+3<b.byteLength;o+=4){let n=v.getUint16(o,true);const c=v.getUint16(o+2,false),
   r=(c>>8&248)|(c>>13),g=(c>>3&252)|(c>>9&3),bl=(c<<3&248)|(c>>2&7);
   for(;n>0&&p<W*H;n--,p++){d[p*4]=r;d[p*4+1]=g;d[p*4+2]=bl;d[p*4+3]=255}}
  lx.putImageData(im,0,0);
  if(!dirty.has('flip'))f.flip.checked=fl;   // Drehung per BOOT-Taste uebernehmen
  const st=['led','vfd','lcd','matrix','flap','neon','crt'][v.getUint16(4,true)>>1&7];   // Stil per BOOT-Taste: Farben neu holen
  if(cfgc&&cfgc.style&&st&&st!==cfgc.style&&!dirty.size){cfgc.style=st;load()}
  lcd.style.transform=cfgc&&fl!==cfgc.flip0?'rotate(180deg)':'';lcd.style.filter='brightness('+f.bright.value/100+')';
  setTimeout(scr,150)}).catch(e=>{if(e!==0)setTimeout(scr,2000)})}
window.uiReady=true;
setLang(lang,true);
load();spy();scr();
</script></body></html>)HTML";
