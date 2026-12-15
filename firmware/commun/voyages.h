// =====================================================================
//  voyages.h — des objets qui passent d'un écran à l'autre
//
//  Les 3 écrans du visage (les 2 yeux et la bouche) partagent un même
//  repère « de face », en millimètres, vu par celui qui regarde Claudy :
//    x vers SA droite, y vers le bas, origine entre les deux yeux.
//    œil gauche de Claudy (à droite pour nous) : ( +37, 0 )
//    œil droit de Claudy  (à gauche pour nous) : ( -37, 0 )
//    bouche : ( 0, +48 )   (tete v1.12 : EYE_X 37, EYE_Z 80, MOUTH_Z 32)
//
//  Chaque écran calcule la même trajectoire au même moment (l'animation
//  démarre en même temps partout grâce à la synchro de l'œil gauche) et ne
//  dessine que la partie qui tombe sur lui. Entre deux écrans, l'objet passe
//  « derrière la peau » : on ne le voit plus, puis il réapparaît à côté.
//
//  Aucune dépendance Arduino (sert aussi aux aperçus sur PC).
// =====================================================================
#pragma once
#include <stdint.h>
#include <math.h>
#include "claudy_messages.h"

static const float VOY_OEIL_X   = 37.0f;    // mm
static const float VOY_BOUCHE_Y = 48.0f;    // mm
static const float VOY_PX_MM_OEIL   = 12.8f;   // AMOLED 1,43" : 466 px sur ~36,4 mm
static const float VOY_PX_MM_BOUCHE = 7.4f;    // LCD 1,9" : 320 px sur 43,1 mm

enum FormeVoyage : uint8_t { FV_ROND = 0, FV_COEUR, FV_ETINCELLE };

struct ObjetVoyage {
  float x, y;          // position (mm, repère de face)
  float taille;        // rayon (mm)
  uint8_t forme;       // FormeVoyage
  float r, v, b;       // couleur 0..255
  float eclat;         // 0..1
};

// Moments clés (ms depuis le début de l'animation) partagés par les écrans
static const float BALLE_AVALEE   = 4300;
static const float LUCIOLE_POSE   = 6400;
static const float LUCIOLE_GOBEE  = 6900;
static const float COMETE_BOUCHE  = 3200;
static const float BISOU_DEPART   = 900;
static const float BISOU_ARRIVEE  = 2700;

static inline bool estVoyage(uint8_t a) {
  return a == ANIM_BALLE || a == ANIM_LUCIOLE || a == ANIM_COMETE || a == ANIM_BISOU_VOLANT;
}

static inline float voyLisse(float x) { if (x <= 0) return 0; if (x >= 1) return 1; return x * x * (3 - 2 * x); }

// Arc de parabole de p0 à p1, qui monte de h mm au-dessus de la ligne droite
static inline void voyArc(float x0, float y0, float x1, float y1, float h, float u, float& x, float& y) {
  if (u < 0) u = 0; if (u > 1) u = 1;
  x = x0 + (x1 - x0) * u;
  y = y0 + (y1 - y0) * u - 4 * h * u * (1 - u);
}

// Courbe de Catmull-Rom passant par des points datés
struct PointDate { float t, x, y; };
static inline void voyCourbe(const PointDate* p, int n, float t, float& x, float& y) {
  if (t <= p[0].t) { x = p[0].x; y = p[0].y; return; }
  if (t >= p[n - 1].t) { x = p[n - 1].x; y = p[n - 1].y; return; }
  int i = 0;
  while (i < n - 2 && t > p[i + 1].t) i++;
  const PointDate& a = p[i > 0 ? i - 1 : 0];
  const PointDate& b = p[i];
  const PointDate& c = p[i + 1];
  const PointDate& d = p[i + 2 < n ? i + 2 : n - 1];
  float u = (t - b.t) / (c.t - b.t), u2 = u * u, u3 = u2 * u;
  x = 0.5f * ((2 * b.x) + (-a.x + c.x) * u + (2 * a.x - 5 * b.x + 4 * c.x - d.x) * u2 + (-a.x + 3 * b.x - 3 * c.x + d.x) * u3);
  y = 0.5f * ((2 * b.y) + (-a.y + c.y) * u + (2 * a.y - 5 * b.y + 4 * c.y - d.y) * u2 + (-a.y + 3 * b.y - 3 * c.y + d.y) * u3);
}

