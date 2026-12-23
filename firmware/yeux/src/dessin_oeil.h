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
#include "personnages.h"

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
  IRIS_ICONE,      // un symbole dans l'œil : ? ! ou des chiffres (ImageOeil::icone)
  IRIS_MOTIF,      // un motif animé qui remplit l'iris (ImageOeil::motif, rév. 9)
};

// Motifs de IRIS_MOTIF. Couleurs : un dégradé de la couleur de l'humeur vers
// couleur2 (ou l'arc-en-ciel si arcEnCiel). param[0..2] : réglages du motif.
enum MotifIris : uint8_t {
  M_PROGRES = 0,   // anneau de chargement, param0 = 0..1
  M_HYPNOSE,       // anneaux qui défilent, param0 = nombre d'anneaux
  M_RADAR,         // balayage, phase = tours
  M_LAVE,          // plasma de couleurs
  M_KALEIDO,       // kaléidoscope, param0 = nombre de branches
  M_GALAXIE,       // bras spiraux, param0 = nombre de bras
  M_CIBLE,         // anneaux rouge et blanc
  M_DAMIER,        // damier tourné, param0 = cases par rayon
  M_ECLIPSE,       // soleil + lune en (param0, param1) (en rayons de l'iris)
  M_TROU_NOIR,     // disque d'accrétion qui tourne, param0 = taille du trou
  M_YIN_YANG,      // deux couleurs
  M_VAGUES,        // eau qui ondule
  M_BATTERIE,      // param0 = niveau 0..1, param1 = 1 : l'éclair de la charge
  M_FLAMMES,       // feu : couleur (bas des flammes) vers couleur2 (cœur)
  M_HYPERESPACE,   // étoiles qui filent, param0 = longueur des traînées 0..1
  M_TELE,          // neige de vieille télé ; param0 = 1 : la mire
  M_FLEUR,         // param0 = pétales, param1 = ouverture 0..1
};

// Sinus rapide par table (le motif en calcule beaucoup par image)
struct TableSinus {
  float v[1024];
  TableSinus() { for (int i = 0; i < 1024; i++) v[i] = sinf(i * 6.2831853f / 1024); }
};
static inline float sinT(float x) {
  static const TableSinus T;
  int i = (int)(x * (1024 / 6.2831853f) + 1024 * 4096) & 1023;
  return T.v[i];
}

// Petits objets dessinés par-dessus l'œil
enum TypeParticule : uint8_t {
  P_ROND = 0,      // flocon, bulle, fumée, étincelle de feu d'artifice
  P_COEUR,
  P_ETINCELLE,     // étoile à 4 branches
  P_GOUTTE,        // larme
  P_Z,             // lettre Z du sommeil
  P_ANNEAU,        // cercle creux (écoute)
  P_NOTE,          // note de musique (croche)
  P_PERSO,         // dessin de personnages.h : r = Personnage, v = 1 miroir, b = angle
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
  char icone[3];          // IRIS_ICONE : 1 ou 2 caractères parmi « ? ! 0-9 - »
  uint8_t motif;          // IRIS_MOTIF : MotifIris
  float param[3];         // IRIS_MOTIF : réglages du motif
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
    icone[0] = im.icone[0]; icone[1] = im.icone[1]; icone[2] = 0;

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
    motif = im.motif; prm[0] = im.param[0]; prm[1] = im.param[1]; prm[2] = im.param[2];
    if (mode == IRIS_MOTIF) {
      // Dégradé (en boucle) de la couleur de l'humeur vers couleur2, et un fondu vers le noir
      for (int i = 0; i < 16; i++) { float k = 1 - i / 16.0f; fondu[i] = rgb565(R * k * k + 8 * k, V * k * k + 8 * k, B * k * k + 8 * k); }
      if (!arcEnCiel) for (int i = 0; i < 64; i++) {
        float w = 0.5f - 0.5f * cosf(i * 6.2831853f / 64);
        arc[i] = rgb565(R + (im.couleur2[0] - R) * w, V + (im.couleur2[1] - V) * w, B + (im.couleur2[2] - B) * w);
        arcOmbre[i] = assombrir565(arc[i], 2, 5);
      }
    }
    if (arcEnCiel) {
      for (int i = 0; i < 64; i++) {
        float r, v, b;
        teinte(i / 64.0f + phase, r, v, b);
        arc[i] = rgb565(40 + r * 215, 40 + v * 215, 40 + b * 215);
        arcOmbre[i] = assombrir565(arc[i], 2, 5);
      }
    }

