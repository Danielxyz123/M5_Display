#include "app.h"
#include <sys/time.h>
#include "uhr_ring.h"

// =============================================================================
// Uhrseite als Ring-Uhr: außen Sekunden (fließend, mit leuchtendem Kopf), Mitte Minuten,
// innen Stunden; zur vollen Minute fegt ein Komet den Sekundenring leer.
// In der Mitte Uhrzeit, Außentemperatur, Wochentag und Datum.
// drawUhr() zeichnet Grundbild und Text, uhrAnimieren() (aus loop) bewegt die Ringe (ca. 30 Bilder/s).
// Gezeichnet wird nur, was sich ändert (kein Flackern, kein Sprite nötig).
// =============================================================================
static const char* const WOCHENTAG[] = { "Sonntag", "Montag", "Dienstag", "Mittwoch",
                                         "Donnerstag", "Freitag", "Samstag" };
static const char* const MONAT[] = { "Januar", "Februar", "Maerz", "April", "Mai", "Juni", "Juli",
                                     "August", "September", "Oktober", "November", "Dezember" };

static const int      CX = 160, CY = 120;
static const uint16_t HG = TFT_BLACK;
static const float    GLUT = 36.0f;           // Länge des leuchtenden Kopfes am Sekundenring [Grad]
static const float    KOMET_KOPF = 14.0f;
static const uint32_t KOMET_MS = 900;
static const uint32_t BILD_MS = 33;

struct Ring { int ri, ro; uint16_t farbe, spur; float gemalt; };
static Ring rStd = { 88,  95, 0xFC00, 0, 0 };  // orange
static Ring rMin = { 99,  106, 0x2D5F, 0, 0 }; // hellblau
static Ring rSek = { 110, 116, 0x07F6, 0, 0 }; // türkis
static bool     bereit = false;
static uint32_t kometStart = 0;
static float    kometAlt = 0;

static void punkt(float grad, int r, int& x, int& y) {
  const float a = grad * (float)M_PI / 180.0f;
  x = CX + (int)lroundf(r * sinf(a));
  y = CY - (int)lroundf(r * cosf(a));
}

// Ringstück von a1 bis a2, pixelgenau zeilenweise (keine Lücken); mit laenge > 0 leuchtet es zum Kopf hin auf.
// Gleichfarbige Pixel einer Zeile werden als eine Linie gezeichnet.
static void bogen(const Ring& r, float a1, float a2, uint16_t farbe, float kopf = 0, float laenge = 0) {
  if (a1 < 0) a1 = 0;
  if (a2 > 360) a2 = 360;
  if (a2 <= a1) return;
  // Umriss des Stücks: Endpunkte innen/außen und die darin liegenden Achsen
  int x0 = 999, x1 = -999, y0 = 999, y1 = -999, x, y;
  auto nimm = [&](float g, int rad) { punkt(g, rad, x, y); x0 = min(x0, x); x1 = max(x1, x); y0 = min(y0, y); y1 = max(y1, y); };
  nimm(a1, r.ri); nimm(a1, r.ro); nimm(a2, r.ri); nimm(a2, r.ro);
  for (int g = 0; g <= 360; g += 90) if (g > a1 && g < a2) nimm(g, r.ro);
  x0 -= 1; x1 += 1; y0 -= 1; y1 += 1;
  const int ri2 = r.ri * r.ri, ro2 = r.ro * r.ro;
  for (int py = y0; py <= y1; py++) {
    const int dy = py - CY;
    int lauf = -1;                                          // Beginn der aktuellen gleichfarbigen Strecke
    uint16_t lf = 0;
    for (int px = x0; px <= x1 + 1; px++) {
      const int dx = px - CX, d2 = dx * dx + dy * dy;
      bool drin = false;
      uint16_t f = 0;
      if (px <= x1 && d2 >= ri2 && d2 <= ro2) {
        const float g = pixelWinkel(dx, dy);
        if (g >= a1 && g < a2) { drin = true; f = laenge > 0 ? kopfFarbe(farbe, g, kopf, laenge) : farbe; }
      }
      if (lauf >= 0 && (!drin || f != lf)) { M5.Lcd.drawFastHLine(lauf, py, px - lauf, lf); lauf = -1; }
      if (drin && lauf < 0) { lauf = px; lf = f; }
    }
  }
}

// Stunden-/Minutenring bis `ziel` füllen; beim Umlauf leeren und neu beginnen
static void ringSetzen(Ring& r, float ziel) {
  if (ringUmlauf(ziel, r.gemalt)) { bogen(r, 0, 360, r.spur); r.gemalt = 0; }
  if (ziel > r.gemalt) bogen(r, r.gemalt, ziel, r.farbe);
  r.gemalt = fmaxf(r.gemalt, ziel);
}