// ---------------------------------------------------------------------
//  Les trajectoires
// ---------------------------------------------------------------------
// Balle : sort de l'œil droit (à gauche pour nous), rebondit sur l'œil gauche,
// revient, puis tombe dans la bouche qui l'avale.
static inline bool posBalle(float ta, float& x, float& y, float& r) {
  const float E = VOY_OEIL_X;
  r = 4.6f;
  if (ta < 700) { x = -E; y = 0; r = 4.6f * voyLisse(ta / 700.0f); return ta > 60; }
  if (ta < 1900) { voyArc(-E, 0, E, 0, 22, (ta - 700) / 1200.0f, x, y); return true; }
  if (ta < 3100) { voyArc(E, 0, -E * 0.55f, -2, 16, (ta - 1900) / 1200.0f, x, y); return true; }
  if (ta < BALLE_AVALEE) {
    float u = (ta - 3100) / (BALLE_AVALEE - 3100);
    voyArc(-E * 0.55f, -2, 0, VOY_BOUCHE_Y, 14, u, x, y);
    r = 4.6f * (1 - 0.35f * voyLisse((u - 0.8f) / 0.2f));
    return true;
  }
  return false;     // avalée !
}

// Luciole : vol en zigzag partout sur le visage, se pose sur la bouche
static inline void posLuciole(float ta, float& x, float& y) {
  float t = ta * 0.001f;
  float lx = 50 * sinf(t * 1.05f + 0.6f) + 8 * sinf(t * 4.1f);
  float ly = 18 + 26 * sinf(t * 0.73f + 2.2f) + 6 * sinf(t * 5.3f + 1);
  if (ta < 500) {                     // arrive de la gauche (pour nous)
    float u = voyLisse(ta / 500.0f);
    lx = -75 + (lx + 75) * u; ly = -10 + (ly + 10) * u;
  }
  if (ta < LUCIOLE_POSE - 1200) { x = lx; y = ly; return; }
  float u = voyLisse((ta - (LUCIOLE_POSE - 1200)) / 1200.0f);   // descend se poser sur la bouche
  x = lx * (1 - u);
  y = ly + (VOY_BOUCHE_Y - 2 - ly) * u;
  if (ta >= LUCIOLE_POSE) { x = 0; y = VOY_BOUCHE_Y - 2 + sinf(ta * 0.02f) * 0.5f; }
}

// Comète : entre en haut à droite, traverse l'œil gauche, l'œil droit,
// plonge dans la bouche et ressort en bas à gauche
static const PointDate COMETE_PTS[] = {
  {    0,  90, -35 }, {  500,  70, -18 }, { 1100,  37,  -2 }, { 1700,   0,  10 },
  { 2200, -37,   0 }, { 2700, -32,  28 }, { COMETE_BOUCHE, 0, VOY_BOUCHE_Y }, { 3800, 30, 58 }, { 4500, 90, 75 },
};
static inline void posComete(float ta, float& x, float& y) {
  voyCourbe(COMETE_PTS, sizeof(COMETE_PTS) / sizeof(COMETE_PTS[0]), ta, x, y);
}

