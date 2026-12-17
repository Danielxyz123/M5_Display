#pragma once
// Nachtruhe des Displays – reine Logik ohne Arduino (Tests: test/nacht_test.cpp, ohne Gerät mit g++)
//
// Wann Nacht ist, bestimmt die Zeitschaltuhr im ioBroker (Kanal "M5Display", Topic M5Display/nacht = true/false,
// der MQTT-Broker schickt den Wert beim Abonnieren). Hat das Display noch keinen Wert, gelten die eigenen
// Rückfall-Zeiten NACHT_VON_MIN..NACHT_BIS_MIN. Nachts ist das Display aus; ein Tastendruck macht es
// NACHT_WACH_MS hell (jeder weitere Druck verlängert), der Druck, der es weckt, löst sonst nichts aus.
#include <stdint.h>

// mqttNacht: -1 = noch kein Wert, 0 = Tag, 1 = Nacht;  minuten: seit Mitternacht (nur gültig, wenn hatZeit)
inline bool nachtAktiv(int8_t mqttNacht, bool hatZeit, int minuten, int vonMin, int bisMin) {
  if (mqttNacht >= 0) return mqttNacht == 1;
  if (!hatZeit) return false;
  return vonMin > bisMin ? (minuten >= vonMin || minuten < bisMin) : (minuten >= vonMin && minuten < bisMin);
}

// Tastendruck vor weniger als wachMs (letzteTaste 0 = noch nie)
inline bool istWach(uint32_t jetzt, uint32_t letzteTaste, uint32_t wachMs) {
  return letzteTaste != 0 && (uint32_t)(jetzt - letzteTaste) < wachMs;
}

// Helligkeit: Nacht (ohne Tastendruck) = aus > per A+C gedimmt > normal
inline uint8_t sollHelligkeit(bool nacht, bool wach, bool gedimmt, uint8_t normal, uint8_t dim, uint8_t aus) {
  if (nacht && !wach) return aus;
  return gedimmt ? dim : normal;
}

// MQTT-Wert -> 1 (Nacht) / 0 (Tag): "true", "1", "on", "ein" = Nacht
inline int8_t nachtWert(const char* s) {
  if (!s) return 0;
  char k[6] = {0};
  for (int i = 0; i < 5 && s[i]; i++) k[i] = (s[i] >= 'A' && s[i] <= 'Z') ? s[i] + 32 : s[i];
  return (k[0] == '1' && !k[1]) || (k[0] == 't' && k[1] == 'r' && k[2] == 'u' && k[3] == 'e' && !k[4]) ||
         (k[0] == 'o' && k[1] == 'n' && !k[2]) || (k[0] == 'e' && k[1] == 'i' && k[2] == 'n' && !k[3]) ? 1 : 0;
}
