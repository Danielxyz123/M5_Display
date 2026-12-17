// Tests für src/nacht.h (ohne Gerät):
//   g++ -std=c++17 -Isrc test/nacht_test.cpp -o nacht_test && ./nacht_test
#include <cstdio>
#include "nacht.h"

static int fehler = 0;
#define PRUEFE(x) do { if (!(x)) { std::printf("FEHLER Zeile %d: %s\n", __LINE__, #x); fehler++; } } while (0)
constexpr int VON = 23 * 60, BIS = 6 * 60;

int main() {
  // Zeitschaltuhr bestimmt, sobald ein Wert da ist – auch gegen die eigenen Zeiten
  PRUEFE(nachtAktiv(1, true, 12 * 60, VON, BIS));
  PRUEFE(!nachtAktiv(0, true, 2 * 60, VON, BIS));
  // Rückfall ohne MQTT-Wert: 23:00..6:00
  PRUEFE(!nachtAktiv(-1, true, 22 * 60 + 59, VON, BIS));
  PRUEFE(nachtAktiv(-1, true, 23 * 60, VON, BIS));
  PRUEFE(nachtAktiv(-1, true, 5 * 60 + 59, VON, BIS));
  PRUEFE(!nachtAktiv(-1, true, 6 * 60, VON, BIS));
  PRUEFE(!nachtAktiv(-1, false, 2 * 60, VON, BIS));            // ohne Uhrzeit nie dunkel
  PRUEFE(nachtAktiv(-1, true, 13 * 60, 12 * 60, 14 * 60));     // Zeiten ohne Mitternacht

  // 60 s wach nach dem letzten Tastendruck, auch über den millis()-Überlauf
  PRUEFE(!istWach(1000, 0, 60000));
  PRUEFE(istWach(60999, 1000, 60000));
  PRUEFE(!istWach(61000, 1000, 60000));
  PRUEFE(istWach(5000, 0xFFFFF000u, 60000));

  // Helligkeit
  PRUEFE(sollHelligkeit(true, false, false, 100, 10, 0) == 0);  // Nacht: aus
  PRUEFE(sollHelligkeit(true, true, false, 100, 10, 0) == 100); // Taste: an
  PRUEFE(sollHelligkeit(true, true, true, 100, 10, 0) == 10);   // Taste + gedimmt
  PRUEFE(sollHelligkeit(false, false, true, 100, 10, 0) == 10);
  PRUEFE(sollHelligkeit(false, false, false, 100, 10, 0) == 100);

  // MQTT-Werte
  PRUEFE(nachtWert("true") == 1 && nachtWert("TRUE") == 1 && nachtWert("1") == 1 && nachtWert("ON") == 1 && nachtWert("ein") == 1);
  PRUEFE(nachtWert("false") == 0 && nachtWert("0") == 0 && nachtWert("") == 0 && nachtWert(nullptr) == 0 && nachtWert("truex") == 0);

  std::printf(fehler ? "%d Fehler\n" : "alle Tests ok\n", fehler);
  return fehler ? 1 : 0;
}
