// =====================================================================
//  jeux.h — les jeux de Claudy : dés, flèche « Qui ? », oracle, ping-pong
//
//  Le résultat vient de la graine de l'animation (animSeq de l'œil gauche),
//  la même sur les deux yeux, la bouche et le cerveau : chacun le calcule de
//  son côté et tout le monde tombe d'accord, sans message de plus.
//
//  Aucune dépendance Arduino.
// =====================================================================
#pragma once
#include <stdint.h>
#include <math.h>
#include "claudy_messages.h"

static inline uint32_t jeuHasard(uint32_t graine, uint32_t sel) {
  uint32_t h = (graine & 255) * 2654435761u ^ sel * 0x9E3779B9u;
  h ^= h >> 15; h *= 0x2c1b3c6d; h ^= h >> 12; h *= 0x297a2d39; h ^= h >> 15;
  return h;
}

// ---- Les dés : un par œil, 1 à 6 ----
static const float DES_FIN = 2600;            // les dés s'arrêtent (ms)
static inline void tirageDes(uint32_t graine, int& gauche, int& droit) {
  gauche = 1 + jeuHasard(graine, 11) % 6;
  droit = 1 + jeuHasard(graine, 12) % 6;
}

// ---- La flèche : un angle à l'écran (radians, 0 = vers la droite, sens horaire) ----
static const float FLECHE_FIN = 4200;         // elle s'arrête
static inline float angleFleche(uint32_t graine, float ta) {
  // de quoi désigner quelqu'un autour de la table : à gauche, à droite, devant (en bas), en biais
  static const float A[7] = { 0.0f, 0.55f, 1.1f, 1.5707963f, 2.04f, 2.59f, 3.1415927f };
  float fin = A[jeuHasard(graine, 21) % 7] + 6 * 6.2831853f;
  float u = ta / FLECHE_FIN; u = u < 0 ? 0 : (u > 1 ? 1 : u);
  float reste = (1 - u) * (1 - u) * (1 - u);
  float a = fin * (1 - reste);
  if (ta > FLECHE_FIN && ta < FLECHE_FIN + 700) { float t = ta - FLECHE_FIN; a += 0.09f * sinf(t * 0.03f) * expf(-t / 180); }   // elle vibre un peu
  return a;
}

// ---- L'oracle : on pose une question, il répond ----
static const float ORACLE_REPOND = 3300;
enum HumeurOracle : uint8_t { ORACLE_CONTENT = 0, ORACLE_NON, ORACLE_BOF, ORACLE_SURPRIS };
struct ReponseOracle { const char* texte; uint8_t humeur; };          // 7 lettres au plus (largeur de la bouche)
static const ReponseOracle REPONSES_ORACLE[] = {
  { "OUI !",   ORACLE_CONTENT }, { "NON !",  ORACLE_NON },     { "BOF...", ORACLE_BOF },   { "JAMAIS", ORACLE_NON },
  { "OH OUI",  ORACLE_CONTENT }, { "HEIN ?", ORACLE_SURPRIS }, { "DEMAIN", ORACLE_BOF },   { "CHUT !", ORACLE_SURPRIS },
  { "OUI !",   ORACLE_CONTENT }, { "NON !",  ORACLE_NON },
};
static inline const ReponseOracle& reponseOracle(uint32_t graine) {
  return REPONSES_ORACLE[jeuHasard(graine, 31) % (sizeof(REPONSES_ORACLE) / sizeof(REPONSES_ORACLE[0]))];
}

