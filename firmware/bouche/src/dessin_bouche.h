// =====================================================================
//  dessin_bouche.h — la bouche de Claudy, dans le style de ses yeux
//
//  Même recette que les yeux : un trait lumineux de la couleur de l'humeur
//  (anneau sombre autour, cœur plus clair, petit reflet blanc en haut à
//  gauche) sur fond noir. Et une touche de dessin animé rétro : bouche en D
//  avec dents et langue, petites fossettes en parenthèses aux coins, bouche
//  qui ondule quand Claudy est pompette...
//
//  Aucune dépendance Arduino : le même code fabrique les aperçus sur PC.
//  L'image entière tient en mémoire (320 x 170 x 2 octets = 109 Ko).
//
//  Repère de la bouche : x vers la droite de l'écran, y vers le bas, origine
//  au centre de la bouche. u = x / largeur va de -1 (coin gauche) à +1.
//    ligne(u)  = -sourire * u² + penche * u          (le milieu des lèvres)
//    haut(u)   = ligne(u) - ouvHaut * g(u)
//    bas(u)    = ligne(u) + ouvBas  * g(u)            g(u) = (1 - u²)^rondeur
//  rondeur 0,5 = ovale, 1 = bouche en D, 2 = bouche en amande
// =====================================================================
#pragma once
#include <stdint.h>
#include <string.h>
#include <math.h>
#include "claudy_messages.h"
#include "styles_visage.h"
#include "personnages.h"

#ifndef BOUCHE_L
#define BOUCHE_L 320
#endif
#ifndef BOUCHE_H
#define BOUCHE_H 170
#endif

struct FormeBouche {
  float largeur;     // demi-largeur (pixels)
  float sourire;     // les coins montent (+) ou tombent (-) de tant de pixels
  float ouvHaut;     // ouverture au-dessus de la ligne, au centre (pixels)
  float ouvBas;      // ouverture en dessous
  float rondeur;     // exposant de g(u)
  float penche;      // coin droit plus haut (-) ou plus bas (+) : sourire en coin
  float dents;       // 0..1 : rangée de dents en haut
  float langue;      // 0..1 : taille de la langue
  float fossettes;   // 0..1 : parenthèses aux coins
  float epaisseur;   // épaisseur du trait (pixels)
  float r, v, b;     // couleur (la même que l'iris des yeux)
};
static const int NB_PARAMS_BOUCHE = 13;

// Les 7 humeurs (mêmes couleurs que les yeux)
inline FormeBouche formeBouche(uint8_t expr) {
  switch (expr) {
    case EXPR_CONTENT:   // le grand sourire en D des vieux dessins animés
      return { 112, 30, 3, 52, 0.9f, 0, 0.75f, 0.75f, 1, 11,   70, 235, 170 };
    case EXPR_TRISTE:    // arc à l'envers, lèvres pincées
      return {  74, -20, 0, 0, 1, 0, 0, 0, 0, 10,   70, 120, 255 };
    case EXPR_FACHE:     // grimace, dents serrées
      return {  92, -8, 22, 22, 0.3f, 0, 1, 0, 0, 10,  255,  70,  40 };
    case EXPR_SURPRIS:   // le « oh ! » tout rond
      return {  30, 0, 30, 36, 0.5f, 0, 0, 0, 0, 11,  140, 225, 255 };
    case EXPR_ENDORMI:   // petite bouche ronde et molle
      return {  22, 0, 7, 11, 0.5f, 0, 0, 0, 0, 9,     35,  95, 150 };
    case EXPR_CURIEUX:   // sourire en coin
      return {  70, 10, 0, 6, 1, -18, 0, 0, 0.6f, 10,  255, 190,  40 };
    case EXPR_NEUTRE:
    default:             // petit sourire tranquille
      return {  80, 9, 0, 0, 1, 0, 0, 0, 0.45f, 10,    40, 190, 255 };
  }
}

static const char* const NOMS_HUMEURS_BOUCHE[EXPR_NB] = {
  "neutre", "content", "triste", "fache", "surpris", "endormi", "curieux"
};

// Mélange progressif d'une forme vers une autre (k = 0..1)
inline void melangerForme(FormeBouche& a, const FormeBouche& c, float k) {
  float* pa = &a.largeur; const float* pc = &c.largeur;
  for (int i = 0; i < NB_PARAMS_BOUCHE; i++) pa[i] += (pc[i] - pa[i]) * k;
}

// Dents
enum ModeDents : uint8_t { DENTS_RANGEE = 0, DENTS_SEPAREES, DENTS_CITROUILLE, DENTS_CLAQUENT };

// Petits objets par-dessus la bouche (mêmes formes que les yeux)
enum TypeParticuleB : uint8_t { PB_ROND = 0, PB_COEUR, PB_ETINCELLE, PB_GOUTTE, PB_Z, PB_ANNEAU, PB_NOTE, PB_PERSO /* personnages.h : r = Personnage, v = 1 miroir, b = angle */ };

struct ParticuleB {
  bool actif;
  uint8_t type;
  float x, y, vx, vy, taille, vie, vieMax;
  uint8_t r, v, b;
  float eclat;
};

