#pragma once
// Gemeinsamer Header: bindet Konfiguration, Daten und die Schnittstellen aller Module ein.
//
//   config.h      Einstellungen, Grenzwerte, MQTT-Topics, Seitennummern
//   daten.*       Messwerte, Wetter, Verlauf, Anzeigezustand, Hilfsfunktionen
//   netz.cpp      WLAN, MQTT, OTA, Verbindungsdiagnose
//   zeit.cpp      Uhrzeit (NTP), Nachtmodus / Helligkeit
//   tasten.cpp    Tasten A/B/C
//   seiten.cpp    automatischer Seitenwechsel, Blättern, Seite zeichnen
//   zeichnen.cpp  Zeichenhilfen (Felder, Verläufe, Zahlen mit Komma/Grad)
//   seite_*.cpp   je eine Seite: Solar, Heizung, Wetter, Uhr, Sonne & Mond, Verlauf, Diagnose
//   smiley.cpp    Einblendungen steuern + Morgen-Smiley (animiert)
//   mond.cpp      Gute-Nacht-Mond (animiert)
//   lampe.cpp     Küchenlampe: Speicherplätze empfangen, wählen, laden (Seite: seite_lampe.cpp)
//   astro.cpp     Sonne (Auf-/Untergang, Tageslänge) und Mond (Phase, Voll-/Neumond) berechnen
//   stoerung.cpp  Störungen erkennen, Alarm (Rahmen blinkt, Sprung zur Diagnose)

#include "config.h"
#include "daten.h"

// ---- netz -------------------------------------------------------------------
extern PubSubClient mqttClient;
extern uint32_t wifiAbbrueche, mqttAbbrueche, mqttStill, neustarts;
extern uint8_t  eigenerGrund, wifiGrund, rtcOrt;
extern int32_t  mqttGrund;
extern char     rtcTopic[28], rstText[8], topicVorher[28];
extern uint8_t  ortVorher;
extern uint32_t tLetzteNachricht;
#define ORT(n) (rtcOrt = (n))          // Programmstelle merken (nach Absturz in diag sichtbar)
void diagnoseStart();
void initWifi();
void mqttStart();
void handleOta();
void handleWifi();
void handleMqtt();
void callbackMqttReceive(char* topic, byte* payload, unsigned int length);

// ---- zeit -------------------------------------------------------------------
void zeitStart();
bool minutenJetzt(int& minuten);       // Minuten seit Mitternacht; false = noch keine Uhrzeit
bool istNacht();
void handleHelligkeit();
bool displayAus();                     // Display gerade dunkel (Nachtruhe) – erster Tastendruck weckt nur

// ---- tasten -----------------------------------------------------------------
extern bool diagFrei;                  // Verlauf/Diagnose per langem B freigegeben
void handleButtons();
void handleTestMode();

// ---- seiten -----------------------------------------------------------------
void handleAutoWechsel();
bool autoAngehalten();                 // Störung oder Wetterwarnung → kein automatischer Wechsel
void seiteWechseln(int schritt);
void drawPage();
void drawOverview(bool force);
void drawHeizung();
void drawWetter(bool force);
void drawUhr(bool force);
void drawAstro(bool force);            // seite_astro.cpp
void drawLampe(bool force);            // seite_lampe.cpp
void verlaufStart();
void sampleHistory();
void drawHistory();
void drawDiagnose();
void drawGeraete(bool force);          // seite_geraete.cpp
void drawPrognose(bool force);         // seite_prognose.cpp

// ---- zeichnen ---------------------------------------------------------------
void drawFieldShadow(int x, int y, int w, int h, int radius, uint16_t shadowColor);
void drawFieldBorder(int x, int y, int w, int h, int radius, uint16_t borderColor);
void fillGradientRoundRect(int x, int y, int w, int h, int radius, uint16_t colorStart, uint16_t colorEnd);
void fmtKomma(char* buf, size_t len, float v);
void drawWert(const char* zahl, bool grad, int cx, int y, int font, int size, uint16_t color);
void drawSeitenRahmen(uint16_t aussen, uint16_t innen);

// ---- smiley -----------------------------------------------------------------
extern uint8_t  smileyNach;            // Seite nach dem Smiley
extern uint32_t tSmiley;
extern uint16_t smileyNr;
extern uint8_t  smileyDemo;            // 0 aus, sonst Demo-Schritt
bool smileyZeit();                     // morgens oder abends?
void zeigeSmileyJetzt();
void drawSmiley();
void animSmiley();
void uhrAnimieren();                   // Ring-Uhr: Ringe bewegen (aus loop)
void starteSmileyDemo();
bool smileyDemoWeiter();
void smileyBefehl(const byte* p, unsigned int len);
void drawMond(uint16_t nr);              // mond.cpp
void animMond();

// ---- lampe ------------------------------------------------------------------
struct LampePlatz { char id[10]; char name[24]; char art; uint8_t nf; uint16_t farbe[3]; int8_t bri; };   // art F/E/A, X = Aus; Farbe je Segment; bri % (-1 unbekannt)
struct LampeDaten {
  LampePlatz platz[LAMPE_MAX_PLAETZE];
  int      n = 0, auswahl = 0;
  char     aktiv[10] = "";             // aktiver Speicherplatz laut ioBroker
  bool     an = false;
  uint32_t t = 0, bestaetigt = 0;      // Empfangszeit, Zeitpunkt der Bestätigung
  uint8_t  vorher = SEITE_SOLAR;       // Seite vor der Lampenseite
  bool     waehlen = false;            // Auswahl betreten (A/C gehen durch die Einträge)
  bool     direkt = false;             // mit B 1–3 s geöffnet (Zurueck schließt die Seite)
};
extern LampeDaten lampe;
void lampeEmpfangen(const byte* payload, unsigned int length);
void lampeOeffnen(bool vonHinten = false, bool waehlen = true);
void lampeSchliessen();
void lampeBlaettern(int schritt);
void lampeBestaetigen();
void lampeTasteB();                    // kurzer B-Druck auf der Lampenseite
bool lampeSeitentasteBlaettert();      // A/C gehen durch die Einträge (sonst durch die Seiten)
void lampeTick();

// ---- astro ------------------------------------------------------------------
struct SonneTag { time_t auf, unter, daemmUnter; int laengeMin; };   // Zeiten als Epoche, 0 = findet nicht statt
struct MondInfo { float beleuchtung; bool zunehmend; const char* name; };
SonneTag sonneBerechnen(time_t jetzt);  // für den lokalen Kalendertag von jetzt
MondInfo mondBerechnen(time_t jetzt);
time_t   naechsterMond(time_t ab, bool voll);

// ---- stoerung ---------------------------------------------------------------
extern char     lastFault[64];
extern uint32_t lastFaultMillis;
extern bool     faultActive;
extern uint32_t tAlarm;                // Zeitpunkt der letzten neuen Störung (0 = keine)
void pruefeStoerung();
void handleAlarm();
