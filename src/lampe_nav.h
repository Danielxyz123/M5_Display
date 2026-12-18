#pragma once
// Tasten auf der Lampenseite – reine Logik ohne Arduino (Tests: test/lampe_nav_test.cpp, mit g++)
//
// Ansicht (mit A/C erreicht):  A/C = weiter zur nächsten Seite, B = Auswahl betreten
// Auswahl (B gedrückt oder B 1–3 s von überall): A/C = durch die Einträge, B = laden;
//   "Zurueck" verlässt die Auswahl (direkt mit B 1–3 s geöffnet: die Seite)
enum class LampeAktion { SeiteWechseln, Blaettern, Betreten, Laden, AuswahlVerlassen, Schliessen };

inline LampeAktion lampeSeitentaste(bool auswahl) {
  return auswahl ? LampeAktion::Blaettern : LampeAktion::SeiteWechseln;
}

inline LampeAktion lampeTasteB(bool auswahl, bool zurueckGewaehlt, bool direkt) {
  if (!auswahl) return LampeAktion::Betreten;
  if (!zurueckGewaehlt) return LampeAktion::Laden;
  return direkt ? LampeAktion::Schliessen : LampeAktion::AuswahlVerlassen;
}
