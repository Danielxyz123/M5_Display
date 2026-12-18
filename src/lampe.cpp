#include "app.h"
#include "lampe_nav.h"

// =============================================================================
// Lampe (Govee über ioBroker-Skript Govee/05_M5): Speicherplätze empfangen, auswählen, laden
//   Liste kommt per MQTT (LAMP_TOPIC_SPEICHER), Auswahl geht als Platz-ID an LAMP_TOPIC_WAHL.
//   Erreichbar mit A/C beim Blättern (nie automatisch): dort blättern A/C weiter durch die Seiten,
//   B betritt die Auswahl. B 1–3 s halten öffnet die Seite gleich mit Auswahl.
//   In der Auswahl: A/C = durch die Einträge (im Kreis), B = laden; am Ende "Aus" und "Zurueck"
//   (Zurueck = Auswahl verlassen, bei B-1–3-s-Öffnung die Seite). Tastenlogik: lampe_nav.h
//   LAMPE_HALTEN_MS nach dem letzten Tastendruck ebenfalls zurück zur vorherigen Seite.
//   Die Liste ist dynamisch: so viele Plätze, wie das Skript schickt (bis LAMPE_MAX_PLAETZE - 2), sie scrollt.
// =============================================================================
LampeDaten lampe;

static uint16_t farbe565(const char* hex) {
  if (!hex || hex[0] != '#' || strlen(hex) < 7) return TFT_DARKGREY;
  const long v = strtol(hex + 1, nullptr, 16);
  return M5.Lcd.color565((v >> 16) & 0xFF, (v >> 8) & 0xFF, v & 0xFF);
}

// JSON {"l":[[id,name,art,farbe],...],"a":aktiv,"an":true}
void lampeEmpfangen(const byte* payload, unsigned int length) {
  DynamicJsonDocument doc(4096);
  if (deserializeJson(doc, payload, length)) { DEBUG_PRINT(F("Lampen-JSON fehlerhaft\n")); return; }
  lampe.n = 0;
  for (JsonArrayConst e : doc["l"].as<JsonArrayConst>()) {
    if (lampe.n >= LAMPE_MAX_PLAETZE - 2) break;               // zwei Plätze bleiben für "Aus" und "Zurueck"
    LampePlatz& p = lampe.platz[lampe.n++];
    strncpy(p.id, e[0] | "", sizeof(p.id) - 1);     p.id[sizeof(p.id) - 1] = '\0';
    strncpy(p.name, e[1] | "", sizeof(p.name) - 1); p.name[sizeof(p.name) - 1] = '\0';
    p.art = (e[2] | "F")[0];
    p.nf = 0;                                                  // Anzeigefarben je Segment (Skript rechnet Kelvin + Helligkeit ein)
    if (e[3].is<JsonArrayConst>()) { for (JsonVariantConst f : e[3].as<JsonArrayConst>()) if (p.nf < 3) p.farbe[p.nf++] = farbe565(f | ""); }
    else p.farbe[p.nf++] = farbe565(e[3] | "");
    if (!p.nf) p.farbe[p.nf++] = TFT_DARKGREY;
    p.bri = e[4] | -1;
  }
  LampePlatz& aus = lampe.platz[lampe.n++];                   // feste letzte Einträge
  strcpy(aus.id, "aus"); strcpy(aus.name, "Aus"); aus.art = 'X'; aus.nf = 1; aus.farbe[0] = TFT_BLACK; aus.bri = -1;
  LampePlatz& zur = lampe.platz[lampe.n++];
  strcpy(zur.id, "zurueck"); strcpy(zur.name, "Zurueck"); zur.art = 'Z'; zur.nf = 1; zur.farbe[0] = TFT_NAVY; zur.bri = -1;
  if (lampe.auswahl >= lampe.n) lampe.auswahl = lampe.n - 1;
  strncpy(lampe.aktiv, doc["a"] | "", sizeof(lampe.aktiv) - 1);
  lampe.an = doc["an"] | false;
  lampe.t = millis();
  if (page == SEITE_LAMPE) forceRedraw = true;
}

static int indexVon(const char* id) {
  for (int i = 0; i < lampe.n; i++) if (!strcmp(lampe.platz[i].id, id)) return i;
  return -1;
}

// Auswahl beginnt beim aktiven Platz (sonst beim ersten); vonHinten (mit A erreicht) beim Eintrag vor "Aus"
void lampeOeffnen(bool vonHinten, bool waehlen) {
  if (page != SEITE_LAMPE) lampe.vorher = page;
  lampe.waehlen = waehlen;
  lampe.direkt = waehlen;
  const int a = indexVon(lampe.aktiv);
  lampe.auswahl = a >= 0 ? a : (vonHinten && lampe.n > 2 ? lampe.n - 3 : 0);
  lampe.bestaetigt = 0;
  page = SEITE_LAMPE;
  lastPageSwitch = millis();
  forceRedraw = true;
}

void lampeSchliessen() {
  lampe.waehlen = lampe.direkt = false;
  page = lampe.vorher < SEITE_SMILEY ? lampe.vorher : SEITE_SOLAR;
  lastPageSwitch = millis();
  forceRedraw = true;
}

// A/C auf der Lampenseite: durch die Einträge, im Kreis (verlassen nur über "Zurueck" oder nach Zeit)
void lampeBlaettern(int schritt) {
  if (lampe.n <= 0) return;
  lampe.auswahl = (lampe.auswahl + lampe.n + schritt) % lampe.n;
  lampe.bestaetigt = 0;
  forceRedraw = true;
}

bool lampeSeitentasteBlaettert() { return lampeSeitentaste(lampe.waehlen) == LampeAktion::Blaettern; }

// kurzer B-Druck auf der Lampenseite (Logik: lampe_nav.h)
void lampeTasteB() {
  const bool zurueck = lampe.n > 0 && !strcmp(lampe.platz[lampe.auswahl].id, "zurueck");
  switch (lampeTasteB(lampe.waehlen, zurueck, lampe.direkt)) {
    case LampeAktion::Betreten: {
      const int a = indexVon(lampe.aktiv);
      lampe.auswahl = a >= 0 ? a : 0;
      lampe.waehlen = true;
      lampe.bestaetigt = 0;
      forceRedraw = true;
      break;
    }
    case LampeAktion::AuswahlVerlassen:
      lampe.waehlen = false;
      lampe.bestaetigt = 0;
      forceRedraw = true;
      break;
    case LampeAktion::Schliessen: lampeSchliessen(); break;
    default: lampeBestaetigen(); break;
  }
}

void lampeBestaetigen() {
  if (lampe.n <= 0) return;
  const LampePlatz& p = lampe.platz[lampe.auswahl];
  if (!strcmp(p.id, "zurueck")) { lampeSchliessen(); return; }
  mqttClient.publish(LAMP_TOPIC_WAHL, p.id, false);
  if (strcmp(p.id, "aus") != 0) strncpy(lampe.aktiv, p.id, sizeof(lampe.aktiv) - 1);
  lampe.bestaetigt = millis();
  forceRedraw = true;
}

// in loop(): LAMPE_HALTEN_MS nach dem letzten Tastendruck zurück zur vorherigen Seite
void lampeTick() {
  if (page != SEITE_LAMPE) return;
  const uint32_t seit = lastButton ? lastButton : lastPageSwitch;
  if (millis() - seit >= LAMPE_HALTEN_MS && !M5.BtnA.isPressed() && !M5.BtnB.isPressed() && !M5.BtnC.isPressed()) {
    lampe.bestaetigt = 0;
    lampeSchliessen();
  }
}
