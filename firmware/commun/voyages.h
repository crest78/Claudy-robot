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
#include "personnages.h"
#include "jeux.h"

static const float VOY_OEIL_X   = 37.0f;    // mm
static const float VOY_BOUCHE_Y = 48.0f;    // mm
static const float VOY_PX_MM_OEIL   = 12.8f;   // AMOLED 1,43" : 466 px sur ~36,4 mm
static const float VOY_PX_MM_BOUCHE = 7.4f;    // LCD 1,9" : 320 px sur 43,1 mm

// FV_PERSO : un dessin de personnages.h, avec r = Personnage, v = 1 s'il regarde à gauche, b = angle (tours / 256)
enum FormeVoyage : uint8_t { FV_ROND = 0, FV_COEUR, FV_ETINCELLE, FV_PERSO };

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

static inline bool estVisite(uint8_t a) {
  return (a >= ANIM_FANTOME && a <= ANIM_ARAIGNEE) || a == ANIM_DENTIER || a == ANIM_POUSSIN || a == ANIM_PINGPONG;
}
static inline bool estVoyage(uint8_t a) {
  return estVisite(a) || a == ANIM_BALLE || a == ANIM_LUCIOLE || a == ANIM_COMETE || a == ANIM_BISOU_VOLANT;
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
//  Révision 10 : les visiteurs
// ---------------------------------------------------------------------
static const float FANTOME_BOUH   = 5200;   // arrivé dans la bouche
static const float FANTOME_PART   = 6300;
static const float PAPILLON_POSE  = 2700;   // posé sur l'œil droit de Claudy
static const float PAPILLON_PART  = 4400;
static const float PAPILLON_BOUCHE = 5900;
static const float TRAIN_RETOUR   = 4700;   // il repasse par la bouche
static const float FUSEE_DEPART   = 1800;
static const float FUSEE_RETOUR   = 5300;   // elle retraverse la bouche
static const float SOUC_PREND_1   = 1500, SOUC_PREND_2 = 2500;   // vole l'iris de l'œil gauche
static const float SOUC_REND_1    = 4000, SOUC_REND_2  = 5000;   // ... et le rend
static const float POISSONS_BOUCHE = 5200;
static const float SERPENT_VIT    = 0.047f; // mm par ms
static const float ABEILLE_PIQUE  = 5000;
static const float CADEAU_LACHE   = 2300, CADEAU_BOUCHE = 3500;
static const float PIZZA_BOUCHE   = 2300, PIZZA_CROC = 700;      // une bouchée toutes les 700 ms (4 bouchées)
static const float ARAIGNEE_2 = 3300, ARAIGNEE_3 = 6000;         // sur l'autre œil, puis sur la bouche

// Révision 11
static const float DENTIER_SORT = 700, DENTIER_REVIENT = 6300;     // sort de la bouche, y retourne
static const float POUSSIN_FEND = 1900, POUSSIN_ECLOT = 3300, POUSSIN_PART = 4700, POUSSIN_BOUCHE = 5900, POUSSIN_VA = 7000;

#define VOY_CHEMIN(tab, t, x, y) voyCourbe(tab, sizeof(tab) / sizeof(tab[0]), t, x, y)

static const PointDate FANTOME_PTS[] = {
  { 0, -78, -8 }, { 1300, -37, 0 }, { 2100, -12, 12 }, { 3000, 34, -3 }, { 3700, 38, 2 }, { 4500, 18, 28 },
  { FANTOME_BOUH, 0, 47 }, { FANTOME_PART, 0, 48 }, { 7300, -45, 70 } };
static const PointDate PAPILLON_PTS[] = {
  { 0, 72, -34 }, { 700, 45, -8 }, { 1200, 30, 6 }, { 1900, 2, -10 }, { PAPILLON_POSE, -37, -1 }, { PAPILLON_PART, -37, -1 },
  { 5000, -18, 22 }, { PAPILLON_BOUCHE, 2, 46 }, { 6700, 18, 42 }, { 7800, 70, 10 } };
static const PointDate FUSEE_PTS[] = {
  { 0, 0, 49 }, { FUSEE_DEPART, 0, 48 }, { 2300, 8, 32 }, { 2900, 36, 4 }, { 3500, 34, -34 }, { 4100, -20, -36 },
  { 4600, -37, 0 }, { 5000, -24, 34 }, { 5700, 6, 50 }, { 6700, 95, 30 } };
static const PointDate SOUCOUPE_PTS[] = {
  { 0, 95, -30 }, { 1100, 37, -7 }, { SOUC_PREND_2 + 100, 37, -7 }, { 3600, -37, -7 }, { SOUC_REND_2 + 100, -37, -7 },
  { 5900, -4, 42 }, { 6700, 2, 45 }, { 7900, 90, 20 } };
static const PointDate POISSON_PTS[] = {
  { 0, -75, 4 }, { 1500, -37, -3 }, { 3100, 37, 3 }, { 3900, 66, 18 }, { 4400, 45, 46 }, { POISSONS_BOUCHE, 5, 47 }, { 6600, -75, 50 } };
static const PointDate ABEILLE_PTS[] = {
  { 0, -75, -20 }, { 700, -42, -5 }, { 1300, -32, 6 }, { 1900, 0, -6 }, { 2600, 42, -6 }, { 3200, 33, 5 }, { 3800, 45, 22 },
  { 4400, 14, 36 }, { 4800, 9, 38 }, { ABEILLE_PIQUE, 5, 44 }, { 5250, 14, 36 }, { 6300, 85, 0 } };

static const PointDate DENTIER_PTS[] = {
  { DENTIER_SORT, 0, 48 }, { 1300, 22, 20 }, { 1800, 37, 2 }, { 2900, 37, 2 }, { 3500, 0, -12 }, { 4000, -37, 2 }, { 5300, -37, 2 },
  { 5800, -20, 24 }, { DENTIER_REVIENT, 0, 48 } };

static inline void posAraignee(float ta, float& x, float& y) {
  // descend dans un œil, remonte, recommence dans l'autre, puis tombe sur la bouche
  if (ta < ARAIGNEE_2) { x = -VOY_OEIL_X; y = -28 + 26 * voyLisse(ta / 1300) - 28 * voyLisse((ta - 2500) / 700); }
  else if (ta < ARAIGNEE_3) { x = VOY_OEIL_X; y = -28 + 29 * voyLisse((ta - ARAIGNEE_2) / 1000) - 32 * voyLisse((ta - 5200) / 700); }
  else { x = 0; y = 20 + 26 * voyLisse((ta - ARAIGNEE_3) / 600) - 30 * voyLisse((ta - 7300) / 800); }
  x += 1.6f * sinf(ta * 0.004f);
}
static inline void posPizza(float ta, float& x, float& y) {
  if (ta < 900) { x = VOY_OEIL_X; y = -32 + 32 * voyLisse(ta / 900); return; }
  if (ta < 1300) { x = VOY_OEIL_X; y = 0; return; }
  voyArc(VOY_OEIL_X, 0, 0, VOY_BOUCHE_Y - 3, 12, (ta - 1300) / (PIZZA_BOUCHE - 1300), x, y);
}

// Serpent : une ligne brisée, comme dans les vieux jeux. dist = chemin parcouru (mm)
static const float SERPENT_PTS[][2] = {
  { -62, -8 }, { -30, -8 }, { -30, 8 }, { -44, 8 }, { -44, 0 }, { 32, 0 }, { 32, -9 }, { 45, -9 }, { 45, 8 }, { 30, 8 },
  { 30, 48 }, { -70, 48 } };
static const float SERPENT_POMMES[3] = { 40, 146, 254 };    // où sont les pommes sur le chemin (mm)
static inline void posSerpent(float dist, float& x, float& y, int* dir = nullptr) {
  const int n = sizeof(SERPENT_PTS) / sizeof(SERPENT_PTS[0]);
  if (dist < 0) dist = 0;
  for (int i = 0; i < n - 1; i++) {
    float dx = SERPENT_PTS[i + 1][0] - SERPENT_PTS[i][0], dy = SERPENT_PTS[i + 1][1] - SERPENT_PTS[i][1];
    float l = fabsf(dx) + fabsf(dy);                         // toujours horizontal ou vertical
    if (dist <= l || i == n - 2) {
      float u = dist / l;
      x = SERPENT_PTS[i][0] + dx * u; y = SERPENT_PTS[i][1] + dy * u;
      if (dir) *dir = dx > 0 ? 0 : (dy > 0 ? 64 : (dx < 0 ? 128 : 192));
      return;
    }
    dist -= l;
  }
}

// Le personnage principal (celui que les yeux suivent). false = plus personne
static inline bool posVisite(uint8_t anim, float ta, float& x, float& y, uint32_t graine = 0) {
  switch (anim) {
    case ANIM_DENTIER:
      if (ta < DENTIER_SORT || ta > DENTIER_REVIENT) return false;
      VOY_CHEMIN(DENTIER_PTS, ta, x, y);
      if (y < 12) y -= 2.4f * fabsf(sinf(ta * 0.0121f));                      // il sautille en claquant
      return true;
    case ANIM_POUSSIN:
      if (ta < POUSSIN_PART) { x = VOY_OEIL_X; y = -34 + 36 * voyLisse(ta / 700); return true; }      // l'œuf tombe du ciel
      if (ta < POUSSIN_BOUCHE) { voyArc(VOY_OEIL_X, 2, 4, VOY_BOUCHE_Y - 1, 10, (ta - POUSSIN_PART) / (POUSSIN_BOUCHE - POUSSIN_PART), x, y); return true; }
      if (ta < POUSSIN_VA) { x = 4 - 8 * voyLisse((ta - POUSSIN_BOUCHE) / 1000); y = VOY_BOUCHE_Y - 1 - 1.5f * fabsf(sinf(ta * 0.012f)); return true; }
      voyArc(-4, VOY_BOUCHE_Y - 1, -40, 0, 12, (ta - POUSSIN_VA) / 900, x, y);
      if (ta > POUSSIN_VA + 1500) { x -= (ta - POUSSIN_VA - 1500) * 0.045f; y -= 1.5f * fabsf(sinf(ta * 0.014f)); }
      return x > -66;
    case ANIM_PINGPONG: { EtatPingPong e = etatPingPong(graine, ta); x = e.x; y = e.y; return e.balle && fabsf(x) < 60; }
    case ANIM_FANTOME:  if (ta > 7300) return false; VOY_CHEMIN(FANTOME_PTS, ta, x, y); y += 1.6f * sinf(ta * 0.005f); return true;
    case ANIM_PAPILLON: if (ta > 7800) return false; VOY_CHEMIN(PAPILLON_PTS, ta, x, y);
      if (ta < PAPILLON_POSE - 200 || ta > PAPILLON_PART + 200) y += 2.2f * sinf(ta * 0.012f);
      return true;
    case ANIM_TRAIN:
      if (ta < TRAIN_RETOUR) { x = -68 + ta * 0.036f; y = 3; return x < 72; }
      x = 40 - (ta - TRAIN_RETOUR) * 0.030f; y = VOY_BOUCHE_Y + 1; return true;
    case ANIM_FUSEE:    if (ta > 6700) return false; VOY_CHEMIN(FUSEE_PTS, ta, x, y);
      if (ta < FUSEE_DEPART) x += 0.5f * sinf(ta * 0.09f) * voyLisse(ta / FUSEE_DEPART);   // les moteurs chauffent
      return true;
    case ANIM_SOUCOUPE: if (ta > 7900) return false; VOY_CHEMIN(SOUCOUPE_PTS, ta, x, y); y += 0.8f * sinf(ta * 0.006f); return true;
    case ANIM_POISSONS: if (ta > 7300) return false; VOY_CHEMIN(POISSON_PTS, ta, x, y); y += 1.2f * sinf(ta * 0.006f); return true;
    case ANIM_SERPENT:  posSerpent(ta * SERPENT_VIT, x, y); return x > -60 || ta < 1000;
    case ANIM_ABEILLE:  if (ta > 6300) return false; VOY_CHEMIN(ABEILLE_PTS, ta, x, y);
      if (ta < 4700) { x += 1.8f * sinf(ta * 0.013f); y += 2.2f * sinf(ta * 0.021f); }
      return true;
    case ANIM_CANARDS:  x = -62 + ta * 0.021f; y = 4; return x < 62;
    case ANIM_TRAINEAU: x = -64 + ta * 0.030f; y = -1 - 5 * sinf((x + 64) * 0.024f); return x < 70;
    case ANIM_PIZZA:    posPizza(ta, x, y); return ta < PIZZA_BOUCHE + 4 * PIZZA_CROC;
    case ANIM_ARAIGNEE: posAraignee(ta, x, y); return true;
    default: return false;
  }
}

static inline ObjetVoyage unPerso(uint8_t id, float x, float y, float taille, bool gauche = false, uint8_t angle = 0, float eclat = 1) {
  return { x, y, taille, FV_PERSO, (float)id, gauche ? 1.0f : 0.0f, (float)angle, eclat };
}

static inline int objetsVisite(uint8_t anim, float ta, ObjetVoyage* o, int n, uint32_t graine = 0) {
  int k = 0;
  float x, y;
  if (n < 20) return 0;                       // la taille des tableaux des yeux et de la bouche
  bool la = posVisite(anim, ta, x, y, graine);
  bool pas = ((int)(ta / 160)) & 1;           // deux dessins qui alternent
  switch (anim) {
    case ANIM_DENTIER: {
      if (!la) break;
      bool pose = y < 12 && y > -8;
      bool ouvert = pose ? ((int)(ta / 130)) & 1 : true;
      if (pose && !ouvert) for (int i = 0; i < 4; i++) {                          // clac clac !
        float a = 0.8f + i * 1.57f;
        o[k++] = { x + 11.5f * cosf(a), y + 9.5f * sinf(a), 1.7f, FV_ETINCELLE, 255, 240, 160, 1 };
      }
      o[k++] = unPerso(ouvert ? PERSO_DENTIER_O : PERSO_DENTIER_F, x, y, 9.5f, false, pose ? (uint8_t)(int)(7 * sinf(ta * 0.009f)) : (uint8_t)(int)(ta * 0.25f));
      break;
    }
    case ANIM_POUSSIN: {
      if (!la) break;
      if (ta < POUSSIN_ECLOT) {                                                     // l'œuf tremble, se fend...
        float f = ta > 900 ? 9 * sinf(ta * 0.045f) * voyLisse((ta - 900) / 1800) * (sinf(ta * 0.006f) > -0.2f ? 1 : 0) : 0;
        o[k++] = unPerso(ta < POUSSIN_FEND ? PERSO_OEUF1 : PERSO_OEUF2, x, y, 10.5f, false, (uint8_t)(int)f);
        break;
      }
      float e = ta - POUSSIN_ECLOT;
      if (e < 900) for (int i = 0; i < 9; i++) {                                    // ... éclate !
        float a = i * 0.698f, d = e * 0.018f;
        o[k++] = { x + cosf(a) * d, y + sinf(a) * d + e * e * 0.000012f, 1.8f * (1 - e / 900), FV_ROND, 250, 246, 235, 1 };
      }
      bool gauche = ta > POUSSIN_PART;
      bool aile = ta > POUSSIN_PART && (y < 44 && y > 4 ? ((int)(ta / 70)) & 1 : ((int)(ta / 210)) & 1);
      if (ta < POUSSIN_PART) o[k++] = unPerso(PERSO_POUSSIN_COQUILLE, x, y, 9.5f - 3 * (1 - voyLisse(e / 250)), ((int)(ta / 420)) & 1);
      else o[k++] = unPerso(aile ? PERSO_POUSSIN2 : PERSO_POUSSIN1, x, y, 8.5f, gauche);
      break;
    }
    case ANIM_PINGPONG: {
      EtatPingPong e = etatPingPong(graine, ta);
      float entre = 26 * (1 - voyLisse(ta / 600)) + 26 * voyLisse((ta - PP_FIN) / 500);
      o[k++] = unPerso(PERSO_RAQUETTE_R, PP_X + 3 + entre, e.yG, 9, true, (uint8_t)(int)(e.frappe && e.x > 0 ? 244 : 0));
      o[k++] = unPerso(PERSO_RAQUETTE_B, -PP_X - 3 - entre, e.yD, 9, false, (uint8_t)(int)(e.frappe && e.x < 0 ? 12 : 0));
      if (la) {
        EtatPingPong q = etatPingPong(graine, ta - 35);
        if (q.balle) o[k++] = { q.x, q.y, 2.2f, FV_ROND, 255, 190, 90, 0.35f };
        o[k++] = { x, y, 2.8f, FV_ROND, 255, 236, 200, 1 };
      }
      break;
    }
    case ANIM_FANTOME: {
      if (!la) break;
      float t = 7.5f;
      if (ta > FANTOME_BOUH && ta < FANTOME_PART) t += 2.5f * voyLisse((ta - FANTOME_BOUH) / 150);   // BOUH !
      o[k++] = unPerso(pas ? PERSO_FANTOME1 : PERSO_FANTOME2, x, y, t, ta > FANTOME_PART);
      break;
    }
    case ANIM_PAPILLON: {
      if (!la) break;
      bool pose = ta > PAPILLON_POSE && ta < PAPILLON_PART;
      bool ouvert = pose ? ((int)(ta / 480)) & 1 : ((int)(ta / 90)) & 1;
      o[k++] = unPerso(ouvert ? PERSO_PAPILLON1 : PERSO_PAPILLON2, x, y, 7, false, pose ? 0 : (uint8_t)(int)(10 * sinf(ta * 0.006f)));
      break;
    }
    case ANIM_TRAIN: {
      bool retour = ta >= TRAIN_RETOUR;
      float t = retour ? 6.2f : 7.5f, dir = retour ? -1.0f : 1.0f;
      if (!retour) x = -68 + ta * 0.036f;
      y = retour ? VOY_BOUCHE_Y + 1 : 3;
      for (int i = 0; i < 6; i++) {           // la fumée reste en arrière et monte
        float age = fmodf(ta + i * 160, 960) / 960;
        o[k++] = { x + dir * t * 0.45f - dir * age * 9, y - t * 1.05f - age * 6, 2.6f * sinf(3.0f * (0.12f + 0.88f * age)), FV_ROND, 225, 230, 240, 1 };
      }
      static const uint8_t W[3] = { PERSO_WAGON_R, PERSO_WAGON_B, PERSO_WAGON_V };
      for (int i = 0; i < 3; i++) o[k++] = unPerso(W[i], x - dir * (i + 1) * t * 1.98f, y + 0.25f * sinf(ta * 0.02f + i), t, retour);
      o[k++] = unPerso(PERSO_LOCO, x, y, t, retour);
      break;
    }
    case ANIM_FUSEE: {
      if (!la) break;
      uint8_t angle = 192;                    // debout, le nez en l'air
      if (ta > FUSEE_DEPART) {
        float xa, ya, xb, yb;
        VOY_CHEMIN(FUSEE_PTS, ta - 30, xa, ya); VOY_CHEMIN(FUSEE_PTS, ta + 30, xb, yb);
        angle = (uint8_t)(int)lroundf(atan2f(yb - ya, xb - xa) * (256 / 6.2831853f));
      }
      for (int i = 9; i >= 1; i--) {          // la traînée
        float t = ta - i * 55;
        if (t < FUSEE_DEPART) continue;
        float a, b; VOY_CHEMIN(FUSEE_PTS, t, a, b);
        float q = 1 - i / 10.0f;
        o[k++] = { a, b, 0.5f + 2.0f * q, FV_ROND, 255, 120 + 110 * q, 50, 1 };
      }
      if (ta < FUSEE_DEPART + 600) for (int i = 0; i < 6; i++) {        // nuage du décollage
        float age = fmodf(ta + i * 130, 780) / 780, f = voyLisse((ta - 500) / 800) * (1 - voyLisse((ta - FUSEE_DEPART) / 600));
        o[k++] = { (i & 1 ? 1 : -1) * (3 + age * 14), VOY_BOUCHE_Y + 8, 3.0f * f * sinf(3.0f * (0.1f + 0.9f * age)), FV_ROND, 230, 230, 240, 1 };
      }
      o[k++] = unPerso(ta < 600 || (((int)(ta / 70)) & 1) ? PERSO_FUSEE1 : PERSO_FUSEE2, x, y, 7.5f, false, angle);
      break;
    }
    case ANIM_SOUCOUPE: {
      if (!la) break;
      bool rayon = (ta > SOUC_PREND_1 - 300 && ta < SOUC_PREND_2) || (ta > SOUC_REND_1 - 300 && ta < SOUC_REND_2);
      if (rayon && ((int)(ta / 60)) % 5) o[k++] = unPerso(PERSO_FAISCEAU, x, y + 11, 7.5f, false, 0, 0.55f);
      o[k++] = unPerso(((int)(ta / 220)) & 1 ? PERSO_SOUCOUPE1 : PERSO_SOUCOUPE2, x, y, 8, false, (uint8_t)(int)(6 * sinf(ta * 0.004f)));
      break;
    }
    case ANIM_POISSONS: {
      static const uint8_t P[3] = { PERSO_POISSON_J, PERSO_POISSON_B, PERSO_POISSON_O };
      for (int i = 2; i >= 0; i--) {
        float t = ta - i * 420;
        if (t < 0 || !posVisite(ANIM_POISSONS, t, x, y)) continue;
        for (int j = 0; j < 2; j++) {         // deux bulles chacun
          float age = fmodf(ta + i * 330 + j * 450, 900) / 900;
          o[k++] = { x + 1.5f * sinf(age * 7 + i), y - 5 - age * 11, (0.8f + 0.5f * j) * (1 - 0.7f * age), FV_ROND, 190, 240, 255, 1 };
        }
        o[k++] = unPerso(P[i], x, y + (i - 1) * 3.5f, i == 0 ? 5.5f : 6.5f, t > 4000);
      }
      break;
    }
    case ANIM_SERPENT: {
      float dist = ta * SERPENT_VIT;
      int longueur = 5;
      for (int i = 0; i < 3; i++) {
        if (dist < SERPENT_POMMES[i] - 3) { posSerpent(SERPENT_POMMES[i], x, y); o[k++] = unPerso(PERSO_POMME, x, y, 3.6f); }
        else longueur += 3;                   // mangée : il grandit
      }
      for (int i = longueur; i >= 1; i--) {
        if (dist < i * 4.1f) continue;
        posSerpent(dist - i * 4.1f, x, y);
        o[k++] = { x, y, 2.6f - 0.06f * i, FV_ROND, i & 1 ? 60.0f : 95.0f, i & 1 ? 175.0f : 220.0f, i & 1 ? 75.0f : 90.0f, 1 };
      }
      int dir = 0; posSerpent(dist, x, y, &dir);
      o[k++] = unPerso(PERSO_SERPENT, x, y, 4.0f, dir == 128, dir == 128 ? 0 : (uint8_t)dir);
      break;
    }
    case ANIM_ABEILLE:
      if (!la) break;
      o[k++] = unPerso(((int)(ta / 45)) & 1 ? PERSO_ABEILLE1 : PERSO_ABEILLE2, x, y, 6.5f, ta > 3000 && ta < ABEILLE_PIQUE,
                       (uint8_t)(int)(8 * sinf(ta * 0.013f)));
      break;
    case ANIM_CANARDS:
      for (int i = 4; i >= 0; i--) {          // le 4e caneton court pour rattraper les autres
        float retard = i == 0 ? 0 : 5 + i * 11.0f;
        if (i == 4) retard = 88 - 26 * voyLisse((ta - 3300) / 2600);
        float X = -62 + ta * 0.021f - retard, vite = i == 4 ? 0.02f : 0.011f;
        if (X < -62 || X > 62) continue;
        float saut = fabsf(sinf(ta * vite + i)) * (i == 4 ? 2.4f : 1.1f);
        o[k++] = i == 0 ? unPerso(PERSO_CANE, X, 2 - saut, 8)
                        : unPerso(((int)(ta / (i == 4 ? 90 : 170)) + i) & 1 ? PERSO_CANETON1 : PERSO_CANETON2, X, 6 - saut, 4.6f);
      }
      break;
    case ANIM_TRAINEAU: {
      if (ta > CADEAU_LACHE && ta < CADEAU_BOUCHE) {
        float u = (ta - CADEAU_LACHE) / (CADEAU_BOUCHE - CADEAU_LACHE);
        o[k++] = unPerso(PERSO_CADEAU, -8 + 8 * u, 4 + (VOY_BOUCHE_Y - 4) * u * u, 4.5f, false, (uint8_t)(int)(u * 256));
      }
      for (int i = 0; i < 8; i++) {           // poudre d'étoiles derrière
        float age = fmodf(ta + i * 110, 880) / 880, X = x - 18 - age * 16;
        o[k++] = { X, -1 - 5 * sinf((X + 64) * 0.024f) + 5 * sinf(i * 2.4f) + 3 * age, 1.9f * (1 - age) + 0.4f, FV_ETINCELLE, 255, 235, 140, 1 - 0.6f * age };
      }
      float xt = x - 14.5f;
      o[k++] = unPerso(PERSO_TRAINEAU, xt, 0.5f - 5 * sinf((xt + 64) * 0.024f), 7.5f);
      o[k++] = unPerso(pas ? PERSO_RENNE1 : PERSO_RENNE2, x, y, 7.5f);
      break;
    }
    case ANIM_PIZZA: {
      if (!la) break;
      int b = ta < PIZZA_BOUCHE ? 0 : (int)((ta - PIZZA_BOUCHE) / PIZZA_CROC);
      float t = ta < 900 ? 8 : 8 - 1.2f * voyLisse((ta - 1300) / 900);
      float u = (ta - 1300) / (PIZZA_BOUCHE - 1300); u = u < 0 ? 0 : (u > 1 ? 1 : u);
      o[k++] = unPerso(PERSO_PIZZA1 + (b > 3 ? 3 : b), x, y, t, false, (uint8_t)(int)(u * 256));   // un tour en l'air
      break;
    }
    case ANIM_ARAIGNEE: {
      float haut = ta < ARAIGNEE_3 ? -24 : 34;
      for (int i = 0; i < 12; i++) {          // le fil
        float Y = haut + i * 2.2f;
        if (Y < y - 4) o[k++] = { x - 1.6f * sinf(ta * 0.004f) * (1 - i / 12.0f), Y, 0.45f, FV_ROND, 210, 215, 235, 1 };
      }
      o[k++] = unPerso(((int)(ta / 230)) & 1 ? PERSO_ARAIGNEE1 : PERSO_ARAIGNEE2, x, y, 7);
      break;
    }
    default: break;
  }
  return k;
}

// ---------------------------------------------------------------------
//  Objets visibles à l'instant ta (mm). Renvoie leur nombre (max n).
// ---------------------------------------------------------------------
static inline int objetsVoyage(uint8_t anim, float ta, ObjetVoyage* o, int n, uint32_t graine = 0) {
  if (estVisite(anim)) return objetsVisite(anim, ta, o, n, graine);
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
static inline bool regardVoyage(uint8_t anim, float ta, float& x, float& y, uint32_t graine = 0) {
  if (estVisite(anim)) return posVisite(anim, ta, x, y, graine);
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
