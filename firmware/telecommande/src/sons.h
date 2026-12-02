// =====================================================================
//  sons.h — petits bips rigolos sur le buzzer (G2) de la télécommande
//  Les notes passent dans une file : jouer() ne bloque jamais.
// =====================================================================
#pragma once
#include <M5Unified.h>

struct Note { uint16_t freq; uint16_t ms; };   // freq 0 = silence

static Note fileNotes[48];
static uint8_t nbNotes = 0, noteCourante = 0;
static uint32_t finNote = 0;
static bool sonMuet = false;

inline void sonsArreter() { nbNotes = noteCourante = 0; M5.Speaker.stop(); }

inline void jouer(const Note* notes, uint8_t n) {
  if (sonMuet || !M5.Speaker.isEnabled()) return;
  if (n > sizeof(fileNotes) / sizeof(fileNotes[0])) n = sizeof(fileNotes) / sizeof(fileNotes[0]);
  memcpy(fileNotes, notes, n * sizeof(Note));
  nbNotes = n; noteCourante = 0; finNote = 0;
}

inline void sonsBoucle() {
  if (noteCourante >= nbNotes) return;
  uint32_t t = millis();
  if (finNote && (int32_t)(t - finNote) < 0) return;
  const Note& n = fileNotes[noteCourante++];
  if (n.freq) M5.Speaker.tone(n.freq, n.ms);
  finNote = t + n.ms + 15;
}

#define JOUER(...) do { static const Note _n[] = { __VA_ARGS__ }; jouer(_n, sizeof(_n) / sizeof(Note)); } while (0)

inline void sonTic()      { JOUER({2200, 18}); }
inline void sonMode()     { JOUER({1400, 30}, {2000, 40}); }
inline void sonDemarrage(){ JOUER({660, 70}, {880, 70}, {1320, 120}, {0, 60}, {1760, 60}); }
inline void sonEnvoiIR()  { JOUER({2600, 25}, {0, 30}, {2600, 25}); }
inline void sonErreur()   { JOUER({300, 120}, {220, 200}); }
inline void sonEcoute()   { JOUER({900, 50}, {1400, 70}); }
inline void sonFinEcoute(){ JOUER({1400, 50}, {900, 70}); }
inline void sonTournis()  {
  JOUER({600, 50}, {950, 50}, {600, 50}, {950, 50}, {550, 50}, {880, 50},
        {500, 60}, {800, 60}, {450, 70}, {700, 70}, {400, 90}, {300, 160});
}
inline void sonDemo()     { JOUER({523, 80}, {659, 80}, {784, 80}, {1047, 160}); }

inline void sonHumeur(uint8_t e) {
  switch (e) {
    case EXPR_CONTENT: JOUER({880, 60}, {1109, 60}, {1319, 60}, {1760, 120}); break;
    case EXPR_TRISTE:  JOUER({660, 180}, {587, 180}, {523, 220}, {440, 380}); break;
    case EXPR_FACHE:   JOUER({196, 90}, {0, 30}, {185, 90}, {0, 30}, {175, 220}); break;
    case EXPR_SURPRIS: JOUER({600, 40}, {900, 40}, {1300, 40}, {1900, 120}); break;
    case EXPR_ENDORMI: JOUER({440, 250}, {0, 120}, {330, 400}); break;
    case EXPR_CURIEUX: JOUER({700, 90}, {0, 40}, {1050, 160}); break;
    default:           JOUER({880, 70}, {880, 70}); break;
  }
}

// Petit gimmick par animation : on varie selon le numéro
inline void sonAnimation(uint8_t a) {
  switch (a) {
    case ANIM_HOQUET:     JOUER({1200, 40}, {0, 300}, {1300, 40}, {0, 300}, {1400, 40}); break;
    case ANIM_POMPETTE:   JOUER({500, 120}, {450, 120}, {520, 120}, {430, 200}, {1200, 40}); break;
    case ANIM_AMOUREUX:   JOUER({784, 100}, {0, 40}, {784, 100}, {0, 200}, {988, 200}); break;
    case ANIM_RIRE:       JOUER({1000, 50}, {0, 40}, {1100, 50}, {0, 40}, {1200, 50}, {0, 40}, {1300, 80}); break;
    case ANIM_ETERNUE:    JOUER({600, 150}, {0, 80}, {700, 150}, {0, 80}, {1500, 30}, {200, 120}); break;
    case ANIM_COLERE:     JOUER({150, 300}); break;
    case ANIM_LARMES:     JOUER({700, 200}, {600, 300}); break;
    case ANIM_TOURNIS:    sonTournis(); break;
    case ANIM_FEU_ARTIFICE: JOUER({2000, 30}, {1500, 30}, {1000, 30}, {0, 150}, {300, 60}, {0, 60}, {2500, 40}); break;
    default:              JOUER({1000, 40}, {1500, 60}); break;
  }
}
