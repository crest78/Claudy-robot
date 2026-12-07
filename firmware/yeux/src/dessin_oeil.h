// =====================================================================
//  dessin_oeil.h — dessin de l'œil, bande par bande (aucune dépendance
//  Arduino : le même code sert aussi à fabriquer les aperçus sur PC)
//
//  Plutôt que de dessiner l'image entière en mémoire (466 x 466 x 2 octets
//  = 434 Ko), on calcule une bande de quelques lignes à la fois et on
//  l'envoie aussitôt à l'écran.
//
//  Couches, de l'arrière vers l'avant :
//    1. l'iris (rond, cœur, étoile, spirale, flocon...) avec pupille et reflets
//    2. les paupières noires qui le recoupent
//    3. les particules (larmes, Zzz, flocons de neige, cœurs, bulles...)
// =====================================================================
#pragma once
#include <stdint.h>
#include <string.h>
#include <math.h>
#include "humeurs.h"
#include "styles_visage.h"

#ifndef ECRAN_TAILLE
#define ECRAN_TAILLE 466
#endif

// Formes possibles de l'iris
enum ModeIris : uint8_t {
  IRIS_ROND = 0,   // l'œil normal
  IRIS_COEUR,      // amoureux
  IRIS_ETOILE,     // ébloui
  IRIS_SPIRALE,    // pompette, tournis
  IRIS_FLOCON,     // hiver, Noël
  IRIS_FENTE,      // pupille fendue (Halloween)
};

// Petits objets dessinés par-dessus l'œil
enum TypeParticule : uint8_t {
  P_ROND = 0,      // flocon, bulle, fumée, étincelle de feu d'artifice
  P_COEUR,
  P_ETINCELLE,     // étoile à 4 branches
  P_GOUTTE,        // larme
  P_Z,             // lettre Z du sommeil
  P_ANNEAU,        // cercle creux (écoute)
};

struct Particule {
  bool actif;
  uint8_t type;
  float x, y;        // position écran (pixels)
  float vx, vy;      // vitesse (pixels / s)
  float taille;      // rayon (pixels)
  float vie, vieMax; // ms restantes / au départ
  uint8_t r, v, b;
  float eclat;       // 0..1, calculé à chaque image (fondu)
};

// Tout ce qu'il faut pour dessiner une image
struct ImageOeil {
  FormeOeil forme;        // humeur en cours (déjà mélangée pendant les transitions)
  float regardX, regardY; // décalage de l'iris en pixels
  float fermeture;        // 0 = ouvert, 1 = paupières fermées
  float respiration;      // petit +- sur la pupille (pixels)
  int   cote;             // 0 = œil gauche de Claudy, 1 = droit
  bool  retourne;         // image tournée de 180°
  // Effets des animations
  uint8_t modeIris;       // ModeIris
  float rotation;         // rotation de la forme de l'iris (radians)
  float echelle;          // taille de la forme (1 = normale), pour faire battre un cœur
  bool  arcEnCiel;        // couleurs de l'iris qui tournent
  float phase;            // avance des couleurs / de la spirale
  float couleur2[3];      // 2e couleur (bandes de la spirale, fond du flocon)
  float glitch;           // 0..1 : lignes décalées façon écran qui bugue
  uint32_t graine;        // hasard du glitch
  const Particule* particules;
  int nbParticules;
  uint8_t style;          // style du visage (styles_visage.h)
};

inline void imageParDefaut(ImageOeil& im) {
  memset(&im, 0, sizeof(im));
  im.echelle = 1;
}

static inline uint16_t rgb565(float r, float v, float b) {
  int R = r < 0 ? 0 : (r > 255 ? 255 : (int)r);
  int V = v < 0 ? 0 : (v > 255 ? 255 : (int)v);
  int B = b < 0 ? 0 : (b > 255 ? 255 : (int)b);
  return (uint16_t)(((R & 0xF8) << 8) | ((V & 0xFC) << 3) | (B >> 3));
}

static inline uint16_t assombrir565(uint16_t k, int num, int den) {
  int r5 = (k >> 11) & 31, g6 = (k >> 5) & 63, b5 = k & 31;
  return (uint16_t)(((r5 * num / den) << 11) | ((g6 * num / den) << 5) | (b5 * num / den));
}

