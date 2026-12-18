# M5Stack-Display: PV, Akku, Heizung, Wetter

M5Stack Core (ESP32, 320×240) im Wohnzimmer. Zeigt die wichtigsten Werte aus dem ioBroker (MQTT) und schaltet die Govee-Wohnzimmerlampe.

## Seiten

| Nr. | Seite | Inhalt | Automatischer Wechsel |
|---|---|---|---|
| 0 | Solar | PV (Leistung, Tagesertrag), Netz, Akku (Rahmenfarbe = Zustand Venus), Ladestand, Autarkie | ja |
| 1 | Heizung | Außen/Wohnzimmer, Vorlauf FBH, Kessel, Warmwasser, Brenner heute/24 h, „GLATT!“ bei Glättegefahr | ja |
| 2 | Wetter | jetzt, 4 Stundenfelder, heute/morgen mit Regen (l/m²) und PV-Prognose; Kasten **WARNUNG!** (DWD) bzw. **GLAETTE!** | ja |
| 3 | Uhr | Uhrzeit, Datum, Außentemperatur | ja |
| 4 | Sonne & Mond | Sonnenbogen mit Sonne jetzt, Auf-/Untergang, Tageslänge (± zu gestern), Mondphase als Bild, Beleuchtung, nächster Voll-/Neumond | ja |
| 5 | Verlauf | Netz, PV, Akku der letzten 60 min | nur nach Freigabe |
| 6 | Diagnose | Bridge, Regelung, Venus-Controller, Display, letzte Störung | nur nach Freigabe |
| – | Smiley/Mond | Einblendung morgens/abends | – |

Seiten wechseln alle 10 s (Solar → Heizung → Wetter → Uhr → Sonne & Mond).

**Der automatische Wechsel ruht**, solange
- eine **Störung** vorliegt – eigene Erkennung (Zählerwert veraltet, Heizung sendet nicht, Venus-Störung; Rahmen blinkt rot, beim Auftreten Sprung zur Diagnose) oder eine Störmeldung des ioBroker-Skripts `Meldungen` (alle Geräte), oder
- eine **DWD-Wetterwarnung** vorliegt: Hitze (ab gelb), Sturm/Orkan, Gewitter, Starkregen/Dauerregen, Hagel, strenger Frost (ab orange). Beim Auftreten einmal Sprung zur Wetterseite.

Blättern mit den Tasten geht weiterhin. Sind Warnung und Störung vorbei, wechselt das Display wieder selbst.

## Tasten

| Taste | Klick (< 0,5 s) | Halten |
|---|---|---|
| A (links) | Seite zurück · in der Lampenauswahl: Eintrag zurück | Lampe dunkler (alle 0,4 s) |
| B (Mitte) | Lampe an/aus (mit der zuletzt gewählten Einstellung) · auf der Lampenseite: Auswahl betreten, darin gewählten Platz laden | 1–3 s und loslassen: Lampenseite öffnen/schließen · 3 s: Verlauf/Diagnose freigeben (auf der Diagnose: Testmodus) |
| C (rechts) | Seite vor · in der Lampenauswahl: Eintrag vor | Lampe heller (alle 0,4 s) |
| A + C | – | 3 s: Display dimmen |

Nach einem Tastendruck bleibt die Seite 1 min stehen, danach endet auch die Freigabe von Verlauf/Diagnose.

**Lampenseite „Küchenlampe“** (`lampe.cpp`, `seite_lampe.cpp`): beim Blättern mit A/C nach den automatischen Seiten oder per B 1–3 s, nie im automatischen Wechsel. Beim Blättern ist sie eine normale Seite: A/C gehen weiter zur nächsten Seite, **B betritt die Auswahl**. In der Auswahl (auch direkt mit B 1–3 s) blättern A/C im Kreis durch die Einträge, B lädt; am Ende stehen „Aus“ und „Zurueck“ (Zurueck = Auswahl verlassen, bei Öffnung mit B 1–3 s die Seite). Tastenlogik `lampe_nav.h`, Tests `test/lampe_nav_test.cpp`. Die Liste ist dynamisch (alle Speicherplätze der Lampe, bis 16) und scrollt. Zeigt die Speicherplätze der Lampe aus der Licht-Seite (Farbpunkt, Name, „aktiv“/„fest“/„Effekt“/„Ablauf“) und „Aus“. Nach dem Laden steht „geladen“; 10 s nach dem letzten Tastendruck zurück zur vorherigen Seite. Farbleiste je Segment in der Lichtfarbe (nicht abgedunkelt), Helligkeit als Zahl rechts. Daten: Skript `Govee/05_M5` im ioBroker (Repo *IO-Broker-haus-energie-heizung*, Doku `docs/Govee-Lichtsteuerung.md`).