// ---- Le ping-pong : l'œil gauche de Claudy contre le droit, 3 échanges ----
//  g, d : points déjà marqués ; perdu : la balle file dehors
struct EtatPingPong { float x, y; bool balle; int g, d; float yG, yD; bool frappe; };
static const float PP_X = 47.0f;               // les raquettes (mm)
static const float PP_COUP = 430.0f;           // d'une raquette à l'autre (ms)
static const float PP_FIN = 9000.0f;
static inline EtatPingPong etatPingPong(uint32_t graine, float ta) {
  EtatPingPong e = { 0, 0, false, 0, 0, 0, 0, false };
  float t = ta - 700;
  for (int m = 0; m < 3; m++) {
    int coups = 3 + jeuHasard(graine, 41 + m) % 3;             // 3 à 5 passages, le dernier n'est pas rattrapé
    float vite = PP_COUP * (1 - 0.12f * m);                    // de plus en plus vite
    float duree = coups * vite + 950;
    bool versGauche0 = m & 1;                                  // sert à tour de rôle : vers +x (œil gauche) ou -x
    int dernier = coups - 1;
    bool finVersG = versGauche0 != ((dernier & 1) == 1);
    float yg = 3 * sinf(ta * 0.0021f), yd = 3 * sinf(ta * 0.0024f + 2);
    if (t < duree) {
      if (t >= 0 && t < coups * vite + 500) {
        int i = (int)(t / vite); if (i > dernier) i = dernier;
        float u = t / vite - i;                                // dépasse 1 quand la balle sort
        bool versG = versGauche0 != ((i & 1) == 1);
        float ya = 7 * sinf((graine & 255) + m * 3.1f + i * 2.3f), yb = 7 * sinf((graine & 255) + m * 3.1f + (i + 1) * 2.3f);
        e.x = (versG ? -1 : 1) * PP_X * (1 - 2 * u);
        e.y = ya + (yb - ya) * u - 26 * u * (1 - u);
        e.balle = true;
        e.frappe = u < 0.18f;
        // celui qui attend la balle se place, sauf au dernier coup : trop tard !
        float place = i == dernier ? yb + (yb > 0 ? -13 : 13) : yb;
        float k = u < 0 ? 0 : (u > 1 ? 1 : u); k = k * k * (3 - 2 * k);
        if (versG) { yg = place * k + ya * (1 - k); yd = ya * (1 - k); } else { yd = place * k + ya * (1 - k); yg = ya * (1 - k); }
      } else if (t >= coups * vite + 500) { if (finVersG) e.d++; else e.g++; }
      e.yG = yg; e.yD = yd;
      return e;
    }
    if (finVersG) e.d++; else e.g++;
    t -= duree;
    e.yG = yg; e.yD = yd;
  }
  return e;
}

static inline bool estJeu(uint8_t a) { return a == ANIM_PINGPONG || a == ANIM_DES || a == ANIM_FLECHE || a == ANIM_ORACLE; }

// Ce que la bouche écrit pendant un jeu (au plus 6 lettres). false : la vraie bouche
static inline bool texteJeu(uint8_t anim, uint32_t graine, float ta, char* s, int n) {
  s[0] = 0;
  auto copie = [&](const char* m) { int i = 0; for (; m[i] && i < n - 1; i++) s[i] = m[i]; s[i] = 0; };
  switch (anim) {
    case ANIM_PINGPONG: {
      if (ta < 700) return false;
      EtatPingPong e = etatPingPong(graine, ta);
      char m[6] = { (char)('0' + e.d), ' ', '-', ' ', (char)('0' + e.g), 0 };      // vu de face : l'œil droit est à gauche
      copie(m); return true;
    }
    case ANIM_DES: {
      if (ta < DES_FIN + 500) return false;
      int a, b; tirageDes(graine, a, b);
      if (a == b && ((int)(ta / 450)) & 1) { copie("DOUBLE"); return true; }
      int t = a + b; char m[4]; int i = 0;
      if (t > 9) m[i++] = '1';
      m[i++] = (char)('0' + t % 10); m[i] = 0;
      copie(m); return true;
    }
    case ANIM_FLECHE:
      if (ta < FLECHE_FIN - 300) { copie("QUI ?"); return true; }
      if (ta < FLECHE_FIN + 150) return false;
      copie("TOI !"); return true;
    case ANIM_ORACLE:
      if (ta < 500) return false;
      if (ta < ORACLE_REPOND) { static const char* const H[4] = { "H", "HM", "HMM", "HMMM" }; copie(H[((int)((ta - 500) / 350)) & 3]); return true; }
      copie(reponseOracle(graine).texte); return true;
    default: return false;
  }
}