// atan2 rapide (erreur < 0,01 rad), résultat -pi..pi
static inline float atan2Rapide(float y, float x) {
  float ax = fabsf(x), ay = fabsf(y);
  float mx = ax > ay ? ax : ay, mn = ax > ay ? ay : ax;
  if (mx < 1e-6f) return 0;
  float a = mn / mx, s = a * a;
  float r = ((-0.0464964749f * s + 0.15931422f) * s - 0.327622764f) * s * a + a;
  if (ay > ax) r = 1.57079637f - r;
  if (x < 0) r = 3.14159265f - r;
  if (y < 0) r = -r;
  return r;
}

static inline void teinte(float h, float& r, float& v, float& b) {   // h en tours (0..1)
  h -= floorf(h);
  float x = h * 6;
  int i = (int)x; float f = x - i;
  float q = 1 - f;
  switch (i % 6) {
    case 0: r = 1; v = f; b = 0; break;
    case 1: r = q; v = 1; b = 0; break;
    case 2: r = 0; v = 1; b = f; break;
    case 3: r = 0; v = q; b = 1; break;
    case 4: r = f; v = 0; b = 1; break;
    default: r = 1; v = 0; b = q; break;
  }
}

class DessinOeil {
public:
  static const int N = ECRAN_TAILLE;

