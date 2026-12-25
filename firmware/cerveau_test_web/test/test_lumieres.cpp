// Essai des LED sur PC, sans carte : toutes les animations, humeurs, ambiances et jeux, sur chaque zone.
//   F=<FastLED 3.7.8>/src
//   g++ -std=gnu++17 -O1 -fsanitize=address,undefined -ffunction-sections -Wl,--gc-sections -DFASTLED_STUB_IMPL \
//       -I$F -I$F/platforms/stub test_lumieres.cpp $F/*.cpp $F/platforms/stub/*.cpp -o essai && ./essai
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include "../../commun/claudy_lumieres.h"
using namespace lumieres;

static int rates = 0;
#define VERIFIER(c, ...) do { if (!(c)) { rates++; printf("RATÉ l.%d : ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static const int N[4] = {17, 50, 28, 3};
static ClaudyYeuxSync sync(uint8_t expr, uint8_t anim, uint8_t seq, uint8_t style = 0) {
  ClaudyYeuxSync s = {}; s.magic = CLAUDY_SYNC_MAGIC; s.version = CLAUDY_SYNC_VERSION; s.expression = expr; s.animation = anim; s.animSeq = seq; s.style = style; return s;
}
static ClaudyAmbianceMsg amb(uint32_t horloge, uint8_t drap, uint8_t voix, uint8_t dist = 255, uint8_t evt = 0, uint8_t seq = 0) {
  return {CLAUDY_AMBIANCE_MAGIC, CLAUDY_CORPS_VERSION, drap, voix, dist, evt, seq, horloge};
}
static float lumiere(const CRGB* p, int n) { float s = 0; for (int i = 0; i < n; i++) s += p[i].r + p[i].g + p[i].b; return s / (n * 765.0f); }

