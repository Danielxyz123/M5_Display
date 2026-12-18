#include "app.h"

// =============================================================================
// Lampenseite: Speicherplätze der Küchenlampe. Ansicht: A/C = nächste Seite, B = Auswahl;
// in der Auswahl: A/C = Eintrag, B = laden
// =============================================================================
#define LA_FELD    0x18E3
#define LA_RAHMEN  TFT_DARKCYAN
#define LA_ZEILEN  5                       // sichtbare Einträge

static void zeile(int y, const LampePlatz& p, bool gewaehlt, bool aktiv) {
  const int x = 10, w = 300, h = 30;
  M5.Lcd.fillRoundRect(x, y, w, h, 7, gewaehlt ? TFT_DARKCYAN : LA_FELD);
  if (gewaehlt) M5.Lcd.drawRoundRect(x, y, w, h, 7, TFT_WHITE);
  // Farbmuster: je Segment ein Streifen, ungefähr wie die Lampe leuchtet
  if (p.art == 'X') { M5.Lcd.drawCircle(x + 20, y + 15, 9, TFT_LIGHTGREY); M5.Lcd.drawLine(x + 14, y + 21, x + 26, y + 9, TFT_LIGHTGREY); }
  else if (p.art == 'Z') {                                  // Zurück-Pfeil
    M5.Lcd.fillTriangle(x + 10, y + 15, x + 18, y + 8, x + 18, y + 22, TFT_LIGHTGREY);
    M5.Lcd.fillRect(x + 18, y + 12, 12, 6, TFT_LIGHTGREY);
  }
  else {
    const int fx = x + 6, fy = y + 6, fw = 27, fh = 18, n = p.nf ? p.nf : 1;
    for (int i = 0; i < n; i++) {
      const int a = fx + fw * i / n, b = fx + fw * (i + 1) / n;
      M5.Lcd.fillRect(a, fy, b - a, fh, p.farbe[i]);
    }
    M5.Lcd.drawRoundRect(fx - 1, fy - 1, fw + 2, fh + 2, 3, TFT_LIGHTGREY);
  }
  M5.Lcd.setTextSize(1);
  M5.Lcd.setTextColor(TFT_WHITE);
  M5.Lcd.drawString(p.name, x + 44, y + 7, 2);
  // rechts: Helligkeit und Hinweis (aktiv / fest / Effekt / Ablauf)
  const char* art = aktiv ? "aktiv" : p.art == 'E' ? "Effekt" : p.art == 'A' ? "Ablauf" : !strcmp(p.id, "fest") ? "fest" : "";
  char rechts[24];
  if (p.bri >= 0) snprintf(rechts, sizeof(rechts), *art ? "%d %%  %s" : "%d %%", p.bri, art);
  else snprintf(rechts, sizeof(rechts), "%s", art);
  M5.Lcd.setTextColor(gewaehlt ? TFT_WHITE : TFT_LIGHTGREY);
  if (*rechts) M5.Lcd.drawRightString(rechts, x + w - 10, y + 8, 2);
}

void drawLampe(bool force) {
  if (!force) return;                     // neu gezeichnet wird nur bei Änderung (forceRedraw)
  M5.Lcd.setTextSize(1);
  M5.Lcd.setTextColor(TFT_WHITE);
  M5.Lcd.drawString("Kuechenlampe", 12, 10, 4);
  if (lampe.t) {
    M5.Lcd.setTextColor(lampe.an ? TFT_GREEN : TFT_LIGHTGREY);
    M5.Lcd.drawRightString(lampe.an ? "AN" : "AUS", 306, 14, 2);
  }
  if (lampe.n <= 0) {
    M5.Lcd.setTextColor(TFT_LIGHTGREY);
    M5.Lcd.drawCentreString("Keine Speicherplaetze empfangen", 160, 100, 2);
    M5.Lcd.drawCentreString("(Skript Govee/05_M5 im ioBroker)", 160, 122, 2);
  } else {
    int erste = lampe.auswahl - LA_ZEILEN / 2;
    if (erste > lampe.n - LA_ZEILEN) erste = lampe.n - LA_ZEILEN;
    if (erste < 0) erste = 0;
    for (int i = 0; i < LA_ZEILEN && erste + i < lampe.n; i++) {
      const int k = erste + i;
      zeile(44 + i * 33, lampe.platz[k], lampe.waehlen && k == lampe.auswahl, !strcmp(lampe.platz[k].id, lampe.aktiv));
    }
    if (erste > 0) M5.Lcd.fillTriangle(160, 38, 154, 42, 166, 42, TFT_LIGHTGREY);
    if (erste + LA_ZEILEN < lampe.n) M5.Lcd.fillTriangle(160, 214, 154, 210, 166, 210, TFT_LIGHTGREY);
  }
  // Fußzeile: Tastenbelegung bzw. Bestätigung
  M5.Lcd.fillRect(6, 216, 308, 20, TFT_NAVY);
  if (lampe.bestaetigt) {
    M5.Lcd.setTextColor(TFT_GREEN);
    M5.Lcd.drawCentreString(strcmp(lampe.platz[lampe.auswahl].id, "aus") ? "geladen" : "ausgeschaltet", 160, 218, 2);
  } else if (!lampe.waehlen) {                              // Ansicht: A/C blättern weiter durch die Seiten
    M5.Lcd.setTextColor(TFT_LIGHTGREY);
    M5.Lcd.drawString("< Seite", 16, 218, 2);
    M5.Lcd.setTextColor(TFT_WHITE);
    M5.Lcd.drawCentreString("B = auswaehlen", 160, 218, 2);
    M5.Lcd.setTextColor(TFT_LIGHTGREY);
    M5.Lcd.drawRightString("Seite >", 304, 218, 2);
  } else {
    M5.Lcd.setTextColor(TFT_LIGHTGREY);
    M5.Lcd.drawString("< A", 30, 218, 2);
    M5.Lcd.drawCentreString(!strcmp(lampe.platz[lampe.auswahl].id, "zurueck") ? "B = zurueck" : "B = laden", 160, 218, 2);
    M5.Lcd.drawRightString("C >", 290, 218, 2);
  }
}
