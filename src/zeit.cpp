#include "app.h"
#include "nacht.h"

// =============================================================================
// Zeit: Uhrzeit per NTP, Nachtmodus und Helligkeit
// =============================================================================
void zeitStart() {
  configTzTime(ZEITZONE, "de.pool.ntp.org", "pool.ntp.org");
}

bool minutenJetzt(int& minuten) {
  struct tm t;
  if (!getLocalTime(&t, 0)) return false;                 // noch keine Uhrzeit vom NTP
  minuten = t.tm_hour * 60 + t.tm_min;
  return true;
}

// Nachtruhe: von der Zeitschaltuhr (MQTT), sonst eigene Rückfall-Zeiten (Logik in nacht.h)
bool istNacht() {
  int m = 0;
  const bool hatZeit = minutenJetzt(m);
  return nachtAktiv(nachtMqtt, hatZeit, m, NACHT_VON_MIN, NACHT_BIS_MIN);
}

// Helligkeit: Nachtruhe = aus (bis NACHT_WACH_MS nach dem letzten Tastendruck) > A+C-Dimmen > normal
static uint8_t istHell = BRIGHT_NORMAL;
bool displayAus() { return istHell == BRIGHT_NACHT && istNacht(); }
void handleHelligkeit() {
  const uint8_t soll = sollHelligkeit(istNacht(), istWach(millis(), lastButton, NACHT_WACH_MS), dimmed,
                                      BRIGHT_NORMAL, BRIGHT_DIM, BRIGHT_NACHT);
  if (soll != istHell) {
    istHell = soll;
    M5.Lcd.setBrightness(soll);
  }
}
