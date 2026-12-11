#include "app.h"

// =============================================================================
// Lampe (Govee über ioBroker-Skript Govee/05_M5): Speicherplätze empfangen, auswählen, laden
//   Liste kommt per MQTT (LAMP_TOPIC_SPEICHER), Auswahl geht als Platz-ID an LAMP_TOPIC_WAHL.
//   Erreichbar mit A/C beim Blättern (nie automatisch) oder B 1–3 s halten.
//   A/C = durch die Plätze (über das Listenende hinaus zur Nachbarseite), B = laden;
//   LAMPE_HALTEN_MS nach dem letzten Tastendruck zurück zur vorherigen Seite.
// =============================================================================
LampeDaten lampe;

static uint16_t farbe565(const char* hex) {
  if (!hex || hex[0] != '#' || strlen(hex) < 7) return TFT_DARKGREY;
  const long v = strtol(hex + 1, nullptr, 16);
  return M5.Lcd.color565((v >> 16) & 0xFF, (v >> 8) & 0xFF, v & 0xFF);
}

// JSON {"l":[[id,name,art,farbe],...],"a":aktiv,"an":true}
void lampeEmpfangen(const byte* payload, unsigned int length) {
  DynamicJsonDocument doc(2048);
  if (deserializeJson(doc, payload, length)) { DEBUG_PRINT(F("Lampen-JSON fehlerhaft\n")); return; }
  lampe.n = 0;
  for (JsonArrayConst e : doc["l"].as<JsonArrayConst>()) {
    if (lampe.n >= LAMPE_MAX_PLAETZE - 1) break;               // ein Platz bleibt für "Aus"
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
  LampePlatz& aus = lampe.platz[lampe.n++];                   // fester letzter Eintrag
  strcpy(aus.id, "aus"); strcpy(aus.name, "Aus"); aus.art = 'X'; aus.nf = 1; aus.farbe[0] = TFT_BLACK; aus.bri = -1;
  strncpy(lampe.aktiv, doc["a"] | "", sizeof(lampe.aktiv) - 1);
  lampe.an = doc["an"] | false;
  lampe.t = millis();
  if (page == SEITE_LAMPE) forceRedraw = true;
}

static int indexVon(const char* id) {
  for (int i = 0; i < lampe.n; i++) if (!strcmp(lampe.platz[i].id, id)) return i;
  return -1;
}

// vonHinten: beim Zurückblättern mit A auf dem letzten Eintrag beginnen
void lampeOeffnen(bool vonHinten) {
  if (page != SEITE_LAMPE) lampe.vorher = page;
  const int a = indexVon(lampe.aktiv);
  lampe.auswahl = vonHinten ? (lampe.n > 0 ? lampe.n - 1 : 0) : (a >= 0 ? a : 0);
  lampe.bestaetigt = 0;
  page = SEITE_LAMPE;
  lastPageSwitch = millis();
  forceRedraw = true;
}

void lampeSchliessen() {
  page = lampe.vorher < SEITE_SMILEY ? lampe.vorher : SEITE_SOLAR;
  lastPageSwitch = millis();
  forceRedraw = true;
}

// A/C auf der Lampenseite: durch die Plätze; über den ersten/letzten Eintrag hinaus zur Nachbarseite
void lampeBlaettern(int schritt) {
  const int neu = lampe.auswahl + schritt;
  if (lampe.n <= 0 || neu < 0 || neu >= lampe.n) { seiteWechseln(schritt); return; }
  lampe.auswahl = neu;
  lampe.bestaetigt = 0;
  forceRedraw = true;
}

void lampeBestaetigen() {
  if (lampe.n <= 0) return;
  const LampePlatz& p = lampe.platz[lampe.auswahl];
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