  // À appeler une fois par image, avant les bandes
  void preparer(const ImageOeil& im) {
    const FormeOeil& f = im.forme;
    const float c = N / 2.0f;
    const StyleVisage& st = styleVisage(im.style);
    mode = im.modeIris;
    bool classique = (mode == IRIS_ROND || mode == IRIS_FENTE);
    formeY = classique ? st.forme : YEUX_ROND;   // cœur, étoile... restent dans un disque
    pupille = st.pupille;
    schema = classique ? st.schema : SCH_NORMAL;
    filtre = st.filtre;
    avecReflets = st.reflets;
    cx = c + im.regardX;
    cy = c + im.regardY;
    rI = f.rayonIris;
    if (formeY == YEUX_CARRE) rI *= 0.9f;
    float rP = f.rayonPupille + im.respiration;
    if (classique) rP *= st.taillePupille;
    if (rP < 4) rP = 4;
    if (rP > rI - 30) rP = rI - 30;
    rPup = rP;
    rI2 = (int32_t)(rI * rI);
    float epBord = schema == SCH_CREUX ? 22 : (schema == SCH_CARTOON ? 9 : 16);
    float rInt = schema == SCH_CARTOON ? rP + (rI - rP) * 0.5f : rP + 22;
    tI = seuil(rI); tAnneau = seuil(rI - epBord); tInt = seuil(rInt); tP = seuil(rP); tPin = seuil(rP * 0.55f);
    switch (formeY) {
      case YEUX_LOSANGE: yExt = rI * 1.25f; break;
      default: yExt = rI; break;
    }
    // Reflets : fixes par rapport à la lumière (en haut à gauche de l'iris)
    r1x = cx - rI * 0.36f; r1y = cy - rI * 0.38f; r1 = rI * 0.17f;
    r2x = cx + rI * 0.30f; r2y = cy + rI * 0.27f; r2 = rI * 0.075f;
    r12 = (int32_t)(r1 * r1); r22 = (int32_t)(r2 * r2);
    cosR = cosf(-im.rotation); sinR = sinf(-im.rotation);
    echelle = im.echelle > 0.1f ? im.echelle : 1;
    phase = im.phase;
    arcEnCiel = im.arcEnCiel || (st.palette == PAL_ARC && schema == SCH_NORMAL);
    glitch = im.glitch; graine = im.graine;

    // Couleurs (et leur version dans l'ombre de la paupière)
    float R = f.r, V = f.v, B = f.b;
    if (!im.arcEnCiel) couleurStyle(st.palette, R, V, B);
    uint16_t clair = rgb565(R + (255 - R) * 0.35f, V + (255 - V) * 0.35f, B + (255 - B) * 0.35f);
    coul[0] = rgb565(R * 0.42f, V * 0.42f, B * 0.42f);                     // anneau extérieur
    coul[1] = rgb565(R, V, B);                                              // iris
    coul[2] = clair;                                                        // couronne claire
    coul[3] = rgb565(R * 0.06f + 4, V * 0.06f + 4, B * 0.06f + 8);         // pupille
    coul[4] = rgb565(255, 255, 255);                                        // reflets
    switch (schema) {
      case SCH_CARTOON:   // blanc de l'œil, iris coloré, pupille noire
        coul[1] = rgb565(236, 236, 228); coul[2] = rgb565(R, V, B); coul[3] = rgb565(8, 8, 14); break;
      case SCH_CREUX:     // seuls le bord et la pupille brillent
        coul[0] = rgb565(R, V, B); coul[1] = 0; coul[2] = 0; coul[3] = clair; break;
      case SCH_PLEIN:     // disque uni, cœur plus clair
        coul[3] = clair; break;
      case SCH_INVERSE:   // éclipse
        coul[0] = clair; coul[1] = rgb565(R * 0.16f, V * 0.16f, B * 0.16f);
        coul[2] = rgb565(R * 0.38f, V * 0.38f, B * 0.38f); coul[3] = clair; break;
      default: break;
    }
    coul[5] = rgb565(im.couleur2[0], im.couleur2[1], im.couleur2[2]);      // 2e couleur
    for (int i = 0; i < 6; i++) ombre[i] = assombrir565(coul[i], 2, 5);
    if (arcEnCiel) {
      for (int i = 0; i < 64; i++) {
        float r, v, b;
        teinte(i / 64.0f + phase, r, v, b);
        arc[i] = rgb565(40 + r * 215, 40 + v * 215, 40 + b * 215);
        arcOmbre[i] = assombrir565(arc[i], 2, 5);
      }
    }

    // Paupières : un bord haut et un bord bas par colonne
    // Elles suivent un peu le regard vertical (comme de vraies paupières)
    float suitH = im.regardY * (im.regardY > 0 ? 0.55f : 0.35f);
    float suitB = im.regardY * 0.30f;
    for (int x = 0; x < N; x++) {
      float u = (x - c) / 150.0f;
      if (im.cote == 0) u = -u;           // œil gauche : le nez est vers la gauche de l'écran
      if (u > 1.7f) u = 1.7f;
      if (u < -1.7f) u = -1.7f;
      float h = c + f.haut + f.pente * u + f.courbe * u * u + suitH;
      float b = c + f.bas - f.courbeBas * u * u + suitB;
      if (b < h) b = h;
      // Clignement : les deux paupières se rejoignent (un peu plus bas que le milieu)
      float m = h + (b - h) * 0.62f;
      float fe = im.fermeture < 0 ? 0 : (im.fermeture > 1 ? 1 : im.fermeture);
      h += (m - h) * fe;
      b -= (b - m) * fe;
      haut[x] = (int16_t)floorf(h);
      bas[x] = (int16_t)ceilf(b);
      if (fe >= 0.999f) bas[x] = haut[x];
    }
    retourne = im.retourne;

    // Particules visibles : boîte englobante et couleur
    nbP = 0;
    for (int i = 0; i < im.nbParticules && nbP < MAX_P; i++) {
      const Particule& p = im.particules[i];
      if (!p.actif || p.eclat <= 0.02f) continue;
      PartDessin& d = pd[nbP++];
      d.type = p.type; d.x = p.x; d.y = p.y; d.t = p.taille;
      float m = (p.type == P_Z || p.type == P_GOUTTE) ? 2.1f : 1.05f;
      d.y0 = (int)(p.y - p.taille * m) - 1; d.y1 = (int)(p.y + p.taille * m) + 1;
      d.x0 = (int)(p.x - p.taille * 1.05f) - 1; d.x1 = (int)(p.x + p.taille * 1.05f) + 1;
      d.coul = rgb565(p.r * p.eclat, p.v * p.eclat, p.b * p.eclat);
    }
  }