struct ImageBouche {
  FormeBouche forme;
  float x, y;          // centre de la bouche à l'écran
  float angle;         // inclinaison (radians)
  float vague;         // ondulation (pixels) : pompette, tournis, frissons
  float phaseVague;
  float freqVague;     // nombre d'ondulations sur la largeur (défaut 1,5)
  uint8_t modeDents;
  float boude;         // 0..1 : lèvre du bas qui avance
  float bisou;         // 0..1 : lèvres en cul-de-poule
  float langueSortie;  // 0..1 : tire la langue (blblbl)
  bool arcEnCiel;
  float phase;
  float glitch;
  uint32_t graine;
  float eclat;         // 0..1 (luminosité générale, pour s'éteindre en douceur)
  const ParticuleB* particules;
  int nbParticules;
  uint8_t style;       // style du visage (styles_visage.h)
  const ParticuleB* objets;   // objets des voyages (balle, luciole...) dessinés par-dessus tout
  int nbObjets;
};

// Agrandit (ou réduit) toute la bouche autour de son centre
inline void agrandirBouche(ImageBouche& im, float k) {
  FormeBouche& f = im.forme;
  f.largeur *= k; f.sourire *= k; f.ouvHaut *= k; f.ouvBas *= k; f.penche *= k; f.epaisseur *= k;
  im.vague *= k;
}

inline void imageBoucheParDefaut(ImageBouche& im) {
  memset(&im, 0, sizeof(im));
  im.x = BOUCHE_L / 2.0f; im.y = BOUCHE_H / 2.0f;
  im.freqVague = 1.5f;
  im.eclat = 1;
  im.forme = formeBouche(EXPR_NEUTRE);
}

static inline void teinteB(float h, float& r, float& v, float& b) {   // h en tours
  h -= floorf(h);
  float x = h * 6; int i = (int)x; float f = x - i, q = 1 - f;
  switch (i % 6) {
    case 0: r = 1; v = f; b = 0; break;
    case 1: r = q; v = 1; b = 0; break;
    case 2: r = 0; v = 1; b = f; break;
    case 3: r = 0; v = q; b = 1; break;
    case 4: r = f; v = 0; b = 1; break;
    default: r = 1; v = 0; b = q; break;
  }
}

class DessinBouche {
public:
  static const int L = BOUCHE_L, H = BOUCHE_H;

