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

static const uint8_t TRAME[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };

class DessinOeil {
public:
  static const int N = ECRAN_TAILLE;

  // Les stries de l'iris et l'angle de chaque point : calculés une seule fois au
  // démarrage dans memoire (TAILLE_TEXTURE octets, en PSRAM). Sans elle, l'iris est lisse.
  static const int TT = 440;
  static const size_t TAILLE_TEXTURE = (size_t)TT * TT * 2;
  void texture(uint8_t* memoire) {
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
      hautOuvert[x] = (int16_t)floorf(h);
      // Clignement : les deux paupières se rejoignent (un peu plus bas que le milieu)
      float m = h + (b - h) * 0.62f;
      float fe = im.fermeture < 0 ? 0 : (im.fermeture > 1 ? 1 : im.fermeture);
      h += (m - h) * fe;
      b -= (b - m) * fe;
      if (fe >= 0.999f) b = h;
      haut[x] = h; bas[x] = b;
    }
    retourne = im.retourne;
    // Ce qu'il porte, puis la scène de l'animation
    porte.vider();
    fard = st.accessoire == ACC_CILS && classique;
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
  }

  // Remplit tampon (largeur N, nbLignes lignes) pour les lignes y0..y0+nbLignes-1.
  // Retourne false si toute la bande est noire.
  bool bande(uint16_t* tampon, int y0, int nbLignes) {
    bool allume = false;
    memset(tampon, 0, (size_t)N * nbLignes * 2);
    Coins coins; coins.y = -1000;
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
        if (humain ? ligneHumaine(ligne, y) : (ronde ? ligneRonde(ligne, y) : ligneIris(ligne, y, coins))) a = true;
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
  static const int MAX_P = 64;
  struct PartDessin { uint8_t type; float x, y, t; int x0, x1, y0, y1; CoulVec coul; TracePerso trace; float eclat; };

  // Trame : de quoi donner l'illusion des teintes que l'écran n'a pas (0..15)
  static inline int trame(int x, int y) {
    return TRAME[y & 3][x & 3];
  }
  static inline uint16_t tramer(int r, int v, int b, int t) {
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
    c.ligne(y, N, [&](int x, int r, int v, int b, int k) { poser(ligne, x, y, r, v, b, k); });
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
      bool change = i == 0;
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

  // Le reflet blanc au point (x, y), 0..256 ; e1y, e2y : carrés des écarts en hauteur
  inline int reflet(float x, float e1y, float e2y) const {
    float a = x - r1x, b = x - r2x;
    a = a * a + e1y; b = b * b + e2y;
    int k = 0;
    if (a < (r1 + 1) * (r1 + 1)) k = a < (r1 - 1) * (r1 - 1) ? 256 : (int)(128 * (r1 + 1 - sqrtf(a)));
    else if (b < (r2 + 1) * (r2 + 1)) k = b < (r2 - 1) * (r2 - 1) ? 220 : (int)(110 * (r2 + 1 - sqrtf(b)));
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
      case PUP_EN_ETOILE: { float r = sqrtf(dx * dx + dy * dy) / (rPup * 1.45f);
        float a = atan2Rapide(dy, dx) + 1.5707963f; a -= 1.2566371f * floorf(a / 1.2566371f + 0.5f);   // pointe la plus proche
        return r * cosf(a) + fabsf(r * sinf(a)) * 2.2f < 1; }
      case PUP_EN_COEUR: { float X = dx / rPup * 1.05f, Y = -dy / rPup * 1.05f + 0.2f, a = X * X + Y * Y - 1;
        return a * a * a - X * X * Y * Y * Y < 0; }
      case PUP_BARRE:  { float a = dx / (rPup * 1.6f), b = dy / (rPup * 0.42f); return a * a * a * a + b * b * b * b < 1; }
      case PUP_BOUTON: { float a = fabsf(dx) - rPup * 0.5f, b = fabsf(dy) - rPup * 0.5f; return a * a + b * b < rPup * rPup * 0.09f; }
      case PUP_X:      return fabsf(dx) < rPup && fabsf(dy) < rPup && fabsf(fabsf(dx) - fabsf(dy)) < rPup * 0.3f;
      default:         return false;
    }
  }

  // L'œil « normal » : tout vient de la table
  bool ligneRonde(uint16_t* ligne, int y) {
    float dy = y - cy;
    if (rI < 2 || fabsf(dy) >= yExt + 1) return false;
    float decal = decalage(y), cxl = cx + decal;
    float demi = demiLargeur(dy) + 1.5f;
    int xa = (int)ceilf(cxl - demi), xb = (int)floorf(cxl + demi);
    if (xa < 0) xa = 0;
    if (xb > N - 1) xb = N - 1;
    float e1y = (y - r1y) * (y - r1y), e2y = (y - r2y) * (y - r2y);
    bool avecR = avecReflets && (e1y < (r1 + 1) * (r1 + 1) || e2y < (r2 + 1) * (r2 + 1));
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
    bool allume = false;
    const float yh = y + 0.5f, dy2 = dy * dy;
    const bool disque = formeY == YEUX_ROND;
    const uint8_t* tr = TRAME[y & 3];
    for (int x = xa; x <= xb; x++) {
      float dHaut = yh - haut[x], dBas = bas[x] - yh;
      if (dHaut <= -0.5f || dBas <= -0.5f) continue;     // caché par une paupière
      float dx = x - cxl;
      int i = (int)((disque ? dx * dx + dy2 : mesure(dx, dy)) * (1 / 16.0f));
      if (i >= nbT) continue;
      const Anneau& t = table[i];
      int k = t.k;
      if (!k) continue;
      int r = t.c.r, v = t.c.v, b = t.c.b, tx = x + txd;
      bool texOk = tl && (unsigned)tx < (unsigned)TT;
      if (t.arc) {
        const CoulVec& a = arc[texOk ? ((uint8_t)tl[tx * 2]) >> 2 : ((int)((atan2Rapide(dy, dx) + 3.14159265f) * (64 / 6.2831853f)) & 63)];
        r += ((a.r - r) * t.arc) >> 8; v += ((a.v - v) * t.arc) >> 8; b += ((a.b - b) * t.arc) >> 8;
      }
      int q = lumY;
      if (t.strie && texOk) q = (q * (256 + ((tl[tx * 2 + 1] * t.strie) >> 7))) >> 8;
      r = (r * q) >> 8; v = (v * q) >> 8; b = (b * q) >> 8;
      if (pupForme && fabsf(dx) < portee && fabsf(dy) < portee) {
        int n = dansPupille(dx - 0.25f, dy - 0.25f) + dansPupille(dx + 0.25f, dy + 0.25f);
        if (n == 1 || pupFine) n = n + dansPupille(dx - 0.25f, dy + 0.25f) + dansPupille(dx + 0.25f, dy - 0.25f);
        else n *= 2;
        r += (coul[3].r - r) * n / 4; v += (coul[3].v - v) * n / 4; b += (coul[3].b - b) * n / 4;
      }
      if (avecR) {
        int f = reflet(x - decal, e1y, e2y);
        if (f) {
          if (r > 255) r = 255;
          if (v > 255) v = 255;
          if (b > 255) b = 255;
          r += ((255 - r) * f) >> 8; v += ((255 - v) * f) >> 8; b += ((255 - b) * f) >> 8;
        }
      }
      if (dHaut < 20 || dBas < 9) {                      // près d'une paupière : ombre, et bord lissé
        int lum, couv;
        paupiere(dHaut, dBas, lum, couv);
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
  // Deux zones voisines se touchent-elles sans bord à lisser ?
  static inline bool pareil(int a, int b) {
    if (a == b) return true;
    if (a < 100 || b < 100) return false;
    if (a >= 200) return b >= 200 && a - b <= 3 && b - a <= 3;
    if (b >= 200) return false;
    int d = (a - b) & 63;
    return d <= 8 || d >= 56;
  }
  struct Coins { int16_t z[ECRAN_TAILLE + 1]; int y, xa, xb; };     // zones aux coins des pixels d'une ligne

  // Les formes spéciales (cœur, étoile, motifs...). Les pixels dont les 4 coins ne
  // sont pas dans la même zone sont sur un bord : on y fait la moyenne de 4 points.
  bool ligneIris(uint16_t* ligne, int y, Coins& coins) {
    float dy = y - cy;
    if (rI < 2 || fabsf(dy) >= yExt + 1) return false;
    float decal = decalage(y), cxl = cx + decal;
    float demi = demiLargeur(dy) + 2;
    int xa = (int)ceilf(cxl - demi), xb = (int)floorf(cxl + demi);
    if (xa < 0) xa = 0;
    if (xb > N - 1) xb = N - 1;
    if (xa > xb) return false;
    bool lisse = decal == 0 && filtre != FIL_PIXEL && filtre != FIL_LED;
    float e1y = (y - r1y) * (y - r1y), e2y = (y - r2y) * (y - r2y);
    bool avecR = avecReflets && mode != IRIS_MOTIF && (e1y < (r1 + 1) * (r1 + 1) || e2y < (r2 + 1) * (r2 + 1));
    int16_t dessous[ECRAN_TAILLE + 1];
    if (lisse) {
      if (coins.y != y || coins.xa > xa || coins.xb < xb) {           // première ligne de la bande
        for (int x = xa; x <= xb + 1; x++) coins.z[x] = zoneForme(x - 0.5f - cxl, dy - 0.5f);
        coins.xa = xa; coins.xb = xb;
      }
      int a = xa > 2 ? xa - 2 : 0, b = xb < N - 3 ? xb + 2 : N - 1;    // la ligne suivante peut être un peu plus large
      for (int x = a; x <= b + 1; x++) dessous[x] = zoneForme(x - 0.5f - cxl, dy + 0.5f);
    }
    bool allume = false;
    for (int x = xa; x <= xb; x++) {
      float dHaut = y + 0.5f - haut[x], dBas = bas[x] - y - 0.5f;
      if (dHaut <= -0.5f || dBas <= -0.5f) continue;
      int r, v, b, k = 256, z;
      if (lisse && !(pareil(coins.z[x], coins.z[x + 1]) && pareil(coins.z[x], dessous[x]) && pareil(coins.z[x], dessous[x + 1]))) {
        int n = 0; r = v = b = 0; z = 0;
        for (int i = 0; i < 4; i++) {
          int q = zoneForme(x - cxl + (i & 1 ? 0.25f : -0.25f), dy + (i & 2 ? 0.25f : -0.25f));
          if (q < 0) continue;
          const CoulVec& c = couleurZone(q);
          r += c.r; v += c.v; b += c.b; n++;
          if (q == 3 || q == 5) z = q;
        }
        if (!n) continue;
        r /= n; v /= n; b /= n; k = n * 64;
      } else {
        z = lisse ? dessous[x + 1] : zoneForme(x - cxl, dy);
        if (z < 0) continue;
        const CoulVec& c = couleurZone(z);
        r = c.r; v = c.v; b = c.b;
      }
      int lum, couv;
      paupiere(dHaut, dBas, lum, couv);
      if (avecR && z != 5 && z != 3) { int f = reflet(x - decal, e1y, e2y); r += ((255 - r) * f) >> 8; v += ((255 - v) * f) >> 8; b += ((255 - b) * f) >> 8; }
      poser(ligne, x, y, (r * lum) >> 8, (v * lum) >> 8, (b * lum) >> 8, (couv * k) >> 8);
      allume = true;
    }
    if (lisse) {
      int a = xa > 2 ? xa - 2 : 0, b = xb < N - 3 ? xb + 2 : N - 1;
      memcpy(coins.z + a, dessous + a, (size_t)(b - a + 2) * sizeof(int16_t));
      coins.xa = a; coins.xb = b; coins.y = y + 1;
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
    for (int x = 0; x < N; x++) ligne[x] = m[x & 3];
    return true;
  }

  // Fard à paupières : un dégradé qui part du bord de la paupière du haut
  bool ligneFard(uint16_t* ligne, int y) {
    const float H = 84;
    bool a = false;
    for (int x = 30; x < N - 30; x++) {
      float d = haut[x] - y;
      if (d <= -0.5f || d >= H) continue;
      float k = d < 0.5f ? d + 0.5f : 1 - d / H, u = (x - N * 0.5f) / 205.0f;
      k *= 1 - u * u * u * u;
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
    cote = im.cote;
  }

  static inline float mix(float a, float b, float k) { return a + (b - a) * k; }

  bool ligneHumaine(uint16_t* ligne, int y) {
    const float c = N / 2.0f;
    const float dyI = y - cy;
    const int8_t* tl = nullptr;
    int txd = TT / 2 - (int)lroundf(cx), tyd = (int)lroundf(dyI) + TT / 2;
    if (tex && tyd >= 0 && tyd < TT) tl = (const int8_t*)tex + (size_t)tyd * TT * 2;
    auto borne01 = [](float k) { return k < 0 ? 0.0f : (k > 1 ? 1.0f : k); };
    for (int x = 0; x < N; x++) {
      float dHaut = y + 0.5f - haut[x], dBas = bas[x] - y - 0.5f;   // > 0 : dans l'ouverture
      bool ferme = bas[x] <= haut[x] + 1;
      float u = (x - c) / 150.0f;
      float versOreille = (cote == 0 ? u : -u);       // > 0 vers l'oreille
      float r = 0, v = 0, b = 0, kPeau = 1;             // kPeau : part de peau dans ce pixel (bord lissé)
      if (!ferme && dHaut > -0.5f && dBas > -0.5f) {
        kPeau = 1 - borne01(fminf(dHaut, dBas) + 0.5f);
        // ---- Blanc de l'œil, iris, pupille ----
        float dx = x - cx, d2 = dx * dx + dyI * dyI;
        float ombre = 1.0f;
        if (dHaut < 34) ombre = 0.55f + 0.45f * fmaxf(0, dHaut) / 34.0f;        // ombre de la paupière
        if (dBas < 8) ombre *= 0.82f + 0.0225f * fmaxf(0, dBas);
        float kI = 0, d = 0;
        if (d2 < (rH + 5) * (rH + 5)) { d = sqrtf(d2); kI = borne01(rH - d + 0.5f); }
        if (kI < 1) {
          // blanc de l'œil : un peu rosé vers le coin du nez, ombré vers les coins
          float l = ombre * (1 - 0.18f * u * u);
          float rose = borne01((-versOreille - 0.95f) * 2);
          if (d > 0) l *= 1 - 0.32f * borne01((rH + 4.5f - d) / 4);              // liseré sombre autour de l'iris
          r = mix(242, 225, rose) * l; v = mix(238, 150, rose) * l; b = mix(230, 150, rose) * l;
        }
        if (kI > 0) {
          float t = d / rH, tc = (d - rPH) / (rH - rPH);                       // tc : 0 au bord de la pupille
          float f = 0;
          int tx = x + txd;
          if (tl && (unsigned)tx < (unsigned)TT) f = tl[tx * 2 + 1] * (1 / 127.0f);
          float l = 0.88f + 0.34f * f, R = ir, V = iv, B = ib;
          if (tc < 0.42f) {                                                    // collerette plus claire, au bord dentelé
            float q = borne01(1 - (tc + 0.09f * f) / 0.42f);
            if (noisette) { R = mix(R, 205, q * 0.8f); V = mix(V, 145, q * 0.8f); B = mix(B, 50, q * 0.8f); }
            else { R = mix(R, R * 1.45f + 25, q * 0.6f); V = mix(V, V * 1.45f + 25, q * 0.6f); B = mix(B, B * 1.45f + 25, q * 0.6f); }
          }
          l *= 1 + 0.16f * dyI / rH;                                           // la lumière traverse l'iris vers le bas
          if (tc < 0.08f) l *= 0.55f + 0.45f * fmaxf(0, tc) / 0.08f;            // bord de la pupille
          if (t > 0.84f) { float q = (t - 0.84f) / 0.16f; l *= 1 - q * q * 0.8f; }   // anneau sombre (limbe)
          float kP = borne01(rPH - d + 0.5f);
          R = mix(R * l, 6, kP); V = mix(V * l, 5, kP); B = mix(B * l, 7, kP);
          r = mix(r, R * ombre, kI); v = mix(v, V * ombre, kI); b = mix(b, B * ombre, kI);
        }
        float a1 = (x - hr1x) * (x - hr1x) + (y - hr1y) * (y - hr1y), a2 = (x - hr2x) * (x - hr2x) + (y - hr2y) * (y - hr2y);
        float kR = 0;                                                         // reflets
        if (a1 < (hr1 + 1) * (hr1 + 1)) kR = borne01((hr1 + 1 - sqrtf(a1)) * 0.5f);
        else if (a2 < (hr2 + 1) * (hr2 + 1)) kR = 0.85f * borne01((hr2 + 1 - sqrtf(a2)) * 0.5f);
        if (kR > 0) { float w = 250 * fmaxf(ombre, 0.8f); r = mix(r, w, kR); v = mix(v, w, kR); b = mix(b, w, kR); }
      }
      if (kPeau > 0) {
        float R, V, B;
        // un peu plus clair au milieu, plus sombre vers les bords de l'écran
        float px = (x - c) / c, py = (y - c) / c;
        float l = 1.04f - 0.16f * (px * px + py * py);
        if (dHaut <= 0.5f || ferme) {
          if (ferme && y >= bas[x]) {                                          // œil fermé : la ligne des cils
            float d = y - bas[x], k = borne01(5.5f - d);
            l *= d < 20 ? 0.88f + 0.006f * d : 1;
            R = mix(pr * l, 38, k); V = mix(pv * l, 24, k); B = mix(pb * l, 22, k);
          } else {
            // Paupière du haut, cils, sourcil
            float d = -dHaut + 0.5f;
            float lg = 18 + 14 * fmaxf(0, fminf(1, versOreille * 0.8f + 0.4f));   // cils plus longs vers l'extérieur
            if (ferme) lg *= 0.8f;                                                 // yeux fermés : cils vers le bas
            float pli = fabsf((hautOuvert[x] - 42) - y);                           // pli de la paupière
            if (d < 36) l *= 0.86f + 0.14f * d / 36.0f;
            if (pli < 5) l *= 0.8f + 0.04f * pli;
            R = pr * l; V = pv * l; B = pb * l;
            // sourcil : poil par poil, il suit la pente de la paupière (fâché, triste)
            float sb = fabsf(hautOuvert[x] - 108 - 22 * (1 - fminf(1, u * u)) - y);
            float demi = 14 * (1 - 0.35f * fmaxf(0, versOreille));
            if (sb < demi && versOreille > -1.25f && versOreille < 1.45f) {
              float bout = borne01(fminf(versOreille + 1.25f, 1.45f - versOreille) * 6);
              float poil = 0.72f + 0.28f * sinT(x * 0.95f + (cote == 0 ? -1.4f : 1.4f) * y + 3 * sinT(x * 0.11f));
              float k = borne01((demi - sb) * 0.28f) * bout * (0.55f + 0.45f * poil);
              R = mix(R, pr * 0.30f * poil, k); V = mix(V, pv * 0.23f * poil, k); B = mix(B, pb * 0.20f * poil, k);
            }
            if (d < lg) {                                                          // un cil, de plus en plus fin
              float pente = cote == 0 ? 0.55f : -0.55f;
              float s = fabsf(fmodf(x + d * pente * (1 + versOreille) + 4000, 10.5f) - 5.25f);
              float k = borne01(1.9f * (1 - d / lg) + 0.5f - s);
              R = mix(R, 30, k); V = mix(V, 20, k); B = mix(B, 18, k);
            }
            float k = borne01(6.5f - d);                                           // ligne des cils
            R = mix(R, 38, k); V = mix(V, 24, k); B = mix(B, 22, k);
          }
        } else {
          // Paupière du bas : bord rosé, puis petits cils
          float d = -dBas + 0.5f;
          l *= d < 30 ? 0.9f + 0.1f * d / 30.0f : 1;
          R = pr * l; V = pv * l; B = pb * l;
          if (d < 12 && fabsf(u) < 1.4f) {
            float s = fabsf(fmodf(x + 2000 - d * (cote == 0 ? 0.6f : -0.6f), 17) - 8.5f);
            float k = borne01(1.3f - s) * borne01(12 - d) * 0.9f;
            R = mix(R, 55, k); V = mix(V, 38, k); B = mix(B, 34, k);
          }
          float k = borne01(4.5f - d);
          R = mix(R, pr * 0.85f + 20, k); V = mix(V, pv * 0.55f, k); B = mix(B, pb * 0.6f, k);
        }
        r = mix(r, R, kPeau); v = mix(v, V, kPeau); b = mix(b, B, kPeau);
      }
      if (r > 255) r = 255;
      if (v > 255) v = 255;
      if (b > 255) b = 255;
      ligne[retourne ? N - 1 - x : x] = tramer((int)r, (int)v, (int)b, trame(x, y));
    }
    return true;
  }

  // Est-on dans la particule ? (dx, dy depuis son centre)
  static bool dansParticule(uint8_t type, float dx, float dy, float t) {
    switch (type) {
      case P_COEUR: { float X = dx / t * 1.2f, Y = -dy / t * 1.2f + 0.25f;
                      float a = X * X + Y * Y - 1; return a * a * a - X * X * Y * Y * Y < 0; }
      case P_ETINCELLE: return sqrtf(fabsf(dx) / t) + sqrtf(fabsf(dy) / t) < 1;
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
          uint8_t r, v, b;
          int n = p.trace.point(x - p.x, dy, r, v, b);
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
  bool avecReflets = true, ronde = true, fondColore = false, fard = false;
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
  int16_t hautOuvert[ECRAN_TAILLE];                       // avant le clignement
  // style humain, ou couleur du pelage
  bool humain = false, noisette = false, charbon = false;
  float pr = 0, pv = 0, pb = 0, ir = 0, iv = 0, ib = 0, rH = 0, rPH = 0;
  float hr1x = 0, hr1y = 0, hr1 = 0, hr2x = 0, hr2y = 0, hr2 = 0;
  int cote = 0;
  char icone[3] = {0, 0, 0};
  bool retourne = false, arcEnCiel = false;
  uint8_t mode = IRIS_ROND;
  float cosR = 1, sinR = 0, echelle = 1, phase = 0, glitch = 0;
  uint32_t graine = 0;
  PartDessin pd[MAX_P];
  int nbP = 0;
  CachePersos persos;
  CoucheVec porte;                                        // lunettes, bandeau, cils...
  const CoucheVec* scene = nullptr;
  float buee = 0, essuieX = 0, essuieDX = 0;
  int essuieCote = 0;
};