  // Remplit tampon (largeur N, nbLignes lignes) pour les lignes y0..y0+nbLignes-1.
  // Retourne false si toute la bande est noire.
  bool bande(uint16_t* tampon, int y0, int nbLignes) {
    bool allume = false;
    memset(tampon, 0, (size_t)N * nbLignes * 2);
    for (int l = 0; l < nbLignes; l++) {
      int yEcran = y0 + l;
      uint16_t* ligne = tampon + (size_t)l * N;
      int B = filtre == FIL_PIXEL ? 22 : (filtre == FIL_LED ? 14 : 0);
      int yc = yEcran;
      if (B) { yc = yEcran - yEcran % B + B / 2; if (yc > N - 1) yc = N - 1; }   // une ligne par carré
      int y = retourne ? (N - 1 - yc) : yc;
      bool a = ligneIris(ligne, y);
      if (nbP && ligneParticules(ligne, y)) a = true;
      if (!a) continue;
      allume = true;
      if (B) {
        int yy = yEcran % B;
        float ry = yy - B / 2 + 0.5f, rr = (B / 2 - 1.5f) * (B / 2 - 1.5f);
        for (int x = 0; x < N; x++) {
          int xx = x % B, centre = x - xx + B / 2;
          if (centre > N - 1) centre = N - 1;
          uint16_t k = ligne[centre];
          if (filtre == FIL_PIXEL) { if (xx < 2 || yy < 2) k = 0; }
          else { float rx = xx - B / 2 + 0.5f; if (rx * rx + ry * ry > rr) k = 0; }
          ligne[x] = k;
        }
      } else if (filtre == FIL_CRT) {
        int m = yEcran % 4;
        if (m == 3) memset(ligne, 0, N * 2);
        else if (m == 2) for (int x = 0; x < N; x++) ligne[x] = assombrir565(ligne[x], 3, 5);
      }
    }
    return allume;
  }

private:
  static const int MAX_P = 64;
  struct PartDessin { uint8_t type; float x, y, t; int x0, x1, y0, y1; uint16_t coul; };

  inline void poser(uint16_t* ligne, int x, uint16_t k) {
    ligne[retourne ? (N - 1 - x) : x] = k;
  }

  // Forme des yeux : une "distance" au centre et le seuil pour un rayon r
  inline float mesure(float dx, float dy) const {
    switch (formeY) {
      case YEUX_CARRE:   { float a = dx * dx, b = dy * dy; return a * a + b * b; }
      case YEUX_LOSANGE: return (fabsf(dx) + fabsf(dy)) * 0.8f;
      case YEUX_OVALE:   return dx * dx * 1.69f + dy * dy;
      default:           return dx * dx + dy * dy;
    }
  }
  inline float seuil(float r) const {
    if (r < 0) r = 0;
    switch (formeY) {
      case YEUX_CARRE:   return r * r * r * r;
      case YEUX_LOSANGE: return r;
      default:           return r * r;
    }
  }
  float demiLargeur(float dy) const {
    float ay = fabsf(dy);
    switch (formeY) {
      case YEUX_CARRE:   { float a = rI * rI, b = dy * dy; float v = a * a - b * b; return v > 0 ? sqrtf(sqrtf(v)) : 0; }
      case YEUX_LOSANGE: return rI * 1.25f - ay;
      case YEUX_OVALE:   return sqrtf(fmaxf(0, rI * rI - dy * dy)) / 1.3f;
      default:           return sqrtf(fmaxf(0, rI * rI - dy * dy));
    }
  }

