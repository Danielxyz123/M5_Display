#include "app.h"

// =============================================================================
// Seite Geräte: wann Spülmaschine, Waschmaschine, Trockner einschalten
// Daten: ioBroker-Skript Geraete_Empfehlung (PV-Prognose, Maschinen vor Akku), Topic Geraete/empfehlung
//   grün  = jetzt / ab HH:MM mit >= 50 % Sonnenstrom
//   gelb  = möglich, 30–50 % Sonnenstrom
//   grau  = egal (heute zu wenig Sonne) oder keine aktuellen Daten
// =============================================================================

void drawGeraete(bool force) {
  static bool warAktuell = false;
  const bool aktuell = frisch(emp.t, GERAETE_MAX_AGE_MS);
  if (!force && !empNeu && aktuell == warAktuell) return;
  empNeu = false;
  warAktuell = aktuell;

  M5.Lcd.fillRect(4, 4, 312, 232, TFT_NAVY);
  M5.Lcd.setTextSize(1);
  M5.Lcd.setTextColor(TFT_WHITE, TFT_NAVY);
  M5.Lcd.drawCentreString("Geraete einschalten", 160, 10, 4);

  if (emp.t == 0) {
    M5.Lcd.setTextColor(TFT_LIGHTGREY, TFT_NAVY);
    M5.Lcd.drawCentreString("noch keine Daten", 160, 110, 4);
    return;
  }

  // Kurztext (z. B. "Truebe - Zeitpunkt egal")
  M5.Lcd.setTextColor(aktuell ? TFT_YELLOW : TFT_DARKGREY, TFT_NAVY);
  M5.Lcd.drawCentreString(emp.kurz, 160, 42, 2);

  // je Gerät eine Zeile: Name links, Zeitpunkt rechts, darunter der Sonnenanteil
  for (uint8_t i = 0; i < emp.n; i++) {
    const auto& g = emp.g[i];
    const int y = 70 + i * 50;
    const bool egal = strcmp(g.wann, "egal") == 0;
    uint16_t farbe = !aktuell ? TFT_DARKGREY : egal ? TFT_LIGHTGREY : g.gut ? TFT_GREEN : TFT_YELLOW;

    M5.Lcd.fillRoundRect(10, y, 300, 44, 8, TFT_BLACK);
    M5.Lcd.drawRoundRect(10, y, 300, 44, 8, farbe);
    M5.Lcd.setTextColor(aktuell ? TFT_WHITE : TFT_DARKGREY, TFT_BLACK);
    M5.Lcd.drawString(g.name, 20, y + 4, 4);
    char buf[24];
    snprintf(buf, sizeof(buf), "%d %% Sonnenstrom", g.anteil);
    M5.Lcd.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
    M5.Lcd.drawString(buf, 20, y + 28, 1);
    M5.Lcd.setTextColor(farbe, TFT_BLACK);
    M5.Lcd.drawRightString(g.wann, 300, y + 10, 4);
  }

  // Fuß: Hinweis für morgen oder Stand der Berechnung
  char fuss[64];
  if (!aktuell)            snprintf(fuss, sizeof(fuss), "Daten veraltet (Stand %s)", emp.zeit);
  else if (emp.morgen[0])  snprintf(fuss, sizeof(fuss), "%s", emp.morgen);
  else                     snprintf(fuss, sizeof(fuss), "Maschinen vor Akku - Stand %s", emp.zeit);
  M5.Lcd.setTextColor(aktuell ? TFT_CYAN : TFT_DARKGREY, TFT_NAVY);
  M5.Lcd.drawCentreString(fuss, 160, 222, 1);
}
