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
//    2. les paupières qui le recoupent (noires, ou de la couleur du pelage)
//    3. ce qu'il porte (accessoires.h) et les scènes des animations (formes.h)
//    4. les particules (larmes, Zzz, flocons de neige, cœurs, bulles...)
//
//  Netteté (24 déc.) : tous les bords sont lissés, l'iris a des stries et du
//  volume, et les dégradés sont tramés (l'écran n'a que 65 000 couleurs).
//  L'œil rond va plus vite qu'avant : une table donne la couleur selon la
//  distance au centre, au lieu d'un calcul par point.
// =====================================================================
#pragma once
#include <stdint.h>
#include <string.h>
#include <math.h>
#include "humeurs.h"
#include "styles_visage.h"
#include "personnages.h"
#include "formes.h"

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
  bool prete;
  // Pas dans un constructeur : au démarrage de l'ESP32, avant setup(), les calculs à virgule plantent la carte
  void remplir() { if (prete) return; for (int i = 0; i < 1024; i++) v[i] = sinf(i * 6.2831853f / 1024); prete = true; }
};
static TableSinus SINUS;
static inline float sinT(float x) {
  int i = (int)(x * (1024 / 6.2831853f) + 1024 * 4096) & 1023;
  return SINUS.v[i];
}

// Petits objets dessinés par-dessus l'œil
static inline float cosT(float x) { return sinT(x + 1.5707963f); }
// Logarithme rapide (erreur < 0,01)
static inline float logRapide(float x) {
  union { float f; uint32_t i; } u = { x };
  const int e = (int)(u.i >> 23) - 128;
  u.i = (u.i & 0x7FFFFF) | 0x3F800000;
  return (((-0.33582878f * u.f + 2.0f) * u.f - 0.65871759f) + e) * 0.69314718f;
}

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
  float temps;            // ms, pour ce qui bouge tout seul (cils, sourcils, reflets des lunettes)
  float accessoireLeve;   // 0..1 : bandeau ou lunettes de soleil relevés (l'œil a quelque chose à montrer)
  const CoucheVec* scene; // formes de l'animation, par-dessus l'œil (nullptr = rien)
  float buee;             // 0..1 : buée sur l'écran
  float essuieX, essuieDX;// balai d'essuie-glace : position en bas de l'écran, et pente
  int8_t essuieCote;      // côté déjà essuyé : -1 à gauche du balai, 1 à droite, 0 aucun
};

inline void imageParDefaut(ImageOeil& im) {
  memset(&im, 0, sizeof(im));
  im.echelle = 1;
}

#include "accessoires.h"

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

// 1 / x rapide pour x > 0 (erreur < 0,02 %) : la division à virgule est un appel de fonction sur l'ESP32
static inline float inverse(float x) {
  union { float f; uint32_t i; } u = { x };
  u.i = 0x7EF311C7u - u.i;
  float y = u.f;
  y = y * (2 - x * y);
  return y * (2 - x * y);
}