// ---------------------------------------------------------------------
//  Objets visibles à l'instant ta (mm). Renvoie leur nombre (max n).
// ---------------------------------------------------------------------
static inline int objetsVoyage(uint8_t anim, float ta, ObjetVoyage* o, int n) {
  int k = 0;
  switch (anim) {
    case ANIM_BALLE: {
      float x, y, r;
      if (!posBalle(ta, x, y, r) || n < 2) break;
      // une petite ombre de mouvement derrière la balle
      float xp, yp, rp;
      if (ta > 760 && posBalle(ta - 45, xp, yp, rp))
        o[k++] = { xp, yp, rp * 0.8f, FV_ROND, 255, 120, 60, 0.35f };
      o[k++] = { x, y, r, FV_ROND, 255, 150, 60, 1 };
      // reflet sur la balle
      if (k < n) o[k++] = { x - r * 0.35f, y - r * 0.35f, r * 0.28f, FV_ROND, 255, 240, 210, 1 };
      break;
    }
    case ANIM_LUCIOLE: {
      if (ta > LUCIOLE_GOBEE) break;
      // traînée lumineuse
      for (int i = 6; i >= 1 && k < n - 2; i--) {
        float x, y; posLuciole(ta - i * 55, x, y);
        o[k++] = { x, y, 1.5f - i * 0.15f, FV_ROND, 180, 255, 60, 0.35f + 0.5f * (1 - i / 7.0f) };
      }
      float x, y; posLuciole(ta, x, y);
      float clign = 0.75f + 0.25f * sinf(ta * 0.018f);
      o[k++] = { x, y, 2.4f, FV_ROND, 190, 255, 60, clign };                   // le ventre qui brille
      o[k++] = { x - 0.4f, y - 0.4f, 1.0f, FV_ROND, 255, 255, 215, 1 };        // son cœur tout blanc
      break;
    }
    case ANIM_COMETE: {
      if (ta > 4500) break;
      for (int i = 13; i >= 1 && k < n - 1; i--) {
        float x, y; posComete(ta - i * 40, x, y);
        float q = 1 - i / 14.0f;
        o[k++] = { x, y, 0.6f + 2.2f * q, FV_ROND, 255, 150 + 100 * q, 60 + 170 * q * q, 0.4f + 0.6f * q };
      }
      float x, y; posComete(ta, x, y);
      o[k++] = { x, y, 3.2f, FV_ETINCELLE, 255, 255, 235, 1 };
      break;
    }
    case ANIM_BISOU_VOLANT: {
      if (ta < BISOU_DEPART || ta > BISOU_ARRIVEE) break;
      float u = (ta - BISOU_DEPART) / (BISOU_ARRIVEE - BISOU_DEPART);
      float bat = 1 + 0.12f * sinf(ta * 0.02f);
      if (u < 0.55f) {                      // un cœur qui monte et grossit
        float w = voyLisse(u / 0.55f);
        o[k++] = { 4 * sinf(u * 9), VOY_BOUCHE_Y - (VOY_BOUCHE_Y - 10) * w, (2.5f + 3.5f * w) * bat, FV_COEUR, 255, 60, 130, 1 };
      } else {                              // il se partage en deux, un pour chaque œil
        float w = voyLisse((u - 0.55f) / 0.45f);
        for (int c = -1; c <= 1 && k < n; c += 2)
          o[k++] = { c * VOY_OEIL_X * w, 10 - 10 * w, (6 - 1.5f * w) * bat, FV_COEUR, 255, 60, 130, 1 };
      }
      break;
    }
    default: break;
  }
  return k;
}

// Où les yeux regardent pendant un voyage (mm). false = regard libre.
static inline bool regardVoyage(uint8_t anim, float ta, float& x, float& y) {
  switch (anim) {
    case ANIM_BALLE: {
      float r;
      if (posBalle(ta, x, y, r)) return true;
      if (ta < BALLE_AVALEE + 1400) { x = 0; y = VOY_BOUCHE_Y; return true; }   // on regarde la bouche mâcher
      return false;
    }
    case ANIM_LUCIOLE:
      if (ta > LUCIOLE_GOBEE + 900) return false;
      posLuciole(ta < LUCIOLE_GOBEE ? ta : LUCIOLE_GOBEE, x, y);
      return true;
    case ANIM_COMETE:
      if (ta > 4200) return false;
      posComete(ta + 120, x, y);       // les yeux anticipent un peu
      return true;
    case ANIM_BISOU_VOLANT:
      if (ta < BISOU_DEPART) { x = 0; y = VOY_BOUCHE_Y; return true; }
      if (ta < BISOU_DEPART + (BISOU_ARRIVEE - BISOU_DEPART) * 0.55f) {
        float u = voyLisse((ta - BISOU_DEPART) / ((BISOU_ARRIVEE - BISOU_DEPART) * 0.55f));
        x = 0; y = VOY_BOUCHE_Y - (VOY_BOUCHE_Y - 10) * u; return true;
      }
      return false;
    default: return false;
  }
}