  bool ligneIris(uint16_t* ligne, int y) {
    float dy = y - cy;
    if (fabsf(dy) >= yExt) return false;
    // Glitch : certaines lignes sont décalées sur le côté
    float decal = 0;
    if (glitch > 0) {
      uint32_t h = (uint32_t)(y / 9) * 2654435761u ^ graine;
      h ^= h >> 13; h *= 0x5bd1e995; h ^= h >> 15;
      if ((h & 255) < (uint32_t)(glitch * 110)) decal = ((int)((h >> 8) & 127) - 64) * glitch * 1.6f;
    }
    float cxl = cx + decal;
    float demi = demiLargeur(dy);
    int xa = (int)ceilf(cxl - demi), xb = (int)floorf(cxl + demi);
    if (xa < 0) xa = 0;
    if (xb > N - 1) xb = N - 1;
    int32_t d1y = (int32_t)(y - r1y), d2y = (int32_t)(y - r2y);
    d1y *= d1y; d2y *= d2y;
    bool allume = false;
    for (int x = xa; x <= xb; x++) {
      int hx = haut[x], bx = bas[x];
      if (y < hx || y >= bx) continue;          // caché par une paupière
      float dxf = x - cxl;
      bool dansOmbre = (y - hx < 7) || (bx - y <= 5);
      // Reflets (communs à toutes les formes)
      bool reflet = false;
      if (avecReflets) {
        int32_t e1 = (int32_t)((x - decal - r1x) * (x - decal - r1x)) + d1y;
        int32_t e2 = (int32_t)((x - decal - r2x) * (x - decal - r2x)) + d2y;
        reflet = e1 < r12 || e2 < r22;
      }
      uint16_t k;
      if (mode == IRIS_ROND || mode == IRIS_FENTE) {
        if (reflet) k = dansOmbre ? ombre[4] : coul[4];
        else {
          float d2 = mesure(dxf, dy);
          bool pup;
          if (mode == IRIS_FENTE || pupille == PUP_FENTE) {
            float a = dxf / (rPup * 0.32f), b = dy / (rPup * 1.55f);
            pup = a * a + b * b < 1;
          } else switch (pupille) {
            case PUP_AUCUNE: pup = false; break;
            case PUP_CARREE: pup = fabsf(dxf) < rPup * 0.88f && fabsf(dy) < rPup * 0.88f; break;
            case PUP_CROIX:  pup = (fabsf(dxf) < rPup * 0.22f && fabsf(dy) < rPup * 1.25f) ||
                                   (fabsf(dy) < rPup * 0.22f && fabsf(dxf) < rPup * 1.25f); break;
            case PUP_ANNEAU: pup = d2 < tP && d2 > tPin; break;
            default:         pup = d2 < tP; break;
          }
          int z = pup ? 3 : (d2 < tInt ? 2 : (d2 < tAnneau ? 1 : 0));
          if (arcEnCiel && (z == 1 || z == 2)) {
            int i = (int)((atan2Rapide(dy, dxf) + 3.14159265f) * (64 / 6.2831853f)) & 63;
            k = dansOmbre ? arcOmbre[i] : arc[i];
          } else k = dansOmbre ? ombre[z] : coul[z];
        }
      } else {
        int z = zoneForme(dxf, dy);
        if (z < 0) continue;
        if (z != 5 && z != 3 && reflet) z = 4;
        k = dansOmbre ? ombre[z] : coul[z];
      }
      poser(ligne, x, k);
      allume = true;
    }
    return allume;
  }

  // Formes spéciales : renvoie la couleur (indice) ou -1 si le pixel reste noir
  int zoneForme(float dx, float dy) {
    float nx = dx / rI, ny = dy / rI;
    float rx = nx * cosR - ny * sinR, ry = nx * sinR + ny * cosR;
    switch (mode) {
      case IRIS_COEUR: {
        float s = 1.22f / echelle;
        float X = rx * s, Y = -ry * s + 0.28f;
        float a = X * X + Y * Y - 1;
        if (a * a * a - X * X * Y * Y * Y >= 0) return -1;
        float X2 = X * 1.45f, Y2 = (Y - 0.12f) * 1.45f;     // cœur intérieur plus clair
        float a2 = X2 * X2 + Y2 * Y2 - 1;
        return (a2 * a2 * a2 - X2 * X2 * Y2 * Y2 * Y2 < 0) ? 2 : 1;
      }
      case IRIS_ETOILE: {
        float r = sqrtf(rx * rx + ry * ry) / echelle;
        float th = atan2Rapide(ry, rx);
        float c = fabsf(cosf(2.5f * th + 1.5707963f));
        float bord = 0.42f + 0.56f * c * c;
        if (r >= bord) return -1;
        return r < bord * 0.5f ? 2 : 1;
      }
      case IRIS_SPIRALE: {
        float r = sqrtf(nx * nx + ny * ny);
        if (r < 0.13f) return 3;                       // petit point au centre
        float th = atan2Rapide(ny, nx);
        float v = th * (2 / 6.2831853f) + r * 3.2f - phase;
        v -= floorf(v);
        if (r > 0.93f) return 0;
        return v < 0.5f ? 1 : 5;
      }
      case IRIS_FLOCON: {
        float r = sqrtf(rx * rx + ry * ry);
        if (r > 0.94f) return 0;
        float th = atan2Rapide(ry, rx);
        const float S = 1.0471976f;                    // 60°
        float t6 = th - S * floorf(th / S + 0.5f);     // angle relatif à la branche la plus proche
        float a = r * cosf(t6), b = fabsf(r * sinf(t6));
        bool blanc = (b < 0.065f && r < 0.84f) || r < 0.16f;
        // petites branches en V sur chaque bras
        for (int i = 0; i < 2 && !blanc; i++) {
          float d0 = i ? 0.55f : 0.33f, lg = i ? 0.2f : 0.16f;
          if (a > d0 && a < d0 + lg && fabsf((a - d0) * 0.8f - b) < 0.05f) blanc = true;
        }
        if (fabsf(r - 0.86f) < 0.045f && b < 0.06f) blanc = true;   // bouts ronds
        return blanc ? 4 : 5;
      }
      default: return 1;
    }
  }