int main() {
  // 1. rien ne déborde, quelles que soient la zone et l'animation (garde de 4 LED de chaque côté)
  for (int a = 0; a < ANIM_NB; a++) for (int e = 0; e < EXPR_NB; e += 3) {
    Visage v; Monde m; uint32_t t = 1000;
    recuSync(v, sync(e, 0, 0), t); recuSync(v, sync(e, a, 1 + a, a % NB_STYLES), t);
    for (int k = 0; k < 24; k++, t += DUREES[a] / 22 + 1) {
      recuSync(v, sync(e, a, 1 + a, a % NB_STYLES), t); recuAmbiance(m, amb(t, k * 11, k * 10, k * 2, k % 19, k), t); avancer(m, v, t);
      for (int z = 0; z < 4; z++) for (int n : {0, 1, 2, N[z]}) {
        CRGB b[60]; fill_solid(b, 60, CRGB(1, 2, 3));
        dessiner(b + 4, n, z, v, m, t); figee(b + 4, n, m);
        for (int i = 0; i < 4; i++) VERIFIER(b[i] == CRGB(1, 2, 3) && b[4 + n + i] == CRGB(1, 2, 3), "débordement anim %d zone %d", a, z);
      }
    }
  }
  // 2. la voix : le torse suit, le socle suit plus tard, le silence revient au calme
  { Visage v; Monde m; uint32_t t = 10000, debut = 0, torse = 0, socle = 0; CRGB p[50], s[28];
    for (; t < 14000; t += 16) {
      bool parle = t > 12000; recuSync(v, sync(EXPR_CONTENT, 0, 1), t);
      recuAmbiance(m, amb(t, parle ? AMB_PARLE | AMB_SON : 0, t > 13000 ? 255 : 0), t); avancer(m, v, t);
      dessiner(p, 50, Z_TORSE, v, m, t); dessiner(s, 28, Z_SOCLE_AVANT, v, m, t);
      if (t > 12700 && t < 13000) VERIFIER(lumiere(p, 50) < 0.12f, "torse trop clair dans un silence : %.2f", lumiere(p, 50));
      if (t > 13000) { if (!debut) debut = t; if (!torse && lumiere(p, 50) > 0.3f) torse = t; if (!socle && lumiere(s, 28) > 0.25f) socle = t; }
    }
    VERIFIER(torse && torse - debut < 150, "torse : %u ms", torse - debut); VERIFIER(socle && socle > torse && socle - debut < 600, "socle : %u ms", socle - debut);
    printf("voix : torse %u ms, socle %u ms\n", torse - debut, socle - debut);
  }
  // 3. la tête et le corps ont démarré à des heures différentes : même image quand même
  { Visage v1, v2; Monde a, b; CRGB p[17], q[17]; uint32_t t = 100000, t2 = 7000; 
    for (int k = 0; k < 400; k++, t += 20, t2 += 20) { recuSync(v1, sync(1, 0, 3), t); recuSync(v2, sync(1, 0, 3), t2);
      recuAmbiance(a, amb(t, 0, 0), t); recuAmbiance(b, amb(t, 0, 0), t2); avancer(a, v1, t); avancer(b, v2, t2);
      dessiner(p, 17, 0, v1, a, t); dessiner(q, 17, 0, v2, b, t2); }
    int e = 0; for (int i = 0; i < 17; i++) e += abs(p[i].r - q[i].r) + abs(p[i].g - q[i].g) + abs(p[i].b - q[i].b);
    VERIFIER(e < 60, "tête et corps décalés : %d", e); }
  // 4. plus on est près, plus c'est lumineux ; cerveau muet : la voix s'éteint toute seule
  { float l[2]; for (int k = 0; k < 2; k++) { Visage v; Monde m; CRGB p[50]; float s = 0; uint32_t t = 5000;
      for (; t < 25000; t += 20) { recuSync(v, sync(1, 0, 3), t); recuAmbiance(m, amb(t, AMB_PERSONNE, 0, k ? 7 : 40), t); avancer(m, v, t); dessiner(p, 50, 1, v, m, t); if (t > 12000) s += lumiere(p, 50); }
      l[k] = s;
      recuAmbiance(m, amb(t, AMB_PARLE, 255), t); for (int j = 0; j < 100; j++) avancer(m, v, t += 20);
      VERIFIER(m.voix < 0.01f && m.parle < 0.01f && !m.la, "voix coincée"); VERIFIER(elan(m, t) < 1.01f, "élan coincé"); }
    printf("près / loin : x%.2f\n", l[1] / l[0]); VERIFIER(l[1] > l[0] * 1.2f, "la distance ne se voit pas"); }
  // 5. pas d'éclairs : la lumière moyenne d'une zone ne fait jamais plus de 3 allers-retours francs par seconde
  { int pire = 0, quoi = 0; for (int a = 0; a < ANIM_NB; a++) for (int fete = 0; fete < 2; fete++) {
      Visage v; Monde m; uint32_t t = 5000; recuSync(v, sync(1, 0, 0), t); CRGB p[50];
      for (; t < 9000; t += 16) { recuSync(v, sync(1, 0, 0), t); recuAmbiance(m, amb(t, fete ? AMB_PARTY : 0, 0), t); avancer(m, v, t); }
      uint32_t t0 = t; float ext = -1; int sens = 1; uint32_t bascules[400]; int nb = 0;
      for (; t < t0 + DUREES[a]; t += 16) { recuSync(v, sync(1, a, 1), t); recuAmbiance(m, amb(t, fete ? AMB_PARTY : 0, 0), t); avancer(m, v, t); dessiner(p, 50, 1, v, m, t);
        float l = lumiere(p, 50); if (ext < 0) ext = l;
        if (sens >= 0 && l > ext) ext = l; else if (sens <= 0 && l < ext) ext = l;
        else if (fabsf(l - ext) > 0.2f) { sens = l > ext ? 1 : -1; ext = l; if (nb < 400) bascules[nb++] = t; } }
      for (int i = 0; i < nb; i++) { int c = 0; for (int j = i; j < nb && bascules[j] - bascules[i] < 1000; j++) c++; if (c > pire) { pire = c; quoi = a; } if (c > 6) { VERIFIER(false, "anim %d : %d bascules en 1 s", a, c); break; } }
    } printf("bascules franches en 1 s, au pire : %d (anim %d)\n", pire, quoi); }
  printf(rates ? "%d ERREURS\n" : "tout est bon\n", rates);
  return rates != 0;
}
