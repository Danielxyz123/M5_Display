// Tests für src/lampe_nav.h:  g++ -std=c++17 -Isrc test/lampe_nav_test.cpp -o lampe_nav_test && ./lampe_nav_test
#include <cstdio>
#include "lampe_nav.h"

static int fehler = 0;
#define PRUEFE(x) do { if (!(x)) { std::printf("FEHLER Zeile %d: %s\n", __LINE__, #x); fehler++; } } while (0)
using A = LampeAktion;

int main() {
  PRUEFE(lampeSeitentaste(false) == A::SeiteWechseln);     // Ansicht: A/C blättern durch die Seiten
  PRUEFE(lampeSeitentaste(true) == A::Blaettern);          // Auswahl: durch die Einträge
  PRUEFE(lampeTasteB(false, false, false) == A::Betreten);
  PRUEFE(lampeTasteB(false, true, true) == A::Betreten);
  PRUEFE(lampeTasteB(true, false, false) == A::Laden);
  PRUEFE(lampeTasteB(true, true, false) == A::AuswahlVerlassen);
  PRUEFE(lampeTasteB(true, true, true) == A::Schliessen);
  std::printf(fehler ? "%d Fehler\n" : "alle Tests ok\n", fehler);
  return fehler ? 1 : 0;
}
