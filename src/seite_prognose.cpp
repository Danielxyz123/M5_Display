#include "app.h"

// =============================================================================
// Seite PV-Prognose: Ertrag je Stunde heute (oben) und morgen (unten)
// Daten: pvforecast über das ioBroker-Skript Geraete_Empfehlung, Topic Prognose/pv (alle 5 min)
// Heute ist jeder Balken geteilt: links Prognose (gelb, laufende Stunde orange), rechts gemessen (grün)
// =============================================================================

// Balken je Stunde von h0 bis h1 in x 16..304, y0 (oben) .. y0+hoehe; ist != nullptr → geteilter Balken
static void balken(const int16_t* wh, const int16_t* ist, int h0, int h1, int y0, int hoehe, int maxWh,
                   int jetztH, bool aktuell) {
  const int n = h1 - h0 + 1, x0 = 16, breite = 288;
  const int schritt = breite / n, bw = schritt - 3;
  const int halb = ist ? (bw - 1) / 2 : bw;                                       // Breite je Teilbalken
  auto hoeheVon = [&](int v) { return maxWh > 0 ? min(hoehe, (int)lroundf((float)v * hoehe / maxWh)) : 0; };
  M5.Lcd.drawFastHLine(x0 - 2, y0 + hoehe, breite + 4, TFT_DARKGREY);          // Grundlinie
  for (int i = 0; i < n; i++) {
    const int h = h0 + i, x = x0 + i * schritt;
    uint16_t farbeP = !aktuell ? TFT_DARKGREY : !ist ? TFT_CYAN : h == jetztH ? TFT_ORANGE : TFT_YELLOW;
    int bh = hoeheVon(wh[h]);
    if (bh > 0) M5.Lcd.fillRect(x, y0 + hoehe - bh, halb, bh, farbeP);
    if (ist && h <= jetztH) {                                                      // gemessen, nur bis jetzt
      bh = hoeheVon(ist[h]);
      if (bh > 0) M5.Lcd.fillRect(x + halb + 1, y0 + hoehe - bh, halb, bh, aktuell ? TFT_GREEN : TFT_DARKGREY);
    }
    if (i % 2 == 0) {                                                              // jede zweite Stunde beschriften
      char b[4]; snprintf(b, sizeof(b), "%d", h);
      M5.Lcd.setTextColor(TFT_LIGHTGREY, TFT_NAVY);
      M5.Lcd.drawCentreString(b, x + bw / 2, y0 + hoehe + 2, 1);
    }
  }
}

void drawPrognose(bool force) {
  static int letzteStunde = -1;
  static bool warAktuell = false;
  struct tm t;
  const int jetztH = getLocalTime(&t, 0) ? t.tm_hour : -1;
  const bool aktuell = frisch(prog.t, PROGNOSE_MAX_AGE_MS);
  if (!force && !progNeu && jetztH == letzteStunde && aktuell == warAktuell) return;
  progNeu = false;
  letzteStunde = jetztH;
  warAktuell = aktuell;

  M5.Lcd.fillRect(4, 4, 312, 232, TFT_NAVY);
  M5.Lcd.setTextSize(1);
  M5.Lcd.setTextColor(TFT_WHITE, TFT_NAVY);
  M5.Lcd.drawCentreString("PV-Prognose", 160, 8, 4);
  if (prog.t == 0) {
    M5.Lcd.setTextColor(TFT_LIGHTGREY, TFT_NAVY);
    M5.Lcd.drawCentreString("noch keine Daten", 160, 110, 4);
    return;
  }

  // Stundenbereich: erste bis letzte Stunde mit Ertrag, mindestens 8 Stunden; Skala für beide Tage gleich
  int h0 = 23, h1 = 0, maxWh = 300;
  for (int h = 0; h < 24; h++) {
    if (prog.a[h] > 0 || prog.b[h] > 0 || prog.ist[h] > 0) { h0 = min(h0, h); h1 = max(h1, h); }
    maxWh = max(maxWh, (int)max(max(prog.a[h], prog.b[h]), prog.ist[h]));
  }
  if (h0 > h1) { h0 = 8; h1 = 16; }
  while (h1 - h0 < 7) { if (h0 > 0) h0--; if (h1 - h0 < 7 && h1 < 23) h1++; }

  // Heute: Prognose und gemessen
  char z1[12], z2[12], buf[64];
  fmtKomma(z1, sizeof(z1), prog.heute);
  if (w.tPvHeute) { fmtKomma(z2, sizeof(z2), w.pvHeute); snprintf(buf, sizeof(buf), "Heute %s kWh  (Ist %s)", z1, z2); }
  else            snprintf(buf, sizeof(buf), "Heute %s kWh", z1);
  M5.Lcd.setTextColor(aktuell ? TFT_YELLOW : TFT_DARKGREY, TFT_NAVY);
  M5.Lcd.drawString(buf, 12, 38, 2);
  // Legende rechts: gelb = Prognose, grün = Ist
  M5.Lcd.fillRect(238, 44, 6, 6, aktuell ? TFT_YELLOW : TFT_DARKGREY);
  M5.Lcd.setTextColor(TFT_LIGHTGREY, TFT_NAVY);
  M5.Lcd.drawString("Prog.", 247, 43, 1);
  M5.Lcd.fillRect(278, 44, 6, 6, aktuell ? TFT_GREEN : TFT_DARKGREY);
  M5.Lcd.drawString("Ist", 287, 43, 1);
  balken(prog.a, prog.ist, h0, h1, 58, 66, maxWh, jetztH, aktuell);

  // Morgen
  fmtKomma(z1, sizeof(z1), prog.morgen);
  snprintf(buf, sizeof(buf), "Morgen %s kWh", z1);
  M5.Lcd.setTextColor(aktuell ? TFT_CYAN : TFT_DARKGREY, TFT_NAVY);
  M5.Lcd.drawString(buf, 12, 140, 2);
  balken(prog.b, nullptr, h0, h1, 160, 50, maxWh, jetztH, aktuell);

  snprintf(buf, sizeof(buf), aktuell ? "forecast.solar - Stand %s" : "Daten veraltet (Stand %s)", prog.zeit);
  M5.Lcd.setTextColor(aktuell ? TFT_LIGHTGREY : TFT_DARKGREY, TFT_NAVY);
  M5.Lcd.drawCentreString(buf, 160, 226, 1);
}