// atan2 rapide (erreur < 0,01 rad), résultat -pi..pi
static inline float atan2Rapide(float y, float x) {
  float ax = fabsf(x), ay = fabsf(y);
  float mx = ax > ay ? ax : ay, mn = ax > ay ? ay : ax;
  if (mx < 1e-6f) return 0;
  float a = mn * inverse(mx), s = a * a;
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

static const uint8_t TRAME[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };

class DessinOeil {
public:
  static const int N = ECRAN_TAILLE;

  // Les stries de l'iris et l'angle de chaque point : calculés une seule fois au
  // démarrage dans memoire (TAILLE_TEXTURE octets, en PSRAM). Sans elle, l'iris est lisse.
  static const int TT = 440;
  static const size_t TAILLE_TEXTURE = (size_t)TT * TT * 2;
  void texture(uint8_t* memoire) {
    SINUS.remplir();
    if (!memoire) return;
    uint8_t alea[512];
    uint32_t h = 0x1234567;
    for (int i = 0; i < 512; i++) { h ^= h << 13; h ^= h >> 17; h ^= h << 5; alea[i] = h >> 24; }
    auto brin = [&](float a, int nb, int decal) {       // bruit lisse le long du tour (a en tours)
      float p = a * nb; p -= nb * floorf(p / nb);
      int i = (int)p; float f = p - i; f = f * f * (3 - 2 * f);
      float u = alea[(i + decal) & 511], v = alea[((i + 1) % nb + decal) & 511];
      return (u + (v - u) * f) / 127.5f - 1;
    };
    for (int y = 0; y < TT; y++) for (int x = 0; x < TT; x++) {
      float dx = x - TT / 2, dy = y - TT / 2, r = sqrtf(dx * dx + dy * dy);
      float a = atan2Rapide(dy, dx) * (1 / 6.2831853f) + 0.5f;
      float t = a + 0.006f * sinf(r * 0.07f + 25 * sinT(a * 6.2831853f));      // les stries ondulent un peu
      float f = 0.6f * brin(t, 90, 0) + 0.45f * brin(t, 210, 130) + 0.3f * brin(a, 23, 370) * sinf(r * 0.11f + 9 * brin(a, 40, 60));
      f = f < -1 ? -1 : (f > 1 ? 1 : f);
      uint8_t* d = memoire + ((size_t)y * TT + x) * 2;
      d[0] = (uint8_t)(int)(a * 255.99f); d[1] = (uint8_t)(int8_t)(int)(f * 127);
    }
    tex = memoire;
  }

  // À appeler une fois par image, avant les bandes
  void preparer(const ImageOeil& im) {
    const FormeOeil& f = im.forme;
    const float c = N / 2.0f;
    SINUS.remplir(); ombres.remplir();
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
    if (rI > 212) rI = 212;
    if (formeY == YEUX_CARRE) rI *= 0.9f;
    float rP = f.rayonPupille + im.respiration;
    if (classique) rP *= st.taillePupille;
    if (rP < 4) rP = 4;
    if (rP > rI - 30) rP = rI - 30;
    if (rP < 1) rP = 1;
    rPup = rP;
    float epBord = schema == SCH_CREUX ? 22 : (schema == SCH_CARTOON ? 9 : 16);
    float rInt = schema == SCH_CARTOON ? rP + (rI - rP) * 0.5f : rP + 22;
    switch (formeY) {
      case YEUX_LOSANGE: yExt = rI * 1.25f; break;
      default: yExt = rI; break;
    }
    // Reflets : fixes par rapport à la lumière (en haut à gauche de l'iris)
    r1x = cx - rI * 0.36f; r1y = cy - rI * 0.38f; r1 = rI * 0.17f;
    r2x = cx + rI * 0.30f; r2y = cy + rI * 0.27f; r2 = rI * 0.075f;
    cosR = cosf(-im.rotation); sinR = sinf(-im.rotation);
    echelle = im.echelle > 0.1f ? im.echelle : 1;
    iE = 1 / echelle; iR = 1 / rI;
    phase = im.phase;
    arcEnCiel = im.arcEnCiel || (st.palette == PAL_ARC && schema == SCH_NORMAL);
    glitch = im.glitch; graine = im.graine;
    icone[0] = im.icone[0]; icone[1] = im.icone[1]; icone[2] = 0;

    // Couleurs (et leur version dans l'ombre de la paupière)
    float R = f.r, V = f.v, B = f.b;
    if (!im.arcEnCiel) couleurStyle(st.palette, R, V, B);
    if (st.accessoire == ACC_BOULE && im.cote == 1 && classique) { R = 40; V = 190; B = 80; }   // une boule rouge, une verte
    CoulVec base = coulVec(R, V, B), noir = { 0, 0, 0 }, blanc = { 255, 255, 255 };
    CoulVec clair = melangeVec(base, blanc, 0.35f);
    coul[0] = melangeVec(noir, base, 0.42f);                                // anneau extérieur
    coul[1] = base;                                                         // iris
    coul[2] = clair;                                                        // couronne claire
    coul[3] = coulVec(R * 0.06f + 4, V * 0.06f + 4, B * 0.06f + 8);         // pupille
    coul[4] = blanc;                                                        // reflets
    switch (schema) {
      case SCH_CARTOON:   // blanc de l'œil, iris coloré, pupille noire
        coul[1] = { 240, 240, 233 }; coul[2] = base; coul[3] = { 8, 8, 14 }; break;
      case SCH_CREUX:     // seuls le bord et la pupille brillent
        coul[0] = base; coul[1] = noir; coul[2] = noir; coul[3] = clair; break;
      case SCH_PLEIN:     // disque uni, cœur plus clair
        coul[3] = clair; break;
      case SCH_INVERSE:   // éclipse
        coul[0] = clair; coul[1] = melangeVec(noir, base, 0.16f);
        coul[2] = melangeVec(noir, base, 0.38f); coul[3] = clair; break;
      default: break;
    }
    coul[5] = coulVec(im.couleur2[0], im.couleur2[1], im.couleur2[2]);      // 2e couleur
    motif = im.motif; prm[0] = im.param[0]; prm[1] = im.param[1]; prm[2] = im.param[2];
    if (mode == IRIS_MOTIF) {
      // Dégradé (en boucle) de la couleur de l'humeur vers couleur2, et un fondu vers le noir
      for (int i = 0; i < 16; i++) { float k = 1 - i / 16.0f; fondu[i] = coulVec(R * k * k + 8 * k, V * k * k + 8 * k, B * k * k + 8 * k); }
      if (!arcEnCiel) for (int i = 0; i < 64; i++) arc[i] = melangeVec(base, coul[5], 0.5f - 0.5f * cosf(i * 6.2831853f / 64));
    }
    if (arcEnCiel) for (int i = 0; i < 64; i++) {
      float r, v, b;
      teinte(i / 64.0f + phase, r, v, b);
      arc[i] = coulVec(40 + r * 215, 40 + v * 215, 40 + b * 215);
    }

    // Style humain : peau, iris strié (une fois par image)
    humain = (schema == SCH_HUMAIN);
    if (humain) preparerHumain(im, st, R, V, B);
    // Pelage, plumes, neige : tout l'écran est coloré autour de l'œil
    fondColore = !humain && st.peau != PEAU_AUCUNE;
    if (fondColore) couleurPeau(st.peau, pr, pv, pb);
    if (st.palette == PAL_CHARBON && classique) {        // un morceau de charbon
      coul[0] = { 24, 25, 32 }; coul[1] = { 50, 52, 64 }; coul[2] = { 64, 66, 80 };
    } else if (fondColore && classique) coul[0] = coulVec(pr * 0.55f, pv * 0.5f, pb * 0.5f);
    ronde = classique && !humain;
    charbon = st.palette == PAL_CHARBON;
    if (ronde) preparerTable(rI, epBord, rInt, rP);

    // Paupières : un bord haut et un bord bas par colonne
    // Elles suivent un peu le regard vertical (comme de vraies paupières). Humain : pas les minuscules
    // tremblements du regard, sinon toute la peau serait à redessiner à chaque image
    float suivi = im.regardY;
    if (humain) { if (fabsf(suivi - suiviH) < 2.2f) suivi = suiviH; else suiviH = suivi; }
    float suitH = suivi * (suivi > 0 ? 0.55f : 0.35f);
    float suitB = suivi * 0.30f;
    bool paupieresPareilles = !toutNeuf && im.style == styleAvant && im.cote == coteAvant && humain == humainAvant;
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
      const int16_t ho = (int16_t)entierBas(h);
      if (ho != hautOuvert[x]) { hautOuvert[x] = ho; paupieresPareilles = false; }
      // Clignement : les deux paupières se rejoignent (un peu plus bas que le milieu)
      float m = h + (b - h) * 0.62f;
      float fe = im.fermeture < 0 ? 0 : (im.fermeture > 1 ? 1 : im.fermeture);
      h += (m - h) * fe;
      b -= (b - m) * fe;
      if (fe >= 0.999f) b = h;
      haut[x] = h; bas[x] = b;
      const int16_t h16 = (int16_t)entierBas(h * 16 + 0.5f), b16 = (int16_t)entierBas(b * 16 + 0.5f);
      if (h16 != haut16[x] || b16 != bas16[x]) { haut16[x] = h16; bas16[x] = b16; paupieresPareilles = false; }
    }
    for (int k = 0; k < NB16; k++) { hautB[k] = -32768; basB[k] = 32767; }
    for (int x = 0; x < N; x++) { const int k = x >> 4; if (haut16[x] > hautB[k]) hautB[k] = haut16[x]; if (bas16[x] < basB[k]) basB[k] = bas16[x]; }
    if (humain) { if (!paupieresPareilles) colonnesHumaines(); irisHumain(); }
    retourne = im.retourne;
    // Ce qu'il porte, puis la scène de l'animation
    porte.vider();
    fard = st.accessoire == ACC_CILS && classique;
    opaque = st.accessoire == ACC_SOLEIL && !humain && im.glitch <= 0.01f;
    porteFixe = st.accessoire != ACC_AUCUN && st.accessoire != ACC_CILS && !filtre;
    if (st.accessoire || fondColore) accessoiresOeil(porte, im, st, { cx, cy, rI, haut, classique });
    scene = im.scene && im.scene->nombre() ? im.scene : nullptr;
    buee = im.buee; essuieX = im.essuieX; essuieDX = im.essuieDX; essuieCote = im.essuieCote;

    // Particules visibles : boîte englobante et couleur
    nbP = 0;
    if (st.accessoire == ACC_BANDEAU && im.cote == 1 && im.accessoireLeve < 0.9f) {      // le crâne cousu sur le bandeau
      PartDessin& d = pd[nbP++];
      d.type = P_PERSO; d.x = c; d.y = 252 - 500 * im.accessoireLeve; d.t = 78; d.eclat = 1;
      d.trace = TracePerso(persos.prendre(PERSO_CRANE), d.t, false, 0);
      d.x0 = (int)(d.x - 90); d.x1 = (int)(d.x + 90); d.y0 = (int)(d.y - 90); d.y1 = (int)(d.y + 90);
    }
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
      d.coul = { p.r, p.v, p.b }; d.eclat = p.eclat > 1 ? 1 : p.eclat;
      if (p.type == P_PERSO) {                          // l'angle peut faire dépasser les coins
        float e = p.taille * PERSO_MARGE * (p.b ? 1.42f : 1);
        d.x0 = (int)(p.x - e) - 1; d.x1 = (int)(p.x + e) + 1; d.y0 = (int)(p.y - e) - 1; d.y1 = (int)(p.y + e) + 1;
        d.trace = TracePerso(persos.prendre(p.r), p.taille, p.v, p.b); d.eclat = p.eclat;
      }
    }
    chercherChangements(im, paupieresPareilles);
  }

  // Quand la peau ou le pelage remplit l'écran, on ne redessine que ce qui a bougé depuis l'image d'avant.
  // toutRefaire() : l'image d'avant n'est plus là (jeu, écran tourné...), la prochaine est à dessiner en entier.
  void toutRefaire() { toutNeuf = true; }
  bool partielle() const { return partiel; }               // seulement le rectangle zone() ; sinon toute l'image
  struct Zone { int x0, y0, x1, y1; void ajouter(const Zone& z) { if (z.x0 < x0) x0 = z.x0; if (z.y0 < y0) y0 = z.y0; if (z.x1 > x1) x1 = z.x1; if (z.y1 > y1) y1 = z.y1; } };
  const Zone& zone() const { return change; }

  // Remplit tampon (largeur N, nbLignes lignes) pour les lignes y0..y0+nbLignes-1.
  // Retourne false si toute la bande est noire.
  bool bande(uint16_t* tampon, int y0, int nbLignes) {
    bool allume = false;
    if (!humain && !fondColore) memset(tampon, 0, (size_t)N * nbLignes * 2);      // sinon chaque point est peint
    Coins coins; coins.y = coins.cj = -1000; coins.cx = 1e9f;
    int ycAvant = -1; bool aAvant = false;
    uint16_t brute[ECRAN_TAILLE];                       // styles « gros pixels » et LED : la ligne d'avant le filtre
    for (int l = 0; l < nbLignes; l++) {
      int yEcran = y0 + l;
      uint16_t* ligne = tampon + (size_t)l * N;
      int B = filtre == FIL_PIXEL ? 22 : (filtre == FIL_LED ? 14 : 0);
      int yc = yEcran;
      if (B) { yc = yEcran - yEcran % B + B / 2; if (yc > N - 1) yc = N - 1; }   // une ligne par carré
      int y = retourne ? (N - 1 - yc) : yc;
      bool a;
      if (B && yc == ycAvant) { a = aAvant; memcpy(ligne, brute, sizeof brute); }   // déjà calculée
      else {
        a = fondColore && ligneFond(ligne, y);
        if (opaque && porte.cache(y, change0.x0, change0.x1)) a = true;             // l'œil est derrière les verres : rien à dessiner
        else if (humain ? ligneHumaine(ligne, y) : (ronde ? ligneRonde(ligne, y) : ligneIris(ligne, y, coins))) a = true;
        if (fard && ligneFard(ligne, y)) a = true;
        if (porte.touche(y)) { ligneFormes(porte, ligne, y); a = true; }
        if (buee > 0.01f && ligneBuee(ligne, y)) a = true;
        if (scene && scene->touche(y)) { ligneFormes(*scene, ligne, y); a = true; }
        if (nbP && ligneParticules(ligne, y)) a = true;
        if (B) { memcpy(brute, ligne, sizeof brute); ycAvant = yc; aAvant = a; }
      }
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
  void chercherChangements(const ImageOeil& im, bool paupieresPareilles) {
    const Zone rien = { N, N, -1, -1 };
    // Sur fond noir aussi, quand il porte quelque chose (sauf les cils : le fard suit les paupières)
    const bool plein = (humain || fondColore || porteFixe) && !retourne && glitch <= 0 && buee <= 0.01f;
    Zone iris = rien, effets = rien;
    if (plein) {
      const float r = (humain ? rH + 6 : fmaxf(yExt, rI)) + 4;
      iris = { (int)(cx - r) - 1, (int)(cy - r) - 1, (int)(cx + r) + 1, (int)(cy + r) + 1 };
      if (scene) scene->etendue(effets.x0, effets.y0, effets.x1, effets.y1);
      for (int i = 0; i < nbP; i++) effets.ajouter({ pd[i].x0, pd[i].y0, pd[i].x1, pd[i].y1 });
    }
    partiel = plein && pleinAvant && !toutNeuf && im.style == styleAvant && im.cote == coteAvant && (!humain || paupieresPareilles) && humain == humainAvant;
    change0 = iris;
    if (opaque) {                                          // un œil tout entier derrière les verres ne compte pas
      if (iris.x1 < iris.x0) { const float r = fmaxf(yExt, rI) + 4; change0 = { (int)(cx - r) - 1, (int)(cy - r) - 1, (int)(cx + r) + 1, (int)(cy + r) + 1 }; }
      bool tout = true;
      for (int y = change0.y0; y <= change0.y1 && tout; y++) if (y >= 0 && y < N) tout = porte.cache(y, change0.x0, change0.x1);
      if (tout && plein) iris = rien;
    }
    if (partiel) {
      change = iris; change.ajouter(irisAvant); change.ajouter(effets); change.ajouter(effetsAvant);
      porte.differences(porteAvant, change.x0, change.y0, change.x1, change.y1);
      if (change.x0 < 0) change.x0 = 0;
      if (change.y0 < 0) change.y0 = 0;
      if (change.x1 > N - 1) change.x1 = N - 1;
      if (change.y1 > N - 1) change.y1 = N - 1;
      if (change.x1 >= change.x0) { change.x0 &= ~1; change.x1 |= 1; }      // colonnes par paires
    } else change = { 0, 0, N - 1, N - 1 };
    if (plein) porteAvant = porte;
    irisAvant = iris; effetsAvant = effets; pleinAvant = plein; toutNeuf = false;
    styleAvant = im.style; coteAvant = im.cote; humainAvant = humain;
  }

  static const int MAX_P = 64;
  struct PartDessin { uint8_t type; float x, y, t; int x0, x1, y0, y1; CoulVec coul; TracePerso trace; float eclat; };

  // Trame : de quoi donner l'illusion des teintes que l'écran n'a pas (0..15)
  static inline int trame(int x, int y) {
    return TRAME[y & 3][x & 3];
  }
  static inline __attribute__((always_inline)) uint16_t tramer(int r, int v, int b, int t) {
    r += t >> 1; v += t >> 2; b += t >> 1;
    if (r > 255) r = 255;
    if (v > 255) v = 255;
    if (b > 255) b = 255;
    return (uint16_t)(((r & 0xF8) << 8) | ((v & 0xFC) << 3) | (b >> 3));
  }
  // Pose une couleur avec la couverture k (0..256)
  inline void poser(uint16_t* ligne, int x, int y, int r, int v, int b, int k) {
    uint16_t& p = ligne[retourne ? (N - 1 - x) : x];
    if (k < 256) {
      if (k <= 0) return;
      int R = (p >> 11) & 31, V = (p >> 5) & 63, B = p & 31;
      R = (R << 3) | (R >> 2); V = (V << 2) | (V >> 4); B = (B << 3) | (B >> 2);
      r = R + (((r - R) * k) >> 8); v = V + (((v - V) * k) >> 8); b = B + (((b - B) * k) >> 8);
    }
    p = tramer(r, v, b, trame(x, y));
  }
  void ligneFormes(const CoucheVec& c, uint16_t* ligne, int y) {
    const Poseur p = { this, ligne, y };
    c.ligne(y, N, p);
  }
  struct Poseur {                                          // un point, ou un morceau de ligne d'un coup (formes.h)
    DessinOeil* o; uint16_t* ligne; int y;
    void operator()(int x, int r, int v, int b, int k) const { o->poser(ligne, x, y, r, v, b, k); }
    void plage(int xa, int xb, int r, int v, int b) const { const CoulVec c = { (uint8_t)r, (uint8_t)v, (uint8_t)b }; o->plage(ligne, xa, xb, y, c); }
    void voile(int xa, int xb, int r, int v, int b, int k) const { o->voile(ligne, xa, xb, y, r, v, b, k); }
  };
  // Une couleur transparente (k : 1..255) sur tout un morceau
  __attribute__((noinline)) void voile(uint16_t* ligne, int x, int xb, int y, int r, int v, int b, int k) const {
    if (k <= 0) return;
    const uint8_t* tr = TRAME[y & 3];
    uint16_t* d = ligne + (retourne ? N - 1 - x : x);
    const int pas = retourne ? -1 : 1;
    if (xb - x > 90) {
      // Long morceau (verres fumés) : chaque teinte de l'écran est mélangée une seule fois, puis on lit.
      // Les trois couleurs tiennent dans un mot ; plafonnées à 248 et 252, la trame ne peut pas déborder.
      uint32_t tR[32], tV[64], tB[32], tT[4];
      for (int i = 0; i < 32; i++) {
        const int e = (i << 3) | (i >> 2), R = e + (((r - e) * k) >> 8), B = e + (((b - e) * k) >> 8);
        tR[i] = (uint32_t)(R > 248 ? 248 : R) << 20; tB[i] = B > 248 ? 248 : B;
      }
      for (int i = 0; i < 64; i++) { const int e = (i << 2) | (i >> 4), V = e + (((v - e) * k) >> 8); tV[i] = (uint32_t)(V > 252 ? 252 : V) << 10; }
      for (int i = 0; i < 4; i++) { const uint32_t t = tr[i]; tT[i] = ((t >> 1) << 20) | ((t >> 2) << 10) | (t >> 1); }
      for (; x <= xb; x++, d += pas) {
        const uint32_t p = *d, q = tR[p >> 11] + tV[(p >> 5) & 63] + tB[p & 31] + tT[x & 3];
        *d = (uint16_t)(((q >> 12) & 0xF800) | ((q >> 7) & 0x07E0) | ((q >> 3) & 0x001F));
      }
      return;
    }
    for (; x <= xb; x++, d += pas) {
      const int p = *d, t = tr[x & 3];
      int R = (p >> 11) & 31, V = (p >> 5) & 63, B = p & 31;
      R = (R << 3) | (R >> 2); V = (V << 2) | (V >> 4); B = (B << 3) | (B >> 2);
      *d = tramer(R + (((r - R) * k) >> 8), V + (((v - V) * k) >> 8), B + (((b - B) * k) >> 8), t);
    }
  }

  // Forme des yeux : une « distance au centre » au carré, telle que le bord soit à rI
  inline float mesure(float dx, float dy) const {
    switch (formeY) {
      case YEUX_CARRE:   { float a = dx * dx, b = dy * dy; return sqrtf(a * a + b * b); }
      case YEUX_LOSANGE: { float a = (fabsf(dx) + fabsf(dy)) * 0.8f; return a * a; }
      case YEUX_OVALE:   return dx * dx * 1.69f + dy * dy;
      default:           return dx * dx + dy * dy;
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

  // Couleur de l'œil rond selon la distance au centre (au carré, par pas de 16) :
  // les anneaux, leurs bords lissés, et la place des stries. Une fois par image.
  void preparerTable(float r, float epBord, float rInt, float rP) {
    bool net = schema == SCH_CARTOON, creux = schema == SCH_CREUX, plein = schema == SCH_PLEIN;
    bool pupRonde = mode == IRIS_ROND && (pupille == PUP_RONDE || pupille == PUP_ANNEAU);
    float lA = net || creux ? 1.0f : 5.0f, lI = net || creux ? 1.0f : 14.0f;       // largeur des passages d'une couleur à l'autre
    nbT = (int)((r + 1.5f) * (r + 1.5f) / 16) + 2;
    if (nbT > NT) nbT = NT;
    auto pas = [](float d, float bord, float l) { float k = (bord - d) / l + 0.5f; return k < 0 ? 0.0f : (k > 1 ? 1.0f : k); };
    // Les limites (au carré) où quelque chose change : ailleurs, on recopie la case d'avant
    const float lim[5][2] = { { rP * 0.55f - 1, rP * 0.55f + 1 }, { rP - 1, rP + 11 }, { rInt - lI * 0.5f, rInt + lI * 0.5f },
                              { r - epBord - lA * 0.5f, r - epBord + lA * 0.5f }, { r - 1, r + 2 } };
    int l0[5], l1[5];
    for (int j = 0; j < 5; j++) {
      l0[j] = lim[j][0] > 0 ? (int)(lim[j][0] * lim[j][0] / 16) - 1 : -1;
      l1[j] = lim[j][1] > 0 ? (int)(lim[j][1] * lim[j][1] / 16) + 2 : 0;
    }
    for (int i = 0; i < nbT; i++) {
      bool change = i == 0 || i == nbT - 1;
      for (int j = 0; j < 5 && !change; j++) change = i >= l0[j] && i <= l1[j];
      if (!change) { table[i] = table[i - 1]; continue; }
      float d = sqrtf((i + 0.5f) * 16);
      float kA = pas(d, r - epBord, lA), kI = pas(d, rInt, lI), kP = pupRonde ? pas(d, rP, 1.2f) : 0;
      if (pupRonde && pupille == PUP_ANNEAU) kP *= 1 - pas(d, rP * 0.55f, 1.2f);
      CoulVec c = coul[0];
      if (kA > 0) c = melangeVec(c, coul[1], kA);
      if (kI > 0) c = melangeVec(c, coul[2], kI);
      float haloP = net && pupRonde ? 0 : 0.35f * pas(d, rP + 5, 10) * (1 - kP);     // la pupille creuse un peu l'iris
      if (haloP > 0 && !creux && !plein) c = melangeVec(c, coul[3], haloP);
      if (kP > 0) c = melangeVec(c, coul[3], kP);
      Anneau& t = table[i];
      t.c = c;
      t.k = (uint8_t)(255 * pas(d, r, 1.2f));
      t.arc = (uint8_t)(arcEnCiel ? 255 * kA * (1 - kP) : 0);
      float strie = net ? kI : (0.25f + 0.75f * kA);
      if (creux || plein) strie = charbon ? 1.0f : (plein ? 0.35f : 0);
      t.strie = (uint8_t)(90 * strie * (1 - kP));
    }
    table[nbT - 1].k = 0;
  }

  // Ombre et bord des paupières : lumière 0..256 et couverture 0..256 d'un point
  static inline void paupiere(float dHaut, float dBas, int& lum, int& couv) {
    couv = 256; lum = 256;
    if (dHaut < 0.5f || dBas < 0.5f) {
      if (dHaut <= -0.5f || dBas <= -0.5f) { couv = 0; return; }
      float k = dHaut < dBas ? dHaut : dBas;
      couv = (int)((k + 0.5f) * 256);
    }
    if (dHaut < 20) { float t = dHaut < 0 ? 0 : dHaut * 0.05f; lum = (int)(256 * (0.36f + 0.64f * t * (2 - t))); }
    if (dBas < 9) { float t = dBas < 0 ? 0 : dBas * 0.111f; lum = (int)(lum * (0.5f + 0.5f * t)); }
  }

  // Les mêmes, distances en 1/16 de pixel (> -8)
  struct Ombres {
    uint16_t h[43] = {0}, b[20] = {0};                        // par demi-pixel, à partir de -0,5
    void remplir() {
      if (h[42]) return;
      for (int i = 0; i < 43; i++) { float t = (i - 0.5f) * 0.025f; t = t < 0 ? 0 : (t > 1 ? 1 : t); h[i] = (uint16_t)(256 * (0.36f + 0.64f * t * (2 - t))); }
      for (int i = 0; i < 20; i++) { float t = (i - 0.5f) * 0.0555f; b[i] = (uint16_t)(256 * (0.5f + 0.5f * (t < 0 ? 0 : (t > 1 ? 1 : t)))); }
    }
  };
  Ombres ombres;
  inline void paupiere16(int dHaut, int dBas, int& lum, int& couv) const {
    const int m = dHaut < dBas ? dHaut : dBas;
    couv = m >= 8 ? 256 : (m + 8) * 16;
    lum = dHaut < 320 ? ombres.h[(dHaut + 8) >> 3] : 256;
    if (dBas < 144) lum = (lum * ombres.b[(dBas + 8) >> 3]) >> 8;
  }
  // De x (déjà loin des paupières) jusqu'où reste-t-on à plus de mh sous celle du haut et mb au-dessus de celle du bas ? (1/16 de pixel)
  inline int loin(int x, int f, int yh, int mh, int mb) const {
    while (x < f) {
      const int n = x + 1, k = n >> 4;
      if (yh - hautB[k] >= mh && basB[k] - yh >= mb) { x = (k << 4) + 15; if (x > f) x = f; }        // tout le bloc de 16
      else if (yh - haut16[n] >= mh && bas16[n] - yh >= mb) x = n;
      else break;
    }
    return x;
  }
  // Le reflet blanc au point (x, y), 0..256 ; e1y, e2y : carrés des écarts en hauteur
  inline int reflet(float x, float e1y, float e2y) const {
    float a = x - r1x, b = x - r2x;
    a = a * a + e1y; b = b * b + e2y;
    int k = 0;
    if (a < (r1 + 1) * (r1 + 1)) k = a < (r1 - 1) * (r1 - 1) ? 256 : (int)(128 * (r1 + 1 - racine(a)));
    else if (b < (r2 + 1) * (r2 + 1)) k = b < (r2 - 1) * (r2 - 1) ? 220 : (int)(110 * (r2 + 1 - racine(b)));
    return k < 0 ? 0 : k;
  }

  // Décalage d'une ligne pendant le glitch
  float decalage(int y) const {
    if (glitch <= 0) return 0;
    uint32_t h = (uint32_t)(y / 9) * 2654435761u ^ graine;
    h ^= h >> 13; h *= 0x5bd1e995; h ^= h >> 15;
    return (h & 255) < (uint32_t)(glitch * 110) ? ((int)((h >> 8) & 127) - 64) * glitch * 1.6f : 0;
  }

  // Les pupilles qui ne sont pas rondes
  bool dansPupille(float dx, float dy) const {
    if (mode == IRIS_FENTE || pupille == PUP_FENTE) {
      float a = dx / (rPup * 0.32f), b = dy / (rPup * 1.55f);
      return a * a + b * b < 1;
    }
    switch (pupille) {
      case PUP_CARREE: return fabsf(dx) < rPup * 0.88f && fabsf(dy) < rPup * 0.88f;
      case PUP_CROIX:  return (fabsf(dx) < rPup * 0.22f && fabsf(dy) < rPup * 1.25f) ||
                              (fabsf(dy) < rPup * 0.22f && fabsf(dx) < rPup * 1.25f);
      case PUP_EN_ETOILE: {
        static const float PX[5] = { 0, 0.951057f, 0.587785f, -0.587785f, -0.951057f }, PY[5] = { -1, -0.309017f, 0.809017f, 0.809017f, -0.309017f };
        float m = -1; int j = 0;                                                    // la pointe la plus proche
        for (int i = 0; i < 5; i++) { float d = dx * PX[i] + dy * PY[i]; if (d > m) { m = d; j = i; } }
        return m + fabsf(dx * PY[j] - dy * PX[j]) * 2.2f < rPup * 1.45f; }
      case PUP_EN_COEUR: { float X = dx / rPup * 1.05f, Y = -dy / rPup * 1.05f + 0.2f, a = X * X + Y * Y - 1;
        return a * a * a - X * X * Y * Y * Y < 0; }
      case PUP_BARRE:  { float a = dx / (rPup * 1.6f), b = dy / (rPup * 0.42f); return a * a * a * a + b * b * b * b < 1; }
      case PUP_BOUTON: { float a = fabsf(dx) - rPup * 0.5f, b = fabsf(dy) - rPup * 0.5f; return a * a + b * b < rPup * rPup * 0.09f; }
      case PUP_X:      return fabsf(dx) < rPup && fabsf(dy) < rPup && fabsf(fabsf(dx) - fabsf(dy)) < rPup * 0.3f;
      default:         return false;
    }
  }

  // Le cas courant (loin des paupières, des reflets et des pupilles spéciales) : le plus vite possible
  template <bool ARC> __attribute__((noinline)) void rondeVite(uint16_t* ligne, int x, int xb, const uint16_t* idx, const int8_t* tl, int lumY, int y) const {
    const uint8_t* tr = TRAME[y & 3];
    const Anneau* const T = table;
    uint16_t* d = ligne + (retourne ? N - 1 - x : x);
    const int pas = retourne ? -1 : 1;
    for (; x <= xb; x++, d += pas) {
      const Anneau& t = T[idx[x]];
      int r = t.c.r, v = t.c.v, b = t.c.b, q = lumY;
      if (ARC && t.arc) {
        const CoulVec& a = arc[((uint8_t)tl[x * 2]) >> 2];
        r += ((a.r - r) * t.arc) >> 8; v += ((a.v - v) * t.arc) >> 8; b += ((a.b - b) * t.arc) >> 8;
      }
      if (t.strie) q = (q * (256 + ((tl[x * 2 + 1] * t.strie) >> 7))) >> 8;
      *d = tramer((r * q) >> 8, (v * q) >> 8, (b * q) >> 8, tr[x & 3]);
    }
  }
  // La case de la table pour chaque point de la ligne
  void casesLigne(uint16_t* idx, int xa, int xb, float cxl, float dy) const {
    const int32_t fin = (int32_t)nbT;
    const float dx = xa - cxl;
    if (formeY == YEUX_CARRE) {
      const float b2 = dy * dy * dy * dy;
      for (int x = xa; x <= xb; x++) { float a = x - cxl; a *= a; int i = (int)(racine(a * a + b2) * (1 / 16.0f)); idx[x] = i < fin ? i : fin - 1; }
      return;
    }
    if (formeY == YEUX_LOSANGE) {
      const float a = 0.8f / 4, b = fabsf(dy) * a;
      for (int x = xa; x <= xb; x++) { float m = fabsf(x - cxl) * a + b; int i = (int)(m * m); idx[x] = i < fin ? i : fin - 1; }
      return;
    }
    const float k = (formeY == YEUX_OVALE ? 1.69f : 1.0f) * 4096;               // 65536 / 16
    int32_t d = (int32_t)(dx * dx * k + dy * dy * 4096) + 1024, e = (int32_t)((2 * dx + 1) * k);     // un carré avance par différences
    const int32_t ee = (int32_t)(2 * k);
    for (int x = xa; x <= xb; x++, d += e, e += ee) { int32_t i = d >> 16; if (i < 0) i = 0; idx[x] = i < fin ? i : fin - 1; }
  }
  // Part (0..4) de la pupille spéciale dans chaque point ; un sondage tous les 4 points suffit loin des bords
  void pupilleLigne(uint8_t* pup, int pa, int pb, float cxl, float dy, bool fine) const {
    auto deux = [&](float dx) { return (dansPupille(dx, dy - 0.25f) ? 1 : 0) | (dansPupille(dx, dy + 0.25f) ? 2 : 0); };
    int avant = deux(pa - cxl);
    for (int x = pa; x <= pb; x += 4) {
      int apres = deux(x + 4 - cxl);
      int f = x + 3 < pb ? x + 3 : pb;
      if (avant == apres && (avant == 0 || avant == 3) && !(fine && avant == 0 && deux(x + 2 - cxl))) memset(pup + x, avant ? 4 : 0, f - x + 1);
      else for (int i = x; i <= f; i++) {
        float dx = i - cxl;
        pup[i] = dansPupille(dx - 0.25f, dy - 0.25f) + dansPupille(dx + 0.25f, dy + 0.25f) + dansPupille(dx - 0.25f, dy + 0.25f) + dansPupille(dx + 0.25f, dy - 0.25f);
      }
      avant = apres;
    }
  }

  // L'œil « normal » : tout vient de la table
  bool ligneRonde(uint16_t* ligne, int y) {
    float dy = y - cy;
    if (rI < 2 || fabsf(dy) >= yExt + 1) return false;
    float decal = decalage(y), cxl = cx + decal;
    float demi = demiLargeur(dy) + 1.5f;
    int xa = entierHaut(cxl - demi), xb = entierBas(cxl + demi);
    if (xa < 0) xa = 0;
    if (xb > N - 1) xb = N - 1;
    // Tout au bord des paupières : rien à voir
    const int yh = y * 16 + 8;
    while (xa <= xb && (yh - haut16[xa] <= -8 || bas16[xa] - yh <= -8)) xa++;
    while (xb >= xa && (yh - haut16[xb] <= -8 || bas16[xb] - yh <= -8)) xb--;
    if (xa > xb) return false;
    float e1y = (y - r1y) * (y - r1y), e2y = (y - r2y) * (y - r2y);
    // Un peu de volume : le bas de l'iris prend la lumière, le haut est plus profond
    float vol = schema == SCH_CARTOON ? 0.06f : 0.16f;
    int lumY = (int)(256 * (1 + vol * dy / rI));
    bool pupForme = pupille != PUP_RONDE && pupille != PUP_ANNEAU && pupille != PUP_AUCUNE;
    if (mode == IRIS_FENTE) pupForme = true;
    const bool pupFine = pupille == PUP_X || pupille == PUP_CROIX || pupille == PUP_EN_ETOILE;
    float portee = rPup * 1.62f + 1;
    const int8_t* tl = nullptr;
    int txd = TT / 2 - (int)lroundf(cxl), tyd = (int)lroundf(dy) + TT / 2;
    if (tex && tyd >= 0 && tyd < TT) tl = (const int8_t*)tex + (size_t)tyd * TT * 2;
    uint16_t idx[ECRAN_TAILLE];
    casesLigne(idx, xa, xb, cxl, dy);
    // Morceaux de la ligne où il y a quelque chose en plus : 1 = reflet, 2 = pupille spéciale
    int ra[3], rb[3]; uint8_t pup[ECRAN_TAILLE + 4];
    ra[0] = ra[1] = ra[2] = 1; rb[0] = rb[1] = rb[2] = 0;
    if (avecReflets) {
      float h = (r1 + 1) * (r1 + 1) - e1y;
      if (h > 0) { h = racine(h); ra[0] = entierHaut(r1x + decal - h); rb[0] = entierBas(r1x + decal + h); }
      h = (r2 + 1) * (r2 + 1) - e2y;
      if (h > 0) { h = racine(h); ra[1] = entierHaut(r2x + decal - h); rb[1] = entierBas(r2x + decal + h); }
    }
    if (pupForme && fabsf(dy) < portee) {
      ra[2] = entierHaut(cxl - portee); rb[2] = entierBas(cxl + portee);
      if (ra[2] < xa) ra[2] = xa;
      if (rb[2] > xb) rb[2] = xb;
      if (ra[2] <= rb[2]) {
        pupilleLigne(pup, ra[2], rb[2], cxl, dy, pupFine);
        while (ra[2] <= rb[2] && !pup[ra[2]]) ra[2]++;                // le tour de la pupille est un iris normal
        while (rb[2] >= ra[2] && !pup[rb[2]]) rb[2]--;
      }
    }
    const uint8_t* tr = TRAME[y & 3];
    bool allume = false;
    for (int x = xa; x <= xb; x++) {
      const int dHaut = yh - haut16[x], dBas = bas16[x] - yh;
      if (dHaut <= -8 || dBas <= -8) continue;           // caché par une paupière
      const int tx = x + txd;
      const bool texOk = tl && (unsigned)tx < (unsigned)TT, special = (x >= ra[2] && x <= rb[2]) || (x >= ra[0] && x <= rb[0]) || (x >= ra[1] && x <= rb[1]);
      if (texOk && !special && dHaut >= 320 && dBas >= 144 && table[idx[x]].k == 255) {
        // Jusqu'où peut-on aller vite ?
        int f = xb < TT - 1 - txd ? xb : TT - 1 - txd, z = x;
        for (int i = 0; i < 3; i++) if (ra[i] <= rb[i] && ra[i] > x && ra[i] <= f) f = ra[i] - 1;
        z = loin(z, f, yh, 320, 144);
        while (z > x && table[idx[z]].k != 255) z--;
        if (arcEnCiel) rondeVite<true>(ligne, x, z, idx, tl + txd * 2, lumY, y);
        else rondeVite<false>(ligne, x, z, idx, tl + txd * 2, lumY, y);
        allume = true; x = z; continue;
      }
      const Anneau& t = table[idx[x]];
      int k = t.k;
      if (!k) continue;
      int r = t.c.r, v = t.c.v, b = t.c.b;
      const int np = x >= ra[2] && x <= rb[2] ? pup[x] : 0;
      if (np < 4) {
        if (t.arc) {
          const CoulVec& a = arc[texOk ? ((uint8_t)tl[tx * 2]) >> 2 : ((int)((atan2Rapide(dy, x - cxl) + 3.14159265f) * (64 / 6.2831853f)) & 63)];
          r += ((a.r - r) * t.arc) >> 8; v += ((a.v - v) * t.arc) >> 8; b += ((a.b - b) * t.arc) >> 8;
        }
        int q = lumY;
        if (t.strie && texOk) q = (q * (256 + ((tl[tx * 2 + 1] * t.strie) >> 7))) >> 8;
        r = (r * q) >> 8; v = (v * q) >> 8; b = (b * q) >> 8;
        if (np) { r += ((coul[3].r - r) * np) >> 2; v += ((coul[3].v - v) * np) >> 2; b += ((coul[3].b - b) * np) >> 2; }
      } else { r = coul[3].r; v = coul[3].v; b = coul[3].b; }
      if ((x >= ra[0] && x <= rb[0]) || (x >= ra[1] && x <= rb[1])) {
        int f = reflet(x - decal, e1y, e2y);
        if (f) {
          if (r > 255) r = 255;
          if (v > 255) v = 255;
          if (b > 255) b = 255;
          r += ((255 - r) * f) >> 8; v += ((255 - v) * f) >> 8; b += ((255 - b) * f) >> 8;
        }
      }
      if (dHaut < 320 || dBas < 144) {                   // près d'une paupière : ombre, et bord lissé
        int lum, couv;
        paupiere16(dHaut, dBas, lum, couv);
        r = (r * lum) >> 8; v = (v * lum) >> 8; b = (b * lum) >> 8;
        k = (k * couv) >> 8;
      }
      if (k >= 255) ligne[retourne ? N - 1 - x : x] = tramer(r, v, b, tr[x & 3]);
      else poser(ligne, x, y, r > 255 ? 255 : r, v > 255 ? 255 : v, b > 255 ? 255 : b, k);
      allume = true;
    }
    return allume;
  }

  // Couleur d'un indice de zone (voir zoneForme)
  inline const CoulVec& couleurZone(int z) const { return z >= 200 ? fondu[z - 200] : (z >= 100 ? arc[z - 100] : coul[z]); }
  // Les formes spéciales (cœur, étoile, motifs...) sont longues à calculer : on les sonde d'abord sur
  // une grille de 4 x 4 pixels. Un carreau dont les coins et le milieu sont dans la même zone se
  // remplit d'un coup (les dégradés sont interpolés) ; dans les autres, chaque pixel est calculé à
  // ses 4 coins, et leur moyenne lisse les bords.
  static const int NG = ECRAN_TAILLE / 4 + 2;
  struct Coins {
    int16_t z[ECRAN_TAILLE + 6];                 // zones aux coins des pixels, sur la ligne de coins « y »
    int y, cj;
    int16_t g[2][NG];                            // la grille : bord du haut, bord du bas
    bool uni[NG], su[NG];                        // carreau uni ; coins z connus pour ce carreau
    float cx;
  };
  void grille(Coins& c, int cj, float cxl) {
    const bool monte = c.cj == cj - 1 && c.cx == cxl, descend = c.cj == cj + 1 && c.cx == cxl;
    if (monte) memcpy(c.g[0], c.g[1], sizeof c.g[0]);
    if (descend) memcpy(c.g[1], c.g[0], sizeof c.g[0]);
    c.cj = cj; c.cx = cxl; c.y = -1000; memset(c.su, 0, sizeof c.su);
    const float yh = cj * 4 - 0.5f - cy, r = fmaxf(yExt, rI) + 6;
    const int a = borneI((int)(cxl - r) / 4, NG - 2), b = borneI((int)(cxl + r) / 4 + 1, NG - 2);
    const bool fin = mode == IRIS_MOTIF && (motif == M_RADAR || motif == M_HYPERESPACE || motif == M_TELE);     // trop de petits détails
    if (fin) { for (int i = 0; i < NG; i++) c.uni[i] = false; return; }
    for (int i = a; i <= b + 1; i++) {
      const float x = i * 4 - 0.5f - cxl;
      if (!monte) c.g[0][i] = zoneForme(x, yh);
      if (!descend) c.g[1][i] = zoneForme(x, yh + 4);
    }
    for (int i = 0; i < NG; i++) {
      c.uni[i] = false;
      if (i < a || i > b) continue;
      const int k = c.g[0][i];
      if (k < 100) c.uni[i] = k == c.g[0][i + 1] && k == c.g[1][i] && k == c.g[1][i + 1] && k == zoneForme(i * 4 + 1.5f - cxl, yh + 2);
      else {                                               // dégradé : assez régulier pour être interpolé ?
        const int f = k / 100, l = f == 2 ? 9 : 14;
        const int q[3] = { c.g[0][i + 1], c.g[1][i], c.g[1][i + 1] };
        int e[3], j = 0;
        for (; j < 3; j++) { if (q[j] / 100 != f) break; e[j] = ecartZone(k, q[j]); if (e[j] > l || e[j] < -l) break; }
        if (j < 3) continue;
        const int m = zoneForme(i * 4 + 1.5f - cxl, yh + 2);
        if (m / 100 != f) continue;
        j = ecartZone(k, m) * 4 - e[0] - e[1] - e[2];
        c.uni[i] = j <= 9 && j >= -9;
      }
    }
  }
  static inline int ecartZone(int a, int b) { return a >= 200 || a < 100 ? b - a : ((b - a + 96) & 63) - 32; }     // le dégradé 100..163 boucle

  void plage(uint16_t* ligne, int x, int xb, int y, const CoulVec& c) const {
    uint16_t m[4]; for (int i = 0; i < 4; i++) m[i] = tramer(c.r, c.v, c.b, trame(i, y));
    if (retourne) for (uint16_t* d = ligne + N - 1 - x; x <= xb; x++) *d-- = m[x & 3];
    else for (; x <= xb; x++) ligne[x] = m[x & 3];
  }
  void degrade(uint16_t* ligne, int x, int xb, int y, int z0, int pas, int base) const {
    const uint8_t* tr = TRAME[y & 3];
    for (; x <= xb; x++, z0 += pas) {
      const CoulVec& c = base >= 200 ? fondu[borneI((z0 >> 6) - 200, 15)] : arc[((z0 >> 6) - 100) & 63];
      ligne[retourne ? N - 1 - x : x] = tramer(c.r, c.v, c.b, tr[x & 3]);
    }
  }

  bool ligneIris(uint16_t* ligne, int y, Coins& coins) {
    float dy = y - cy;
    if (rI < 2 || fabsf(dy) >= yExt + 1) return false;
    float decal = decalage(y), cxl = cx + decal;
    float demi = demiLargeur(dy) + 2;
    int xa = entierHaut(cxl - demi), xb = entierBas(cxl + demi);
    if (xa < 0) xa = 0;
    if (xb > N - 1) xb = N - 1;
    if (xa > xb) return false;
    const bool lisse = decal == 0 && filtre != FIL_PIXEL && filtre != FIL_LED;
    float e1y = (y - r1y) * (y - r1y), e2y = (y - r2y) * (y - r2y);
    bool avecR = avecReflets && mode != IRIS_MOTIF && (e1y < (r1 + 1) * (r1 + 1) || e2y < (r2 + 1) * (r2 + 1));
    const int yh = y * 16 + 8;
    int16_t autre[ECRAN_TAILLE + 6];
    int16_t *hautC = coins.z, *basC = autre;                // lignes de coins au-dessus et en dessous de ce pixel
    bool garde = false;                                     // une des deux est déjà connue (ligne d'avant)
    const int cj = y >> 2, fy = (y & 3) * 2 + 1;
    if (lisse) {
      if (coins.cj != cj || coins.cx != cxl) grille(coins, cj, cxl);
      garde = coins.y == y || coins.y == y + 1;
      if (coins.y == y + 1) { hautC = autre; basC = coins.z; }
    }
    const uint8_t* tr = TRAME[y & 3];
    bool allume = false;
    int dernier = -1;                                       // dernier coin calculé sur la ligne
    for (int x = xa; x <= xb; ) {
      const int i = x >> 2;
      int f = lisse ? ((i * 4 + 3) < xb ? i * 4 + 3 : xb) : x;
      int z0 = 0, pas = 0;                                  // carreau uni : zone (1/64) au premier pixel, et pas
      const bool uni = lisse && coins.uni[i];
      const int base = uni ? coins.g[0][i] : 0;
      if (uni) {
        const int k = base;
        if (k < 0) { x = f + 1; continue; }
        if (k < 100) {                                      // couleur unie : avec les carreaux suivants
          z0 = k * 64;
          for (int j = i + 1; j * 4 <= xb && coins.uni[j] && coins.g[0][j] == k; j++) f = j * 4 + 3 < xb ? j * 4 + 3 : xb;
        } else {
          const int d1 = ecartZone(k, coins.g[0][i + 1]), d2 = ecartZone(k, coins.g[1][i]), d3 = ecartZone(k, coins.g[1][i + 1]);
          const int g = d2 * fy, d = d1 * (8 - fy) + d3 * fy;               // bords gauche et droit, en 1/8
          pas = (d - g) * 2; z0 = k * 64 + g * 8 + pas / 2 + pas * (x & 3) + 32;
        }
      } else if (lisse) {
        const bool su = garde && coins.su[i];
        for (int j = i * 4 > dernier ? i * 4 : dernier + 1; j <= i * 4 + 4; j++) {
          if (!su || hautC == autre) hautC[j] = zoneForme(j - 0.5f - cxl, dy - 0.5f);
          if (!su || basC == autre) basC[j] = zoneForme(j - 0.5f - cxl, dy + 0.5f);
        }
        dernier = i * 4 + 4; coins.su[i] = true;
      }
      for (; x <= f; x++, z0 += pas) {
        const int dHaut = yh - haut16[x], dBas = bas16[x] - yh;
        if (dHaut <= -8 || dBas <= -8) continue;
        if (uni && !avecR && dHaut >= 320 && dBas >= 144) {               // loin des paupières : au plus vite
          const int e = loin(x, f, yh, 320, 144);
          if (base < 100) plage(ligne, x, e, y, couleurZone(base));
          else degrade(ligne, x, e, y, z0, pas, base);
          z0 += pas * (e - x); x = e; allume = true;
          continue;
        }
        int r, v, b, k = 256, z;
        if (uni || !lisse) {
          if (uni) { z = z0 >> 6; if (base >= 200) z = borneI(z - 200, 15) + 200; else if (base >= 100) z = 100 + ((z - 100) & 63); }
          else z = zoneForme(x - cxl, dy);
          if (z < 0) continue;
          const CoulVec& c = couleurZone(z);
          r = c.r; v = c.v; b = c.b;
        } else {
          const int q[4] = { hautC[x], hautC[x + 1], basC[x], basC[x + 1] };
          if (q[0] == q[1] && q[0] == q[2] && q[0] == q[3]) {               // loin d'un bord : rien à mélanger
            if (q[0] < 0) continue;
            const CoulVec& c = couleurZone(q[0]);
            if (!avecR && dHaut >= 320 && dBas >= 144) { ligne[retourne ? N - 1 - x : x] = tramer(c.r, c.v, c.b, tr[x & 3]); allume = true; continue; }
          }
          int n = 0; r = v = b = 0; z = 0;
          for (int j = 0; j < 4; j++) {
            if (q[j] < 0) continue;
            const CoulVec& c = couleurZone(q[j]);
            r += c.r; v += c.v; b += c.b; n++;
            if (q[j] == 3 || q[j] == 5) z = q[j];
          }
          if (!n) continue;
          if (n == 4) { r >>= 2; v >>= 2; b >>= 2; } else { r /= n; v /= n; b /= n; }
          k = n * 64;
        }
        if (avecR && z != 5 && z != 3) { int f = reflet(x - decal, e1y, e2y); if (f) { r += ((255 - r) * f) >> 8; v += ((255 - v) * f) >> 8; b += ((255 - b) * f) >> 8; } }
        if (dHaut < 320 || dBas < 144) {
          int lum, couv;
          paupiere16(dHaut, dBas, lum, couv);
          r = (r * lum) >> 8; v = (v * lum) >> 8; b = (b * lum) >> 8; k = (couv * k) >> 8;
        }
        poser(ligne, x, y, r, v, b, k);
        allume = true;
      }
    }
    if (lisse) {                                            // la ligne de coins commune avec la prochaine ligne
      if (retourne) { if (hautC == autre) memcpy(coins.z, autre, sizeof autre); coins.y = y; }
      else { if (basC == autre) memcpy(coins.z, autre, sizeof autre); coins.y = y + 1; }
    }
    return allume;
  }

  // Le pelage, les plumes ou la neige autour de l'œil
  bool ligneFond(uint16_t* ligne, int y) {
    float q = (y - N * 0.5f) / (N * 0.5f), l = 1.02f - 0.12f * q * q - 0.06f * q;
    int r = (int)(pr * l), v = (int)(pv * l), b = (int)(pb * l);
    if (r > 255) r = 255;
    if (v > 255) v = 255;
    if (b > 255) b = 255;
    uint16_t m[4];
    for (int x = 0; x < 4; x++) m[x] = tramer(r, v, b, trame(x, y));
    const uint32_t p[2] = { m[0] | (uint32_t)m[1] << 16, m[2] | (uint32_t)m[3] << 16 };
    for (int x = change.x0 & ~1; x <= change.x1; x += 2) *(uint32_t*)(ligne + x) = p[(x >> 1) & 1];      // 2 points à la fois
    return true;
  }

  // Fard à paupières : un dégradé qui part du bord de la paupière du haut
  bool ligneFard(uint16_t* ligne, int y) {
    const float H = 84;
    bool a = false;
    for (int x = 30; x < N - 30; x++) {
      if (!(x & 15) && hautB[x >> 4] <= y * 16 - 16) { x += 15; continue; }          // tout le bloc est sous la paupière
      const float d = haut[x] - y;
      if (d <= -0.5f || d >= H) continue;
      float k = d < 0.5f ? d + 0.5f : 1 - d * (1 / H), u = (x - N * 0.5f) * (1 / 205.0f);
      u *= u; k *= 1 - u * u;
      if (k <= 0.02f) continue;
      poser(ligne, x, y, 170 + (int)(70 * k), 40 + (int)(50 * k), 190, (int)(256 * k * (2 - k)));
      a = true;
    }
    return a;
  }

  // La buée, sauf là où le balai est passé
  bool ligneBuee(uint16_t* ligne, int y) {
    float limite = essuieX + essuieDX * (N - y);
    int xa = 0, xb = N - 1;
    if (essuieCote < 0) xa = (int)limite;
    if (essuieCote > 0) xb = (int)limite;
    if (xa < 0) xa = 0;
    if (xb > N - 1) xb = N - 1;
    for (int x = xa; x <= xb; x++) {
      float n = 0.9f + 0.06f * sinT(x * 0.013f + y * 0.007f) + 0.04f * sinT(x * 0.031f - y * 0.027f);
      poser(ligne, x, y, 178, 196, 212, (int)(256 * buee * n));
    }
    return xa <= xb;
  }

  // Formes spéciales : renvoie la couleur (indice) ou -1 si le pixel reste noir
  int zoneForme(float dx, float dy) {
    float nx = dx * iR, ny = dy * iR;
    float rx = nx * cosR - ny * sinR, ry = nx * sinR + ny * cosR;
    switch (mode) {
      case IRIS_COEUR: {
        float s = 1.22f * iE;
        float X = rx * s, Y = -ry * s + 0.28f;
        float a = X * X + Y * Y - 1;
        if (a * a * a - X * X * Y * Y * Y >= 0) return -1;
        float X2 = X * 1.45f, Y2 = (Y - 0.12f) * 1.45f;     // cœur intérieur plus clair
        float a2 = X2 * X2 + Y2 * Y2 - 1;
        return (a2 * a2 * a2 - X2 * X2 * Y2 * Y2 * Y2 < 0) ? 2 : 1;
      }
      case IRIS_ETOILE: {
        float r = racine(rx * rx + ry * ry) * iE;
        float th = atan2Rapide(ry, rx);
        float c = fabsf(sinT(2.5f * th + 3.1415927f));
        float bord = 0.42f + 0.56f * c * c;
        if (r >= bord) return -1;
        return r < bord * 0.5f ? 2 : 1;
      }
      case IRIS_SPIRALE: {
        float r = racine(nx * nx + ny * ny);
        if (r < 0.13f) return 3;                       // petit point au centre
        float th = atan2Rapide(ny, nx);
        float v = th * (2 / 6.2831853f) + r * 3.2f - phase;
        v -= entierBas(v);
        if (r > 0.93f) return 0;
        return v < 0.5f ? 1 : 5;
      }
      case IRIS_FLOCON: {
        float r = racine(rx * rx + ry * ry);
        if (r > 0.94f) return 0;
        float th = atan2Rapide(ry, rx);
        const float S = 1.0471976f;                    // 60°
        float t6 = th - S * entierBas(th * (1 / S) + 0.5f);     // angle relatif à la branche la plus proche
        float a = r * cosT(t6), b = fabsf(r * sinT(t6));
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
        float X = rx * iE, Y = ry * iE;
        bool dans = false;
        int n = icone[1] ? 2 : 1;
        for (int i = 0; i < n && !dans; i++) {
          float ox = n == 2 ? (i ? 0.31f : -0.31f) : 0;
          float sx = n == 2 ? 1 / 0.56f : 1.0f;
          dans = glyphe(icone[i], (X - ox) * sx, Y * sx);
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
    float r = racine(r2);
    if (r > 0.95f && motif != M_ECLIPSE) return 0;                 // fin liseré sombre autour
    switch (motif) {
      case M_PROGRES: {
        if (r < 0.5f) return r < 0.42f ? -1 : 0;
        if (r > 0.88f) return 0;
        float a = atan2Rapide(rx, -ry) * (1 / PI2); if (a < 0) a += 1; // 0 en haut, sens horaire
        if (a < prm[0]) return 100 + (((int)(a * 64 + phase * 30)) & 63);
        return 3;
      }
      case M_HYPNOSE: {
        float v = r * prm[0] - phase; v -= entierBas(v);
        if (v < 0.45f) return 3;
        return 100 + (((int)((r + phase * 0.1f) * 64)) & 63);
      }
      case M_RADAR: {
        if (fabsf(r - 0.33f) < 0.012f || fabsf(r - 0.66f) < 0.012f || fabsf(rx) < 0.008f || fabsf(ry) < 0.008f) return 202;
        float a = atan2Rapide(ry, rx) * (1 / PI2);
        float d = phase - a; d -= entierBas(d);                        // 0 = sous l'aiguille
        if (d < 0.22f) return 200 + (int)(d * (15 / 0.22f));
        return 215;
      }
      case M_LAVE: {
        float v = sinT(nx * 4.2f + phase) + sinT(ny * 3.7f - phase * 1.3f) + sinT((nx + ny) * 3.1f + phase * 0.7f)
                + sinT(r * 7.0f - phase * 1.7f);
        return 100 + (((int)((v + 4) * 9 + phase * 6)) & 63);
      }
      case M_KALEIDO: {
        float a = atan2Rapide(ry, rx);
        const float sec = PI2 * inverse(prm[0]);
        a = fabsf(a - sec * entierBas(a * prm[0] * (1 / PI2) + 0.5f));                 // replié dans une branche (miroir)
        float x = r * sinT(a + 1.5707963f), y = r * sinT(a);
        float v = sinT(x * 9 - phase * 2) * sinT(y * 11 + phase) + 0.6f * sinT(r * 13 - phase * 3);
        if (v > 0.55f) return 4;
        if (v < -0.6f) return 3;
        return 100 + (((int)((v + 1) * 20 + r * 30 + phase * 8)) & 63);
      }
      case M_GALAXIE: {
        if (r < 0.1f) return 4;
        float a = atan2Rapide(ry, rx);
        float v = a * prm[0] * (1 / PI2) + logRapide(r + 0.05f) * 1.3f - phase;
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
        float s = prm[0] * iE;
        int a = (int)entierBas(rx * s + phase), b = (int)entierBas(ry * s);
        return ((a + b) & 1) ? 1 : 5;
      }
      case M_ECLIPSE: {
        if (r > 0.97f) return 0;
        float mx = rx - prm[0], my = ry - prm[1];
        float dm = racine(mx * mx + my * my);
        if (dm < 0.9f) return dm > 0.85f ? 4 : -1;                   // la lune (noire, bord blanc)
        float g = 1 - r;                                             // soleil : centre très clair
        return g > 0.6f ? 4 : (g > 0.3f ? 2 : 1);
      }
      case M_TROU_NOIR: {
        if (r < prm[0]) return -1;
        if (r < prm[0] + 0.035f) return 4;                           // horizon qui brille
        float a = atan2Rapide(ry, rx);
        float v = a * 2 * (1 / PI2) + 0.35f * inverse(r + 0.05f) - phase;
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
        float f = v - entierBas(v);
        if (f < 0.07f) return 4;                                     // écume
        return 100 + (((int)(v * 10 + phase * 2)) & 63);
      }
      case M_BATTERIE: {
        float x = rx * iE, y = ry * iE, ax = fabsf(x), ay = fabsf(y);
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
        float a = (atan2Rapide(ny, nx) * (1 / PI2) + 0.5f) * S;
        int i = (int)a; float bord = fabsf(a - i - 0.5f);
        uint32_t h = (uint32_t)(i % S + 1) * 2654435761u; h ^= h >> 15; h *= 0x2c1b3c6d; h ^= h >> 13;
        float v = logRapide(r + 0.02f) * 0.42f - phase * (0.7f + (h & 255) / 400.0f) + ((h >> 8) & 1023) / 1023.0f;
        v -= entierBas(v);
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
        float barre = ny * 0.5f + 0.5f - phase * 0.021f; barre -= entierBas(barre);
        int g = (int)(h & 15);
        return 200 + (barre < 0.16f ? g / 3 : g);
      }
      case M_FLEUR: {
        float a = atan2Rapide(ry, rx), n = prm[0];
        float c = fabsf(cosT(a * n * 0.5f)), l = (0.3f + 0.64f * racine(c)) * prm[1];
        if (r < 0.2f * (0.4f + 0.6f * prm[1])) return ((int)((rx + 2) * 22) + (int)((ry + 2) * 22)) & 1 ? 4 : 5;   // le cœur
        if (r < l) {
          if (c > 0.995f && r < l * 0.75f) return 0;                  // la nervure
          return 100 + (int)(r / l * 32);
        }
        float c2 = fabsf(sinT(a * n * 0.5f)), l2 = (0.3f + 0.6f * racine(c2)) * prm[1];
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
    return racine(ex * ex + ey * ey);
  }

  // Un symbole dans un carré -1..1 (y vers le bas)
  static bool glyphe(char c, float x, float y) {
    const float E = 0.11f;                                // demi-épaisseur du trait
    switch (c) {
      case '!':
        return distSeg(x, y, 0, -0.62f, 0, 0.16f) < E * 1.25f || (x * x + (y - 0.5f) * (y - 0.5f)) < 0.15f * 0.15f;
      case '?': {
        float cy = -0.25f, rr = racine(x * x + (y - cy) * (y - cy));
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
    if (x > 0.45f || x < -0.45f || y > 0.76f || y < -0.76f) return false;
    // Milieu et demi-longueurs de chaque segment (tous droits : pas besoin de division)
    static const float S[7][4] = { {0, -H, W, 0}, {W, -H / 2, 0, H / 2}, {W, H / 2, 0, H / 2}, {0, H, W, 0},
                                   {-W, H / 2, 0, H / 2}, {-W, -H / 2, 0, H / 2}, {0, 0, W, 0} };
    for (int i = 0; i < 7; i++) if ((m >> i) & 1) {
      float ex = fabsf(x - S[i][0]) - S[i][2], ey = fabsf(y - S[i][1]) - S[i][3];
      if (ex < 0) ex = 0;
      if (ey < 0) ey = 0;
      if (ex * ex + ey * ey < (E * 1.15f) * (E * 1.15f)) return true;
    }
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
    cote = im.cote;
    prI = (int)pr; pvI = (int)pv; pbI = (int)pb;
    sourR = (int)(pr * 0.30f); sourV = (int)(pv * 0.23f); sourB = (int)(pb * 0.20f);
    roseR = (int)(pr * 0.85f + 20); if (roseR > 255) roseR = 255; roseV = (int)(pv * 0.55f); roseB = (int)(pb * 0.6f);
    d2Lisere = (int)((rH + 4.5f) * (rH + 4.5f) / 16);                       // liseré : 4 pixels autour de l'iris
    iLisere = (int)(0.32f * 256 * 256 / ((rH + 2.5f) * 8 / 16));
    if (!sinus8[64]) for (int i = 0; i < 256; i++) sinus8[i] = (int8_t)(127 * sinT(i * 6.2831853f / 256));
    for (int i = 0; i < 182; i++) racineCase[i] = (uint8_t)racine(i * 16.0f + 8);    // distance au centre / 4, toutes les 16 cases
  }

  struct ColHumaine { int16_t sourcil, pente; uint16_t ombre, lgCil, invCil, demi, bout, poil; uint8_t br, bv, bb; bool petits; };
  // Tout ce qui ne dépend que de la colonne, ou que de la distance au centre : une fois par
  // image. Après, chaque point n'est qu'une lecture et quelques multiplications entières.
  void colonnesHumaines() {
    const float c = N / 2.0f, sens = cote == 0 ? 1.0f : -1.0f;
    auto b01 = [](float k) { return k < 0 ? 0.0f : (k > 1 ? 1.0f : k); };
    for (int x = 0; x < N; x++) {
      ColHumaine& h = hum[x];
      const float u = (x - c) / 150.0f, vo = u * sens, u2 = u * u;                 // vo > 0 vers l'oreille
      const float px = (x - c) / c, rose = b01((-vo - 0.95f) * 2), l = 1 - 0.18f * u2;
      h.br = (uint8_t)((242 - 17 * rose) * l); h.bv = (uint8_t)((238 - 88 * rose) * l); h.bb = (uint8_t)((230 - 80 * rose) * l);
      for (int j = 0; j < 4; j++) blanc[j][x] = tramer(h.br, h.bv, h.bb, trame(x, j));
      h.ombre = (uint16_t)(1024 * 0.16f * px * px);
      const float ferme = bas[x] <= haut[x] + 1 ? 0.8f : 1.0f;                       // yeux fermés : cils vers le bas
      const float lg = (18 + 14 * b01(vo * 0.8f + 0.4f)) * ferme;                    // cils plus longs vers l'extérieur
      h.lgCil = (uint16_t)(lg * 16); h.invCil = (uint16_t)(1.9f * 16 * 4096 / h.lgCil);
      h.pente = (int16_t)(sens * 0.55f * (1 + vo) * 256);
      h.sourcil = (int16_t)((hautOuvert[x] - 108 - 22 * (1 - (u2 < 1 ? u2 : 1))) * 16);
      const float bout = b01(fminf(vo + 1.25f, 1.45f - vo) * 6);
      h.demi = bout > 0 ? (uint16_t)(14 * 16 * (1 - 0.35f * (vo > 0 ? vo : 0))) : 0;
      h.bout = (uint16_t)(256 * bout);
      h.poil = (uint16_t)((int)((x * 0.95f + 3 * sinT(x * 0.11f)) * (1024 / 6.2831853f)) & 1023);
      h.petits = fabsf(u) < 1.4f;
      // De haut en bas, ce qu'on trouve dans cette colonne : peau, sourcil, peau, pli, peau,
      // paupière et cils, œil, cils du bas, peau. zoneH[x][i] : la ligne où finit la zone i
      const int H = haut16[x], B = bas16[x]; int16_t* z = zoneH[x] + 1;
      const bool clos = B <= H + 16;
      z[0] = (h.sourcil - h.demi) >> 4; z[1] = h.demi ? ((h.sourcil + h.demi) >> 4) + 1 : z[0];
      z[2] = hautOuvert[x] - 46; z[3] = hautOuvert[x] - 37;
      z[4] = (H - 568) >> 4;
      z[5] = clos ? (B >> 4) + 1 : (H + 15) >> 4; z[6] = clos ? z[5] : ((B - 1) >> 4);
      z[7] = clos ? (B >> 4) + 21 : (B + 480) >> 4;
      z[-1] = -32768; z[8] = 32767;
      for (int i = 1; i < 8; i++) if (z[i] < z[i - 1]) z[i] = z[i - 1];
    }
    for (int k = 0; k < NB16; k++) {                                                // les mêmes, par blocs de 16 colonnes
      const int a = k * 16, b = a + 16 < N ? a + 16 : N;
      int16_t *bas = zoneBas[k], *haut = zoneHaut[k];                               // début au plus bas, fin au plus haut
      for (int i = 0; i < 10; i++) bas[i] = haut[i] = zoneH[a][i];
      for (int x = a + 1; x < b; x++) for (int i = 1; i < 9; i++) { const int v = zoneH[x][i]; if (v > bas[i]) bas[i] = v; if (v < haut[i]) haut[i] = v; }
    }
    for (int i = 0; i < NPEAU; i++) {                                               // la peau, de sombre à claire
      float l = 0.46f + 0.58f * i / (NPEAU - 1);
      const CoulVec k = coulVec(pr * l, pv * l, pb * l);
      for (int j = 0; j < 16; j++) peau[j >> 2][i * 4 + (j & 3)] = tramer(k.r, k.v, k.b, trame(j & 3, j >> 2));
    }
    for (int i = 0; i < 70; i++) { float d = (i - 1) * 0.5f; ombreH[i] = (uint16_t)(256 * (0.55f + 0.45f * (d < 0 ? 0 : (d > 34 ? 34 : d)) / 34)); }
  }
  // L'iris selon la distance au centre (au carré, par pas de 16)
  void irisHumain() {
    auto b01 = [](float k) { return k < 0 ? 0.0f : (k > 1 ? 1.0f : k); };
    nbH = (int)((rH + 1.5f) * (rH + 1.5f) / 16) + 2;
    if (nbH > NT) nbH = NT;
    const float lP = rH - rPH;
    for (int i = 0; i < nbH; i++) {
      const float d = racine((i + 0.5f) * 16), t = d / rH, tc = (d - rPH) / lP;
      const float q = b01(1 - tc / 0.42f);                                          // collerette plus claire
      Anneau& a = table[i];
      if (noisette) a.c = coulVec(ir + (205 - ir) * q * 0.8f, iv + (145 - iv) * q * 0.8f, ib + (50 - ib) * q * 0.8f);
      else a.c = coulVec(ir + (ir * 0.45f + 25) * q * 0.6f, iv + (iv * 0.45f + 25) * q * 0.6f, ib + (ib * 0.45f + 25) * q * 0.6f);
      float l = 1;
      if (tc < 0.08f) l *= 0.55f + 0.45f * (tc > 0 ? tc : 0) / 0.08f;               // bord de la pupille
      if (t > 0.84f) { float z = (t - 0.84f) / 0.16f; l *= 1 - (z < 1 ? z * z : 1) * 0.8f; }   // anneau sombre (limbe)
      l *= 1 - b01(rPH - d + 0.5f);                                                 // pupille
      a.k = (uint8_t)(255 * b01(rH - d + 0.5f));
      a.arc = (uint8_t)(255 * l);
      a.strie = (uint8_t)(tc < 0.55f && tc > -0.1f ? 1 : 0);                         // le bord de la collerette est dentelé
    }
    table[nbH - 1].k = 0;
    dentelle = (int)(0.09f * lP * 16);
  }

  static inline int borneI(int k, int a) { return k < 0 ? 0 : (k > a ? a : k); }
  static inline int mixI(int a, int b, int k) { return a + (((b - a) * k) >> 8); }

  // Un point du blanc de l'œil ou de l'iris (tl : la ligne de la texture, décalée ; d2 : distance² / 16)
  inline void pointOeil(const ColHumaine& h, int dHaut, int dBas, int d2, int f, int lumY, int& r, int& v, int& b) const {
    int om = dHaut < 544 ? ombreH[(dHaut + 8) >> 3] : 256;                          // ombre de la paupière
    if (dBas < 128) om = (om * (210 + ((dBas > 0 ? dBas : 0) * 92 >> 8))) >> 8;
    const int kI = d2 < nbH ? table[d2].k : 0;
    if (kI < 255) {
      int l = om;
      if (d2 < d2Lisere) { int k = ((d2Lisere - d2) * iLisere) >> 8; l = (l * (256 - (k > 82 ? 82 : k))) >> 8; }     // liseré sombre autour de l'iris
      r = (h.br * l) >> 8; v = (h.bv * l) >> 8; b = (h.bb * l) >> 8;
    }
    if (kI > 0) {
      const Anneau& t = table[d2];
      const CoulVec* c = &t.c;
      if (t.strie) { int j = d2 + ((dentelle * f * racineCase[d2 >> 4]) >> 12); c = &table[j < 0 ? 0 : (j >= nbH ? nbH - 1 : j)].c; }
      int l = ((225 + ((f * 87) >> 7)) * t.arc) >> 8;
      l = (((l * lumY) >> 8) * om) >> 8;
      const int R = (c->r * l) >> 8, V = (c->v * l) >> 8, B = (c->b * l) >> 8;
      if (kI == 255) { r = R; v = V; b = B; }
      else { r = mixI(r, R, kI); v = mixI(v, V, kI); b = mixI(b, B, kI); }
    }
  }

  // À quelle distance (1/16 de pixel) du cil le plus proche est-on ? Un cil tous les 10,5 points en haut, 17 en bas
  inline int ecartCil(int x, int d) const { int m = (x * 16 + ((d * hum[x].pente) >> 8) + 16800) % 168 - 84; return m < 0 ? -m : m; }
  inline int ecartPetit(int x, int d) const { int m = (x * 16 + 27200 - ((d * (cote == 0 ? 154 : -154)) >> 8)) % 272 - 136; return m < 0 ? -m : m; }
  // Un point de peau : paupières, cils, sourcil
  inline void pointPeau(const ColHumaine& h, int x, int y, int l0, int dHaut, int dBas, int ph, int& R, int& V, int& B) const {
    int l = l0 - h.ombre;                                                           // en 1/1024
    const bool ferme = bas16[x] <= haut16[x] + 16;
    if (dHaut <= 8 || ferme) {
      if (ferme && y * 16 >= bas16[x]) {                                            // œil fermé : la ligne des cils
        const int d = y * 16 - bas16[x], k = borneI((88 - d) * 16, 256);
        if (d < 320) l = (l * (901 + ((d * 98) >> 8))) >> 10;
        teintePeau(l, R, V, B);
        if (k) { R = mixI(R, 38, k); V = mixI(V, 24, k); B = mixI(B, 22, k); }
        return;
      }
      const int d = 8 - dHaut;                                                      // paupière du haut
      if (d < 576) l = (l * (881 + (d >> 2))) >> 10;
      int pli = hautOuvert[x] - 42 - y; if (pli < 0) pli = -pli;
      if (pli < 5) l = (l * (819 + 41 * pli)) >> 10;
      teintePeau(l, R, V, B);
      // sourcil : poil par poil, il suit la pente de la paupière (fâché, triste)
      int sb = h.sourcil - y * 16; if (sb < 0) sb = -sb;
      if (sb < h.demi) {
        const int poil = 184 + (int)(sinus8[((h.poil + ph) & 1023) >> 2] * 72 >> 7);           // 0..256
        int k = ((h.demi - sb) * 72) >> 4; if (k > 256) k = 256;
        k = (((k * h.bout) >> 8) * (141 + ((115 * poil) >> 8))) >> 8;
        R = mixI(R, (sourR * poil) >> 8, k); V = mixI(V, (sourV * poil) >> 8, k); B = mixI(B, (sourB * poil) >> 8, k);
      }
      if (d < h.lgCil) {                                                            // un cil, de plus en plus fin
        const int m = ecartCil(x, d);
        const int k = borneI((38 - ((d * h.invCil) >> 12) - m) * 16, 256);
        if (k) { R = mixI(R, 30, k); V = mixI(V, 20, k); B = mixI(B, 18, k); }
      }
      if (d < 104) { const int k = borneI((104 - d) * 16, 256); R = mixI(R, 38, k); V = mixI(V, 24, k); B = mixI(B, 22, k); }     // ligne des cils
      return;
    }
    // Paupière du bas : bord rosé, puis petits cils
    const int d = 8 - dBas;
    if (d < 480) l = (l * (921 + ((d * 55) >> 8))) >> 10;
    teintePeau(l, R, V, B);
    if (d < 192 && h.petits) {
      const int m = ecartPetit(x, d);
      int k = borneI((21 - m) * 16, 256);
      if (k) { k = (k * borneI((192 - d) * 16, 256) * 230) >> 16; R = mixI(R, 55, k); V = mixI(V, 38, k); B = mixI(B, 34, k); }
    }
    if (d < 72) { const int k = borneI((72 - d) * 16, 256); R = mixI(R, roseR, k); V = mixI(V, roseV, k); B = mixI(B, roseB, k); }
  }
  inline void teintePeau(int l, int& R, int& V, int& B) const { R = (prI * l) >> 10; V = (pvI * l) >> 10; B = (pbI * l) >> 10; if (R > 255) R = 255; }

  // De la peau loin de tout : un dégradé
  __attribute__((noinline)) void peauLisse(uint16_t* ligne, int x, int xb, int l0, int y) const {
    const uint16_t* t = peau[y & 3];
    const ColHumaine* h = hum + x;
    l0 -= 471;
    for (; x <= xb; x++, h++) {
      int i = ((l0 - h->ombre) * 343) >> 10;
      if (i < 0) i = 0;
      if (i > NPEAU - 1) i = NPEAU - 1;
      ligne[x] = t[i * 4 + (x & 3)];
    }
  }

  bool ligneHumaine(uint16_t* ligne, int y) {
    const float c = N / 2.0f, dyI = y - cy, py = (y - c) / c;
    const int8_t* tl = nullptr;
    int txd = TT / 2 - (int)lroundf(cx), tyd = (int)lroundf(dyI) + TT / 2;
    if (tex && tyd >= 0 && tyd < TT) tl = (const int8_t*)tex + (size_t)tyd * TT * 2;
    const int yh = y * 16 + 8, l0 = (int)(1024 * (1.04f - 0.16f * py * py));          // plus clair au milieu, plus sombre au bord
    const int lumY = (int)(256 * (1 + 0.16f * dyI / rH));                             // la lumière traverse l'iris vers le bas
    const int ph = (int)((cote == 0 ? -1.4f : 1.4f) * y * (1024 / 6.2831853f)) & 1023;
    // Où est l'iris, où sont les reflets sur cette ligne
    int ia = N, ib = -1, ra[2] = { N, N }, rb[2] = { -1, -1 };
    float q = (rH + 5) * (rH + 5) - dyI * dyI;
    if (q > 0) { q = racine(q); ia = entierHaut(cx - q); ib = entierBas(cx + q); }
    const float e1 = (y - hr1y) * (y - hr1y), e2 = (y - hr2y) * (y - hr2y);
    q = (hr1 + 1) * (hr1 + 1) - e1; if (q > 0) { q = racine(q); ra[0] = entierHaut(hr1x - q); rb[0] = entierBas(hr1x + q); }
    q = (hr2 + 1) * (hr2 + 1) - e2; if (q > 0) { q = racine(q); ra[1] = entierHaut(hr2x - q); rb[1] = entierBas(hr2x + q); }
    const float dx = (ia > 0 ? ia : 0) - cx;
    const int32_t d0 = (int32_t)((dx * dx + dyI * dyI) * 4096), e0 = (int32_t)((2 * dx + 1) * 4096);
    const int xi = ia > 0 ? ia : 0;
    int z = 0;
    const int fin = change.x1 + 1;
    for (int x = change.x0; x < fin;) {
      const int16_t* l = zoneH[x] + 1;
      while (y < l[z - 1]) z--;
      while (y >= l[z]) z++;
      int f = x + 1;                                                                // la même zone jusqu'à f
      while (f < fin) {
        const int k = f >> 4;
        if (y >= zoneBas[k][z] && y < zoneHaut[k][z + 1]) f = (k + 1) << 4;          // tout le bloc de 16
        else if (y >= zoneH[f][z] && y < zoneH[f][z + 1]) f++;
        else break;
      }
      if (f > fin) f = fin;
      if (z == 6) {
        while (x < f) {
          if (x < ia || x > ib) { int g = x < ia && ia < f ? ia : f; blancLisse(ligne, x, g - 1, yh, y); x = g; continue; }
          const int g = ib + 1 < f ? ib + 1 : f, k = x - xi;
          irisLigne(ligne, x, g - 1, yh, y, d0 + k * e0 + k * (k - 1) * 4096, e0 + k * 8192, tl ? tl + txd * 2 : nullptr, -txd, lumY);
          x = g;
        }
      } else if (z & 1) for (; x < f; x++) {
        // Le plus souvent, entre deux cils, il n'y a que la peau
        int l = l0 - hum[x].ombre;
        bool simple = z == 3;
        if (z == 3) { int pli = hautOuvert[x] - 42 - y; if (pli < 0) pli = -pli; if (pli < 5) l = (l * (819 + 41 * pli)) >> 10; }
        else if (z == 5 && bas16[x] > y * 16) {
          const int d = 8 - (yh - haut16[x]);
          if (d < 576) l = (l * (881 + (d >> 2))) >> 10;
          simple = d >= 104 && (d >= hum[x].lgCil || ecartCil(x, d) >= 38 - ((d * hum[x].invCil) >> 12));
          int pli = hautOuvert[x] - 42 - y; if (pli < 5 && pli > -5) simple = false;
        } else if (z == 7 && bas16[x] > haut16[x] + 16) {
          const int d = 8 - (bas16[x] - yh);
          if (d < 480) l = (l * (921 + ((d * 55) >> 8))) >> 10;
          simple = d >= 192 || (d >= 72 && (!hum[x].petits || ecartPetit(x, d) >= 21));
        }
        if (simple) { ligne[x] = peau[y & 3][borneI(((l - 471) * 343) >> 10, NPEAU - 1) * 4 + (x & 3)]; continue; }
        const int dHaut = yh - haut16[x], dBas = bas16[x] - yh;
        int r, v, b; pointPeau(hum[x], x, y, l0, dHaut, dBas, ph, r, v, b);
        const int m = dHaut < dBas ? dHaut : dBas;
        if (m > -8 && bas16[x] > haut16[x] + 16) {                                  // bord lissé avec l'œil
          int R, V, B, d2 = NT; const int tx = x + txd;
          if (x >= ia && x <= ib) { const int k = x - xi; d2 = (d0 + k * e0 + k * (k - 1) * 4096) >> 16; if (d2 < 0) d2 = 0; }
          pointOeil(hum[x], dHaut, dBas, d2, tl && (unsigned)tx < (unsigned)TT ? tl[tx * 2 + 1] : 0, lumY, R, V, B);
          const int k = m < 8 ? (m + 8) * 16 : 256; r = mixI(r, R, k); v = mixI(v, V, k); b = mixI(b, B, k);
        }
        ligne[x] = tramer(r, v, b, trame(x, y));
      } else { peauLisse(ligne, x, f - 1, l0, y); x = f; }
    }
    // Les reflets, par-dessus l'œil
    for (int i = 0; i < 2; i++) for (int x = ra[i] < 0 ? 0 : ra[i]; x <= rb[i] && x < N; x++) {
      const int dHaut = yh - haut16[x], dBas = bas16[x] - yh, m = dHaut < dBas ? dHaut : dBas;
      if (m <= -8) continue;
      int k = borneI((int)(((i ? hr2 : hr1) + 1 - racine((x - (i ? hr2x : hr1x)) * (x - (i ? hr2x : hr1x)) + (i ? e2 : e1))) * 128), 256);
      if (i) k = (k * 218) >> 8;
      if (m < 8) k = (k * (m + 8)) >> 4;
      const int w = dHaut < 302 ? 200 : (dHaut < 544 ? (250 * ombreH[(dHaut + 8) >> 3]) >> 8 : 250);
      const int p = ligne[x], r = (p >> 11) << 3, v = ((p >> 5) & 63) << 2, b = (p & 31) << 3;
      ligne[x] = tramer(mixI(r, w, k), mixI(v, w, k), mixI(b, w, k), trame(x, y));
    }
    if (retourne) for (int x = 0; x < N / 2; x++) { uint16_t k = ligne[x]; ligne[x] = ligne[N - 1 - x]; ligne[N - 1 - x] = k; }
    return true;
  }
  // Le blanc de l'œil, loin de l'iris
  __attribute__((noinline)) void blancLisse(uint16_t* ligne, int x, int xb, int yh, int y) const {
    const uint8_t* tr = TRAME[y & 3];
    for (; x <= xb; x++) {
      const int dHaut = yh - haut16[x], dBas = bas16[x] - yh;
      if (dHaut >= 544 && dBas >= 128) {
        const int f = loin(x, xb, yh, 544, 128);
        memcpy(ligne + x, blanc[y & 3] + x, (size_t)(f - x + 1) * 2); x = f; continue;
      }
      const ColHumaine& h = hum[x];
      int om = dHaut < 544 ? ombreH[(dHaut + 8) >> 3] : 256;
      if (dBas < 128) om = (om * (210 + (dBas * 92 >> 8))) >> 8;
      ligne[x] = tramer((h.br * om) >> 8, (h.bv * om) >> 8, (h.bb * om) >> 8, tr[x & 3]);
    }
  }
  // L'iris et son tour ; d, e : distance² (par différences) ; x0 : première colonne de la texture
  __attribute__((noinline)) void irisLigne(uint16_t* ligne, int x, int xb, int yh, int y, int32_t d, int32_t e, const int8_t* tl, int x0, int lumY) const {
    const uint8_t* tr = TRAME[y & 3];
    int clair = x - 1;                                                              // jusque-là, on est loin des paupières
    const bool texOk = tl && (unsigned)(x - x0) < (unsigned)TT && (unsigned)(xb - x0) < (unsigned)TT;
    for (; x <= xb; x++, d += e, e += 8192) {
      if (texOk && x > clair && yh - haut16[x] >= 544 && bas16[x] - yh >= 128) clair = loin(x, xb, yh, 544, 128);
      if (x <= clair) {
        const int d2 = d >> 16;
        if (d2 >= 0 && d2 < nbH && table[d2].k == 255) {
          const Anneau& t = table[d2];
          if (!t.arc) { ligne[x] = 0; continue; }                                   // la pupille
          const int f = tl[x * 2 + 1];
          const CoulVec* c = &t.c;
          if (t.strie) { int j = d2 + ((dentelle * f * racineCase[d2 >> 4]) >> 12); c = &table[j < 0 ? 0 : (j >= nbH ? nbH - 1 : j)].c; }
          const int l = ((((225 + ((f * 87) >> 7)) * t.arc) >> 8) * lumY) >> 8;
          ligne[x] = tramer((c->r * l) >> 8, (c->v * l) >> 8, (c->b * l) >> 8, tr[x & 3]);
          continue;
        }
      }
      int d2 = d >> 16, r = 0, v = 0, b = 0; if (d2 < 0) d2 = 0;
      const int dHaut = yh - haut16[x], dBas = bas16[x] - yh;
      if (d2 < nbH && table[d2].k == 255) {
        const Anneau& t = table[d2];
        if (!t.arc) { ligne[x] = 0; continue; }                                     // la pupille
        const int f = tl && (unsigned)(x - x0) < (unsigned)TT ? tl[x * 2 + 1] : 0;
        const CoulVec* c = &t.c;
        if (t.strie) { int j = d2 + ((dentelle * f * racineCase[d2 >> 4]) >> 12); c = &table[j < 0 ? 0 : (j >= nbH ? nbH - 1 : j)].c; }
        int l = ((((225 + ((f * 87) >> 7)) * t.arc) >> 8) * lumY) >> 8;
        if (dHaut < 544) l = (l * ombreH[(dHaut + 8) >> 3]) >> 8;
        if (dBas < 128) l = (l * (210 + (dBas * 92 >> 8))) >> 8;
        ligne[x] = tramer((c->r * l) >> 8, (c->v * l) >> 8, (c->b * l) >> 8, tr[x & 3]);
        continue;
      }
      pointOeil(hum[x], yh - haut16[x], bas16[x] - yh, d2, tl && (unsigned)(x - x0) < (unsigned)TT ? tl[x * 2 + 1] : 0, lumY, r, v, b);
      ligne[x] = tramer(r, v, b, tr[x & 3]);
    }
  }

  // Est-on dans la particule ? (dx, dy depuis son centre)
  static bool dansParticule(uint8_t type, float dx, float dy, float t) {
    switch (type) {
      case P_COEUR: { float X = dx / t * 1.2f, Y = -dy / t * 1.2f + 0.25f;
                      float a = X * X + Y * Y - 1; return a * a * a - X * X * Y * Y * Y < 0; }
      case P_ETINCELLE: return racine(fabsf(dx) / t) + racine(fabsf(dy) / t) < 1;
      case P_GOUTTE: if (dy >= 0) return dx * dx + dy * dy < t * t;
                     return dy > -2 * t && fabsf(dx) < t * (1 + dy / (2 * t));
      case P_NOTE: { float hx = dx + t * 0.35f, hy = dy - t * 0.9f;
                     float a = (hx * 0.8f + hy * 0.6f) / (t * 0.62f), b = (-hx * 0.6f + hy * 0.8f) / (t * 0.45f);
                     if (a * a + b * b < 1) return true;
                     if (dx > t * 0.05f && dx < t * 0.3f && dy > -t * 1.6f && dy < t * 0.9f) return true;
                     return dy > -t * 1.6f && dy < -t * 1.2f && dx > t * 0.05f && dx < t * 0.05f + (dy + t * 1.6f) * 1.6f + t * 0.4f; }
      case P_Z: { float e = t * 0.24f;
                  if (fabsf(dx) > t || fabsf(dy) > t) return false;
                  return fabsf(dy + t * 0.85f) < e || fabsf(dy - t * 0.85f) < e || fabsf(dx + dy) < e * 1.3f; }
      default: return false;
    }
  }

  bool ligneParticules(uint16_t* ligne, int y) {
    bool allume = false;
    for (int i = 0; i < nbP; i++) {
      const PartDessin& p = pd[i];
      if (y < p.y0 || y > p.y1) continue;
      float dy = y - p.y, t = p.t;
      const int fondu = (int)(256 * p.eclat);                  // apparaît et disparaît en transparence
      int xa = p.x0 < 0 ? 0 : p.x0, xb = p.x1 > N - 1 ? N - 1 : p.x1;
      if (p.type == P_PERSO) {
        int plein = p.eclat >= 0.97f ? 64 : (int)(64 * p.eclat);   // en transparence (faisceau, apparition)
        for (int x = xa; x <= xb; x++) {
          uint8_t r, v, b; char l;
          int n = p.trace.suite(x - p.x, dy, l);
          if (n) {                                                   // une case unie : d'un coup
            const int f = x + n - 1 < xb ? x + n - 1 : xb;
            if (l != '.') {
              TracePerso::couleur(l, r, v, b); allume = true;
              if (plein == 64) { const CoulVec c = { r, v, b }; plage(ligne, x, f, y, c); } else voile(ligne, x, f, y, r, v, b, 4 * plein);
            }
            x = f; continue;
          }
          n = p.trace.point(x - p.x, dy, r, v, b);
          if (!n) continue;
          poser(ligne, x, y, r, v, b, n * plein); allume = true;
        }
        continue;
      }
      if (p.type == P_ROND || p.type == P_ANNEAU) {
        float e = p.type == P_ANNEAU ? t * 0.12f + 2 : 0, re = (t + 0.5f) * (t + 0.5f);
        for (int x = xa; x <= xb; x++) {
          float dx = x - p.x, d2 = dx * dx + dy * dy;
          if (d2 >= re) continue;
          int k = 256;
          if (e > 0) { float d = sqrtf(d2), a = fminf(t - d, d - (t - e)) + 0.5f; if (a <= 0) continue; if (a < 1) k = (int)(256 * a); }
          else if (t < 1 || d2 > (t - 0.5f) * (t - 0.5f)) k = (int)(256 * fminf(1, t + 0.5f - sqrtf(d2)));
          poser(ligne, x, y, p.coul.r, p.coul.v, p.coul.b, (k * fondu) >> 8); allume = true;
        }
        continue;
      }
      for (int x = xa; x <= xb; x++) {
        float dx = x - p.x;
        int n = dansParticule(p.type, dx - 0.25f, dy - 0.25f, t) + dansParticule(p.type, dx + 0.25f, dy - 0.25f, t) +
                dansParticule(p.type, dx - 0.25f, dy + 0.25f, t) + dansParticule(p.type, dx + 0.25f, dy + 0.25f, t);
        if (n) { poser(ligne, x, y, p.coul.r, p.coul.v, p.coul.b, (n * fondu) >> 2); allume = true; }
      }
    }
    return allume;
  }

  float cx = 0, cy = 0, rI = 0, rPup = 0, yExt = 0;
  uint8_t formeY = YEUX_ROND, pupille = PUP_RONDE, schema = SCH_NORMAL, filtre = FIL_AUCUN;
  bool avecReflets = true, ronde = true, fondColore = false, fard = false, opaque = false, porteFixe = false;
  float r1x = 0, r1y = 0, r1 = 0, r2x = 0, r2y = 0, r2 = 0;
  CoulVec coul[6];
  CoulVec arc[64], fondu[16];
  // œil rond : couleur selon la distance au centre
  struct Anneau { CoulVec c; uint8_t k, arc, strie; };    // k = couverture, arc = part d'arc-en-ciel
  static const int NT = 2900;                             // rayon 214 au plus
  Anneau table[NT];
  int nbT = 0;
  const uint8_t* tex = nullptr;                           // stries et angles (texture())
  uint8_t motif = 0;
  float prm[3] = {0, 0, 0};
  float haut[ECRAN_TAILLE], bas[ECRAN_TAILLE];
  int16_t haut16[ECRAN_TAILLE], bas16[ECRAN_TAILLE];      // les mêmes, en 1/16 de pixel
  static const int NB16 = (ECRAN_TAILLE + 15) / 16;
  int16_t hautB[NB16], basB[NB16];                        // au plus bas, au plus haut, par blocs de 16 colonnes
  int16_t hautOuvert[ECRAN_TAILLE];                       // avant le clignement
  // style humain, ou couleur du pelage
  bool humain = false, noisette = false, charbon = false;
  float pr = 0, pv = 0, pb = 0, ir = 0, iv = 0, ib = 0, rH = 0, rPH = 0;
  float hr1x = 0, hr1y = 0, hr1 = 0, hr2x = 0, hr2y = 0, hr2 = 0;
  int cote = 0;
  float iR = 1, iE = 1;                                   // 1 / rI, 1 / echelle
  ColHumaine hum[ECRAN_TAILLE];
  int16_t zoneH[ECRAN_TAILLE][10], zoneBas[NB16][10], zoneHaut[NB16][10];
  uint16_t blanc[4][ECRAN_TAILLE];                         // le blanc de l'œil en pleine lumière, déjà tramé
  static const int NPEAU = 200;
  uint16_t peau[4][NPEAU * 4];                             // la peau de sombre à claire, déjà tramée
  uint16_t ombreH[70];
  int8_t sinus8[256] = {0};
  uint8_t racineCase[182];
  int nbH = 0, dentelle = 0, prI = 0, pvI = 0, pbI = 0, sourR = 0, sourV = 0, sourB = 0, roseR = 0, roseV = 0, roseB = 0, d2Lisere = 0, iLisere = 0;
  char icone[3] = {0, 0, 0};
  bool retourne = false, arcEnCiel = false;
  uint8_t mode = IRIS_ROND;
  float cosR = 1, sinR = 0, echelle = 1, phase = 0, glitch = 0;
  uint32_t graine = 0;
  PartDessin pd[MAX_P];
  int nbP = 0;
  CachePersos persos;
  CoucheVec porte, porteAvant;                            // lunettes, bandeau, cils...
  Zone change = { 0, 0, N - 1, N - 1 }, irisAvant, effetsAvant, change0;      // ce qui bouge d'une image à l'autre
  bool toutNeuf = true, partiel = false, pleinAvant = false, humainAvant = false;
  int styleAvant = -1, coteAvant = -1;
  float suiviH = 0;                                       // regard suivi par les paupières humaines
  const CoucheVec* scene = nullptr;
  float buee = 0, essuieX = 0, essuieDX = 0;
  int essuieCote = 0;
};
