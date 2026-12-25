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
#include "formes.h"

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
  float temps;                // ms, pour ce qui bouge tout seul (tétine, guirlande, moustaches)
  const CoucheVec* scene;     // formes de l'animation, par-dessus la bouche (nullptr = rien)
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

  // Dessine l'image dans img (L x H pixels RGB565), lignes haut_ à bas_ comprises :
  // deux DessinBouche, un par cœur, se partagent l'image (voir main.cpp)
  void dessiner(uint16_t* img, const ImageBouche& im, int haut_ = 0, int bas_ = H - 1) {
    fb = img; Y0 = haut_; Y1 = bas_;
    f = im.forme;
    temps = im.temps;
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
    for (int i = 0; i <= NG; i++) tabG[i] = powf((float)i / NG, f.rondeur);
    if (st.peau != PEAU_AUCUNE && st.bouche != TB_LEVRES && st.bouche != TB_BARATIN) fondColore(st.peau); else memset(fb + Y0 * L, 0, (size_t)L * (Y1 - Y0 + 1) * 2);
    porte.vider();
    bool arc = im.arcEnCiel || st.palette == PAL_ARC;
    if (!im.arcEnCiel) couleurStyle(st.palette, f.r, f.v, f.b);
    uint8_t tb = st.bouche;
    if (tb == TB_FIN) f.epaisseur *= 0.5f;
    if (tb == TB_EPAIS) f.epaisseur *= 1.6f;
    if (tb == TB_BAGUES) {             // toujours un grand sourire à montrer
      if (f.largeur > 50) { f.ouvHaut = fmaxf(f.ouvHaut, 7); f.ouvBas = fmaxf(f.ouvBas, 24); f.rondeur = fminf(f.rondeur, 0.7f); f.dents = 1; }
    }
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
      finir(im, st.filtre);
      return;
    }
    if (tb == TB_BEC || tb == TB_LAPIN || tb == TB_TETINE || tb == TB_CHARBON || tb == TB_GUIRLANDE) {
      bool tenue = true;
      if (tb == TB_BEC) bec(im, ouverte, R, V, B);
      else if (tb == TB_LAPIN) museau(im, ouverte, R, V, B);
      else if (tb == TB_CHARBON) charbon(im, ouverte, R, V, B);
      else if (tb == TB_GUIRLANDE) guirlande(im, ouverte, R, V, B);
      else tenue = tetine(coulR);
      if (tenue) { finir(im, st.filtre); return; }
    }
    if (tb == TB_BARATIN) baratin(ouverte);
    if (tb == TB_LEVRES || tb == TB_ROUGE || tb == TB_BARATIN) {   // style humain : peau, vraies lèvres ; diva : rouge à lèvres
      levres(im, ouverte, R, V, B, st.peau, tb == TB_ROUGE);
      finir(im, FIL_AUCUN);
      return;
    }
    if (ouverte) interieur(im, R, V, B);
    if (ouverte && tb == TB_BAGUES && f.dents > 0.3f) bagues();
    if (tb == TB_DENT_OR) barbe();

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
      const float noir[3] = { 0, 0, 0 };
      const Tube t[3] = { { e * 0.5f + (tb == TB_FIN ? 2.5f : 4.5f), sombre, arc, 0.42f }, { e * 0.5f, coulTube, arc, 1 },
                          { tb == TB_CREUX ? e * 0.24f : e * 0.17f, tb == TB_CREUX ? noir : coulCoeur, false, 1 } };
      trait(px, py, n, t, 3, im.phase);
    }

    // Lèvre du bas qui avance (boude)
    if (im.boude > 0.02f) {
      int m = 0; float qx[16], qy[16];
      for (int i = 0; i <= 12; i++) {
        float u = -0.42f + 0.84f * i / 12;
        float t = u / 0.42f;
        point(u, (ouverte ? bas(u) : ligne(u)) + im.boude * (5 + 14 * (1 - t * t)), qx[m], qy[m]); m++;
      }
      const Tube t[2] = { { e * 0.5f + 4, sombre, false, 1 }, { e * 0.45f, coulTube, false, 1 } };
      trait(qx, qy, m, t, 2);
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

    // ---- 5. Dent en or, tétine tombée... ----
    if (tb == TB_DENT_OR) dentEnOr(ouverte, e);
    if (tb == TB_TETINE) tetineTombee(coulR);

    finir(im, st.filtre);
  }