  // Dessine toute l'image dans img (L x H pixels RGB565)
  void dessiner(uint16_t* img, const ImageBouche& im) {
    fb = img;
    memset(fb, 0, (size_t)L * H * 2);
    f = im.forme;
    if (f.largeur < 4) f.largeur = 4;
    if (f.ouvHaut < 0) f.ouvHaut = 0;
    if (f.ouvBas < 0) f.ouvBas = 0;
    if (f.rondeur < 0.2f) f.rondeur = 0.2f;
    ca = cosf(im.angle); sa = sinf(im.angle);
    // la bouche est centrée sur sa hauteur réelle (coins relevés, menton...)
    {
      float hMin = fminf(-f.sourire, -f.ouvHaut), hMax = fmaxf(f.ouvBas, -f.sourire > 0 ? -f.sourire : 0.0f);
      if (-f.sourire < 0 && f.ouvBas < 0.5f) hMax = 0;
      float mil = (hMin + hMax) * 0.5f;
      ox = im.x + mil * sa; oy = im.y - mil * ca;
    }
    vague = im.vague; phaseV = im.phaseVague; freqV = im.freqVague;
    eclat = im.eclat < 0 ? 0 : (im.eclat > 1 ? 1 : im.eclat);
    const StyleVisage& st = styleVisage(im.style);
    bool arc = im.arcEnCiel || st.palette == PAL_ARC;
    if (!im.arcEnCiel) couleurStyle(st.palette, f.r, f.v, f.b);
    uint8_t tb = st.bouche;
    if (tb == TB_FIN) f.epaisseur *= 0.5f;
    if (tb == TB_EPAIS) f.epaisseur *= 1.6f;
    float R = f.r * eclat, V = f.v * eclat, B = f.b * eclat;

    // Couleurs, comme l'iris : anneau sombre, couleur, cœur clair, reflet
    float coulR[3] = { R, V, B };
    float sombre[3] = { R * 0.42f, V * 0.42f, B * 0.42f };
    float clair[3] = { R + (255 * eclat - R) * 0.45f, V + (255 * eclat - V) * 0.45f, B + (255 * eclat - B) * 0.45f };

    // ---- 1. Intérieur de la bouche (dents, langue) ----
    float ouv = f.ouvHaut + f.ouvBas;
    bool ouverte = ouv > 2.5f;
    if (tb == TB_EGALISEUR) {          // robot : barres verticales, sans intérieur ni fossettes
      egaliseur(ouverte, coulR, sombre, clair, arc, im.phase);
      for (int i = 0; i < im.nbParticules; i++) if (im.particules[i].actif) particule(im.particules[i]);
      for (int i = 0; i < im.nbObjets; i++) particule(im.objets[i]);
      if (im.glitch > 0.01f) glitcher(im.glitch, im.graine);
      filtrer(st.filtre);
      return;
    }
    if (tb == TB_LEVRES) {             // style humain : peau, vraies lèvres
      levres(im, ouverte, R, V, B, st.peau);
      for (int i = 0; i < im.nbParticules; i++) if (im.particules[i].actif) particule(im.particules[i]);
      for (int i = 0; i < im.nbObjets; i++) particule(im.objets[i]);
      if (im.glitch > 0.01f) glitcher(im.glitch, im.graine);
      return;
    }
    if (ouverte) interieur(im, R, V, B);

    // ---- 1b. La langue tirée, sous la lèvre du bas ----
    if (im.langueSortie > 0.02f) langueTiree(im.langueSortie, ouverte);

    // ---- 2. Les lèvres : un tube lumineux ----
    int n = 0;
    const int NS = 36;
    if (ouverte) {
      for (int i = 0; i <= NS; i++) { float u = -1 + 2.0f * i / NS; point(u, haut(u), px[n], py[n]); n++; }
      for (int i = NS - 1; i >= 1; i--) { float u = -1 + 2.0f * i / NS; point(u, bas(u), px[n], py[n]); n++; }
      px[n] = px[0]; py[n] = py[0]; n++;
    } else {
      for (int i = 0; i <= NS; i++) { float u = -1 + 2.0f * i / NS; point(u, ligne(u), px[n], py[n]); n++; }
    }
    float e = f.epaisseur * (1 + im.bisou * 0.7f);
    float coulTube[3], coulCoeur[3];
    for (int k = 0; k < 3; k++) { coulTube[k] = coulR[k]; coulCoeur[k] = clair[k]; }
    if (im.arcEnCiel) {
      // l'arc-en-ciel se dessine segment par segment plus bas
    }
    if (tb == TB_POINTILLE) {
      perles(px, py, n, e, coulTube, sombre, clair, arc, im.phase);
    } else {
      trait(px, py, n, e * 0.5f + (tb == TB_FIN ? 2.5f : 4.5f), sombre, arc, im.phase, 0.42f);
      trait(px, py, n, e * 0.5f, coulTube, arc, im.phase, 1.0f);
      if (tb == TB_CREUX) { float noir[3] = { 0, 0, 0 }; trait(px, py, n, e * 0.24f, noir, false, 0, 1.0f); }
      else trait(px, py, n, e * 0.17f, coulCoeur, false, 0, 1.0f);
    }

    // Lèvre du bas qui avance (boude)
    if (im.boude > 0.02f) {
      int m = 0; float qx[16], qy[16];
      for (int i = 0; i <= 12; i++) {
        float u = -0.42f + 0.84f * i / 12;
        float t = u / 0.42f;
        point(u, (ouverte ? bas(u) : ligne(u)) + im.boude * (5 + 14 * (1 - t * t)), qx[m], qy[m]); m++;
      }
      trait(qx, qy, m, e * 0.5f + 4, sombre, false, 0, 1);
      trait(qx, qy, m, e * 0.45f, coulTube, false, 0, 1);
    }

    if (tb == TB_COUTURE) coudre(n, e);
    if (tb == TB_CROCS) crocs(ouverte, e);
    if (tb == TB_MOUSTACHE) moustache(ouverte, e, st.palette == PAL_GLACE);

    // ---- 3. Fossettes : petites parenthèses aux coins ----
    if (f.fossettes > 0.03f && !ouverte_ovale()) {
      for (int c = -1; c <= 1; c += 2) fossette(c, e, coulTube, sombre);
    }

    // ---- 4. Reflet blanc en haut à gauche (comme sur les yeux) ----
    if (st.reflets && tb != TB_POINTILLE && tb != TB_CREUX) {
      float u0 = ouverte ? -0.62f : -0.55f, u1 = ouverte ? -0.42f : -0.36f;
      if (f.largeur < 40) { u0 = -0.75f; u1 = -0.45f; }
      float yy0 = (ouverte ? haut(u0) : ligne(u0)) - e * 0.12f;
      float yy1 = (ouverte ? haut(u1) : ligne(u1)) - e * 0.12f;
      float ax, ay, bx, by;
      point(u0, yy0, ax, ay); point(u1, yy1, bx, by);
      float blanc[3] = { 255 * eclat, 255 * eclat, 255 * eclat };
      capsule(ax, ay, bx, by, e * 0.16f + 0.6f, blanc);
    }

    // ---- 5. Particules, puis les objets des voyages ----
    for (int i = 0; i < im.nbParticules; i++) if (im.particules[i].actif) particule(im.particules[i]);
    for (int i = 0; i < im.nbObjets; i++) particule(im.objets[i]);

    // ---- 6. Glitch : lignes décalées ----
    if (im.glitch > 0.01f) glitcher(im.glitch, im.graine);

    // ---- 7. Rendu du style : gros pixels, LED, vieil écran ----
    filtrer(st.filtre);
  }

private:
  uint16_t* fb = nullptr;
  FormeBouche f;
  float ox = 0, oy = 0, ca = 1, sa = 0, vague = 0, phaseV = 0, freqV = 1.5f, eclat = 1;
  float px[80], py[80];

  bool ouverte_ovale() const { return f.rondeur < 0.62f && f.ouvHaut + f.ouvBas > 12; }

  float g(float u) const {
    float a = 1 - u * u; if (a <= 0) return 0;
    return powf(a, f.rondeur);
  }
  float ligne(float u) const {
    float y = -f.sourire * u * u + f.penche * u;
    if (vague != 0) y += vague * sinf(u * 3.14159265f * freqV + phaseV) * (1 - u * u * 0.6f);
    return y;
  }
  float haut(float u) const { return ligne(u) - f.ouvHaut * g(u); }
  float bas(float u) const { return ligne(u) + f.ouvBas * g(u); }

  // repère bouche -> écran
  void point(float u, float y, float& X, float& Y) const {
    float x = u * f.largeur;
    X = ox + x * ca - y * sa;
    Y = oy + x * sa + y * ca;
  }

