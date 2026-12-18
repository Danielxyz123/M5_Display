#pragma once
// Ring-Uhr – reine Rechnung ohne Arduino (Tests: test/uhr_ring_test.cpp, ohne Gerät mit g++)
// Winkel in Grad, 0 = oben (12 Uhr), im Uhrzeigersinn.
#include <stdint.h>
#include <math.h>

inline float sekWinkel(int s, int ms)  { return (s + ms / 1000.0f) * 6.0f; }     // fließend
inline float minWinkel(int m, int s)   { return (m + s / 60.0f) * 6.0f; }
inline float stdWinkel(int h, int m)   { return ((h % 12) + m / 60.0f) * 30.0f; }

// Winkel eines Pixels relativ zur Mitte (dx nach rechts, dy nach unten): 0 = oben, im Uhrzeigersinn, 0..<360
inline float pixelWinkel(int dx, int dy) {
  float a = atan2f((float)dx, (float)-dy) * 57.29578f;
  if (a < 0) a += 360.0f;
  return a >= 360.0f ? 0.0f : a;
}

// zwei RGB565-Farben mischen: t = 0 → a, t = 1 → b
inline uint16_t mische(uint16_t a, uint16_t b, float t) {
  if (t <= 0) return a;
  if (t >= 1) return b;
  const int r = ((a >> 11) & 31) + (int)((((b >> 11) & 31) - ((a >> 11) & 31)) * t + 0.5f);
  const int g = ((a >> 5) & 63)  + (int)((((b >> 5) & 63)  - ((a >> 5) & 63))  * t + 0.5f);
  const int l = (a & 31)         + (int)(((b & 31)         - (a & 31))         * t + 0.5f);
  return (uint16_t)((r << 11) | (g << 5) | l);
}

// Leuchtender Kopf: auf den letzten `laenge` Grad vor `kopf` wird die Farbe zur Spitze hin fast weiß
inline uint16_t kopfFarbe(uint16_t farbe, float a, float kopf, float laenge) {
  float t = 1.0f - (kopf - a) / laenge;
  if (t <= 0) return farbe;
  if (t > 1) t = 1;
  return mische(farbe, 0xFFFF, t * t * 0.9f);
}

// Komet zur vollen Minute: Position nach `ms` (bremst zum Ende ab), -1 = fertig
inline float kometWinkel(uint32_t ms, uint32_t dauer) {
  if (ms >= dauer) return -1;
  const float x = 1.0f - (float)ms / dauer;
  return 360.0f * (1.0f - x * x);
}

// Ring neu beginnen? (Ziel ist deutlich kleiner als das schon Gemalte: Minute/Stunde/12 h vorbei)
inline bool ringUmlauf(float ziel, float gemalt) { return ziel + 1.0f < gemalt; }