static bool jetzt(struct tm& t, int& ms) {
  struct timeval tv;
  gettimeofday(&tv, nullptr);
  localtime_r(&tv.tv_sec, &t);
  ms = tv.tv_usec / 1000;
  return t.tm_year >= 120;                                  // vor 2020 = noch keine NTP-Zeit
}

static void textZeichnen(const struct tm& t, bool tempDa, float temp) {
  char buf[24];
  M5.Lcd.fillRect(CX - 55, 58, 110, 30, HG);                // Temperatur
  M5.Lcd.fillRect(CX - 80, 94, 160, 50, HG);                // Uhrzeit
  M5.Lcd.fillRect(CX - 68, 148, 136, 40, HG);               // Wochentag + Datum
  if (tempDa) {
    char zahl[12];
    fmtKomma(zahl, sizeof(zahl), temp);
    drawWert(zahl, true, CX, 60, 4, 1, temp <= 0 ? TFT_CYAN : TFT_LIGHTGREY);
  }
  snprintf(buf, sizeof(buf), "%02d:%02d", t.tm_hour, t.tm_min);
  M5.Lcd.setTextSize(1);
  M5.Lcd.setTextColor(TFT_WHITE);
  M5.Lcd.drawCentreString(buf, CX, 95, 7);
  M5.Lcd.setTextColor(rMin.farbe);
  M5.Lcd.drawCentreString(WOCHENTAG[t.tm_wday], CX, 150, 2);
  snprintf(buf, sizeof(buf), "%d. %s", t.tm_mday, MONAT[t.tm_mon]);
  M5.Lcd.setTextColor(TFT_LIGHTGREY);
  M5.Lcd.drawCentreString(buf, CX, 169, 2);
}

void drawUhr(bool force) {
  static int letzteMinute = -1;
  static bool letzteTemp = false;
  static float letzterWert = -999;
  struct tm t;
  int ms;
  const bool zeit = jetzt(t, ms);
  float temp = 0;
  const bool tempDa = aussenTemp(temp);
  const bool tempNeu = tempDa != letzteTemp || (tempDa && fabsf(temp - letzterWert) >= 0.05f);
  if (!force && bereit && zeit && t.tm_min == letzteMinute && !tempNeu) return;

  if (force || !bereit) {
    M5.Lcd.fillRect(4, 4, 312, 232, HG);
    bereit = false;
    if (!zeit) {
      M5.Lcd.setTextSize(1);
      M5.Lcd.setTextColor(TFT_LIGHTGREY, HG);
      M5.Lcd.drawCentreString("Uhrzeit fehlt noch", CX, 105, 4);
      return;
    }
    for (Ring* r : { &rStd, &rMin, &rSek }) {
      r->spur = mische(r->farbe, HG, 0.82f);
      r->gemalt = 0;
      bogen(*r, 0, 360, r->spur);
    }
    ringSetzen(rStd, stdWinkel(t.tm_hour, t.tm_min));       // Stunden/Minuten sofort, Sekunden laufen an
    ringSetzen(rMin, minWinkel(t.tm_min, t.tm_sec));
    kometStart = 0;
    bereit = true;
  }
  letzteMinute = t.tm_min;
  letzteTemp = tempDa;
  letzterWert = temp;
  textZeichnen(t, tempDa, temp);
}

void uhrAnimieren() {
  static uint32_t letztesBild = 0;
  if (!bereit || page != SEITE_UHR || forceRedraw || displayAus()) return;
  if (millis() - letztesBild < BILD_MS) return;
  letztesBild = millis();
  struct tm t;
  int ms;
  if (!jetzt(t, ms)) return;

  ringSetzen(rStd, stdWinkel(t.tm_hour, t.tm_min));
  ringSetzen(rMin, minWinkel(t.tm_min, t.tm_sec));

  // Sekunden: fließend füllen, die letzten GLUT Grad leuchten zur Spitze hin auf
  const float sek = sekWinkel(t.tm_sec, ms);
  if (ringUmlauf(sek, rSek.gemalt)) {                       // volle Minute → Komet fegt den alten Ring leer
    kometStart = millis();
    kometAlt = 0;
    rSek.gemalt = 0;
  }
  bogen(rSek, fminf(rSek.gemalt, sek) - GLUT, sek, rSek.farbe, sek, GLUT);
  rSek.gemalt = sek;

  if (kometStart) {
    const float k = kometWinkel(millis() - kometStart, KOMET_MS);
    const float vorn = k < 0 ? 360 : k;
    bogen(rSek, fmaxf(kometAlt - KOMET_KOPF, sek), fmaxf(vorn - KOMET_KOPF, sek), rSek.spur);   // hinter dem Kopf leer
    if (k < 0) {
      bogen(rSek, fmaxf(360 - KOMET_KOPF, sek), 360, rSek.spur);
      kometStart = 0;
    } else {
      bogen(rSek, fmaxf(k - KOMET_KOPF, sek), k, rSek.farbe, k, KOMET_KOPF);
    }
    kometAlt = vorn;
  }
}