  static inline uint16_t rgb(float r, float v, float b) {
    int R = r < 0 ? 0 : (r > 255 ? 255 : (int)r);
    int V = v < 0 ? 0 : (v > 255 ? 255 : (int)v);
    int B = b < 0 ? 0 : (b > 255 ? 255 : (int)b);
    return (uint16_t)(((R & 0xF8) << 8) | ((V & 0xFC) << 3) | (B >> 3));
  }
  // mélange (couverture k) d'une couleur dans le pixel
  inline void poser(int x, int y, const float* c, float k) {
    if ((unsigned)x >= (unsigned)L || (unsigned)y >= (unsigned)H) return;
    uint16_t& p = fb[y * L + x];
    if (k >= 0.999f) { p = rgb(c[0], c[1], c[2]); return; }
    float r = ((p >> 11) & 31) * (255 / 31.0f), v = ((p >> 5) & 63) * (255 / 63.0f), b = (p & 31) * (255 / 31.0f);
    p = rgb(r + (c[0] - r) * k, v + (c[1] - v) * k, b + (c[2] - b) * k);
  }

  // Bout de trait arrondi, bords adoucis
  void capsule(float ax, float ay, float bx, float by, float rayon, const float* c) {
    int x0 = (int)floorf(fminf(ax, bx) - rayon - 1), x1 = (int)ceilf(fmaxf(ax, bx) + rayon + 1);
    int y0 = (int)floorf(fminf(ay, by) - rayon - 1), y1 = (int)ceilf(fmaxf(ay, by) + rayon + 1);
    if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 > L - 1) x1 = L - 1; if (y1 > H - 1) y1 = H - 1;
    float dx = bx - ax, dy = by - ay, l2 = dx * dx + dy * dy;
    float inv = l2 > 1e-6f ? 1 / l2 : 0;
    float rr = (rayon + 0.5f) * (rayon + 0.5f);
    for (int y = y0; y <= y1; y++) {
      float wy = y - ay;
      for (int x = x0; x <= x1; x++) {
        float wx = x - ax;
        float t = (wx * dx + wy * dy) * inv;
        t = t < 0 ? 0 : (t > 1 ? 1 : t);
        float ex = wx - dx * t, ey = wy - dy * t;
        float d2 = ex * ex + ey * ey;
        if (d2 >= rr) continue;
        float k = rayon + 0.5f - sqrtf(d2);
        poser(x, y, c, k > 1 ? 1 : k);
      }
    }
  }

  void trait(const float* X, const float* Y, int n, float rayon, const float* c, bool arc, float phase, float force) {
    for (int i = 0; i + 1 < n; i++) {
      if (arc) {
        float r, v, b; teinteB(phase + (float)i / (n - 1), r, v, b);
        float k[3] = { (60 + r * 195) * eclat * force, (60 + v * 195) * eclat * force, (60 + b * 195) * eclat * force };
        capsule(X[i], Y[i], X[i + 1], Y[i + 1], rayon, k);
      } else capsule(X[i], Y[i], X[i + 1], Y[i + 1], rayon, c);
    }
  }

  // Bouche de robot : une rangée de barres qui suivent la forme de la bouche
  void egaliseur(bool ouverte, const float* c, const float* sombre, const float* clair, bool arc, float phase) {
    const int NB = 13;
    float rb = fmaxf(3.5f, f.epaisseur * 0.42f);
    for (int i = 0; i < NB; i++) {
      float u = -0.92f + 1.84f * i / (NB - 1);
      float y0 = (ouverte ? haut(u) : ligne(u)) - rb * 0.6f;
      float y1 = (ouverte ? bas(u) : ligne(u)) + rb * 0.6f;
      float ax, ay, bx, by;
      point(u, y0, ax, ay); point(u, y1, bx, by);
      float k[3] = { c[0], c[1], c[2] };
      if (arc) { float r, v, b; teinteB(phase + i / (float)NB, r, v, b);
                 k[0] = (60 + r * 195) * eclat; k[1] = (60 + v * 195) * eclat; k[2] = (60 + b * 195) * eclat; }
      capsule(ax, ay, bx, by, rb + 3, sombre);
      capsule(ax, ay, bx, by, rb, k);
      capsule(ax, ay, bx, by, rb * 0.35f, clair);
    }
  }

  // Bouche en perles lumineuses, régulièrement espacées le long du tracé
  void perles(const float* X, const float* Y, int n, float e, const float* c, const float* sombre,
              const float* clair, bool arc, float phase) {
    float pas = fmaxf(9, e * 1.5f), r = e * 0.55f, reste = 0;
    float total = 0;
    for (int i = 0; i + 1 < n; i++) total += sqrtf((X[i+1]-X[i])*(X[i+1]-X[i]) + (Y[i+1]-Y[i])*(Y[i+1]-Y[i]));
    int j = 0;
    for (int i = 0; i + 1 < n; i++) {
      float dx = X[i+1] - X[i], dy = Y[i+1] - Y[i], l = sqrtf(dx * dx + dy * dy);
      float t = reste;
      while (t <= l) {
        float x = X[i] + dx * (l > 0 ? t / l : 0), y = Y[i] + dy * (l > 0 ? t / l : 0);
        float k[3] = { c[0], c[1], c[2] };
        if (arc) { float rr, v, b; teinteB(phase + j * pas / fmaxf(total, 1), rr, v, b);
                   k[0] = (60 + rr * 195) * eclat; k[1] = (60 + v * 195) * eclat; k[2] = (60 + b * 195) * eclat; }
        capsule(x, y, x, y, r + 3, sombre);
        capsule(x, y, x, y, r, k);
        capsule(x - r * 0.3f, y - r * 0.3f, x - r * 0.3f, y - r * 0.3f, r * 0.3f, clair);
        t += pas; j++;
      }
      reste = t - l;
    }
  }

  void filtrer(uint8_t filtre) {
    if (filtre == FIL_CRT) {
      for (int y = 0; y < H; y++) {
        uint16_t* l = fb + y * L;
        if (y % 3 == 2) memset(l, 0, L * 2);
        continue;
      }
      return;
    }
    if (filtre != FIL_PIXEL && filtre != FIL_LED) return;
    const int B = filtre == FIL_PIXEL ? 10 : 8;
    float rr = (B / 2 - 1.0f) * (B / 2 - 1.0f);
    for (int by = 0; by < H; by += B) for (int bx = 0; bx < L; bx += B) {
      int cy = by + B / 2 < H ? by + B / 2 : H - 1, cx = bx + B / 2 < L ? bx + B / 2 : L - 1;
      uint16_t k = fb[cy * L + cx];
      for (int y = by; y < by + B && y < H; y++) for (int x = bx; x < bx + B && x < L; x++) {
        uint16_t v = k;
        if (filtre == FIL_PIXEL) { if (x - bx < 1 || y - by < 1) v = 0; }
        else { float dx = x - bx - B / 2 + 0.5f, dy = y - by - B / 2 + 0.5f; if (dx * dx + dy * dy > rr) v = 0; }
        fb[y * L + x] = v;
      }
    }
  }

  // Fil de doudou : des points de couture en travers de la bouche
  void coudre(int n, float e) {
    float fil[3] = { 245 * eclat, 240 * eclat, 225 * eclat }, noir[3] = { 10 * eclat, 8 * eclat, 14 * eclat };
    float reste = 12;
    for (int i = 0; i + 1 < n; i++) {
      float dx = px[i + 1] - px[i], dy = py[i + 1] - py[i], l = sqrtf(dx * dx + dy * dy);
      for (; reste <= l; reste += 22) {
        float x = px[i] + dx * reste / l, y = py[i] + dy * reste / l, nx = -dy / l, ny = dx / l, d = e * 0.5f + 7;
        capsule(x - nx * d, y - ny * d, x + nx * d, y + ny * d, 4.0f, noir);
        capsule(x - nx * d, y - ny * d, x + nx * d, y + ny * d, 2.2f, fil);
      }
      reste -= l;
    }
  }

  // Deux petits crocs qui dépassent de la lèvre du haut
  void crocs(bool ouverte, float e) {
    float blanc[3] = { 250 * eclat, 250 * eclat, 245 * eclat }, noir[3] = { 0, 0, 0 };
    float h = 20 + e * 0.4f;
    for (int passe = 0; passe < 2; passe++) for (int c = -1; c <= 1; c += 2) for (int i = 0; i <= 12; i++) {
      float u = c * (f.largeur < 45 ? 0.35f : 0.42f), t = i / 12.0f, X, Y;
      point(u, (ouverte ? haut(u) : ligne(u)) + e * 0.25f + h * t, X, Y);
      capsule(X, Y, X, Y, 6.0f * (1 - t) + (passe ? 0.7f : 3.2f), passe ? blanc : noir);
    }
  }

  // Une grosse moustache qui bouge avec la lèvre
  void moustache(bool ouverte, float e, bool blanche) {
    float poil[3] = { 120 * eclat, 68 * eclat, 34 * eclat }, clair[3] = { 178 * eclat, 112 * eclat, 62 * eclat }, noir[3] = { 0, 0, 0 };
    if (blanche) { poil[0] = 215 * eclat; poil[1] = 222 * eclat; poil[2] = 238 * eclat; clair[0] = clair[1] = clair[2] = 255 * eclat; }
    float y0 = (ouverte ? haut(0) : ligne(0)) - e * 0.5f - 13;
    for (int passe = 0; passe < 3; passe++) for (int c = -1; c <= 1; c += 2) {
      float ax = 0, ay = 0;
      for (int i = 0; i <= 16; i++) {
        float t = i / 16.0f, u = t * 88;                                   // vers l'extérieur
        float y = y0 + 20 * sinf(t * 2.7f) - 24 * t * t * t * t;              // tombe, puis le bout remonte
        float X = ox + c * u * ca - y * sa, Y = oy + c * u * sa + y * ca;
        float r = 15 * sqrtf(fmaxf(0, 1 - t)) * (0.55f + 0.45f * sinf(t * 3.1416f)) + 1.5f;
        if (i) {
          if (passe == 0) capsule(ax, ay, X, Y, r + 3.5f, noir);
          else if (passe == 1) capsule(ax, ay, X, Y, r, poil);
          else if (i > 2 && i < 14) capsule(ax, ay - r * 0.35f, X, Y - r * 0.35f, 1.3f, clair);
        }
        ax = X; ay = Y;
      }
    }
  }

  void fossette(int cote, float e, const float* c, const float* sombre) {
    // coin de la bouche et direction vers l'extérieur
    float u = (float)cote;
    float ax, ay;
    point(u, ligne(u), ax, ay);
    // vers l'extérieur, à l'horizontale de la bouche (parenthèse bien droite)
    float dx = ca * cote, dy = sa * cote;
    float R = 16 + f.epaisseur * 0.5f;
    // l'arc entoure le coin, comme une parenthèse
    float cx = ax - dx * (R - 8), cy = ay - dy * (R - 8);
    float a0 = atan2f(dy, dx);
    float ouv = 0.85f * f.fossettes;
    float qx[12], qy[12];
    for (int i = 0; i < 12; i++) {
      float a = a0 - ouv + 2 * ouv * i / 11;
      qx[i] = cx + cosf(a) * R; qy[i] = cy + sinf(a) * R;
    }
    trait(qx, qy, 12, e * 0.28f + 3.5f, sombre, false, 0, 1);
    trait(qx, qy, 12, e * 0.28f, c, false, 0, 1);
  }

  void interieur(const ImageBouche& im, float R, float V, float B) {
    // boîte englobante
    float bx0 = 1e9f, by0 = 1e9f, bx1 = -1e9f, by1 = -1e9f;
    for (int i = 0; i <= 20; i++) {
      float u = -1 + i / 10.0f, X, Y;
      point(u, haut(u), X, Y); bx0 = fminf(bx0, X); bx1 = fmaxf(bx1, X); by0 = fminf(by0, Y); by1 = fmaxf(by1, Y);
      point(u, bas(u), X, Y);  bx0 = fminf(bx0, X); bx1 = fmaxf(bx1, X); by0 = fminf(by0, Y); by1 = fmaxf(by1, Y);
    }
    int x0 = (int)bx0 - 1, x1 = (int)bx1 + 1, y0 = (int)by0 - 1, y1 = (int)by1 + 1;
    if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 > L - 1) x1 = L - 1; if (y1 > H - 1) y1 = H - 1;

    float fond[3] = { R * 0.10f + 22 * eclat, V * 0.05f + 3 * eclat, B * 0.08f + 10 * eclat };
    float dent[3] = { 245 * eclat, 245 * eclat, 238 * eclat };
    float dentOmbre[3] = { 175 * eclat, 180 * eclat, 190 * eclat };
    float lang[3] = { 245 * eclat, 85 * eclat, 115 * eclat };
    float langSombre[3] = { 190 * eclat, 50 * eclat, 80 * eclat };
    float ouv = f.ouvHaut + f.ouvBas;
    float hDents = f.dents * fminf(ouv * 0.42f, 24.0f);
    if (im.modeDents == DENTS_SEPAREES || im.modeDents == DENTS_CLAQUENT) hDents = f.dents * ouv * 0.5f;
    float rxL = f.largeur * 0.5f * f.langue, ryL = ouv * 0.5f * f.langue;
    float largDent = f.largeur > 60 ? 21 : 13;

    for (int y = y0; y <= y1; y++) {
      for (int x = x0; x <= x1; x++) {
        float wx = x - ox, wy = y - oy;
        float lx = wx * ca + wy * sa, ly = -wx * sa + wy * ca;   // repère bouche
        float u = lx / f.largeur;
        if (u <= -1 || u >= 1) continue;
        float h = haut(u), b = bas(u);
        if (ly <= h || ly >= b) continue;
        const float* c = fond;
        float bord = f.epaisseur * 0.5f + 3;   // caché sous le tube des lèvres
        float dh = ly - h - bord, db = b - ly - bord;
        switch (im.modeDents) {
          case DENTS_RANGEE:
            if (dh < hDents * (0.55f + 0.45f * sqrtf(fmaxf(0, 1 - u * u)))) c = (dh > hDents * 0.7f) ? dentOmbre : dent;
            break;
          case DENTS_SEPAREES:
          case DENTS_CLAQUENT: {
            float m = fmodf(lx + f.largeur * 4 + largDent * 0.5f, largDent);
            bool fente = m < 2.2f;
            if (dh < hDents && !fente) c = dent;
            else if (db < hDents && !fente) c = dent;
            if (fabsf(dh - db) < 1.2f && f.dents > 0.5f) c = fond;   // ligne entre les deux rangées
            break;
          }
          case DENTS_CITROUILLE: {
            float m = fmodf(lx + f.largeur * 4, 26) / 26;     // dents en triangle
            float tri = 1 - fabsf(m * 2 - 1);
            if (dh < hDents * 1.3f * tri) c = dent;
            float m2 = fmodf(lx + f.largeur * 4 + 13, 26) / 26;
            float tri2 = 1 - fabsf(m2 * 2 - 1);
            if (db < hDents * 1.1f * tri2 && fabsf(u) < 0.7f) c = dent;
            break;
          }
        }
        if (c == fond && f.langue > 0.05f) {
          float tx = lx / rxL, ty = (ly - bas(0) + ryL * 0.35f) / ryL;
          float d = tx * tx + ty * ty;
          if (d < 1) c = (fabsf(lx) < 1.6f && ty < 0.2f) ? langSombre : lang;
        }
        poser(x, y, c, 1);
      }
    }
  }

  // ------------------------------------------------------------------
  //  Style humain : fond de peau et vraies lèvres (arc de Cupidon,
  //  lèvre du bas plus charnue avec un reflet), intérieur comme d'habitude
  // ------------------------------------------------------------------
  void levres(const ImageBouche& im, bool ouverte, float R, float V, float B, uint8_t typePeau) {
    float pr, pv, pb; couleurPeau(typePeau ? typePeau : PEAU_CLAIRE, pr, pv, pb);
    // 1. la peau, un peu plus claire au milieu
    for (int y = 0; y < H; y++) {
      float dy = (y - H * 0.5f) / (H * 0.5f);
      for (int x = 0; x < L; x++) {
        float dx = (x - L * 0.5f) / (L * 0.5f);
        float l = eclat * (1.03f - 0.1f * (dx * dx + dy * dy));
        fb[y * L + x] = rgb(pr * l, pv * l, pb * l);
      }
    }
    // 2. l'intérieur (dents, langue) si la bouche est ouverte
    if (ouverte) interieur(im, R * 0.6f, V * 0.3f, B * 0.3f);
    if (im.langueSortie > 0.02f) langueTiree(im.langueSortie, ouverte);
    // couleur des lèvres : un rose tiré de la peau ; « Humain humeur » : un peu de la couleur de l'humeur
    float lr = pr * 0.78f + 45, lv = pv * 0.45f + 10, lb = pb * 0.5f + 18;
    if (styleVisage(im.style).palette == PAL_HUMEUR) { lr = lr * 0.75f + R / eclat * 0.25f; lv = lv * 0.75f + V / eclat * 0.25f; lb = lb * 0.75f + B / eclat * 0.25f; }
    float e = f.epaisseur * (1 + im.bisou * 0.9f);
    float eH = 0.9f * e + 6, eB = 1.35f * e + 8;        // épaisseur des lèvres au milieu
    // boîte englobante
    float bx0 = 1e9f, by0 = 1e9f, bx1 = -1e9f, by1 = -1e9f;
    for (int i = 0; i <= 20; i++) {
      float u = -1 + i / 10.0f, X, Y;
      point(u, (ouverte ? haut(u) : ligne(u)) - eH, X, Y); bx0 = fminf(bx0, X); bx1 = fmaxf(bx1, X); by0 = fminf(by0, Y); by1 = fmaxf(by1, Y);
      point(u, (ouverte ? bas(u) : ligne(u)) + eB, X, Y);  bx0 = fminf(bx0, X); bx1 = fmaxf(bx1, X); by0 = fminf(by0, Y); by1 = fmaxf(by1, Y);
    }
    int x0 = (int)bx0 - 2, x1 = (int)bx1 + 2, y0 = (int)by0 - 2, y1 = (int)by1 + 2;
    if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 > L - 1) x1 = L - 1; if (y1 > H - 1) y1 = H - 1;
    for (int y = y0; y <= y1; y++) {
      for (int x = x0; x <= x1; x++) {
        float wx = x - ox, wy = y - oy;
        float lx = wx * ca + wy * sa, ly = -wx * sa + wy * ca;
        float u = lx / f.largeur;
        if (u <= -1.04f || u >= 1.04f) continue;
        float uc = u < -1 ? -1 : (u > 1 ? 1 : u);
        float g2 = powf(fmaxf(0, 1 - uc * uc), 0.55f);
        // arc de Cupidon : petit creux au milieu de la lèvre du haut, deux bosses à côté
        float cupidon = 1 - 0.28f * expf(-(uc / 0.09f) * (uc / 0.09f)) + 0.1f * expf(-((fabsf(uc) - 0.2f) / 0.1f) * ((fabsf(uc) - 0.2f) / 0.1f));
        float hautInt = ouverte ? haut(uc) : ligne(uc), basInt = ouverte ? bas(uc) : ligne(uc);
        float hautExt = hautInt - eH * g2 * cupidon, basExt = basInt + eB * g2;
        const float c3[3] = { 0, 0, 0 };
        (void)c3;
        float k[3];
        if (ly > hautExt && ly < hautInt + 1.0f) {            // lèvre du haut, plus sombre, ombrée en bas
          float t = (ly - hautExt) / fmaxf(1, hautInt - hautExt);
          float l = eclat * (0.78f - 0.18f * t);
          k[0] = lr * l; k[1] = lv * l; k[2] = lb * l;
          float bord = fminf(ly - hautExt, 1.2f);               // bord adouci
          poser(x, y, k, bord < 1 ? fmaxf(0.2f, bord) : 1);
        } else if (ly > basInt - 1.0f && ly < basExt) {       // lèvre du bas, charnue, avec un reflet
          float t = (ly - basInt) / fmaxf(1, basExt - basInt);
          float l = eclat * (0.92f + 0.12f * (1 - fabsf(t - 0.4f) * 2.5f));
          k[0] = lr * l; k[1] = lv * l; k[2] = lb * l;
          float refl = expf(-((t - 0.38f) / 0.12f) * ((t - 0.38f) / 0.12f)) * expf(-(uc / 0.35f) * (uc / 0.35f));
          for (int j = 0; j < 3; j++) k[j] += (255 * eclat - k[j]) * 0.35f * refl;
          float bord = fminf(basExt - ly, 1.2f);
          poser(x, y, k, bord < 1 ? fmaxf(0.2f, bord) : 1);
        } else if (ly >= basExt && ly < basExt + 7 && fabsf(uc) < 0.6f) {   // ombre sous la lèvre
          float a = (1 - (ly - basExt) / 7) * 0.22f * (1 - fabsf(uc) / 0.6f);
          float o[3] = { 0, 0, 0 };
          poser(x, y, o, a);
        }
        // trait entre les lèvres quand la bouche est fermée, et coins plus sombres
        if (!ouverte && fabsf(ly - ligne(uc)) < 1.6f && fabsf(u) < 1.02f) {
          float o[3] = { lr * 0.35f * eclat, lv * 0.25f * eclat, lb * 0.28f * eclat };
          poser(x, y, o, 1);
        }
      }
    }
    // fossettes discrètes aux coins
    if (f.fossettes > 0.03f) {
      for (int cote = -1; cote <= 1; cote += 2) {
        float ax, ay; point((float)cote * 1.04f, ligne((float)cote) - 2, ax, ay);
        float o[3] = { pr * 0.7f * eclat, pv * 0.6f * eclat, pb * 0.6f * eclat };
        capsule(ax, ay - 5, ax + cote * 3, ay + 3, 1.6f, o);
      }
    }
  }

  void langueTiree(float k, bool ouverte) {
    float lang[3] = { 245 * eclat, 85 * eclat, 115 * eclat };
    float sombre[3] = { 185 * eclat, 45 * eclat, 75 * eclat };
    float rx = fmaxf(14, f.largeur * 0.3f), lg = 30 * k;
    float y0 = ouverte ? bas(0) : ligne(0);
    // bout arrondi : une suite de disques qui s'arrondissent vers le bout
    for (int i = 0; i <= 10; i++) {
      float t = i / 10.0f;
      float r = rx * (0.75f + 0.25f * sqrtf(fmaxf(0, 1 - (t - 0.5f) * (t - 0.5f) * 4)));
      float X, Y; point(0, y0 - 4 + lg * t, X, Y);
      capsule(X, Y, X, Y, r * (i == 10 ? 0.95f : 1), lang);
    }
    float ax, ay, bx, by;
    point(0, y0, ax, ay); point(0, y0 + lg * 0.75f, bx, by);
    capsule(ax, ay, bx, by, 1.3f, sombre);   // le petit sillon au milieu
  }

  void particule(const ParticuleB& p) {
    float t = p.taille, e = p.eclat * eclat;
    if (e <= 0.02f) return;
    if (p.type == PB_PERSO) {
      TracePerso trace(p.r, t, p.v, p.b);
      float m = t * PERSO_MARGE * (p.b ? 1.42f : 1);
      int x0 = (int)(p.x - m) - 1, x1 = (int)(p.x + m) + 1, y0 = (int)(p.y - m) - 1, y1 = (int)(p.y + m) + 1;
      if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 > L - 1) x1 = L - 1; if (y1 > H - 1) y1 = H - 1;
      for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        uint8_t r, v, b;
        if (!trace.point(x - p.x, y - p.y, r, v, b)) continue;
        float c[3] = { r * eclat, v * eclat, b * eclat };
        poser(x, y, c, p.eclat);
      }
      return;
    }
    float c[3] = { p.r * e, p.v * e, p.b * e };
    float m = (p.type == PB_Z || p.type == PB_GOUTTE || p.type == PB_NOTE) ? 2.1f : 1.1f;
    int x0 = (int)(p.x - t * 1.3f) - 1, x1 = (int)(p.x + t * 1.3f) + 1;
    int y0 = (int)(p.y - t * m) - 1, y1 = (int)(p.y + t * m) + 1;
    if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 > L - 1) x1 = L - 1; if (y1 > H - 1) y1 = H - 1;
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
      float dx = x - p.x, dy = y - p.y;
      bool in = false;
      switch (p.type) {
        case PB_ROND: in = dx * dx + dy * dy < t * t; break;
        case PB_ANNEAU: { float d = dx * dx + dy * dy, ep = t * 0.18f + 1.5f;
                          in = d < t * t && d > (t - ep) * (t - ep); break; }
        case PB_COEUR: { float X = dx / t * 1.2f, Y = -dy / t * 1.2f + 0.25f;
                         float a = X * X + Y * Y - 1; in = a * a * a - X * X * Y * Y * Y < 0; break; }
        case PB_ETINCELLE: { float a = sqrtf(fabsf(dx) / t), b = sqrtf(fabsf(dy) / t); in = a + b < 1; break; }
        case PB_GOUTTE: if (dy >= 0) in = dx * dx + dy * dy < t * t;
                        else in = dy > -2 * t && fabsf(dx) < t * (1 + dy / (2 * t)); break;
        case PB_Z: { float ep = t * 0.24f;
                     if (fabsf(dx) > t || fabsf(dy) > t) break;
                     in = fabsf(dy + t * 0.85f) < ep || fabsf(dy - t * 0.85f) < ep || fabsf(dx + dy) < ep * 1.3f; break; }
        case PB_NOTE: { // croche : tête ronde penchée + hampe + crochet
                        float hx = dx + t * 0.35f, hy = dy - t * 0.9f;
                        float a = (hx * 0.8f + hy * 0.6f) / (t * 0.62f), b = (-hx * 0.6f + hy * 0.8f) / (t * 0.45f);
                        in = a * a + b * b < 1;
                        if (dx > t * 0.05f && dx < t * 0.3f && dy > -t * 1.6f && dy < t * 0.9f) in = true;
                        if (dy > -t * 1.6f && dy < -t * 1.2f && dx > t * 0.05f && dx < t * 0.05f + (dy + t * 1.6f) * 1.6f + t * 0.4f) in = true;
                        break; }
      }
      if (in) poser(x, y, c, 1);
    }
  }

  void glitcher(float force, uint32_t graine) {
    static uint16_t tmp[BOUCHE_L];
    for (int y = 0; y < H; y++) {
      uint32_t h = (uint32_t)(y / 7) * 2654435761u ^ graine;
      h ^= h >> 13; h *= 0x5bd1e995; h ^= h >> 15;
      if ((h & 255) >= (uint32_t)(force * 110)) continue;
      int d = (int)(((int)((h >> 8) & 127) - 64) * force * 1.2f);
      uint16_t* l = fb + y * L;
      memcpy(tmp, l, L * 2);
      for (int x = 0; x < L; x++) { int s = x - d; l[x] = (s >= 0 && s < L) ? tmp[s] : 0; }
      if ((h >> 20) & 1) for (int x = 0; x < L; x++) l[x] = (uint16_t)(l[x] & 0xF81F);   // ligne sans vert
    }
  }
};