    // Style humain : peau, iris strié (une fois par image)
    humain = (schema == SCH_HUMAIN);
    if (humain) preparerHumain(im, st, R, V, B);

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
      if (humain) {
        // œil humain : ouverture en amande, moins ronde ; yeux qui sourient = paupière du bas qui remonte un peu
        h = c + f.haut * 0.72f + f.pente * u + f.courbe * 0.8f * u * u + suitH;
        b = f.courbeBas >= 0 ? c + f.bas * 0.68f - f.courbeBas * u * u + suitB
                             : c + fmaxf(f.bas, 60.0f) + 30 * u * u + suitB;
      }
      if (b < h) b = h;
      hautOuvert[x] = (int16_t)floorf(h); basOuvert[x] = (int16_t)ceilf(b);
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
      if (p.type == P_NOTE) m = 2.1f;
      d.y0 = (int)(p.y - p.taille * m) - 1; d.y1 = (int)(p.y + p.taille * m) + 1;
      float mx = p.type == P_NOTE ? 1.4f : 1.05f;
      d.x0 = (int)(p.x - p.taille * mx) - 1; d.x1 = (int)(p.x + p.taille * mx) + 1;
      d.coul = rgb565(p.r * p.eclat, p.v * p.eclat, p.b * p.eclat);
      if (p.type == P_PERSO) {                          // l'angle peut faire dépasser les coins
        float e = p.taille * PERSO_MARGE * (p.b ? 1.42f : 1);
        d.x0 = (int)(p.x - e) - 1; d.x1 = (int)(p.x + e) + 1; d.y0 = (int)(p.y - e) - 1; d.y1 = (int)(p.y + e) + 1;
        d.r = p.r; d.v = p.v; d.b = p.b; d.eclat = p.eclat;
      }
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
      bool a = humain ? ligneHumaine(ligne, y) : ligneIris(ligne, y);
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
  struct PartDessin { uint8_t type; float x, y, t; int x0, x1, y0, y1; uint16_t coul; uint8_t r, v, b; float eclat; };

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
            case PUP_EN_ETOILE: { float r = sqrtf(dxf * dxf + dy * dy) / (rPup * 1.45f);
              float a = atan2Rapide(dy, dxf) + 1.5707963f; a -= 1.2566371f * floorf(a / 1.2566371f + 0.5f);   // pointe la plus proche
              pup = r * cosf(a) + fabsf(r * sinf(a)) * 2.2f < 1; break; }
            case PUP_EN_COEUR: { float X = dxf / rPup * 1.05f, Y = -dy / rPup * 1.05f + 0.2f, a = X * X + Y * Y - 1;
              pup = a * a * a - X * X * Y * Y * Y < 0; break; }
            case PUP_BARRE:  { float a = dxf / (rPup * 1.6f), b = dy / (rPup * 0.42f); pup = a * a * a * a + b * b * b * b < 1; break; }
            case PUP_BOUTON: { float a = fabsf(dxf) - rPup * 0.5f, b = fabsf(dy) - rPup * 0.5f; pup = a * a + b * b < rPup * rPup * 0.09f; break; }
            case PUP_X:      pup = fabsf(dxf) < rPup && fabsf(dy) < rPup && fabsf(fabsf(dxf) - fabsf(dy)) < rPup * 0.3f; break;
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
        if (z >= 200) k = dansOmbre ? assombrir565(fondu[z - 200], 2, 5) : fondu[z - 200];
        else if (z >= 100) k = dansOmbre ? arcOmbre[z - 100] : arc[z - 100];
        else {
          if (z != 5 && z != 3 && reflet && mode != IRIS_MOTIF) z = 4;
          k = dansOmbre ? ombre[z] : coul[z];
        }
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
      case IRIS_ICONE: {
        float r2 = nx * nx + ny * ny;
        if (r2 > 0.94f * 0.94f) return -1;
        if (r2 > 0.86f * 0.86f) return 1;                // anneau de la couleur de l'humeur
        float X = rx / echelle, Y = ry / echelle;
        bool dans = false;
        int n = icone[1] ? 2 : 1;
        for (int i = 0; i < n && !dans; i++) {
          float ox = n == 2 ? (i ? 0.31f : -0.31f) : 0;
          float sx = n == 2 ? 0.56f : 1.0f;
          dans = glyphe(icone[i], (X - ox) / sx, Y / sx);
        }
        return dans ? 2 : 0;
      }
      case IRIS_MOTIF: return zoneMotif(nx, ny, rx, ry);
      default: return 1;
    }
  }

  // Motifs animés (IRIS_MOTIF) : 0..5 = couleurs de l'œil, 100+i = dégradé, 200+i = fondu, -1 = noir
  int zoneMotif(float nx, float ny, float rx, float ry) {
    const float PI2 = 6.2831853f;
    float r2 = nx * nx + ny * ny;
    if (r2 > 1) return -1;
    float r = sqrtf(r2);
    if (r > 0.95f && motif != M_ECLIPSE) return 0;                 // fin liseré sombre autour
    switch (motif) {
      case M_PROGRES: {
        if (r < 0.5f) return r < 0.42f ? -1 : 0;
        if (r > 0.88f) return 0;
        float a = atan2Rapide(rx, -ry) / PI2; if (a < 0) a += 1; // 0 en haut, sens horaire
        if (a < prm[0]) return 100 + (((int)(a * 64 + phase * 30)) & 63);
        return 3;
      }
      case M_HYPNOSE: {
        float v = r * prm[0] - phase; v -= floorf(v);
        if (v < 0.45f) return 3;
        return 100 + (((int)((r + phase * 0.1f) * 64)) & 63);
      }
      case M_RADAR: {
        if (fabsf(r - 0.33f) < 0.012f || fabsf(r - 0.66f) < 0.012f || fabsf(rx) < 0.008f || fabsf(ry) < 0.008f) return 202;
        float a = atan2Rapide(ry, rx) / PI2;
        float d = phase - a; d -= floorf(d);                        // 0 = sous l'aiguille
        if (d < 0.22f) return 200 + (int)(d * 15 / 0.22f);
        return 215;
      }
      case M_LAVE: {
        float v = sinT(nx * 4.2f + phase) + sinT(ny * 3.7f - phase * 1.3f) + sinT((nx + ny) * 3.1f + phase * 0.7f)
                + sinT(r * 7.0f - phase * 1.7f);
        return 100 + (((int)((v + 4) * 9 + phase * 6)) & 63);
      }
      case M_KALEIDO: {
        float a = atan2Rapide(ry, rx);
        float sec = PI2 / prm[0];
        a = fabsf(a - sec * floorf(a / sec + 0.5f));                 // replié dans une branche (miroir)
        float x = r * sinT(a + 1.5707963f), y = r * sinT(a);
        float v = sinT(x * 9 - phase * 2) * sinT(y * 11 + phase) + 0.6f * sinT(r * 13 - phase * 3);
        if (v > 0.55f) return 4;
        if (v < -0.6f) return 3;
        return 100 + (((int)((v + 1) * 20 + r * 30 + phase * 8)) & 63);
      }
      case M_GALAXIE: {
        if (r < 0.1f) return 4;
        float a = atan2Rapide(ry, rx);
        float v = a * prm[0] / PI2 + logf(r + 0.05f) * 1.3f - phase;
        float c = sinT(v * PI2);
        float bras = c * c;
        int i = (int)((1 - bras * (1.45f - r)) * 15);
        if (i < 0) i = 0;
        if (i >= 14) return r < 0.3f ? 210 : 3;
        return 200 + i;
      }
      case M_CIBLE: {
        int n = (int)(r * 5.5f);
        if (r < 0.12f) return 2;
        return (n & 1) ? 4 : 1;
      }
      case M_DAMIER: {
        float s = prm[0] / echelle;
        int a = (int)floorf(rx * s + phase), b = (int)floorf(ry * s);
        return ((a + b) & 1) ? 1 : 5;
      }
      case M_ECLIPSE: {
        if (r > 0.97f) return 0;
        float mx = rx - prm[0], my = ry - prm[1];
        float dm = sqrtf(mx * mx + my * my);
        if (dm < 0.9f) return dm > 0.85f ? 4 : -1;                   // la lune (noire, bord blanc)
        float g = 1 - r;                                             // soleil : centre très clair
        return g > 0.6f ? 4 : (g > 0.3f ? 2 : 1);
      }
      case M_TROU_NOIR: {
        if (r < prm[0]) return -1;
        if (r < prm[0] + 0.035f) return 4;                           // horizon qui brille
        float a = atan2Rapide(ry, rx);
        float v = a * 2 / PI2 + 0.35f / (r + 0.05f) - phase;
        float c = sinT(v * PI2);
        int i = (int)((1 - c * c * (1.1f - r)) * 14);
        if (i < 0) i = 0;
        return i >= 14 ? 3 : 200 + i;
      }
      case M_YIN_YANG: {
        float x = rx, y = ry;
        bool clair = x > 0;
        float d1 = x * x + (y + 0.5f) * (y + 0.5f), d2 = x * x + (y - 0.5f) * (y - 0.5f);
        if (d1 < 0.25f) clair = true;
        if (d2 < 0.25f) clair = false;
        if (d1 < 0.02f) clair = false;
        if (d2 < 0.02f) clair = true;
        return clair ? 2 : 5;
      }
      case M_VAGUES: {
        float y = ny + 0.06f * sinT(nx * 6 + phase * 3) + 0.03f * sinT(nx * 13 - phase * 5);
        float v = (y + 1) * 3.2f;
        float f = v - floorf(v);
        if (f < 0.07f) return 4;                                     // écume
        return 100 + (((int)(v * 10 + phase * 2)) & 63);
      }
      case M_BATTERIE: {
        float x = rx / echelle, y = ry / echelle, ax = fabsf(x), ay = fabsf(y);
        if (x > 0.66f && x < 0.78f && ay < 0.15f) return 4;           // la borne
        if (ax > 0.66f || ay > 0.4f) return -1;
        if (ax > 0.58f || ay > 0.32f) return 4;                       // le contour
        if (prm[1] > 0.5f) {                                          // l'éclair
          float m = y < 0.02f ? -y * 0.42f + 0.02f : -y * 0.42f - 0.02f;
          float l = y < 0.02f ? 0.13f * (y + 0.29f) / 0.31f + 0.02f : 0.13f * (0.29f - y) / 0.27f + 0.01f;
          if (ay < 0.29f && fabsf(x - m) < l) return 4;
        }
        if (ax > 0.54f || ay > 0.28f) return -1;
        return x < -0.54f + 1.08f * prm[0] ? (y < -0.1f ? 2 : 1) : -1;
      }
      case M_FLAMMES: {
        float t = (1 - ny) * 0.5f;                                    // 0 en bas, 1 en haut
        float x = nx + (0.05f + 0.14f * t) * sinT(ny * 5 + phase * 9);  // les langues de feu ondulent en montant
        float v = 1.3f - 1.5f * t - 0.35f * nx * nx + (0.3f + 0.35f * t) * sinT(x * 9 + 0.8f * sinT(phase * 1.7f)) * (0.75f + 0.25f * sinT(phase * 7 + x * 3))
                + 0.14f * sinT(x * 19 + 2 + phase * 2) + 0.07f * sinT(ny * 15 + phase * 21) * sinT(x * 11);
        if (v < 0.12f) return -1;
        if (v > 1.12f) return 4;
        return 100 + (int)(fminf(1, v) * 32);
      }
      case M_HYPERESPACE: {
        if (r < 0.035f) return 4;
        const int S = 72;
        float a = (atan2Rapide(ny, nx) / PI2 + 0.5f) * S;
        int i = (int)a; float bord = fabsf(a - i - 0.5f);
        uint32_t h = (uint32_t)(i % S + 1) * 2654435761u; h ^= h >> 15; h *= 0x2c1b3c6d; h ^= h >> 13;
        float v = logf(r + 0.02f) * 0.42f - phase * (0.7f + (h & 255) / 400.0f) + ((h >> 8) & 1023) / 1023.0f;
        v -= floorf(v);
        float lg = 0.05f + 0.5f * prm[0];
        if (v < 1 - lg || bord > 0.12f + 0.3f * r) return -1;
        return 200 + (int)((1 - v) / lg * 13);                        // la tête brille, la queue s'éteint
      }
      case M_TELE: {
        int x = (int)((nx + 1) * 34), y = (int)((ny + 1) * 34);
        uint32_t h = (uint32_t)x * 73856093u ^ (uint32_t)y * 19349663u ^ (uint32_t)(int)phase * 83492791u;
        h ^= h >> 13; h *= 0x5bd1e995; h ^= h >> 15;
        if (prm[0] > 0.5f) {                                          // la mire : barres de couleur, bande grise en bas
          if ((h & 63) == 0) return 4;
          if (ny > 0.45f) return 201 + (int)((nx + 1) * 6.4f);
          return 100 + (int)((nx + 1) * 3.99f) * 8 % 64;
        }
        float barre = ny * 0.5f + 0.5f - phase * 0.021f; barre -= floorf(barre);
        int g = (int)(h & 15);
        return 200 + (barre < 0.16f ? g / 3 : g);
      }
      case M_FLEUR: {
        float a = atan2Rapide(ry, rx), n = prm[0];
        float c = fabsf(cosf(a * n * 0.5f)), l = (0.3f + 0.64f * sqrtf(c)) * prm[1];
        if (r < 0.2f * (0.4f + 0.6f * prm[1])) return ((int)((rx + 2) * 22) + (int)((ry + 2) * 22)) & 1 ? 4 : 5;   // le cœur
        if (r < l) {
          if (c > 0.995f && r < l * 0.75f) return 0;                  // la nervure
          return 100 + (int)(r / l * 32);
        }
        float c2 = fabsf(sinf(a * n * 0.5f)), l2 = (0.3f + 0.6f * sqrtf(c2)) * prm[1];
        return r < l2 ? 0 : -1;                                        // les pétales de derrière
      }
      default: return 1;
    }
  }

  // Distance d'un point (px, py) au segment a-b
  static float distSeg(float px, float py, float ax, float ay, float bx, float by) {
    float dx = bx - ax, dy = by - ay, l2 = dx * dx + dy * dy;
    float t = l2 > 0 ? ((px - ax) * dx + (py - ay) * dy) / l2 : 0;
    t = t < 0 ? 0 : (t > 1 ? 1 : t);
    float ex = px - ax - dx * t, ey = py - ay - dy * t;
    return sqrtf(ex * ex + ey * ey);
  }

  // Un symbole dans un carré -1..1 (y vers le bas)
  static bool glyphe(char c, float x, float y) {
    const float E = 0.11f;                                // demi-épaisseur du trait
    switch (c) {
      case '!':
        return distSeg(x, y, 0, -0.62f, 0, 0.16f) < E * 1.25f || (x * x + (y - 0.5f) * (y - 0.5f)) < 0.15f * 0.15f;
      case '?': {
        float cy = -0.25f, rr = sqrtf(x * x + (y - cy) * (y - cy));
        float a = atan2Rapide(y - cy, x) * 57.29578f;    // -180..180, -90 = en haut
        bool arc = fabsf(rr - 0.32f) < E && (a <= 45 || a >= 165);
        return arc || distSeg(x, y, 0.226f, -0.024f, 0, 0.16f) < E || (x * x + (y - 0.5f) * (y - 0.5f)) < 0.14f * 0.14f;
      }
      case '-':
        return distSeg(x, y, -0.3f, 0, 0.3f, 0) < E;
      default: break;
    }
    if (c < '0' || c > '9') return false;
    // Afficheur 7 segments arrondi : a (haut) b c (droite) d (bas) e f (gauche) g (milieu)
    static const uint8_t SEG[10] = { 0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F };
    uint8_t m = SEG[c - '0'];
    const float W = 0.3f, H = 0.62f;
    const float S[7][4] = { {-W, -H, W, -H}, {W, -H, W, 0}, {W, 0, W, H}, {-W, H, W, H},
                            {-W, 0, -W, H}, {-W, -H, -W, 0}, {-W, 0, W, 0} };
    for (int i = 0; i < 7; i++)
      if ((m >> i) & 1 && distSeg(x, y, S[i][0], S[i][1], S[i][2], S[i][3]) < E * 1.15f) return true;
    return false;
  }

  // ------------------------------------------------------------------
  //  Style humain réaliste
  // ------------------------------------------------------------------
  void preparerHumain(const ImageOeil& im, const StyleVisage& st, float R, float V, float B) {
    couleurPeau(st.peau ? st.peau : PEAU_CLAIRE, pr, pv, pb);
    ir = R; iv = V; ib = B;
    if (st.palette == PAL_HUMEUR) { ir = R * 0.75f; iv = V * 0.75f; ib = B * 0.75f; }
    noisette = (st.palette == PAL_H_NOISETTE);
    rH = rI * 0.68f;
    rPH = rPup * 0.62f;
    if (rPH > rH * 0.62f) rPH = rH * 0.62f;
    if (rPH < 12) rPH = 12;
    hr1x = cx - rH * 0.34f; hr1y = cy - rH * 0.36f; hr1 = rH * 0.16f;
    hr2x = cx + rH * 0.32f; hr2y = cy + rH * 0.30f; hr2 = rH * 0.07f;
    // stries de l'iris : une valeur par direction, qui bouge un tout petit peu
    for (int i = 0; i < 128; i++) {
      float a = i * (6.2831853f / 128);
      uint32_t h = (uint32_t)i * 2654435761u; h ^= h >> 13; h *= 0x5bd1e995; h ^= h >> 15;
      fibre[i] = 0.55f * sinf(a * 23 + sinf(a * 7) * 2.5f) + 0.45f * (((h & 255) / 255.0f) * 2 - 1);
    }
    cote = im.cote;
  }

  static inline float mix(float a, float b, float k) { return a + (b - a) * k; }

  // Couleur d'un pixel de peau (au-dessus / en dessous de l'ouverture de l'œil)
  inline uint16_t peau(int x, int y, float k = 1) {
    // un peu plus clair au milieu, plus sombre vers les bords de l'écran
    float dx = (x - N * 0.5f) / (N * 0.5f), dy = (y - N * 0.5f) / (N * 0.5f);
    float l = k * (1.04f - 0.16f * (dx * dx + dy * dy));
    return rgb565(pr * l, pv * l, pb * l);
  }

  bool ligneHumaine(uint16_t* ligne, int y) {
    const float c = N / 2.0f;
    float dyI = y - cy;
    for (int x = 0; x < N; x++) {
      int hx = haut[x], bx = bas[x], ho = hautOuvert[x];
      float u = (x - c) / 150.0f;
      float versOreille = (cote == 0 ? u : -u);       // > 0 vers l'oreille
      uint16_t k;
      if (y < hx) {
        // Paupière du haut, cils, sourcil
        int d = hx - y;
        float lg = 18 + 14 * fmaxf(0, fminf(1, versOreille * 0.8f + 0.4f));   // cils plus longs vers l'extérieur
        if (bx <= hx + 1) lg *= 0.8f;                                          // yeux fermés : cils vers le bas
        float pente = cote == 0 ? 0.55f : -0.55f;
        float s = fmodf(x + d * pente * (1 + versOreille) + 4000, 10.5f);
        if (d <= 6) k = rgb565(38, 24, 22);                                   // ligne des cils
        else if (d < lg && s < 2.6f * (1 - d / lg) + 0.9f) k = rgb565(30, 20, 18);   // un cil
        else {
          // pli de la paupière, à ~42 px au-dessus du bord (ouvert)
          float pli = (ho - 42) - y;
          float ombre = 1.0f;
          if (d < 36) ombre = 0.86f + 0.14f * d / 36.0f;
          if (fabsf(pli) < 5) ombre *= 0.8f + 0.04f * fabsf(pli);
          // sourcil : arc épais, qui suit la pente de la paupière (fâché, triste)
          float sb = ho - 108 - 22 * (1 - fminf(1, u * u)) - y;
          float uS = versOreille;
          if (fabsf(sb) < 13 * (1 - 0.35f * fmaxf(0, uS)) && uS > -1.25f && uS < 1.45f) {
            float poil = 0.75f + 0.25f * sinf(x * 1.7f + y * 0.9f);
            k = rgb565(pr * 0.32f * poil, pv * 0.25f * poil, pb * 0.22f * poil);
          } else k = peau(x, y, ombre);
        }
      } else if (y >= bx) {
        // Paupière du bas
        int d = y - bx;
        if (bx <= hx + 1) {                                                   // œil fermé : la ligne des cils
          k = d < 5 ? rgb565(38, 24, 22) : peau(x, y, d < 20 ? 0.88f + 0.006f * d : 1);
        } else if (d < 4) k = rgb565(pr * 0.85f + 20, pv * 0.55f, pb * 0.6f);   // bord rosé
        else if (d < 11 && fmodf(x + 2000 - d * (cote == 0 ? 0.6f : -0.6f), 17) < 1.6f && fabsf(u) < 1.4f)
          k = rgb565(55, 38, 34);                                             // petits cils du bas
        else k = peau(x, y, d < 30 ? 0.9f + 0.1f * d / 30.0f : 1);
      } else {
        // Blanc de l'œil, iris, pupille
        float dx = x - cx;
        float d2 = dx * dx + dyI * dyI;
        float ombre = 1.0f;
        int dh = y - hx;
        if (dh < 34) ombre = 0.55f + 0.45f * dh / 34.0f;                        // ombre de la paupière
        int db = bx - y;
        if (db < 8) ombre *= 0.82f + 0.0225f * db;
        if (d2 < rH * rH) {
          float d = sqrtf(d2), t = d / rH;
          if ((x - hr1x) * (x - hr1x) + (y - hr1y) * (y - hr1y) < hr1 * hr1 ||
              (x - hr2x) * (x - hr2x) + (y - hr2y) * (y - hr2y) < hr2 * hr2) {
            k = rgb565(250 * fmaxf(ombre, 0.8f), 250 * fmaxf(ombre, 0.8f), 250 * fmaxf(ombre, 0.8f));   // reflet
          } else if (d < rPH) {
            k = rgb565(6, 5, 7);
          } else {
            int i = (int)((atan2Rapide(dyI, dx) + 3.14159265f) * (128 / 6.2831853f)) & 127;
            float f = fibre[i] * (0.6f + 0.4f * sinf(t * 9 + i));
            float l = 0.85f + 0.3f * f;
            float r = ir, v = iv, b = ib;
            float tc = (d - rPH) / (rH - rPH);                                 // 0 au bord de la pupille
            if (tc < 0.3f) {                                                   // collerette plus claire
              float q = 1 - tc / 0.3f;
              if (noisette) { r = mix(r, 205, q * 0.8f); v = mix(v, 145, q * 0.8f); b = mix(b, 50, q * 0.8f); }
              else { r = mix(r, r * 1.45f + 25, q * 0.5f); v = mix(v, v * 1.45f + 25, q * 0.5f); b = mix(b, b * 1.45f + 25, q * 0.5f); }
            }
            if (tc < 0.08f) l *= 0.55f + 0.45f * tc / 0.08f;                    // bord de la pupille
            if (t > 0.86f) l *= 1 - (t - 0.86f) / 0.14f * 0.75f;               // anneau sombre (limbe)
            l *= ombre;
            k = rgb565(r * l, v * l, b * l);
          }
        } else {
          // blanc de l'œil : un peu rosé vers le coin du nez, ombré vers les coins
          float ext = fabsf(u);
          float l = ombre * (1 - 0.18f * ext * ext);
          float rose = fmaxf(0, fminf(1, (-versOreille - 0.95f) * 2));
          float r = mix(242, 225, rose), v = mix(238, 150, rose), b = mix(230, 150, rose);
          // petit liseré sombre autour de l'iris
          if (d2 < (rH + 3) * (rH + 3)) l *= 0.7f;
          k = rgb565(r * l, v * l, b * l);
        }
      }
      poser(ligne, x, k);
    }
    return true;
  }

  bool ligneParticules(uint16_t* ligne, int y) {
    bool allume = false;
    for (int i = 0; i < nbP; i++) {
      const PartDessin& p = pd[i];
      if (y < p.y0 || y > p.y1) continue;
      float dy = y - p.y, t = p.t;
      int xa = p.x0 < 0 ? 0 : p.x0, xb = p.x1 > N - 1 ? N - 1 : p.x1;
      if (p.type == P_PERSO) {
        TracePerso trace(p.r, t, p.v, p.b);
        for (int x = xa; x <= xb; x++) {
          uint8_t r, v, b;
          if (!trace.point(x - p.x, dy, r, v, b)) continue;
          uint16_t k = rgb565(r, v, b);
          if (p.eclat < 0.97f) {                          // en transparence (faisceau, apparition)
            uint16_t f = ligne[retourne ? N - 1 - x : x]; float q = p.eclat;
            k = rgb565(r * q + ((f >> 11) & 31) * 8.2f * (1 - q), v * q + ((f >> 5) & 63) * 4.05f * (1 - q), b * q + (f & 31) * 8.2f * (1 - q));
          }
          poser(ligne, x, k); allume = true;
        }
        continue;
      }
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
          case P_NOTE: { float hx = dx + t * 0.35f, hy = dy - t * 0.9f;
                         float a = (hx * 0.8f + hy * 0.6f) / (t * 0.62f), b = (-hx * 0.6f + hy * 0.8f) / (t * 0.45f);
                         dedans = a * a + b * b < 1;
                         if (dx > t * 0.05f && dx < t * 0.3f && dy > -t * 1.6f && dy < t * 0.9f) dedans = true;
                         if (dy > -t * 1.6f && dy < -t * 1.2f && dx > t * 0.05f && dx < t * 0.05f + (dy + t * 1.6f) * 1.6f + t * 0.4f) dedans = true;
                         break; }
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
  uint16_t fondu[16];
  uint8_t motif = 0;
  float prm[3] = {0, 0, 0};
  int16_t haut[ECRAN_TAILLE], bas[ECRAN_TAILLE];
  int16_t hautOuvert[ECRAN_TAILLE], basOuvert[ECRAN_TAILLE];   // avant le clignement
  // style humain
  bool humain = false, noisette = false;
  float pr = 0, pv = 0, pb = 0, ir = 0, iv = 0, ib = 0, rH = 0, rPH = 0;
  float hr1x = 0, hr1y = 0, hr1 = 0, hr2x = 0, hr2y = 0, hr2 = 0;
  float fibre[128];
  int cote = 0;
  char icone[3] = {0, 0, 0};
  bool retourne = false, arcEnCiel = false;
  uint8_t mode = IRIS_ROND;
  float cosR = 1, sinR = 0, echelle = 1, phase = 0, glitch = 0;
  uint32_t graine = 0;
  PartDessin pd[MAX_P];
  int nbP = 0;
};
