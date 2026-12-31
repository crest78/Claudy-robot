// =====================================================================
//  ecolage.h — Claudy apprend la pièce où on le pose (31 déc., idée de matt)
//
//  Posé dans une pièce où il y a du monde, il retient, carré de 25 cm par carré de 25 cm :
//   - où les gens PASSENT (une personne = une fois par carré traversé)
//   - à quelles HEURES ils viennent (jour de la semaine et heure), et combien de temps il a regardé
//   - ce qui ne bouge JAMAIS : un point du radar figé au millimètre, 10 min en tout, là où presque rien ne vit = un meuble
//  Un meuble appris n'est plus pris pour quelqu'un. Il n'est caché que s'il est figé depuis 5 s : une personne qui
//  passe devant, ou qui bouge sur la chaise, est vue comme avant.
//
//  Il ne sait pas QUI passe : aucune photo, aucun nom, seulement des compteurs.
//  Le plan est vu du radar du torse : si Claudy change de place, il ne vaut plus rien -> bouge() / nouveau().
//
//  Aucune dépendance Arduino : testé sur PC par test/test_ecolage.cpp.
// =====================================================================
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>

namespace ecolage {

const int   CASE = 250, NX = 20, NY = 12;      // mm ; de -2,5 à 2,5 m sur le côté, 3 m devant
const int   N = NX * NY;
const uint32_t PAS_MS = 10000;                 // les temps par carré sont comptés par 10 s
const uint8_t MEUBLE = 60;                     // 60 × 10 s = 10 min figé...
const int   MEUBLE_PART = 4;                   // ... et 4 fois plus longtemps figé que vivant
const uint32_t FIGE_MS = 1500, CACHE_MS = 5000;
const float AILLEURS = 700;                    // mm : une piste qui naît plus près que ça de la dernière place d'une autre est la même personne
const uint32_t SUITE_MS = 5000;
const float PASSAGE = 400;                     // mm parcourus avant de compter une visite

struct Memoire {                               // gardée dans la carte (NVS)
  uint8_t version = 1, on = 0, bouge = 0, libre = 0;
  uint8_t passe[N] = {}, fixe[N] = {}, vif[N] = {};
  uint16_t visites[7][24] = {};                // dimanche = 0
  uint16_t minutes[7][24] = {};                // temps passé à regarder
};

inline int carre(float x, float y) {
  int i = (int)floorf(x / CASE) + NX / 2, j = (int)floorf(y / CASE);
  return i < 0 || i >= NX || j < 0 || j >= NY ? -1 : j * NX + i;
}

class Ecolage {
 public:
  Memoire m;
  bool change = false;                         // à enregistrer

  void nouveau() { bool on = m.on; m = Memoire(); m.on = on; oublierVivants(); change = true; }
  void allumer(bool on) { if (on && m.bouge) nouveau(); if (m.on != (uint8_t)on) change = true; m.on = on; oublierVivants(); }
  void bouge() { if (utile() && !m.bouge) { m.bouge = 1; change = true; } oublierVivants(); }   // le plan ne vaut plus rien
  bool apprend() const { return m.on && !m.bouge; }
  bool utile() const { if (m.on) return true; for (int k = 0; k < N; k++) if (m.fixe[k] || m.passe[k]) return true; return false; }
  bool meuble(int c) const { return c >= 0 && m.fixe[c] >= MEUBLE && m.fixe[c] >= MEUBLE_PART * m.vif[c]; }
  int  meubles() const { int n = 0; for (int k = 0; k < N; k++) n += meuble(k); return n; }