## Daten (MQTT)

| Topic | Quelle | Inhalt |
|---|---|---|
| `PV/*` | FoxEss-Chint-Bridge | Netz, PV, Tagesertrag, Lebenszeichen |
| `Venus-control` | VenusControl-ESP32 | JSON jede Sekunde; daraus auch die **Akkuleistung** (`AC power bat`) |
| `VenusData/*`, `Ven_Neu/powerNeu` | ioBroker | Ladestand, Autarkie, Sollwert |
| `oeg_kmsd/state` | Heizungsregelung | Temperaturen, Relais (JSON) |
| `Heizung/*` | Skript `HeizungMqttDisplay` | Brennerwerte |
| `sensor1/temperature` | Wohnzimmersensor | °C |
| `Wetter/vorhersage` | Skript `WetterMqttDisplay` | JSON: `n` jetzt, `h` Stunden, `d` Tage, `g` Glätte, `w` DWD-Warnung |
| `Meldungen/zusammenfassung` | Skript `Meldungen` | Anzahl Störungen/Warnungen/Infos und wichtigste Meldung; Diagnoseseite Zeile „Meldungen“ |
| `lampe/wohnzimmer/set`, `brightness_set` | Display → ioBroker | Lampe an/aus (B), Helligkeit ±10 (A/C halten) |
| `lampe/wohnzimmer/speicher` | Skript `Govee/05_M5` → Display | Speicherplätze der Lampe (JSON), aktiver Platz, an/aus |
| `lampe/wohnzimmer/speicher_set` | Display → ioBroker | gewählten Platz laden oder `aus` |
| `M5Display/online`, `M5Display/diag` | Display | Lebenszeichen, Diagnose |
| `M5Display/nacht` | Zeitschaltuhr im ioBroker (Kanal `M5Display`) | `true` = Nachtruhe: Anzeige aus (nur Hintergrundlicht, der M5 läuft weiter), Tastendruck = 60 s an; der weckende Druck löst sonst nichts aus. Ohne Wert gilt der Rückfall 23:00–6:00 (`config.h`) |

Sonne und Mond rechnet das Display selbst (`astro.cpp`, Standort `ORT_LAT/ORT_LON` in `config.h`).

## Aufbau (`src/`)

| Datei | Aufgabe |
|---|---|
| `config.h` | Einstellungen, Grenzwerte, Topics, Seitennummern, Standort |
| `daten.*` | Messwerte, Wetter, Verlauf, Anzeigezustand |
| `netz.cpp` | WLAN, MQTT (Empfang/Auswertung), OTA, Verbindungsdiagnose |
| `seite_uhr.cpp` | Ring-Uhr: Ringe für Stunden (orange), Minuten (blau), Sekunden (türkis, fließend mit leuchtendem Kopf, zur vollen Minute fegt ein Komet den Ring leer); Mitte Uhrzeit, Außentemperatur, Wochentag, Datum. Rechnung in `uhr_ring.h`, Tests `test/uhr_ring_test.cpp` (g++) |
| `zeit.cpp` | Uhrzeit (NTP), Nachtruhe/Helligkeit (Logik in `nacht.h`, Tests: `g++ -std=c++17 -Isrc test/nacht_test.cpp -o nacht_test && ./nacht_test`) |
| `tasten.cpp` | Tasten |
| `seiten.cpp` | automatischer Wechsel (inkl. Anhalten bei Warnung/Störung), Blättern, Seite zeichnen |
| `zeichnen.cpp` | Zeichenhilfen |
| `seite_*.cpp` | je eine Seite |
| `astro.cpp` | Sonne (Sonnengleichung) und Mond (Meeus) berechnen |
| `stoerung.cpp` | Störungen erkennen, Alarm |
| `smiley.cpp`, `mond.cpp` | Einblendungen |

## Bauen und Aufspielen

- PlatformIO, Umgebung `m5stack-core-esp32` (USB, COM14).
- Über WLAN: `pio run -e m5stack-core-esp32-ota -t upload` (Umgebung in `ota.ini`, nicht eingecheckt, Vorlage `ota.ini.example`).
- Zugangsdaten in `include/secrets.h` (nicht eingecheckt, Vorlage `secrets.h.example`).
