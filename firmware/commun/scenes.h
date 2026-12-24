// =====================================================================
//  scenes.h — les scènes en formes lisses (formes.h) partagées par les yeux
//  et la bouche. Repère de voyages.h : tout est en millimètres sur le visage,
//  chaque écran dessine son morceau.
//
//  Aucune dépendance Arduino.
// =====================================================================
#pragma once
#include "formes.h"
#include "jeux.h"

// Un écran : le point du visage (mm) en son centre, sa taille et son échelle
struct EcranScene { float mmX, mmY, pxMm; int L, H; };

static inline float sceneLisse(float x) { if (x <= 0) return 0; if (x >= 1) return 1; return x * x * (3 - 2 * x); }

// ---- La bulle de chewing-gum ----
static const float CHEWING_SOUFFLE = 1000, CHEWING_POP = 4600;
// Rayon de la bulle (mm) : il souffle en quatre fois
static inline float rayonChewing(float ta) {
  float r = 0;
  static const float T[4] = { 1000, 1900, 2800, 3700 }, R[4] = { 9, 12, 13, 14 };
  for (int i = 0; i < 4; i++) r += R[i] * sceneLisse((ta - T[i]) / 700);
  return r;
}
static inline void sceneChewing(CoucheVec& c, float ta, float D, const EcranScene& e, uint32_t graine) {
  const CoulVec rose = { 255, 150, 196 }, roseBas = { 226, 84, 150 }, blanc = { 255, 255, 255 };
  auto X = [&](float mm) { return e.L * 0.5f + (mm - e.mmX) * e.pxMm; };
  auto Y = [&](float mm) { return e.H * 0.5f + (mm - e.mmY) * e.pxMm; };
  if (ta < CHEWING_POP) {
    float r = rayonChewing(ta);
    if (r < 0.5f) return;
    float tremble = ta > 4300 ? 0.5f * sinf(ta * 0.09f) : 0.25f * sinf(ta * 0.013f);
    float rx = (r + tremble) * e.pxMm, ry = (r - tremble) * e.pxMm, y = 48 - 0.12f * r;
    c.ovale(X(0), Y(y), rx, ry, 0, { 190, 60, 120 });
    c.ovale(X(0), Y(y), rx - 5, ry - 5, 0, rose); c.versLeBas(roseBas);
    c.ovale(X(-0.42f * r), Y(y - 0.48f * r), 0.26f * rx, 0.14f * ry, -0.7f, blanc, 0.75f);      // le reflet
    c.ovale(X(-0.62f * r), Y(y - 0.18f * r), 0.05f * rx, 0.08f * ry, -0.3f, blanc, 0.6f);
    c.ovale(X(0.40f * r), Y(y + 0.55f * r), 0.30f * rx, 0.09f * ry, -0.6f, { 255, 214, 232 }, 0.5f);
    return;
  }
  // POP ! il en a partout : des taches qui coulent doucement, puis glissent hors de l'écran
  float t = ta - CHEWING_POP, part = sceneLisse((ta - (D - 900)) / 900);
  if (t < 160) c.anneau(X(0), Y(43), (46 + t * 0.12f) * e.pxMm, 26 * (1 - t / 160) + 2, blanc, 0.9f);   // l'onde du POP
  int n = e.L > 400 ? 9 : 8;
  for (int i = 0; i < n; i++) {
    uint32_t h = jeuHasard(graine, 60 + i + (e.mmX > 0 ? 20 : e.mmX < 0 ? 40 : 0));
    float x = e.L * (0.10f + 0.80f * ((i + 0.5f) / n)) + (int)(h % 41) - 20;
    float y = e.H * (0.12f + 0.62f * (((h >> 8) & 255) / 255.0f)) + (part * (1.15f * e.H + 80)) ;
    float r = (e.L > 400 ? 26 : 15) + ((h >> 16) & 15) * (e.L > 400 ? 1.8f : 0.9f);
    float s = sceneLisse(t / 90), coule = (0.25f + ((h >> 20) & 15) / 15.0f) * sceneLisse(t / 1700) * r * 2.4f;
    r *= s;
    c.capsule(x, y, r * 0.42f, x, y + r + coule, r * 0.26f, rose); c.versLeBas({ 238, 110, 170 });     // la coulure
    c.disque(x, y + r + coule, r * 0.32f, { 238, 110, 170 });
    c.ovale(x, y, r * 1.25f, r, ((h >> 4) & 7) * 0.2f, rose);
    c.disque(x + r * 1.15f, y - r * 0.5f, r * 0.3f, rose);
    c.ovale(x - r * 0.4f, y - r * 0.4f, r * 0.26f, r * 0.14f, -0.6f, blanc, 0.7f);
  }
}