  bool ligneParticules(uint16_t* ligne, int y) {
    bool allume = false;
    for (int i = 0; i < nbP; i++) {
      const PartDessin& p = pd[i];
      if (y < p.y0 || y > p.y1) continue;
      float dy = y - p.y, t = p.t;
      int xa = p.x0 < 0 ? 0 : p.x0, xb = p.x1 > N - 1 ? N - 1 : p.x1;
      for (int x = xa; x <= xb; x++) {
        float dx = x - p.x;
        bool dedans = false;
        switch (p.type) {
          case P_ROND: dedans = dx * dx + dy * dy < t * t; break;
          case P_ANNEAU: { float d = dx * dx + dy * dy; float e = t * 0.12f + 2;
                           dedans = d < t * t && d > (t - e) * (t - e); break; }
          case P_COEUR: { float X = dx / t * 1.2f, Y = -dy / t * 1.2f + 0.25f;
                          float a = X * X + Y * Y - 1; dedans = a * a * a - X * X * Y * Y * Y < 0; break; }
          case P_ETINCELLE: { float a = sqrtf(fabsf(dx) / t), b = sqrtf(fabsf(dy) / t); dedans = a + b < 1; break; }
          case P_GOUTTE: if (dy >= 0) dedans = dx * dx + dy * dy < t * t;
                         else dedans = dy > -2 * t && fabsf(dx) < t * (1 + dy / (2 * t)); break;
          case P_Z: { float e = t * 0.24f;
                      if (fabsf(dx) > t || fabsf(dy) > t * 1.0f) break;
                      dedans = fabsf(dy + t * 0.85f) < e || fabsf(dy - t * 0.85f) < e || fabsf(dx + dy) < e * 1.3f; break; }
        }
        if (dedans) { poser(ligne, x, p.coul); allume = true; }
      }
    }
    return allume;
  }

  float cx = 0, cy = 0, rI = 0, rPup = 0;
  int32_t rI2 = 0;
  float tI = 0, tAnneau = 0, tInt = 0, tP = 0, tPin = 0, yExt = 0;
  uint8_t formeY = YEUX_ROND, pupille = PUP_RONDE, schema = SCH_NORMAL, filtre = FIL_AUCUN;
  bool avecReflets = true;
  float r1x = 0, r1y = 0, r1 = 0, r2x = 0, r2y = 0, r2 = 0;
  int32_t r12 = 0, r22 = 0;
  uint16_t coul[6] = {0}, ombre[6] = {0};
  uint16_t arc[64], arcOmbre[64];
  int16_t haut[ECRAN_TAILLE], bas[ECRAN_TAILLE];
  bool retourne = false, arcEnCiel = false;
  uint8_t mode = IRIS_ROND;
  float cosR = 1, sinR = 0, echelle = 1, phase = 0, glitch = 0;
  uint32_t graine = 0;
  PartDessin pd[MAX_P];
  int nbP = 0;
};