private:
  uint16_t* fb = nullptr;
  int Y0 = 0, Y1 = H - 1;             // les lignes dont on s'occupe
  FormeBouche f;
  float ox = 0, oy = 0, ca = 1, sa = 0, vague = 0, phaseV = 0, freqV = 1.5f, eclat = 1;
  float px[80], py[80];
  float temps = 0;
  static const int NG = 256;
  float tabG[NG + 1];                 // (i / NG) ^ rondeur : bien plus rapide que powf à chaque point
  CoucheVec porte;                    // formes lisses des nouvelles bouches
  CachePersos persos;

  // Particules, objets des voyages, scène, glitch, puis le rendu du style (gros pixels, LED, vieil écran)
  void finir(const ImageBouche& im, uint8_t filtre) {
    if (im.scene && im.scene->nombre()) coucher(*im.scene);
    for (int i = 0; i < im.nbParticules; i++) if (im.particules[i].actif) particule(im.particules[i]);
    for (int i = 0; i < im.nbObjets; i++) particule(im.objets[i]);
    if (im.glitch > 0.01f) glitcher(im.glitch, im.graine);
    filtrer(filtre);
  }
  struct Poseur {
    uint16_t* l; int y, ec;
    void operator()(int x, int r, int v, int b, int k) const {
      if (k > 0) melange(l[x], (r * ec) >> 8, (v * ec) >> 8, (b * ec) >> 8, k, x, y);
    }
    void plage(int xa, int xb, int r, int v, int b) const { unie(l, xa, xb, (r * ec) >> 8, (v * ec) >> 8, (b * ec) >> 8, y); }
  };
  void coucher(const CoucheVec& c) {
    const int ec = (int)(eclat * 256);
    for (int y = Y0; y <= Y1; y++) if (c.touche(y)) c.ligne(y, L, Poseur{ fb + y * L, y, ec });
  }
  // Remplit xa..xb d'une couleur unie
  static inline void unie(uint16_t* l, int xa, int xb, int r, int v, int b, int y) {
    uint16_t m[4]; for (int i = 0; i < 4; i++) m[i] = tramer(r, v, b, i, y);
    for (; xa <= xb && (xa & 3); xa++) l[xa] = m[xa & 3];
    const uint32_t m0 = m[0] | ((uint32_t)m[1] << 16), m1 = m[2] | ((uint32_t)m[3] << 16);
    for (; xa + 3 <= xb; xa += 4) { uint32_t* d = (uint32_t*)(l + xa); d[0] = m0; d[1] = m1; }
    for (; xa <= xb; xa++) l[xa] = m[xa & 3];
  }
  // Encore n formes à ajouter à porte : on la dessine si elle est pleine
  void place(int n) { if (porte.nombre() + n > CoucheVec::MAX) { coucher(porte); porte.vider(); } }
  // Trame : de quoi donner l'illusion des teintes que l'écran n'a pas (65 000 couleurs)
  static inline __attribute__((always_inline)) uint16_t tramer(int r, int v, int b, int x, int y) {
    static const uint8_t T[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };
    int t = T[y & 3][x & 3];
    r += t >> 1; v += t >> 2; b += t >> 1;
    if (r > 255) r = 255; else if (r < 0) r = 0;
    if (v > 255) v = 255; else if (v < 0) v = 0;
    if (b > 255) b = 255; else if (b < 0) b = 0;
    return (uint16_t)(((r & 0xF8) << 8) | ((v & 0xFC) << 3) | (b >> 3));
  }
  void fondColore(uint8_t peau) {
    float r, v, b; couleurPeau(peau, r, v, b);
    for (int y = Y0; y <= Y1; y++) {
      float q = (y - H * 0.5f) / (H * 0.5f), l = eclat * (1.0f - 0.08f * q * q - 0.07f * q);
      uint16_t m[4];
      for (int x = 0; x < 4; x++) m[x] = tramer((int)(r * l), (int)(v * l), (int)(b * l), x, y);
      for (int x = 0; x < L; x++) fb[y * L + x] = m[x & 3];
    }
  }

  bool ouverte_ovale() const { return f.rondeur < 0.62f && f.ouvHaut + f.ouvBas > 12; }

  float g(float u) const {
    float a = (1 - u * u) * NG; if (a <= 0) return 0;
    int i = (int)a; if (i >= NG) return 1;
    return tabG[i] + (tabG[i + 1] - tabG[i]) * (a - i);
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
    if ((unsigned)x >= (unsigned)L || y < Y0 || y > Y1) return;
    uint16_t& p = fb[y * L + x];
    melange(p, (int)c[0], (int)c[1], (int)c[2], (int)(k * 256), x, y);
  }
  static inline __attribute__((always_inline)) void melange(uint16_t& p, int r, int v, int b, int k, int x, int y) {   // k : 0..256
    if (k < 256) {
      int R = (p >> 11) & 31, V = (p >> 5) & 63, B = p & 31;
      R = (R << 3) | (R >> 2); V = (V << 2) | (V >> 4); B = (B << 3) | (B >> 2);
      r = R + (((r - R) * k) >> 8); v = V + (((v - V) * k) >> 8); b = B + (((b - B) * k) >> 8);
    }
    p = tramer(r, v, b, x, y);
  }

  // Bout de trait arrondi, bords adoucis
  void capsule(float ax, float ay, float bx, float by, float rayon, const float* c) {
    int x0 = (int)floorf(fminf(ax, bx) - rayon - 1), x1 = (int)ceilf(fmaxf(ax, bx) + rayon + 1);
    int y0 = (int)floorf(fminf(ay, by) - rayon - 1), y1 = (int)ceilf(fmaxf(ay, by) + rayon + 1);
    if (x0 < 0) x0 = 0; if (y0 < Y0) y0 = Y0; if (x1 > L - 1) x1 = L - 1; if (y1 > Y1) y1 = Y1;
    float dx = bx - ax, dy = by - ay, l2 = dx * dx + dy * dy;
    float inv = l2 > 1e-6f ? 1 / l2 : 0;
    if (y0 > y1 || x0 > x1) return;
    const PorteeCapsule t0(dx, dy);
    const int cr = (int)c[0], cv = (int)c[1], cb = (int)c[2];
    for (int y = y0; y <= y1; y++) {
      float wy = y - ay, a, b;
      if (!t0.ligne(wy, rayon + 0.5f, a, b)) continue;
      int xa = entierHaut(ax + a), xb = entierBas(ax + b), p0 = 1, p1 = 0;       // p0..p1 : plein
      if (xa < x0) xa = x0; if (xb > x1) xb = x1;
      if (xa > xb) continue;
      if (t0.ligne(wy, rayon - 0.5f, a, b)) {
        p0 = entierHaut(ax + a); p1 = entierBas(ax + b);
        if (p0 < xa) p0 = xa; if (p1 > xb) p1 = xb;
      }
      uint16_t* l = fb + y * L;
      for (int x = xa; x <= xb; x++) {
        if (x == p0 && p0 <= p1) {
          unie(l, p0, p1, cr, cv, cb, y); x = p1 + 1;
          if (x > xb) break;
        }
        float wx = x - ax, t = (wx * dx + wy * dy) * inv;
        t = t < 0 ? 0 : (t > 1 ? 1 : t);
        float ex = wx - dx * t, ey = wy - dy * t;
        int k = (int)((rayon + 0.5f - racine(ex * ex + ey * ey)) * 256);
        if (k > 0) melange(l[x], cr, cv, cb, k > 256 ? 256 : k, x, y);
      }
    }
  }

  // Un tube lumineux le long d'un tracé : jusqu'à 3 couches l'une sur l'autre (halo, couleur, cœur).
  // Ligne par ligne, on note la distance de chaque point au tracé, puis on colorie une seule fois.
  // Chaque morceau du tracé ne regarde que les points en face de lui (une bande) : dans une bande,
  // la distance avance d'un pas fixe d'un point à l'autre, sans racine carrée.
  static const int NLUT = 400;           // tubes de 25 pixels de rayon au plus
  struct Tube { float rayon; const float* c; bool arc; float force; };
  void trait(const float* X, const float* Y, int n, const Tube* t, int nt, float phase = 0) {
    static const int MAX = 80;
    struct Bande { float x, y, ux, uy, ix, iy, t0, t1, ya, yb; uint8_t r, v, b; } s[MAX];
    struct Rond { float x, y; uint8_t i; } ronds[MAX + 1];
    int ns = 0, nr = 0;
    bool arc = false; float gros = 0, yMin = 1e9f, yMax = -1e9f;
    for (int j = 0; j < nt; j++) { arc |= t[j].arc; if (t[j].rayon > gros) gros = t[j].rayon; }
    const float m = gros + 0.5f;
    for (int i = 0; i + 1 < n && ns < MAX; i++) {
      float dx = X[i + 1] - X[i], dy = Y[i + 1] - Y[i], lg = racine(dx * dx + dy * dy);
      if (lg < 0.01f) continue;
      Bande& k = s[ns];
      float inv = 1 / lg;
      k.x = X[i]; k.y = Y[i]; k.ux = dx * inv; k.uy = dy * inv; k.t0 = 0; k.t1 = lg;
      k.ix = fabsf(k.ux) > 1e-3f ? 1 / k.ux : 0; k.iy = fabsf(k.uy) > 1e-3f ? 1 / k.uy : 0;
      bool rond = ns == 0;
      if (ns) {                                  // au coude, les deux bandes se prolongent pour se rejoindre
        Bande& o = s[ns - 1];
        float c = o.ux * k.ux + o.uy * k.uy, q = c > 0.6f ? fabsf(o.ux * k.uy - o.uy * k.ux) / (1 + c) * m : 0;
        if (c > 0.6f) { o.t1 += q; k.t0 -= q; } else rond = true;      // angle trop vif : un rond
      }
      if (rond) { ronds[nr].x = k.x; ronds[nr].y = k.y; ronds[nr++].i = ns; }
      if (arc) { float r, v, b; teinteB(phase + (float)i / (n - 1), r, v, b);
        k.r = (uint8_t)((60 + r * 195) * eclat); k.v = (uint8_t)((60 + v * 195) * eclat); k.b = (uint8_t)((60 + b * 195) * eclat); }
      ns++;
    }
    if (!ns) return;
    ronds[nr].x = X[n - 1]; ronds[nr].y = Y[n - 1]; ronds[nr++].i = ns - 1;
    for (int i = 0; i < ns; i++) {
      Bande& k = s[i];
      float a = k.y + k.uy * k.t0, b = k.y + k.uy * k.t1, e = fabsf(k.ux) * m;
      k.ya = (a < b ? a : b) - e; k.yb = (a > b ? a : b) + e;
      if (k.ya < yMin) yMin = k.ya; if (k.yb > yMax) yMax = k.yb;
    }
    for (int i = 0; i < nr; i++) { if (ronds[i].y - m < yMin) yMin = ronds[i].y - m; if (ronds[i].y + m > yMax) yMax = ronds[i].y + m; }
    int coul[3][3], force[3], lim[3];            // lim : la couche s'arrête à cette distance (1/256 de pixel)
    for (int j = 0; j < nt; j++) { for (int i = 0; i < 3; i++) coul[j][i] = (int)t[j].c[i]; force[j] = (int)(t[j].force * 256); lim[j] = (int)((t[j].rayon + 0.5f) * 256); }
    int y0 = entierHaut(yMin), y1 = entierBas(yMax);
    if (y0 < Y0) y0 = Y0; if (y1 > Y1) y1 = Y1;
    const int loin = (int)(m * 256);
    // La couleur selon la distance (par 1/16 de pixel), couches déjà superposées ; a : opacité 0..256
    struct Teinte { uint8_t r, v, b; uint16_t a; } lut[NLUT];
    const int nlut = (loin >> 4) + 1 < NLUT ? (loin >> 4) + 1 : NLUT;
    if (!arc) for (int i = 0; i < nlut; i++) {
      int d = i * 16 + 8, r = 0, v = 0, b = 0, a = 0;
      for (int j = 0; j < nt; j++) {
        int k = lim[j] - d; if (k <= 0) continue; if (k > 256) k = 256;
        r += ((coul[j][0] - r) * k) >> 8; v += ((coul[j][1] - v) * k) >> 8; b += ((coul[j][2] - b) * k) >> 8;
        a += ((256 - a) * k) >> 8;                                    // r, v, b : déjà multipliés par l'opacité
      }
      lut[i] = { (uint8_t)r, (uint8_t)v, (uint8_t)b, (uint16_t)a };
    }
    uint16_t dist[L]; uint8_t qui[L];
    for (int y = y0; y <= y1; y++) {
      int xm = L, xM = -1;
      memset(dist, 255, sizeof dist);
      for (int i = 0; i < ns; i++) {
        const Bande& k = s[i];
        if (y < k.ya || y > k.yb) continue;
        const float wy = y - k.y;
        float a = -1e4f, b = 1e4f;
        if (k.iy != 0) { float u = (wy * k.ux - m) * k.iy, v = (wy * k.ux + m) * k.iy; if (u > v) { a = v; b = u; } else { a = u; b = v; } }
        if (k.ix != 0) { float u = (k.t0 - wy * k.uy) * k.ix, v = (k.t1 - wy * k.uy) * k.ix; if (u > v) { float w = u; u = v; v = w; } if (u > a) a = u; if (v < b) b = v; }
        else if (wy * k.uy < k.t0 || wy * k.uy > k.t1) continue;
        a += k.x; b += k.x;
        int xa = a < 0 ? 0 : entierHaut(a), xb = b > L - 1 ? L - 1 : entierBas(b);
        if (xa > xb) continue;
        if (xa < xm) xm = xa; if (xb > xM) xM = xb;
        int32_t d = (int32_t)(((xa - k.x) * k.uy - wy * k.ux) * 65536), pas = (int32_t)(k.uy * 65536);
        if (arc) for (int x = xa; x <= xb; x++, d += pas) { int q = (d < 0 ? -d : d) >> 8; if (q < dist[x]) { dist[x] = q; qui[x] = i; } }
        else for (int x = xa; x <= xb; x++, d += pas) { int q = (d < 0 ? -d : d) >> 8; if (q < dist[x]) dist[x] = q; }
      }
      for (int i = 0; i < nr; i++) {
        const float wy = y - ronds[i].y, h = m * m - wy * wy;
        if (h <= 0) continue;
        const float l = racine(h), x0 = ronds[i].x;
        int xa = x0 - l < 0 ? 0 : entierHaut(x0 - l), xb = x0 + l > L - 1 ? L - 1 : entierBas(x0 + l);
        if (xa > xb) continue;
        if (xa < xm) xm = xa; if (xb > xM) xM = xb;
        for (int x = xa; x <= xb; x++) { int q = (int)(racine((x - x0) * (x - x0) + wy * wy) * 256); if (q < dist[x]) { dist[x] = q; if (arc) qui[x] = ronds[i].i; } }
      }
      uint16_t* l = fb + y * L;
      if (!arc) {
        for (int x = xm; x <= xM; x++) {
          const unsigned i = dist[x] >> 4;
          if (i >= (unsigned)nlut) continue;
          const Teinte& q = lut[i];
          int r = q.r, v = q.v, b = q.b;
          if (q.a < 256) {
            const uint16_t px = l[x]; const int k = 256 - q.a;
            r += ((((px >> 11) & 31) * k * 33) >> 10); v += ((((px >> 5) & 63) * k * 65) >> 12); b += (((px & 31) * k * 33) >> 10);
          }
          l[x] = tramer(r, v, b, x, y);
        }
        continue;
      }
      uint16_t mt[3][4];
      for (int j = 0; j < nt; j++) for (int i = 0; i < 4; i++) mt[j][i] = tramer(coul[j][0], coul[j][1], coul[j][2], i, y);
      for (int x = xm; x <= xM; x++) {
        const int d = dist[x];
        if (d >= loin) continue;
        int h = nt - 1;                          // la plus haute couche qui touche ce point
        while (h > 0 && d >= lim[h]) h--;
        int j = h;                               // et la première opaque en dessous
        while (j > 0 && lim[j] - d < 256) j--;
        if (j == h && lim[j] - d >= 256 && !t[j].arc) { l[x] = mt[j][x & 3]; continue; }
        uint16_t px = l[x];
        int r = (px >> 11) & 31, v = (px >> 5) & 63, b = px & 31;
        r = (r << 3) | (r >> 2); v = (v << 2) | (v >> 4); b = (b << 3) | (b >> 2);
        for (; j <= h; j++) {
          int k = lim[j] - d, cr = coul[j][0], cv = coul[j][1], cb = coul[j][2];
          if (k <= 0) continue;
          if (k > 256) k = 256;
          if (t[j].arc) { const Bande& q = s[qui[x]]; cr = (q.r * force[j]) >> 8; cv = (q.v * force[j]) >> 8; cb = (q.b * force[j]) >> 8; }
          r += ((cr - r) * k) >> 8; v += ((cv - v) * k) >> 8; b += ((cb - b) * k) >> 8;
        }
        l[x] = tramer(r, v, b, x, y);
      }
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
    for (int i = 0; i + 1 < n; i++) total += racine((X[i+1]-X[i])*(X[i+1]-X[i]) + (Y[i+1]-Y[i])*(Y[i+1]-Y[i]));
    int j = 0;
    for (int i = 0; i + 1 < n; i++) {
      float dx = X[i+1] - X[i], dy = Y[i+1] - Y[i], l = racine(dx * dx + dy * dy);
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
      for (int y = Y0; y <= Y1; y++) {
        uint16_t* l = fb + y * L;
        if (y % 3 == 2) memset(l, 0, L * 2);
        continue;
      }
      return;
    }
    if (filtre != FIL_PIXEL && filtre != FIL_LED) return;
    const int B = filtre == FIL_PIXEL ? 10 : 8;
    float rr = (B / 2 - 1.0f) * (B / 2 - 1.0f);
    for (int by = Y0; by <= Y1; by += B) for (int bx = 0; bx < L; bx += B) {
      int cy = by + B / 2 <= Y1 ? by + B / 2 : Y1, cx = bx + B / 2 < L ? bx + B / 2 : L - 1;
      uint16_t k = fb[cy * L + cx];
      for (int y = by; y < by + B && y <= Y1; y++) for (int x = bx; x < bx + B && x < L; x++) {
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
      float dx = px[i + 1] - px[i], dy = py[i + 1] - py[i], l = racine(dx * dx + dy * dy);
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
        float r = 15 * racine(fmaxf(0, 1 - t)) * (0.55f + 0.45f * sinf(t * 3.1416f)) + 1.5f;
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
    const Tube t[2] = { { e * 0.28f + 3.5f, sombre, false, 1 }, { e * 0.28f, c, false, 1 } };
    trait(qx, qy, 12, t, 2);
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
    if (x0 < 0) x0 = 0; if (y0 < Y0) y0 = Y0; if (x1 > L - 1) x1 = L - 1; if (y1 > Y1) y1 = Y1;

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

    // Ce qu'il y a au point (x, y) : -1 dehors, sinon un indice de couleur
    const float* const pal[5] = { fond, dent, dentOmbre, lang, langSombre };
    // La bouche est découpée en colonnes d'un demi-pixel (dans son repère à elle). Dans chacune,
    // de haut en bas, les couleurs et leurs limites (en 1/16 de pixel) : un point se lit, sans calcul.
    const float bas0 = bas(0), bord = f.epaisseur * 0.5f + 3;    // bord : caché sous le tube des lèvres
    const float iL = 1 / f.largeur;
    nbCol = (int)(f.largeur * 4); if (nbCol > MAX_COL) nbCol = MAX_COL;
    const float lx0 = -f.largeur;
    for (int i = 0; i < nbCol; i++) {
      Colonne& c = u_.col[i];
      const float lx = lx0 + (i + 0.5f) * 0.5f, u = lx * iL, gu = g(u), li = ligne(u);
      const float h = li - f.ouvHaut * gu, b = li + f.ouvBas * gu;
      c.lim[0] = c.lim[1] = NIV(h); c.coul[0] = -1; c.n = 1;
      if (b <= h) continue;
      c.lim[1] = NIV(b); c.coul[1] = 0; c.n = 2;
      if (f.langue > 0.05f && ryL > 0) {
        float tx = lx / rxL, d = 1 - tx * tx;
        if (d > 0) {
          float m = bas0 - ryL * 0.35f, q = ryL * racine(d);
          peindre(c, m - q, m + q, 3);
          if (fabsf(lx) < 1.6f) peindre(c, m - q, m + ryL * 0.2f, 4);
        }
      }
      switch (im.modeDents) {
        case DENTS_RANGEE: {
          float m = fabsf(modulo(lx + f.largeur * 4, largDent) - largDent * 0.5f) / largDent;   // une dent : arrondie en bas
          float hd = hDents * (0.55f + 0.45f * racine(1 - u * u)) * (1 - 1.1f * m * m * m);
          if (hd > -bord) { peindre(c, h, h + bord + hd, 2); if (m <= 0.46f) peindre(c, h, h + bord + hd * 0.8f, 1); }
          break;
        }
        case DENTS_SEPAREES:
        case DENTS_CLAQUENT: {
          float m = modulo(lx + f.largeur * 4 + largDent * 0.5f, largDent);
          if (m >= 2.2f) {
            int k = m < 4 || m > largDent - 1.8f ? 2 : 1;
            peindre(c, h, h + bord + hDents, k); peindre(c, b - bord - hDents, b, k);
          }
          if (f.dents > 0.5f) peindre(c, (h + b) * 0.5f - 0.6f, (h + b) * 0.5f + 0.6f, 0);     // ligne entre les deux rangées
          break;
        }
        case DENTS_CITROUILLE: {
          float m = modulo(lx + f.largeur * 4, 26) / 26, m2 = modulo(lx + f.largeur * 4 + 13, 26) / 26;     // dents en triangle
          peindre(c, h, h + bord + hDents * 1.3f * (1 - fabsf(m * 2 - 1)), 1);
          if (fabsf(u) < 0.7f) peindre(c, b - bord - hDents * 1.1f * (1 - fabsf(m2 * 2 - 1)), b, 1);
          break;
        }
      }
    }
    // Colonne lisse : ses voisines ont les mêmes zones, à peu près à la même hauteur
    for (int i = 0; i < nbCol; i++) {
      Colonne& c = u_.col[i];
      c.avant = -32768; c.lim[c.n] = 32700; c.coul[c.n] = -1;       // dehors, au-dessus et au-dessous
      c.lisse = i > 0 && i < nbCol - 1 && semblables(c, u_.col[i - 1]) && semblables(c, u_.col[i + 1]);
    }
    if (y0 > y1 || x0 > x1) return;
    // Un point : colonne (position en 1/65536 de demi-pixel) et hauteur (1/65536 de pixel)
    const int32_t cx = (int32_t)(ca * 65536), sx = (int32_t)(sa * 65536), qx = cx / 4, qs = sx / 4;     // un quart de pixel
    int pi[6][3];
    for (int i = 0; i < 5; i++) for (int j = 0; j < 3; j++) pi[i][j] = (int)pal[i][j];
    for (int y = y0; y <= y1; y++) {
      uint16_t* l = fb + y * L, m[5][4];
      for (int i = 0; i < 5; i++) for (int j = 0; j < 4; j++) m[i][j] = tramer(pi[i][0], pi[i][1], pi[i][2], j, y);
      const float wx = x0 - ox, wy = y - oy;
      int32_t lx = (int32_t)((wx * ca + wy * sa - lx0) * 65536), ly = (int32_t)((-wx * sa + wy * ca) * 65536);
      int z = 0;                                  // la zone du point d'avant : souvent la même
      for (int x = x0; x <= x1; x++, lx += cx, ly -= sx) {
        if (lx >= 0) { avancer(l, x, x1, lx, ly, cx, sx, z, m); if (x > x1) break; }
        const uint32_t i = (uint32_t)(lx >> 15);
        if (i < (uint32_t)nbCol && u_.col[i].lisse) {
          const Colonne& c = u_.col[i];
          const int Y = ly >> 12, n = c.n;
          const int d0 = z > 0 ? Y - c.lim[z - 1] : 99, d1 = c.lim[z] - Y;
          const int k = c.coul[z];
          // sur un bord : mélange des deux zones selon la distance
          const int o = d0 < d1 ? c.coul[z - 1] : (z < n ? c.coul[z + 1] : -1), q = 128 + (d0 < d1 ? d0 : d1) * 16;
          if (k < 0) { if (o >= 0) melange(l[x], pi[o][0], pi[o][1], pi[o][2], 256 - q, x, y); }
          else if (o < 0) melange(l[x], pi[k][0], pi[k][1], pi[k][2], q, x, y);
          else l[x] = tramer(pi[o][0] + (((pi[k][0] - pi[o][0]) * q) >> 8), pi[o][1] + (((pi[k][1] - pi[o][1]) * q) >> 8),
                             pi[o][2] + (((pi[k][2] - pi[o][2]) * q) >> 8), x, y);
          continue;
        }
        if (i - 1 < (uint32_t)(nbCol - 2)) {                          // loin de tout bord ?
          const int Y = ly >> 12;
          int k = u_.col[i].ici(Y);
          if (k != BORD && k == u_.col[i - 1].ici(Y) && k == u_.col[i + 1].ici(Y)) { if (k >= 0) l[x] = m[k][x & 3]; continue; }
        } else if (i + 2 > (uint32_t)nbCol + 3) continue;             // loin dehors
        {                                                             // loin d'une limite : 2 points suffisent
          const uint32_t a = (uint32_t)((lx - qx) >> 15), b = (uint32_t)((lx + qx) >> 15);
          if (a < (uint32_t)nbCol && b < (uint32_t)nbCol) {
            const int Y = ly >> 12, k = u_.col[a].ici(Y), o = u_.col[b].ici(Y);
            if (k >= 0 && o >= 0) { l[x] = tramer((pi[k][0] + pi[o][0]) >> 1, (pi[k][1] + pi[o][1]) >> 1, (pi[k][2] + pi[o][2]) >> 1, x, y); continue; }
          }
        }
        int r = 0, v = 0, b = 0, n = 0;                               // bord vertical : moyenne de 4 points
        for (int j = 0; j < 4; j++) {
          const int32_t a = j & 1 ? 1 : -1, e = j & 2 ? 1 : -1;
          const int q = zone(lx + a * qx + e * qs, ly - a * qs + e * qx);
          if (q >= 0) { r += pi[q][0]; v += pi[q][1]; b += pi[q][2]; n++; }
        }
        if (n) melange(l[x], r / n, v / n, b / n, n * 64, x, y);
      }
    }
  }
  // Avance le long de la ligne tant qu'on est loin de tout bord ; s'arrête (z à jour) au premier point délicat
  __attribute__((noinline)) void avancer(uint16_t* l, int& x_, int x1, int32_t& lx_, int32_t& ly_, int32_t cx, int32_t sx, int& z_, const uint16_t m[5][4]) const {
    int x = x_, z = z_; int32_t lx = lx_, ly = ly_;
    const int32_t fin = nbCol << 15;
    for (; x <= x1 && lx < fin; x++, lx += cx, ly -= sx) {
      const Colonne* c = u_.col + (lx >> 15);
      if (!c->lisse) break;
      const int Y = ly >> 12;
      const int16_t* b = c->lim + z;
      if (z > c->n) { z = c->n; b = c->lim + z; }
      while (Y < b[-1]) { b--; z--; }
      while (Y >= b[0]) { b++; z++; }
      if (Y - b[-1] < 8 || b[0] - Y < 8) break;
      const int k = c->coul[z];
      if (k >= 0) l[x] = m[k][x & 3];
    }
    x_ = x; z_ = z; lx_ = lx; ly_ = ly;
  }
  int zone(int32_t lx, int32_t ly) const {
    const uint32_t i = (uint32_t)(lx >> 15);
    if (i >= (uint32_t)nbCol) return -1;
    const Colonne& c = u_.col[i];
    const int y = ly >> 12; int z = 0;
    while (z < c.n && y >= c.lim[z]) z++;
    return z == c.n ? -1 : c.coul[z];
  }

  // Colonnes préparées : l'intérieur de la bouche, puis les lèvres humaines
  static const int BORD = -2;
  struct Colonne {                                                     // (32 octets)
    int16_t avant, lim[9]; int8_t coul[10]; uint8_t n, lisse;
    // Couleur à la hauteur y, ou BORD à moins d'un demi-pixel d'une limite
    inline int ici(int y) const {
      int z = 0;
      while (y >= lim[z] + 8) z++;
      return y > lim[z] - 8 ? BORD : coul[z];
    }
  };
  // coul[i] : juste au-dessus de lim[i]
  struct Levre { int16_t hautExt, hautInt, basInt, basExt, milieu; uint16_t iH, iB; uint8_t reflet, ombre; };
  static const int MAX_COL = 640;
  union { Colonne col[MAX_COL]; Levre lev[MAX_COL]; } u_;
  int nbCol = 0;
  static inline int NIV(float y) { y *= 16; return y < -32000 ? -32000 : (y > 32000 ? 32000 : entierBas(y)); }
  static inline float modulo(float a, float m) { return a - m * (int)(a / m); }     // a positif
  static bool semblables(const Colonne& a, const Colonne& b) {
    if (a.n != b.n) return false;
    for (int i = 0; i < a.n; i++) { int d = a.lim[i] - b.lim[i]; if (a.coul[i] != b.coul[i] || d > 14 || d < -14) return false; }
    return true;
  }
  // Recouvre [a, b] de la couleur k dans une colonne, sans sortir de la bouche
  static void peindre(Colonne& c, float a, float b, int k) {
    int A = NIV(a), B = NIV(b), fin = c.lim[c.n - 1];
    if (A < c.lim[0]) A = c.lim[0];
    if (B > fin) B = fin;
    if (A >= B || c.n > 6) return;
    Colonne o = c; int n = 1; bool mis = false;
    for (int i = 1; i < o.n; i++) {
      int d = o.lim[i - 1], e = o.lim[i];
      if (d < A) { c.lim[n] = e < A ? e : A; c.coul[n++] = o.coul[i]; }
      if (!mis && e > A) { c.lim[n] = B; c.coul[n++] = k; mis = true; }
      if (e > B) { c.lim[n] = e; c.coul[n++] = o.coul[i]; }
    }
    c.n = n;
  }

  // ------------------------------------------------------------------
  //  Style humain : fond de peau et vraies lèvres (arc de Cupidon,
  //  lèvre du bas plus charnue avec un reflet), intérieur comme d'habitude
  // ------------------------------------------------------------------
  void levres(const ImageBouche& im, bool ouverte, float R, float V, float B, uint8_t typePeau, bool diva) {
    float pr, pv, pb; couleurPeau(typePeau ? typePeau : PEAU_CLAIRE, pr, pv, pb);
    // 1. la peau, un peu plus claire au milieu
    if (!diva) {
      static const int NL = 64;                               // la peau, de sombre à claire
      uint32_t rb[NL]; uint8_t ve[NL];
      for (int i = 0; i < NL; i++) { float l = eclat * (0.83f + 0.2f * i / (NL - 1)); rb[i] = ((uint32_t)(pr * l) << 16) | (uint32_t)(pb * l); ve[i] = (uint8_t)(pv * l); }
      uint16_t dx2[L];
      for (int x = 0; x < L; x++) { int d = x - L / 2; dx2[x] = (uint16_t)(d * d * 65280 / (2 * (L / 2) * (L / 2))); }
      for (int y = Y0; y <= Y1; y++) {
        int d = y - H / 2, h = 65280 - d * d * 32640 / ((H / 2) * (H / 2));
        uint16_t* l = fb + y * L; int av = -1; uint16_t m[4] = { 0, 0, 0, 0 };
        for (int x = 0; x < L; x++) {
          int i = (h - dx2[x]) >> 10; if (i < 0) i = 0;
          if (i != av) { av = i; for (int j = 0; j < 4; j++) m[j] = tramer(rb[i] >> 16, ve[i], rb[i] & 255, j, y); }
          l[x] = m[x & 3];
        }
      }
    }
    if (styleVisage(im.style).bouche == TB_BARATIN) joues();
    // 2. l'intérieur (dents, langue) si la bouche est ouverte
    if (ouverte) interieur(im, R * 0.6f, V * 0.3f, B * 0.3f);
    if (im.langueSortie > 0.02f) langueTiree(im.langueSortie, ouverte);
    // couleur des lèvres : un rose tiré de la peau ; « Humain humeur » : un peu de la couleur de l'humeur
    float lr = pr * 0.78f + 45, lv = pv * 0.45f + 10, lb = pb * 0.5f + 18;
    if (diva) { lr = 252; lv = 26; lb = 74; }
    else if (styleVisage(im.style).palette == PAL_HUMEUR) { lr = lr * 0.75f + R / eclat * 0.25f; lv = lv * 0.75f + V / eclat * 0.25f; lb = lb * 0.75f + B / eclat * 0.25f; }
    float e = f.epaisseur * (1 + im.bisou * 0.9f);
    if (diva) e *= 1.25f;
    float eH = 0.9f * e + 6, eB = 1.35f * e + 8;        // épaisseur des lèvres au milieu
    // boîte englobante
    float bx0 = 1e9f, by0 = 1e9f, bx1 = -1e9f, by1 = -1e9f;
    for (int i = 0; i <= 20; i++) {
      float u = -1 + i / 10.0f, X, Y;
      point(u, (ouverte ? haut(u) : ligne(u)) - eH, X, Y); bx0 = fminf(bx0, X); bx1 = fmaxf(bx1, X); by0 = fminf(by0, Y); by1 = fmaxf(by1, Y);
      point(u, (ouverte ? bas(u) : ligne(u)) + eB, X, Y);  bx0 = fminf(bx0, X); bx1 = fmaxf(bx1, X); by0 = fminf(by0, Y); by1 = fmaxf(by1, Y);
    }
    int x0 = (int)bx0 - 2, x1 = (int)bx1 + 2, y0 = (int)by0 - 2, y1 = (int)by1 + 2;
    if (x0 < 0) x0 = 0; if (y0 < Y0) y0 = Y0; if (x1 > L - 1) x1 = L - 1; if (y1 > Y1) y1 = Y1;
    // Colonnes d'un demi-pixel : les 4 bords des lèvres (1/16 de pixel), et de quoi placer les ombres
    const float lx0 = -1.04f * f.largeur, iL = 1 / f.largeur;
    nbCol = (int)(1.04f * f.largeur * 4); if (nbCol > MAX_COL) nbCol = MAX_COL;
    for (int i = 0; i < nbCol; i++) {
      Levre& c = u_.lev[i];
      float u = (lx0 + (i + 0.5f) * 0.5f) * iL, uc = u < -1 ? -1 : (u > 1 ? 1 : u), au = fabsf(uc);
      float g2 = racine(1 - uc * uc), a = uc / 0.09f, b = (au - 0.2f) / 0.1f;
      // arc de Cupidon : petit creux au milieu de la lèvre du haut, deux bosses à côté
      float cupidon = 1;
      if (au < 0.55f) cupidon += -0.28f * expf(-a * a) + 0.1f * expf(-b * b);
      float li = ligne(uc), gu = ouverte ? g(uc) : 0, hi = li - f.ouvHaut * gu, bi = li + f.ouvBas * gu;
      float he = hi - eH * g2 * cupidon, be = bi + eB * g2;
      c.hautExt = NIV(he); c.hautInt = NIV(hi); c.basInt = NIV(bi); c.basExt = NIV(be); c.milieu = fabsf(u) < 1.02f ? NIV(li) : 32000;
      c.iH = (uint16_t)(4096 / fmaxf(1, hi - he)); c.iB = (uint16_t)(4096 / fmaxf(1, be - bi));
      a = uc / 0.35f; c.reflet = (uint8_t)(255 * expf(-a * a));
      c.ombre = au < 0.6f && !diva ? (uint8_t)(0.22f * 256 * (1 - au / 0.6f)) : 0;
    }
    // Couleurs selon la hauteur dans la lèvre (0..64)
    struct { uint8_t r, v, b, k; } cH[65], cB[65];
    auto o8 = [](float a) { return (uint8_t)(a < 0 ? 0 : (a > 255 ? 255 : a)); };
    for (int i = 0; i <= 64; i++) {
      float t = i / 64.0f, l = eclat * (0.78f - 0.18f * t), q = (t - 0.38f) / 0.12f;
      cH[i] = { o8(lr * l), o8(lv * l), o8(lb * l), 0 };                              // lèvre du haut, plus sombre, ombrée en bas
      l = eclat * (0.92f + 0.12f * (1 - fabsf(t - 0.4f) * 2.5f));
      cB[i] = { o8(lr * l), o8(lv * l), o8(lb * l), (uint8_t)((diva ? 0.85f : 0.35f) * 255 * expf(-q * q)) };   // lèvre du bas, charnue, avec un reflet
    }
    const int blanc = (int)(255 * eclat);
    const int32_t cx = (int32_t)(ca * 65536), sx = (int32_t)(sa * 65536);
    const int tr = (int)(lr * 0.35f * eclat), tv = (int)(lv * 0.25f * eclat), tb = (int)(lb * 0.28f * eclat);
    for (int y = y0; y <= y1; y++) {
      const float wx = x0 - ox, wy = y - oy;
      int32_t lx = (int32_t)((wx * ca + wy * sa - lx0) * 65536), ly = (int32_t)((-wx * sa + wy * ca) * 65536);
      uint16_t* p = fb + y * L;
      for (int x = x0; x <= x1; x++, lx += cx, ly -= sx) {
        uint32_t i = (uint32_t)(lx >> 15);
        if (i >= (uint32_t)nbCol) continue;
        const Levre& c = u_.lev[i];
        const int Y = ly >> 12;
        if (Y <= c.hautExt || Y >= c.basExt + 112) continue;
        if (Y < c.hautInt + 16) {
          int d = Y - c.hautExt, t = (d * c.iH) >> 10; if (t > 64) t = 64;
          int k = d >= 16 ? 256 : (d < 3 ? 51 : d * 16);                             // bord adouci
          melange(p[x], cH[t].r, cH[t].v, cH[t].b, k, x, y);
        } else if (Y > c.basInt - 16 && Y < c.basExt) {
          int d = Y - c.basInt, t = d > 0 ? (d * c.iB) >> 10 : 0; if (t > 64) t = 64;
          int r = cB[t].r, v = cB[t].v, b = cB[t].b, q = (cB[t].k * c.reflet) >> 8;
          if (q) { r += ((blanc - r) * q) >> 8; v += ((blanc - v) * q) >> 8; b += ((blanc - b) * q) >> 8; }
          d = c.basExt - Y;
          melange(p[x], r, v, b, d >= 16 ? 256 : (d < 3 ? 51 : d * 16), x, y);
        } else if (Y >= c.basExt && c.ombre) {                                       // ombre sous la lèvre
          melange(p[x], 0, 0, 0, ((112 - (Y - c.basExt)) * c.ombre) / 112, x, y);
        }
        // trait entre les lèvres quand la bouche est fermée, et coins plus sombres
        if (!ouverte && Y > c.milieu - 26 && Y < c.milieu + 26) melange(p[x], tr, tv, tb, 256, x, y);
      }
    }
    // fossettes discrètes aux coins
    if (diva) {                                   // un grain de beauté, et un éclat sur la lèvre
      float X, Y; point(0.98f, -30, X, Y); porte.disque(X + 14, Y, 4, { 120, 70, 60 });
      float s = sinf(temps * 0.0021f); if (s > 0.7f) { point(-0.45f, (ouverte ? haut(-0.45f) : ligne(-0.45f)) - eH * 0.5f, X, Y);
        float r = 11 * (s - 0.7f) / 0.3f; porte.capsule(X - r, Y, 0.6f, X + r, Y, 0.6f, { 255, 255, 255 }); porte.capsule(X, Y - r, 0.6f, X, Y + r, 0.6f, { 255, 255, 255 }); porte.disque(X, Y, 2.4f, { 255, 255, 255 }); }
      coucher(porte);
    } else if (styleVisage(im.style).bouche == TB_BARATIN) {
      if (ouverte && f.largeur > 60 && f.dents > 0.3f) dentEnOr(true, f.epaisseur * 0.5f);
      guidon(ouverte, eH);
    } else if (f.fossettes > 0.03f) {
      for (int cote = -1; cote <= 1; cote += 2) {
        float ax, ay; point((float)cote * 1.04f, ligne((float)cote) - 2, ax, ay);
        float o[3] = { pr * 0.7f * eclat, pv * 0.6f * eclat, pb * 0.6f * eclat };
        capsule(ax, ay - 5, ax + cote * 3, ay + 3, 1.6f, o);
      }
    }
  }

  // Le Baratineur parle grand et de travers : un coin de la bouche monte plus que l'autre
  void baratin(bool ouverte) {
    if (f.largeur > 45) f.largeur *= 1.16f;
    f.ouvHaut *= 1.1f; f.ouvBas = fminf(f.ouvBas * 1.15f, 62); f.penche += 9;
    if (f.sourire > 24) f.sourire = 24;                             // les lèvres restent dans l'écran
    if (ouverte && f.largeur > 60) f.dents = fmaxf(f.dents, 0.7f);
  }
  // Barbe de trois jours (des points semés toujours au même endroit), et le pli de chaque joue
  void joues() {
    porte.vider();
    uint32_t a = 0x51F15EED;
    for (int i = 0; i < 110; i++) {
      a ^= a << 13; a ^= a >> 17; a ^= a << 5;
      const float x = 6 + (a & 1023) * (L - 12) / 1023.0f, y = 4 + ((a >> 10) & 255) * (H - 8) / 255.0f;
      const float lg = 1.5f + ((a >> 18) & 3), k = 0.28f + ((a >> 20) & 7) * 0.04f;
      place(1); porte.capsule(x, y, 0.9f, x + ((a >> 24) & 3) - 1.5f, y + lg, 0.7f, { 92, 58, 40 }, k);
    }
    for (int c = -1; c <= 1; c += 2) {
      float X, Y; point(c * 1.2f, ligne((float)c), X, Y);
      place(2); porte.capsule(X - c * 5, Y - 30, 1.2f, X + c * 5, Y - 4, 2.4f, { 140, 92, 62 }, 0.7f);
      porte.capsule(X + c * 5, Y - 4, 2.4f, X + c * 1, Y + 22, 1.0f, { 140, 92, 62 }, 0.7f);
    }
    coucher(porte); porte.vider();
  }

  // Moustache en guidon, cirée : deux pointes qui remontent en boucle et frétillent quand il parle
  void guidon(bool ouverte, float eH) {
    porte.vider();
    const float ouv = ouverte ? fminf(1, (f.ouvHaut + f.ouvBas) / 50) : 0;
    const float y0 = (ouverte ? haut(0) : ligne(0)) - eH - 9;
    for (int passe = 0; passe < 3; passe++) for (int c = -1; c <= 1; c += 2) {
      const float fretille = ouv * 5 * sinf(temps * 0.019f + c);
      float ax = 0, ay = 0, ar = 0;
      for (int i = 0; i <= 18; i++) {
        const float t = i < 6 ? i * 0.62f / 6 : 0.62f + (i - 6) * 0.38f / 12, b = t < 0.62f ? 0 : (t - 0.62f) / 0.38f;       // b : la pointe qui s'enroule
        const float R = 13;
        const float u = b > 0 ? 66 + R * cosf(1.5708f - b * 4.4f) : 4 + t / 0.62f * 62;
        const float y = b > 0 ? y0 - 4 + R * sinf(1.5708f - b * 4.4f) : y0 + 9 * sinf(t / 0.62f * 1.5708f);
        const float k = t * t * fretille, r = 9.5f * (1 - t) * (0.6f + 0.4f * sinf(t * 3.1416f)) + 2.2f;
        const float X = ox + c * u * ca - (y - k) * sa, Y = oy + c * u * sa + (y - k) * ca;
        if (i) {
          place(1);
          if (passe == 0) porte.capsule(ax, ay + 2.5f, ar + 1.5f, X, Y + 2.5f, r + 1.5f, { 70, 34, 24 }, 0.35f);       // l'ombre sur la peau
          else if (passe == 1) porte.capsule(ax, ay, ar, X, Y, r, { 48, 26, 20 });
          else if (i > 1 && i < 9) porte.capsule(ax, ay - ar * 0.4f, 1.1f, X, Y - r * 0.4f, 1.1f, { 150, 96, 64 }, 0.9f);
        }
        ax = X; ay = Y; ar = r;
      }
    }
    coucher(porte); porte.vider();
  }

  void langueTiree(float k, bool ouverte) {
    float lang[3] = { 245 * eclat, 85 * eclat, 115 * eclat };
    float sombre[3] = { 185 * eclat, 45 * eclat, 75 * eclat };
    float rx = fmaxf(14, f.largeur * 0.3f), lg = 30 * k;
    float y0 = ouverte ? bas(0) : ligne(0);
    // bout arrondi : une suite de disques qui s'arrondissent vers le bout
    for (int i = 0; i <= 10; i++) {
      float t = i / 10.0f;
      float r = rx * (0.75f + 0.25f * racine(fmaxf(0, 1 - (t - 0.5f) * (t - 0.5f) * 4)));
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
      TracePerso trace(persos.prendre(p.r), t, p.v, p.b);
      float m = t * PERSO_MARGE * (p.b ? 1.42f : 1);
      int x0 = (int)(p.x - m) - 1, x1 = (int)(p.x + m) + 1, y0 = (int)(p.y - m) - 1, y1 = (int)(p.y + m) + 1;
      if (x0 < 0) x0 = 0; if (y0 < Y0) y0 = Y0; if (x1 > L - 1) x1 = L - 1; if (y1 > Y1) y1 = Y1;
      for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        uint8_t r, v, b;
        int n = trace.point(x - p.x, y - p.y, r, v, b);
        if (!n) continue;
        float c[3] = { r * eclat, v * eclat, b * eclat };
        poser(x, y, c, p.eclat * n * 0.25f);
      }
      return;
    }
    float c[3] = { p.r * eclat, p.v * eclat, p.b * eclat };
    const float fondu = p.eclat > 1 ? 1 : p.eclat;
    float m = (p.type == PB_Z || p.type == PB_GOUTTE || p.type == PB_NOTE) ? 2.1f : 1.1f;
    int x0 = (int)(p.x - t * 1.3f) - 1, x1 = (int)(p.x + t * 1.3f) + 1;
    int y0 = (int)(p.y - t * m) - 1, y1 = (int)(p.y + t * m) + 1;
    if (x0 < 0) x0 = 0; if (y0 < Y0) y0 = Y0; if (x1 > L - 1) x1 = L - 1; if (y1 > Y1) y1 = Y1;
    const float ep = t * 0.18f + 1.5f;
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
      float dx = x - p.x, dy = y - p.y, k;
      if (p.type == PB_ROND || p.type == PB_ANNEAU) {
        float d2 = dx * dx + dy * dy;
        if (d2 >= (t + 0.5f) * (t + 0.5f)) continue;
        float d = racine(d2);
        k = t + 0.5f - d;
        if (p.type == PB_ANNEAU) k = fminf(k, d - (t - ep) + 0.5f);
        if (k > 1) k = 1;
      } else k = 0.25f * (dansParticule(p.type, dx - 0.25f, dy - 0.25f, t) + dansParticule(p.type, dx + 0.25f, dy - 0.25f, t) +
                          dansParticule(p.type, dx - 0.25f, dy + 0.25f, t) + dansParticule(p.type, dx + 0.25f, dy + 0.25f, t));
      if (k > 0) poser(x, y, c, k * fondu);
    }
  }

  static bool dansParticule(uint8_t type, float dx, float dy, float t) {
    switch (type) {
      case PB_COEUR: { float X = dx / t * 1.2f, Y = -dy / t * 1.2f + 0.25f;
                       float a = X * X + Y * Y - 1; return a * a * a - X * X * Y * Y * Y < 0; }
      case PB_ETINCELLE: return racine(fabsf(dx) / t) + racine(fabsf(dy) / t) < 1;
      case PB_GOUTTE: if (dy >= 0) return dx * dx + dy * dy < t * t;
                      return dy > -2 * t && fabsf(dx) < t * (1 + dy / (2 * t));
      case PB_Z: { float ep = t * 0.24f;
                   if (fabsf(dx) > t || fabsf(dy) > t) return false;
                   return fabsf(dy + t * 0.85f) < ep || fabsf(dy - t * 0.85f) < ep || fabsf(dx + dy) < ep * 1.3f; }
      case PB_NOTE: { // croche : tête ronde penchée + hampe + crochet
                      float hx = dx + t * 0.35f, hy = dy - t * 0.9f;
                      float a = (hx * 0.8f + hy * 0.6f) / (t * 0.62f), b = (-hx * 0.6f + hy * 0.8f) / (t * 0.45f);
                      if (a * a + b * b < 1) return true;
                      if (dx > t * 0.05f && dx < t * 0.3f && dy > -t * 1.6f && dy < t * 0.9f) return true;
                      return dy > -t * 1.6f && dy < -t * 1.2f && dx > t * 0.05f && dx < t * 0.05f + (dy + t * 1.6f) * 1.6f + t * 0.4f; }
      default: return false;
    }
  }

  // ------------------------------------------------------------------
  //  Les bouches de la révision 11 (24 déc.)
  // ------------------------------------------------------------------
  // Pirate : barbe de trois jours...
  void barbe() {
    uint32_t h = 0x51F15E;
    float poil[3] = { 118 * eclat, 104 * eclat, 96 * eclat };
    for (int i = 0; i < 90; i++) {
      h ^= h << 13; h ^= h >> 17; h ^= h << 5;
      float x = 14 + (h % 292), y = 92 + ((h >> 10) % 74), dx = (x - 160) / 150;
      if (y < 100 + 34 * (1 - dx * dx) * 0.6f && fabsf(dx) < 0.8f && (h >> 20) % 3) continue;
      capsule(x, y, x + 0.8f, y + 3.2f, 0.7f, poil);
    }
  }
  // ... et une dent en or qui brille
  void dentEnOr(bool ouverte, float e) {
    float u = f.largeur < 45 ? 0.2f : 0.34f, X, Y;
    point(u, (ouverte ? haut(u) : ligne(u)) + e * 0.5f + 9, X, Y);
    porte.boite(X, Y, 10.5f, 12, 4, 0, { 60, 36, 0 });
    porte.boite(X, Y - 1, 9, 11, 3.5f, 0, { 255, 226, 110 }); porte.versLeBas({ 206, 136, 20 });
    porte.capsule(X - 4, Y - 6, 1.6f, X - 4, Y + 1, 1.2f, { 255, 255, 230 }, 0.9f);
    float s = fmodf(temps, 3100) / 420;
    if (s < 1) { float r = 17 * sinf(s * 3.1416f);
      for (int i = 0; i < 4; i++) { float a = i * 1.5708f + s; porte.capsule(X + 5, Y - 7, 2.2f, X + 5 + cosf(a) * r, Y - 7 + sinf(a) * r, 0.4f, { 255, 255, 245 }); } }
    coucher(porte);
  }
  // Premier de la classe : des bagues sur les dents du haut
  void bagues() {
    float ouv = f.ouvHaut + f.ouvBas, larg = f.largeur > 60 ? 21 : 13;
    float y0 = f.epaisseur * 0.5f + 3 + f.dents * fminf(ouv * 0.42f, 24.0f) * 0.45f;
    float ax = 0, ay = 0; bool debut = true;
    int n = (int)(f.largeur * 0.8f / larg);
    for (int i = -n; i <= n; i++) {                       // le fil
      float u = i * larg / f.largeur, X, Y; point(u, haut(u) + y0, X, Y);
      if (!debut) porte.capsule(ax, ay, 1.1f, X, Y, 1.1f, { 150, 164, 184 });
      ax = X; ay = Y; debut = false;
    }
    for (int i = -n; i <= n; i++) {
      float u = i * larg / f.largeur, X, Y; point(u, haut(u) + y0, X, Y);
      porte.boite(X, Y, 5.6f, 4.8f, 1.4f, 0, { 236, 242, 250 }); porte.versLeBas({ 128, 142, 166 });
      static const CoulVec K[4] = { { 80, 200, 255 }, { 255, 110, 160 }, { 140, 230, 110 }, { 255, 206, 80 } };
      porte.disque(X, Y, 1.7f, K[(i + 40) & 3]);
    }
    coucher(porte);
    porte.vider();
  }

  // Bébé : la tétine qu'il suçote. Renvoie false quand elle est tombée (il crie, il rit).
  float chute = 0;
  bool tetine(const float* c) {
    float ouv = f.ouvHaut + f.ouvBas, cible = ouv > 30 ? 1 : 0;
    chute += (cible - chute) * 0.16f;
    if (chute > 0.12f) return false;
    dessinerTetine(c, 0);

    return true;
  }
  void tetineTombee(const float* c) { if (chute < 0.97f) dessinerTetine(c, chute * chute * 190); }
  void dessinerTetine(const float* c, float tombe) {
    float suce = sinf(temps * 0.0085f), pause = sinf(temps * 0.0011f) > -0.3f ? 1 : 0.15f;
    float s = 1 - 0.045f * suce * pause, x = ox * 0.6f + 64, y = 76 + 2.5f * suce * pause + tombe;
    float e = 1 / fmaxf(eclat, 0.05f);
    CoulVec k = coulVec(c[0] * e, c[1] * e, c[2] * e), blanc = { 255, 255, 255 };
    CoulVec haut = melangeVec(k, blanc, 0.45f), bas = melangeVec(k, { 0, 0, 20 }, 0.25f);
    porte.ovale(x, y, 80 * s, 48 * s, 0, melangeVec(bas, { 0, 0, 0 }, 0.5f));
    porte.ovale(x, y - 1, 76 * s, 44 * s, 0, haut); porte.versLeBas(bas);
    for (int i = -1; i <= 1; i += 2) { porte.ovale(x + i * 48 * s, y, 10, 13, 0, melangeVec(bas, { 0, 0, 0 }, 0.45f)); }
    porte.ovale(x - 22, y - 28 * s, 26, 6, -0.12f, blanc, 0.6f);
    porte.anneau(x, y + 40, 25, 9, melangeVec(k, blanc, 0.7f));                                       // l'anneau pend et se balance
    porte.disque(x, y + 3, 25, bas);
    porte.disque(x, y, 23, melangeVec(k, blanc, 0.62f)); porte.versLeBas(k);
    coeur(x, y);
    coucher(porte);
    porte.vider();
  }
  void coeur(float x, float y) {
    CoulVec r = { 255, 84, 120 };
    porte.disque(x - 5, y - 3, 6, r); porte.disque(x + 5, y - 3, 6, r); porte.capsule(x, y + 1, 7, x, y + 9, 1.5f, r);
  }

  float bx_[40], by_[40];             // points de trace()

  // Canard : un bec qui s'ouvre vraiment
  void bec(const ImageBouche& im, bool ouverte, float R, float V, float B) {
    (void)ouverte; (void)R; (void)V; (void)B;
    float k = fminf(1.15f, fmaxf(0.62f, f.largeur / 92)) * (1 - 0.3f * im.bisou);
    float ouv = fminf(62, (f.ouvHaut + f.ouvBas) * 1.0f), l = 104 * k, x = 160 + (ox - 160) * 0.8f, y = 66 + im.angle * 20 - ouv * 0.20f;
    float sour = f.sourire * 0.45f;
    CoulVec haut = { 255, 176, 40 }, basH = { 246, 124, 16 }, contourC = { 150, 66, 10 };
    // le bec du bas (il descend), puis l'intérieur, puis le bec du haut
    float yb = y + 26 + ouv;
    porte.ovale(x, yb, l * 0.80f, 23, 0, contourC);
    porte.ovale(x, yb - 1, l * 0.80f - 4, 19, 0, { 240, 128, 24 }); porte.versLeBas({ 204, 88, 10 });
    if (ouv > 3) {
      porte.boite(x, y + 14 + ouv * 0.5f, l * 0.72f, ouv * 0.5f + 10, 16, 0, { 104, 22, 30 }); porte.versLeBas({ 60, 8, 20 });
      if (f.langue > 0.05f || ouv > 24) { porte.ovale(x, yb - 8, l * 0.42f, 6 + ouv * 0.18f, 0, { 250, 110, 130 }); }
    }
    if (im.langueSortie > 0.02f) porte.capsule(x, yb, 15, x, yb + 26 * im.langueSortie, 13, { 250, 100, 125 });
    for (int passe = 0; passe < 2; passe++) for (int i = -1; i <= 1; i += 2) {
      float e = passe ? 0 : 4;
      CoulVec c = passe ? basH : contourC;
      porte.capsule(x, y + 4, 25 + e, x + i * l * 0.86f, y + 14 - sour, 11 + e, c);
    }
    porte.ovale(x, y - 1, l * 0.62f, 27, 0, haut); porte.versLeBas(basH);
    porte.ovale(x, y - 14, l * 0.40f, 7, 0, { 255, 226, 140 }, 0.7f);
    for (int i = -1; i <= 1; i += 2) porte.ovale(x + i * 17, y - 5, 4.5f, 7, i * 0.35f, { 140, 60, 10 });
    coucher(porte);
  }

  // Lapin : nez rose, moustaches et deux grandes dents
  void museau(const ImageBouche& im, bool ouverte, float R, float V, float B) {
    (void)R; (void)V; (void)B;
    float ouv = fminf(60, f.ouvHaut + f.ouvBas), x = 160 + (ox - 160) * 0.8f, y = 56 + (im.y - H * 0.5f) * 0.5f;
    float nif = 2.2f * sinf(temps * 0.021f) * (sinf(temps * 0.0017f) > 0 ? 1 : 0);                      // il renifle
    CoulVec trait_ = { 106, 82, 98 }, blanc = { 255, 252, 250 };
    float l = 40 * fminf(1.4f, fmaxf(0.7f, f.largeur / 80)), s = f.sourire * 0.5f;
    if (ouverte || ouv > 2.5f) {
      porte.ovale(x, y + 34 + ouv * 0.42f, l * 0.80f, 8 + ouv * 0.62f, 0, trait_);
      porte.ovale(x, y + 34 + ouv * 0.42f, l * 0.80f - 4, 4 + ouv * 0.62f, 0, { 112, 24, 48 });
      if (ouv > 14) porte.ovale(x, y + 36 + ouv * 0.80f, l * 0.46f, ouv * 0.2f, 0, { 250, 110, 140 });
    }
    if (im.langueSortie > 0.02f) porte.capsule(x, y + 40, 13, x, y + 46 + 34 * im.langueSortie, 12, { 250, 104, 134 });
    // les deux dents
    for (int i = -1; i <= 1; i += 2) {
      porte.boite(x + i * 10.5f, y + 47, 11.5f, 19, 5, 0, trait_);
      porte.boite(x + i * 10.5f, y + 46, 9.2f, 17.5f, 4, 0, blanc); porte.versLeBas({ 214, 212, 226 });
    }
    // les deux joues rondes par-dessus, et la ligne des babines
    for (int i = -1; i <= 1; i += 2) {
      porte.ovale(x + i * l * 0.66f, y + 21, l * 0.78f, 21, 0, { 246, 238, 244 }); porte.versLeBas({ 224, 210, 220 });
      float ax = x, ay = y + 26;
      for (int j = 1; j <= 7; j++) { float t = j / 7.0f, X = x + i * l * 1.35f * t, Y = y + 26 + 17 * sinf(t * 2.6f) - s * t * t * 1.2f;
        porte.capsule(ax, ay, 2.8f, X, Y, 2.8f - t, trait_); ax = X; ay = Y; }
      for (int j = 0; j < 3; j++) {                                                                      // moustaches
        float a = (j - 1) * 0.24f + 0.03f * sinf(temps * 0.004f + j + i) + nif * 0.02f;
        porte.capsule(x + i * (l + 6), y + 16 + j * 8, 1.9f, x + i * (l + 6 + 92 * cosf(a)), y + 16 + j * 8 + 92 * sinf(a) - 6, 0.6f, blanc);
        porte.disque(x + i * (l * 0.72f + j * 5 - 6), y + 13 + j * 7, 1.7f, { 150, 126, 142 });
      }
    }
    porte.capsule(x, y + 8, 2.6f, x, y + 27, 2.6f, trait_);
    porte.capsule(x - 11, y - 5 + nif, 9, x + 11, y - 5 + nif, 9, { 255, 128, 160 });
    porte.capsule(x, y - 2 + nif, 10, x, y + 8 + nif, 5, { 244, 104, 142 });
    porte.capsule(x - 9, y - 9 + nif, 2.5f, x + 2, y - 10 + nif, 2.5f, { 255, 214, 226 }, 0.9f);
    coucher(porte);
  }

  // Le tracé de la bouche en n + 1 points régulièrement espacés
  int trace(bool ouverte, float pas) {
    int m = 0; const int NS = 36; float tx[80], ty[80];
    if (ouverte) {
      for (int i = 0; i <= NS; i++) { float u = -1 + 2.0f * i / NS; point(u, haut(u), tx[m], ty[m]); m++; }
      for (int i = NS - 1; i >= 0; i--) { float u = -1 + 2.0f * i / NS; point(u, bas(u), tx[m], ty[m]); m++; }
    } else for (int i = 0; i <= NS; i++) { float u = -1 + 2.0f * i / NS; point(u, ligne(u), tx[m], ty[m]); m++; }
    float total = 0;
    for (int i = 0; i + 1 < m; i++) total += racine((tx[i+1]-tx[i])*(tx[i+1]-tx[i]) + (ty[i+1]-ty[i])*(ty[i+1]-ty[i]));
    int n = (int)(total / pas + 0.5f); if (n < 3) n = 3; if (n > 24) n = 24;
    float reste = 0, p = total / n; int k = 0;
    for (int i = 0; i + 1 < m && k <= n; i++) {
      float dx = tx[i+1] - tx[i], dy = ty[i+1] - ty[i], l = racine(dx * dx + dy * dy);
      while (reste <= l + 0.01f && k <= n) { float t = l > 0 ? reste / l : 0; bx_[k] = tx[i] + dx * t; by_[k] = ty[i] + dy * t; k++; reste += p; }
      reste -= l;
    }
    if (ouverte && k > n) k = n;          // le tour est fermé : le dernier point est le premier
    return k;
  }

  // Bonhomme de neige : une bouche en charbon, et le bout de la carotte
  void charbon(const ImageBouche& im, bool ouverte, float R, float V, float B) {
    (void)R; (void)V; (void)B;
    if (ouverte && f.ouvHaut + f.ouvBas > 10) {
      int n = trace(true, 12);
      float mx = 0, my = 0; for (int i = 0; i < n; i++) { mx += bx_[i]; my += by_[i]; }
      if (n) porte.ovale(mx / n, my / n, f.largeur * 0.86f, (f.ouvHaut + f.ouvBas) * 0.44f, 0, { 126, 150, 190 }, 0.55f);
    }
    int n = trace(ouverte, 26);
    for (int i = 0; i < n; i++) {
      uint32_t h = (i + 1) * 2654435761u;
      float r = 9.5f + ((h >> 8) & 3), a = ((h >> 12) & 15) * 0.4f, x = bx_[i], y = by_[i] + 4;
      porte.ovale(x + 2, y + 4, r + 2, r * 0.9f, a, { 150, 172, 206 }, 0.8f);                  // creux dans la neige
      porte.ovale(x, y, r + 1.5f, r, a, { 30, 31, 40 });
      porte.ovale(x - 2.5f, y - 3, r * 0.5f, r * 0.32f, a, { 98, 102, 122 }, 0.9f);
      porte.disque(x - 3.5f, y - 4, 1.6f, { 220, 226, 240 }, 0.9f);
      place(6);
    }
    if (im.langueSortie > 0.02f) { float X, Y; point(0, ouverte ? bas(0) : ligne(0), X, Y); porte.capsule(X, Y, 15, X, Y + 30 * im.langueSortie, 13, { 250, 104, 134 }); }
    float bat = 1.5f * sinf(temps * 0.002f);
    porte.capsule(150, -10, 25, 214 + bat, 31 + bat, 4.5f, { 206, 84, 10 });
    porte.capsule(149, -12, 23, 212 + bat, 28 + bat, 3.5f, { 255, 150, 44 }); porte.versLeBas({ 250, 112, 20 });
    for (int i = 0; i < 3; i++) porte.capsule(158 + i * 15, 6 + i * 8, 1.4f, 166 + i * 13, -1 + i * 8, 1.0f, { 200, 84, 12 });
    coucher(porte);
  }

  // Boules de Noël : une guirlande électrique qui clignote et suit la voix
  void guirlande(const ImageBouche& im, bool ouverte, float R, float V, float B) {
    static const CoulVec K[5] = { { 255, 70, 70 }, { 255, 196, 50 }, { 80, 220, 110 }, { 80, 170, 255 }, { 240, 110, 230 } };
    if (ouverte) interieur(im, R, V, B);
    int n = trace(ouverte, 7.6f);
    for (int i = 0; i + 1 < n; i++) porte.capsule(bx_[i], by_[i], 3.4f, bx_[i + 1], by_[i + 1], 3.4f, { 26, 92, 50 });
    if (ouverte && n > 2) porte.capsule(bx_[n - 1], by_[n - 1], 3.4f, bx_[0], by_[0], 3.4f, { 26, 92, 50 });
    coucher(porte); porte.vider();
    if (im.langueSortie > 0.02f) langueTiree(im.langueSortie, ouverte);
    n = trace(ouverte, 24);
    int tour = (int)(temps / 330);
    for (int i = 0; i < n; i++) {
      CoulVec k = K[i % 5];
      bool on = ouverte || (i + tour) % 3 != 0;
      float x = bx_[i], y = by_[i] + 7;
      if (on) { porte.disque(x, y + 3, 19, k, 0.16f); porte.disque(x, y + 3, 14, k, 0.22f); }
      porte.boite(x, y - 7, 4, 4, 1, 0, { 44, 110, 64 });
      CoulVec c = on ? k : melangeVec(k, { 0, 0, 0 }, 0.68f);
      porte.capsule(x, y, 7.5f, x, y + 8, 3.5f, c);
      if (on) porte.disque(x - 2, y - 1, 2.6f, { 255, 255, 255 }, 0.85f);
      place(8);
    }
    coucher(porte);
  }

  void glitcher(float force, uint32_t graine) {
    uint16_t tmp[BOUCHE_L];
    for (int y = Y0; y <= Y1; y++) {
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
