// Tests für src/uhr_ring.h (ohne Gerät):
//   g++ -std=c++17 -Isrc test/uhr_ring_test.cpp -o uhr_ring_test && ./uhr_ring_test
#include <cmath>
#include <cstdio>
#include "uhr_ring.h"

static int fehler = 0;
#define PRUEFE(x) do { if (!(x)) { std::printf("FEHLER Zeile %d: %s\n", __LINE__, #x); fehler++; } } while (0)
static bool nah(float a, float b) { return std::fabs(a - b) < 0.01f; }

int main() {
  PRUEFE(nah(sekWinkel(0, 0), 0));
  PRUEFE(nah(sekWinkel(15, 0), 90));
  PRUEFE(nah(sekWinkel(30, 500), 183));
  PRUEFE(nah(minWinkel(45, 30), 273));
  PRUEFE(nah(stdWinkel(15, 30), 105));                    // 15:30 = halb vier
  PRUEFE(nah(stdWinkel(0, 0), 0) && nah(stdWinkel(12, 0), 0));

  PRUEFE(mische(0xF800, 0x001F, 0) == 0xF800);
  PRUEFE(mische(0xF800, 0x001F, 1) == 0x001F);
  PRUEFE(mische(0x0000, 0xFFFF, 0.5f) == ((16 << 11) | (32 << 5) | 16));

  PRUEFE(kopfFarbe(0x07E0, 100, 200, 30) == 0x07E0);       // weit hinter dem Kopf: Ringfarbe
  PRUEFE(kopfFarbe(0x07E0, 200, 200, 30) != 0x07E0);       // an der Spitze heller
  PRUEFE(kopfFarbe(0x0000, 200, 200, 30) > kopfFarbe(0x0000, 190, 200, 30));

  PRUEFE(nah(kometWinkel(0, 800), 0));
  PRUEFE(kometWinkel(400, 800) > 180);                     // schnell los, bremst ab
  PRUEFE(kometWinkel(799, 800) < 360);
  PRUEFE(kometWinkel(800, 800) < 0);

  PRUEFE(nah(pixelWinkel(0, -10), 0));                     // oben
  PRUEFE(nah(pixelWinkel(10, 0), 90));                     // rechts
  PRUEFE(nah(pixelWinkel(0, 10), 180));                    // unten
  PRUEFE(nah(pixelWinkel(-10, 0), 270));                   // links
  PRUEFE(pixelWinkel(-1, -100) > 359 && pixelWinkel(-1, -100) < 360);

  PRUEFE(ringUmlauf(0.1f, 359.9f));
  PRUEFE(!ringUmlauf(120.2f, 120.0f));
  PRUEFE(!ringUmlauf(119.8f, 120.0f));                     // kleine Rückschritte (Zeitkorrektur) kein Umlauf

  std::printf(fehler ? "%d Fehler\n" : "alle Tests ok\n", fehler);
  return fehler ? 1 : 0;
}