  // les points d'une trame du radar, bruts. cacher[k] = vrai : c'est un meuble connu, le suivi ne doit pas le voir
  void points(const float* x, const float* y, int n, uint32_t ms, bool* cacher) {
    if (n > NPT) n = NPT;
    bool pris[NPT] = {};
    Vu suite[NPT];
    uint32_t dt = pMs ? ms - pMs : 0; pMs = ms;
    if (dt > 500) dt = 500;
    for (int k = 0; k < n; k++) {              // figé = exactement au même endroit qu'à la trame d'avant, quel que soit son numéro
      suite[k].pris = true; suite[k].x = x[k]; suite[k].y = y[k]; suite[k].depuis = ms;
      for (int i = 0; i < NPT; i++) if (vus[i].pris && !pris[i] && vus[i].x == x[k] && vus[i].y == y[k]) { suite[k].depuis = vus[i].depuis; pris[i] = true; break; }
      uint32_t fige = ms - suite[k].depuis;
      int c = carre(x[k], y[k]);
      cacher[k] = !m.bouge && fige >= CACHE_MS && meuble(c);
      if (c < 0 || !apprend()) continue;
      if (fige >= FIGE_MS) compter(c, true, dt); else compter(c, false, dt);
    }
    for (int k = 0; k < NPT; k++) vus[k] = k < n ? suite[k] : Vu();
  }

  // une personne sûre (piste du suivi). quand = jour * 24 + heure, -1 = heure inconnue
  void personne(uint8_t id, float x, float y, int quand, uint32_t ms) {
    if (!apprend()) return;
    Suivi* s = nullptr;
    for (auto& q : s_) if (q.pris && q.id == id && ms - q.ms < SUITE_MS) s = &q;
    if (!s) for (auto& q : s_) if (q.pris && q.ms != ms && ms - q.ms < SUITE_MS && hypotf(q.x - x, q.y - y) < AILLEURS) { s = &q; s->id = id; break; }   // même personne, le radar a sauté
    if (!s) {
      s = &s_[0];
      for (auto& q : s_) if (!q.pris || (s->pris && ms - q.ms > ms - s->ms)) s = &q;
      *s = Suivi(); s->pris = true; s->id = id; s->x0 = x; s->y0 = y; s->c = -1;
    }
    s->x = x; s->y = y; s->ms = ms;
    if (!s->compte) {                          // pas encore bougé : peut-être un écho
      if (hypotf(x - s->x0, y - s->y0) < PASSAGE) return;
      s->compte = true; total++;
      if (quand >= 0 && quand < 168) { uint16_t& v = m.visites[quand / 24][quand % 24]; if (v < 65535) v++; }
      passer(carre(s->x0, s->y0));
    }
    int c = carre(x, y);
    if (c == s->c) return;
    s->c = c; passer(c);
  }

  // un visage vu là : ce n'est pas un meuble
  void visage(float x, float y) { int c = carre(x, y); if (c >= 0 && m.fixe[c]) { m.fixe[c] = 0; change = true; } }

  void minute(int quand) {                     // appelée une fois par minute
    if (!apprend() || quand < 0 || quand >= 168) return;
    uint16_t& v = m.minutes[quand / 24][quand % 24]; if (v < 65535) v++;
    change = true;
  }
  uint32_t total = 0;                          // visites depuis l'allumage

 private:
  static const int NPT = 3, NS = 6;
  struct Vu { bool pris = false; float x = 0, y = 0; uint32_t depuis = 0; } vus[NPT];
  struct Suivi { bool pris = false, compte = false; uint8_t id = 0; int c = -1; float x = 0, y = 0, x0 = 0, y0 = 0; uint32_t ms = 0; } s_[NS];
  uint32_t pMs = 0;
  uint16_t resteF[N] = {}, resteV[N] = {};     // ms pas encore comptés
  void oublierVivants() { for (auto& q : vus) q = Vu(); for (auto& q : s_) q = Suivi(); memset(resteF, 0, sizeof resteF); memset(resteV, 0, sizeof resteV); }
  void compter(int c, bool fige, uint32_t dt) {
    uint16_t& r = fige ? resteF[c] : resteV[c];
    r += dt;
    if (r < PAS_MS) return;
    r -= PAS_MS; change = true;
    uint8_t& v = fige ? m.fixe[c] : m.vif[c];
    if (v == 255) { m.fixe[c] /= 2; m.vif[c] /= 2; }   // plein : on garde les proportions, et un meuble déplacé finit par s'oublier
    v++;
  }
  void passer(int c) {
    if (c < 0) return;
    change = true;
    if (m.passe[c] == 255) for (auto& p : m.passe) p /= 2;
    m.passe[c]++;
  }
};

}  // namespace ecolage
