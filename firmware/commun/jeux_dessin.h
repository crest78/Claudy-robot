// =====================================================================
//  jeux_dessin.h — les jeux tactiles à l'écran (les deux yeux et la bouche)
//
//  Chaque écran a un JeuEcran : il reçoit l'état de l'arbitre (jeux_regles.h), prépare la scène
//  une fois par image (preparer), puis la dessine bande par bande (bande : aucun changement
//  d'état, les deux cœurs peuvent dessiner en même temps). Formes lisses de formes.h.
//
//  Les ballons de JEU_BULLES vivent sur chaque écran : ils éclatent sous le doigt sans attendre
//  la radio, seul le total part à l'arbitre.
//
//  Aucune dépendance Arduino (sert aussi aux aperçus sur PC, firmware/jeux_test/).
// =====================================================================
#pragma once
#include <stdint.h>
#include <string.h>
#include <math.h>
#include "claudy_jeu.h"
#include "formes.h"

class JeuEcran {
public:
  ClaudyJeuEtat e;
  uint16_t points = 0;             // JEU_BULLES : total éclaté sur cet écran

  void demarrer(uint8_t source, int l, int h, uint32_t graine) {
    moi = source; L = l; H = h; alea = graine | 1; S = l > 400 ? 1.0f : 0.46f;
    memset(&e, 0, sizeof e);
  }

  // État reçu (radio), ou recopié de l'arbitre sur l'œil gauche
  void recevoir(const ClaudyJeuEtat& n, uint32_t t) {
    if (!n.ouvert) { e = n; return; }
    bool nouvelle = n.partie != e.partie || !e.ouvert || n.jeu != e.jeu;
    bool phase = nouvelle || n.phase != e.phase;
    if (nouvelle) { points = 0; memset(ballons, 0, sizeof ballons); memset(eclats, 0, sizeof eclats); naissance = 0; doigt = false; }
    if (phase) phaseMs = t;
    if (phase || n.evtSeq != e.evtSeq) {
      evtMs = t - n.evtMs;
      if (n.evt == EV_BRAVO || n.evt == EV_PALIER) for (int i = 0; i < 14; i++) eclat(L * hasard(), H * hasard(), 60, -1);
      if (n.evt == EV_ATTRAPE && n.cible == moi) for (int i = 0; i < 16; i++) eclat(L * 0.5f + cosf(i * 0.39f) * 150 * S, H * 0.5f + sinf(i * 0.39f) * 150 * S, 250 * S, i % 2 ? 50 : 350);   // autour, pas sur son visage
    }
    e = n; recuMs = t;
  }
  bool ouvert(uint32_t t) const { return e.ouvert && t - recuMs < 2000; }     // l'arbitre s'est tu : retour au visage

  void poser(float x, float y, uint32_t t) {
    doigt = true; dX = x; dY = y; ondeX = x; ondeY = y; ondeMs = t;
    if (e.jeu == JEU_BULLES && e.phase == PH_JOUE) percer(x, y);
  }
  void glisser(float x, float y) {
    if (!doigt) return;
    if (e.jeu == JEU_BULLES && e.phase == PH_JOUE) {
      percer(x, y);
      float d = hypotf(x - dX, y - dY);
      if (d > 9 * S) { teinteDoigt = fmodf(teinteDoigt + d * 0.9f, 360); eclat(x, y, 26 * S, teinteDoigt); dX = x; dY = y; }
    } else { dX = x; dY = y; }
  }
  void lever() { doigt = false; }

  // Une fois par image, avant les bandes
  void preparer(uint32_t t, float dt) {
    T = t; fond.vider(); dev.vider();
    haut = {9, 13, 46}; bas = {30, 58, 120};
    tp = (t - phaseMs) / 1000.0f; te = (t - evtMs) / 1000.0f;
    switch (e.phase) {
      case PH_MENU: menu(); break;
      case PH_COMPTE: compte(); break;
      case PH_FIN: fin(); break;
      default:
        if (e.jeu == JEU_ATTRAPE) attrape();
        else if (e.jeu == JEU_COULEURS) couleurs();
        else jouerBallons(dt);
    }
    for (Eclat& p : eclats) {
      if (p.vie <= 0) continue;
      p.vie -= dt; p.x += p.vx * dt; p.y += p.vy * dt; p.vy += 260 * S * dt;
      if (p.vie <= 0) continue;
      float k = p.vie / p.vieMax;
      dev.disque(p.x, p.y, p.r * (0.35f + 0.65f * k), p.c, k > 0.5f ? 1 : k * 2);
    }
    float to = (t - ondeMs) / 1000.0f;                                  // l'écran a bien senti le doigt
    if (ondeMs && to < 0.35f) dev.anneau(ondeX, ondeY, (30 + 260 * to) * S, 12 * S, BLANC, (1 - to / 0.35f) * 0.8f);
  }

  bool bande(uint16_t* tampon, int y0, int n) const {
    for (int l = 0; l < n; l++) {
      int y = y0 + l;
      uint16_t* ligne = tampon + (size_t)l * L;
      float k = (float)y / (H - 1);
      float r = haut.r + (bas.r - haut.r) * k, v = haut.v + (bas.v - haut.v) * k, b = haut.b + (bas.b - haut.b) * k;
      uint16_t motif[4];                                                  // dégradé sans marches : trame fine
      for (int x = 0; x < 4; x++) motif[x] = trame((int)(r * 8), (int)(v * 8), (int)(b * 8), x, y);
      remplirMotif(ligne, 0, L - 1, motif);
      const Poseur poser = {ligne, y};
      fond.ligne(y, L, poser);
      dev.ligne(y, L, poser);
    }
    return true;
  }

private:
  struct Poseur {                  // un point, ou d'un coup un morceau opaque (formes.h)
    uint16_t* ligne; int y;
    void operator()(int x, int R, int V, int B, int a) const {
      if (a >= 250) { ligne[x] = trame(R * 8, V * 8, B * 8, x, y); return; }
      if (a <= 0) return;
      uint16_t d = ligne[x];
      int dr = (d >> 8) & 0xF8, dv = (d >> 3) & 0xFC, db = (d << 3) & 0xF8;
      dr |= dr >> 5; dv |= dv >> 6; db |= db >> 5;
      ligne[x] = trame((dr * 256 + (R - dr) * a) >> 5, (dv * 256 + (V - dv) * a) >> 5, (db * 256 + (B - db) * a) >> 5, x, y);
    }
    void plage(int xa, int xb, int R, int V, int B) const {
      uint16_t m[4]; for (int i = 0; i < 4; i++) m[i] = trame(R * 8, V * 8, B * 8, i, y);
      remplirMotif(ligne, xa, xb, m);
    }
  };
  static void remplirMotif(uint16_t* l, int xa, int xb, const uint16_t* m) {       // 2 points à la fois
    if ((xa & 1) && xa <= xb) { l[xa] = m[xa & 3]; xa++; }
    const uint32_t p[2] = {m[0] | (uint32_t)m[1] << 16, m[2] | (uint32_t)m[3] << 16};
    for (; xa < xb; xa += 2) *(uint32_t*)(l + xa) = p[(xa >> 1) & 1];
    if (xa == xb) l[xa] = m[xa & 3];
  }
  struct Ballon { bool la; float x, y, r, v, balance, teinte; bool etoile; };
  struct Eclat { float x, y, vx, vy, r, vie, vieMax; CoulVec c; };
  static const int NB_BALLONS = 5, NB_ECLATS = 30;
  Ballon ballons[NB_BALLONS] = {};
  Eclat eclats[NB_ECLATS] = {};
  CoucheVec fond, dev;             // 72 formes chacune ; dev = par-dessus
  CoulVec haut = {0, 0, 0}, bas = {0, 0, 0};
  uint8_t moi = 0; int L = 466, H = 466; float S = 1;
  uint32_t alea = 1, phaseMs = 0, evtMs = 0, recuMs = 0, ondeMs = 0, T = 0;
  float tp = 0, te = 0, ondeX = 0, ondeY = 0, dX = 0, dY = 0, teinteDoigt = 0, naissance = 0;
  bool doigt = false;
  int prochainEclat = 0;

  const CoulVec BLANC = {255, 255, 255}, OR = {255, 206, 56}, ROUGE = {238, 44, 62}, VERT = {34, 168, 84}, NUIT = {26, 20, 40};

  float hasard() { alea ^= alea << 13; alea ^= alea >> 17; alea ^= alea << 5; return (alea & 0xFFFFFF) / 16777216.0f; }
  static float lisse(float x) { return x <= 0 ? 0 : x >= 1 ? 1 : x * x * (3 - 2 * x); }
  static float ressort(float x) { if (x <= 0) return 0; if (x >= 1) return 1; float u = x - 1; return 1 + 2.4f * u * u * u + 1.4f * u * u; }
  static CoulVec deTeinte(float h) {                                      // degrés, couleurs vives
    h = fmodf(h, 360) / 60; if (h < 0) h += 6;
    float x = 1 - fabsf(fmodf(h, 2) - 1), r = 0, v = 0, b = 0;
    if (h < 1) { r = 1; v = x; } else if (h < 2) { r = x; v = 1; } else if (h < 3) { v = 1; b = x; }
    else if (h < 4) { v = x; b = 1; } else if (h < 5) { r = x; b = 1; } else { r = 1; b = x; }
    return coulVec(45 + 210 * r, 45 + 200 * v, 55 + 200 * b);
  }
  // r, v, b en huitièmes (0..2047)
  static uint16_t trame(int r, int v, int b, int x, int y) {
    static const uint8_t B[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
    int d = B[(y & 3) * 4 + (x & 3)];
    r = (r + d * 4) >> 6; v = (v + d * 2) >> 5; b = (b + d * 4) >> 6;
    r = r > 31 ? 31 : r; v = v > 63 ? 63 : v; b = b > 31 ? 31 : b;
    return (uint16_t)((r << 11) | (v << 5) | b);
  }
  void eclat(float x, float y, float vitesse, float teinte) {
    Eclat& p = eclats[prochainEclat]; prochainEclat = (prochainEclat + 1) % NB_ECLATS;
    float a = hasard() * 6.2832f, v = vitesse * (0.4f + 0.6f * hasard());
    p = {x, y, cosf(a) * v, sinf(a) * v, (9 + 9 * hasard()) * S, 0, 0.6f + 0.4f * hasard(), deTeinte(teinte < 0 ? 360 * hasard() : teinte)};
    p.vie = p.vieMax;
  }

  // ---------------- petits dessins ----------------
  // Grand disque transparent posé directement sur le fond : couleurs déjà mélangées, donc rempli d'un coup
  void halo(float x, float y, float r, CoulVec k, float a) {
    auto teinte = [&](float Y) { float q = Y / (H - 1); q = q < 0 ? 0 : q > 1 ? 1 : q; return melangeVec(melangeVec(haut, bas, q), k, a); };
    fond.disque(x, y, r, teinte(y - r)); fond.versLeBas(teinte(y + r));
  }
  void coeur(CoucheVec& c, float x, float y, float r, CoulVec k, float a = 1) {
    c.capsule(x - r * 0.46f, y - r * 0.30f, r * 0.54f, x, y + r * 0.80f, r * 0.10f, k, a);
    c.capsule(x + r * 0.46f, y - r * 0.30f, r * 0.54f, x, y + r * 0.80f, r * 0.10f, k, a);
  }
  void etoile(CoucheVec& c, float x, float y, float r, float tourne, CoulVec k, float a = 1) {
    for (int i = 0; i < 5; i++) {
      float q = tourne - 1.5708f + i * 1.25664f;
      c.capsule(x, y, r * 0.42f, x + cosf(q) * r * 0.9f, y + sinf(q) * r * 0.9f, r * 0.10f, k, a);
    }
  }
  void soleil(CoucheVec& c, float x, float y, float r, float tourne, CoulVec k, float a = 1) {
    for (int i = 0; i < 8; i++) {
      float q = tourne + i * 0.7854f;
      c.capsule(x + cosf(q) * r * 0.78f, y + sinf(q) * r * 0.78f, r * 0.10f, x + cosf(q) * r, y + sinf(q) * r, r * 0.07f, k, a);
    }
    c.disque(x, y, r * 0.58f, k, a);
  }
  void symbole(CoucheVec& c, uint8_t ecran, float x, float y, float r, CoulVec k, float a = 1) {
    if (ecran == ECR_OEIL_DROIT) coeur(c, x, y, r, k, a);
    else if (ecran == ECR_OEIL_GAUCHE) etoile(c, x, y, r, 0, k, a);
    else soleil(c, x, y, r, 0, k, a);
  }
  static CoulVec couleurDe(uint8_t ecran) {
    return ecran == ECR_OEIL_DROIT ? CoulVec{255, 40, 70} : ecran == ECR_OEIL_GAUCHE ? CoulVec{30, 130, 255} : CoulVec{255, 186, 0};
  }
  void ballon(CoucheVec& c, float x, float y, float r, CoulVec k) {       // ballon de baudruche et sa ficelle
    float b = sinf(T * 0.003f + x * 0.05f) * r * 0.16f;
    c.capsule(x, y + r * 1.15f, r * 0.035f, x + b, y + r * 1.62f, r * 0.035f, BLANC, 0.7f);
    c.capsule(x + b, y + r * 1.62f, r * 0.035f, x - b * 0.6f, y + r * 2.05f, r * 0.035f, BLANC, 0.7f);
    c.capsule(x, y + r * 0.98f, r * 0.05f, x, y + r * 1.16f, r * 0.14f, melangeVec(k, NUIT, 0.35f));
    c.ovale(x, y, r * 0.90f, r * 1.05f, 0, melangeVec(k, BLANC, 0.22f)); c.versLeBas(melangeVec(k, NUIT, 0.35f));
    c.ovale(x - r * 0.36f, y - r * 0.48f, r * 0.24f, r * 0.14f, -0.7f, BLANC, 0.85f);
  }
  void cadeau(CoucheVec& c, float x, float y, float s) {
    c.boite(x, y + 22 * s, 84 * s, 66 * s, 10 * s, 0, {150, 70, 230}); c.versLeBas({96, 34, 170});
    c.boite(x, y + 22 * s, 15 * s, 66 * s, 2, 0, OR);
    c.boite(x, y - 44 * s, 96 * s, 22 * s, 9 * s, 0, {176, 96, 250}); c.versLeBas({130, 60, 210});
    c.boite(x, y - 44 * s, 17 * s, 22 * s, 2, 0, {255, 224, 110});
    for (int q = -1; q <= 1; q += 2) {
      c.ovale(x + q * 36 * s, y - 88 * s, 36 * s, 21 * s, q * -0.45f, OR);
      c.ovale(x + q * 37 * s, y - 88 * s, 19 * s, 9 * s, q * -0.45f, {190, 120, 10});
    }
    c.disque(x, y - 74 * s, 16 * s, {255, 224, 110});
  }
  // humeur : 0 = maligne, 1 = attrapée (rit), 2 = échappée (tire la langue)
  void souris(CoucheVec& c, float x, float y, float s, int humeur, float balance = 0) {
    const CoulVec gris = {186, 192, 214}, grisBas = {122, 128, 160}, rose = {255, 158, 176};
    c.capsule(x, y + 92 * s, 40 * s, x, y + 190 * s, 74 * s, gris); c.versLeBas(grisBas);          // le corps
    c.ovale(x, y + 170 * s, 44 * s, 62 * s, 0, {236, 238, 248});
    for (int q = -1; q <= 1; q += 2) {                                                              // les grandes oreilles, qui frémissent
      float ox = x + q * (74 + balance * 4) * s, oy = y - (74 + q * balance * 5) * s;
      c.disque(ox, oy, 56 * s, gris); c.versLeBas(grisBas);
      c.disque(ox, oy + 3 * s, 37 * s, rose);
    }
    c.ovale(x, y + 6 * s, 84 * s, 74 * s, 0, gris); c.versLeBas({150, 156, 186});
    c.ovale(x, y + 38 * s, 46 * s, 34 * s, 0, {236, 238, 248});                                     // le museau
    for (int q = -1; q <= 1; q += 2) for (int i = 0; i < 2; i++)                                     // les moustaches
      c.capsule(x + q * 44 * s, y + (26 + i * 12) * s, 2.5f * s, x + q * 108 * s, y + (14 + i * 28 + balance * 5) * s, 1.5f * s, BLANC, 0.85f);
    for (int q = -1; q <= 1; q += 2) {
      c.disque(x + q * 50 * s, y + 32 * s, 15 * s, {255, 110, 120}, 0.55f);
      if (humeur == 1) {                                                                            // ^ ^
        c.capsule(x + q * 30 * s - 15 * s, y + 4 * s, 5 * s, x + q * 30 * s, y - 12 * s, 5 * s, NUIT);
        c.capsule(x + q * 30 * s, y - 12 * s, 5 * s, x + q * 30 * s + 15 * s, y + 4 * s, 5 * s, NUIT);
      } else {
        c.ovale(x + q * 29 * s, y - 4 * s, 18 * s, 22 * s, 0, BLANC);
        c.disque(x + (q * 29 + balance * 6) * s, y - 1 * s, 11 * s, NUIT);
        c.disque(x + (q * 29 + balance * 6 + 4) * s, y - 6 * s, 4 * s, BLANC);
      }
    }
    c.ovale(x, y + 19 * s, 14 * s, 10 * s, 0, {255, 110, 140});
    if (humeur == 1) { c.ovale(x, y + 50 * s, 24 * s, 17 * s, 0, {130, 20, 40}); c.ovale(x, y + 58 * s, 13 * s, 8 * s, 0, {255, 110, 130}); }
    else {
      arc(c, x, y + 28 * s, 27 * s, 0.55f, 2.59f, 4 * s, 6, {130, 20, 40});                         // le sourire
      if (humeur == 2) c.capsule(x + 4 * s, y + 54 * s, 9 * s, x + 4 * s, y + 68 * s, 9 * s, {255, 96, 126});
    }
  }

  // Arc de cercle en traits ronds, de l'angle a0 à a1 (0 = à droite, sens des aiguilles d'une montre)
  void arc(CoucheVec& c, float x, float y, float r, float a0, float a1, float e, int n, CoulVec k) {
    for (int i = 0; i < n; i++) {
      float p = a0 + (a1 - a0) * i / n, q = a0 + (a1 - a0) * (i + 1) / n;
      c.capsule(x + cosf(p) * r, y + sinf(p) * r, e, x + cosf(q) * r, y + sinf(q) * r, e, k);
    }
  }
  // Chiffres en traits ronds (h = hauteur). Renvoie la largeur prise.
  float chiffre(CoucheVec& c, int n, float x, float y, float h, CoulVec k, float a = 1) {
    // points sur une grille de 4 x 6 (dizaines = x, unités = y), -1 = fin, -2 = on lève le crayon ; les coins sont arrondis
    static const int8_t D[10][11] = {
      {3, 0, 40, 43, 46, 6, 3, -1, -1, -1, -1}, {11, 20, 26, -1, -1, -1, -1, -1, -1, -1, -1},
      {1, 0, 40, 42, 6, 46, -1, -1, -1, -1, -1}, {0, 40, 22, 42, 46, 6, 5, -1, -1, -1, -1},
      {30, 4, 44, -2, 32, 36, -1, -1, -1, -1, -1}, {40, 10, 3, 32, 43, 46, 6, 5, -1, -1, -1},
      {30, 10, 3, 6, 46, 43, 3, -1, -1, -1, -1}, {0, 40, 16, -1, -1, -1, -1, -1, -1, -1, -1},
      {23, 3, 0, 40, 43, 23, -1, -1, -1, -1, -1}, {43, 3, 0, 40, 43, 36, 16, -1, -1, -1, -1}};
    static const uint16_t DROITS = 1 << 1 | 1 << 4 | 1 << 7;             // 1, 4, 7 : des angles nets
    float u = h / 6, e = h * 0.085f;
    auto X = [&](int p) { return x + (p / 10 - 2) * u; };
    auto Y = [&](int p) { return y + (p % 10 - 3) * u; };
    float px = 0, py = 0; bool pose = false;
    auto vers = [&](float qx, float qy) { if (pose) c.capsule(px, py, e, qx, qy, e, k, a); px = qx; py = qy; pose = true; };
    for (int i = 0; i < 11 && D[n][i] != -1; i++) {
      int p = D[n][i], q = i < 10 ? D[n][i + 1] : -1;
      if (p == -2) { pose = false; continue; }
      if (!pose || q < 0 || (DROITS >> n & 1)) { vers(X(p), Y(p)); continue; }
      int o = D[n][i - 1];                                                // coin arrondi : courbe de Bézier en 3 traits
      float ax = (X(o) + X(p)) / 2, ay = (Y(o) + Y(p)) / 2, bx = (X(p) + X(q)) / 2, by = (Y(p) + Y(q)) / 2;
      for (int m = 0; m <= 3; m++) {
        float t = m / 3.0f, w = 1 - t;
        vers(w * w * ax + 2 * w * t * X(p) + t * t * bx, w * w * ay + 2 * w * t * Y(p) + t * t * by);
      }
    }
    if (n == 8) {                                                         // la boucle du bas
      const int8_t G[5] = {23, 3, 6, 46, 43}; pose = false; vers(X(23), Y(23));
      for (int i = 1; i < 5; i++) {
        int o = G[i - 1], p = G[i], q = i < 4 ? G[i + 1] : 23;
        float ax = (X(o) + X(p)) / 2, ay = (Y(o) + Y(p)) / 2, bx = (X(p) + X(q)) / 2, by = (Y(p) + Y(q)) / 2;
        for (int m = 0; m <= 2; m++) { float t = m / 2.0f, w = 1 - t; vers(w * w * ax + 2 * w * t * X(p) + t * t * bx, w * w * ay + 2 * w * t * Y(p) + t * t * by); }
      }
      vers(X(23), Y(23));
    }
    return h * 0.92f;
  }
  void nombre(CoucheVec& c, int n, float x, float y, float h, CoulVec k, float a = 1) {
    if (n > 999) n = 999;
    int d[3], m = 0; do { d[m++] = n % 10; n /= 10; } while (n && m < 3);
    float pas = h * 0.92f, X = x + pas * (m - 1) / 2;
    for (int i = 0; i < m; i++) chiffre(c, d[i], X - i * pas, y, h, k, a);
  }
  // Le score, dans un coin de la bouche
  void scoreBouche(CoulVec k) {
    if (moi != ECR_BOUCHE) return;
    float w = e.score > 99 ? 46 : e.score > 9 ? 34 : 23;
    dev.boite(L - 14 - w, 30, w, 21, 21, 0, {0, 0, 0}, 0.45f);
    nombre(dev, e.score, L - 14 - w, 30, 25, k);
  }
  void etoiles(CoucheVec& c, int n) {                                      // des petites lumières qui scintillent dans le ciel
    for (int i = 0; i < n; i++)
      c.disque(L * fmodf(i * 0.618f + 0.12f, 1), H * (0.10f + 0.56f * fmodf(i * 0.755f + 0.05f, 1)), (3 + i % 3 * 1.6f) * (S < 1 ? 0.6f : 1), {255, 244, 200}, 0.55f + 0.35f * sinf(T * 0.003f + i * 1.9f));
  }
  void herbe(CoucheVec& c) {                                               // deux buttes d'herbe, devant la souris
    c.ovale(L * 0.24f, H * 1.06f, L * 0.46f, H * 0.27f, 0, {98, 196, 92}); c.versLeBas({30, 110, 62});
    c.ovale(L * 0.80f, H * 1.08f, L * 0.48f, H * 0.25f, 0, {124, 214, 100}); c.versLeBas({40, 128, 66});
  }

  // ---------------- les scènes ----------------
  void menu() {
    float b = sinf(T * 0.005f), g = ressort(tp / 0.45f), cx = L * 0.5f, cy = H * 0.5f;
    if (moi == ECR_OEIL_DROIT) { etoiles(fond, 9); souris(fond, cx - 8, cy + 46, 0.98f * g, 0, b); herbe(dev); }
    else if (moi == ECR_OEIL_GAUCHE) {                                    // les trois couleurs, posées comme les trois écrans
      haut = {24, 10, 52}; bas = {64, 24, 104};
      int qui = (int)(T / 480) % 4;
      const uint8_t E[3] = {ECR_OEIL_DROIT, ECR_OEIL_GAUCHE, ECR_BOUCHE};
      const float X[3] = {-82, 82, 0}, Y[3] = {-50, -50, 88};
      for (int i = 0; i < 3; i++) {
        float r = (qui == i ? 84 : 70) * g; CoulVec k = couleurDe(E[i]);
        fond.disque(cx + X[i], cy + Y[i], r, qui == i ? k : melangeVec(k, NUIT, 0.45f));
        symbole(fond, E[i], cx + X[i], cy + Y[i], r * 0.52f, BLANC, qui == i ? 1 : 0.6f);
      }
    } else {
      haut = {8, 44, 60}; bas = {10, 92, 104};
      const float H0[3] = {350, 48, 200};
      for (int i = 0; i < 3; i++) ballon(fond, cx + (i - 1) * 92, cy + 10 + sinf(T * 0.004f + i * 1.7f) * 9, 38 * g, deTeinte(H0[i]));
    }
    float o = fmodf(T * 0.001f, 1.5f) / 1.5f;                             // « touche-moi »
    dev.anneau(cx, cy, (moi == ECR_BOUCHE ? 40 : 150) + 80 * o * (S < 1 ? 0.6f : 1), 7 * (S < 1 ? 0.6f : 1), BLANC, 0.55f * (1 - o));
  }

  void compte() {
    int n = 3 - (int)(tp / 0.75f); if (n < 1) n = 1;
    float u = fmodf(tp, 0.75f) / 0.75f;
    CoulVec k = couleurDe(n == 3 ? ECR_OEIL_DROIT : n == 2 ? ECR_BOUCHE : ECR_OEIL_GAUCHE);
    haut = melangeVec(k, NUIT, 0.55f); bas = melangeVec(k, NUIT, 0.2f);
    fond.disque(L * 0.5f, H * 0.5f, H * 0.40f * ressort(u / 0.35f), BLANC);
    chiffre(fond, n, L * 0.5f, H * 0.5f, H * 0.42f * ressort(u / 0.35f), melangeVec(k, NUIT, 0.15f));
  }

  void attrape() {
    float cx = L * 0.5f, cy = H * (S < 1 ? 0.62f : 0.56f), s = S < 1 ? 0.50f : 1.15f, plonge = H * 1.05f;
    bool ici = e.cible == moi;
    if (!(ici && e.evt == EV_CADEAU)) etoiles(fond, 9);                     // cadeau : après son halo
    if (ici && (e.evt == EV_SOURIS || e.evt == EV_CADEAU)) {
      float reste = e.evtDuree / 1000.0f - te;
      float y = cy + plonge * (1 - ressort(te / 0.26f)) + plonge * lisse((0.16f - reste) / 0.16f);   // surgit, puis replonge
      if (e.evt == EV_SOURIS) souris(fond, cx - 12 * s, y, s, 0, sinf(T * 0.012f));
      else {
        halo(cx, y - 10 * s, (150 + 10 * sinf(T * 0.01f)) * s, OR, 0.28f);
        etoiles(fond, 9);
        cadeau(fond, cx, y + 4 * sinf(T * 0.015f) * s, 1.1f * s);
      }
    } else if (ici && e.evt == EV_ATTRAPE) {
      haut = {60, 24, 90}; bas = {150, 60, 130};
      float g = 1 + 0.12f * sinf(te * 22) * (1 - lisse(te / 0.5f));
      if (e.pas == 3) cadeau(fond, cx, cy, 1.1f * s * g); else souris(fond, cx - 12 * s, cy, s * g, 1);
      float m = ressort(te / 0.2f);
      dev.disque(L * 0.80f, H * 0.27f, 52 * m * (S < 1 ? 0.62f : 1.1f), OR);
      if (m > 0.05f) chiffre(dev, e.pas == 3 ? 3 : 1, L * 0.80f, H * 0.27f, 60 * m * (S < 1 ? 0.62f : 1.1f), NUIT);
    } else if (ici && e.evt == EV_RATE) souris(fond, cx - 12 * s, cy + plonge * lisse(te / 0.4f), s, 2);
    herbe(ici && e.evt == EV_ATTRAPE ? fond : dev);
    if (moi != ECR_BOUCHE && e.resteDs) {                                 // le temps qui reste : des lumières autour de l'œil
      int n = (e.resteDs * 20 + 449) / 450;
      for (int i = 0; i < n && i < 20; i++) {
        float a = -1.5708f + (i + 0.5f) * 0.31416f;
        dev.disque(cx + cosf(a) * 217, H * 0.5f + sinf(a) * 217, 8, n <= 4 ? ROUGE : deTeinte(i * 90));
      }
    }
    scoreBouche(OR);
  }

  void couleurs() {
    CoulVec k = couleurDe(moi);
    bool allume = e.cible == moi && (e.evt == EV_MONTRE || e.evt == EV_JUSTE) && te < e.evtDuree / 1000.0f;
    if (e.cible == moi && e.evt == EV_FAUX) allume = fmodf(te, 0.4f) < 0.25f;      // « c'était celle-ci »
    bool aToi = e.evt == EV_ECOUTE || e.evt == EV_JUSTE;
    if (e.evt == EV_BRAVO) k = deTeinte(T * 0.25f + moi * 120);
    float cx = L * 0.5f, cy = H * 0.5f, R = H * 0.40f;
    if (allume || e.evt == EV_BRAVO) {
      haut = melangeVec(k, BLANC, 0.18f); bas = k;
      float g = ressort(te / 0.14f);
      halo(cx, cy, R * (0.9f + 0.18f * g), melangeVec(k, BLANC, 0.55f), 0.7f);
      symbole(fond, moi, cx, cy, R * (0.55f + 0.22f * g), BLANC);
    } else {
      haut = melangeVec(k, NUIT, 0.90f); bas = melangeVec(k, NUIT, 0.70f);
      fond.disque(cx, cy, R, melangeVec(k, NUIT, 0.55f)); fond.versLeBas(melangeVec(k, NUIT, 0.72f));
      symbole(fond, moi, cx, cy, R * 0.62f, melangeVec(k, NUIT, aToi ? 0.10f : 0.32f));
      if (aToi) {                                                         // à toi de jouer : l'écran respire
        float o = 0.5f + 0.5f * sinf(T * 0.006f);
        dev.anneau(cx, cy, R + (6 + 8 * o) * S, 9 * S, BLANC, 0.35f + 0.5f * o);
      }
    }
    if (moi != ECR_BOUCHE) return;
    for (int i = 0; i < 3; i++) coeur(dev, 24 + (i % 2) * 6, 34 + i * 50, 15, i < e.coeurs ? ROUGE : CoulVec{70, 60, 80});
    // la suite, en petites lumières : combien de notes, et où il en est
    int n = e.longueur > 14 ? 14 : e.longueur;
    for (int i = 0; i < n; i++)
      dev.disque(L - 22 - (i / 7) * 20, 24 + (i % 7) * 20, 7, i < e.pas - (e.longueur > 14 ? e.longueur - 14 : 0) ? BLANC : CoulVec{120, 100, 60});
  }

  void percer(float x, float y) {
    for (Ballon& b : ballons) {
      if (!b.la || hypotf(x - b.x, y - b.y) > b.r * 1.3f) continue;       // petits doigts : on vise large
      b.la = false; points += b.etoile ? 3 : 1;
      for (int i = 0; i < 9; i++) eclat(b.x, b.y, 340 * S, b.etoile ? 48 : b.teinte + hasard() * 40);
      return;
    }
  }
  void jouerBallons(float dt) {
    haut = {6, 40, 58}; bas = {14, 104, 112};
    etoiles(fond, 6);
    naissance -= dt;
    int n = moi == ECR_BOUCHE ? 4 : NB_BALLONS;
    for (int i = 0; i < n; i++) {
      Ballon& b = ballons[i];
      if (!b.la) {
        if (naissance > 0) continue;
        naissance = 0.35f + 0.4f * hasard();
        b.r = (S < 1 ? 27 : 56) * (1 + 0.35f * hasard()); b.etoile = hasard() < 0.14f;
        b.x = L * (S < 1 ? (i + 0.3f + 0.4f * hasard()) / n : 0.22f + 0.56f * (i + hasard()) / n); b.y = H + b.r * 1.5f;
        b.v = (S < 1 ? 34 : 88) * (0.8f + 0.5f * hasard()); b.balance = hasard() * 6.28f; b.teinte = 360 * hasard(); b.la = true;
        continue;
      }
      b.y -= b.v * dt; b.x += sinf(T * 0.0016f + b.balance) * 26 * S * dt;
      if (b.y < -b.r * 2.2f) { b.la = false; continue; }
      if (b.etoile) {
        fond.disque(b.x, b.y, b.r * 1.15f, OR, 0.25f);
        etoile(fond, b.x, b.y, b.r * 1.1f, sinf(T * 0.002f + b.balance) * 0.3f, OR);
        fond.disque(b.x - b.r * 0.2f, b.y - b.r * 0.16f, b.r * 0.12f, BLANC, 0.8f);
      } else ballon(fond, b.x, b.y, b.r, deTeinte(b.teinte));
    }
    scoreBouche(BLANC);
  }

  void fin() {
    bool record = e.score > e.record;
    haut = {58, 20, 96}; bas = {190, 70, 120};
    float cx = L * 0.5f, cy = H * 0.5f;
    for (int i = 0; i < 9; i++) {                                         // confettis
      float y = fmodf(T * (0.10f + 0.01f * (i % 5)) * (S < 1 ? 0.6f : 1) + i * 71, H + 30) - 15;
      fond.boite(fmodf(i * 97.3f + 20, L), y, 9 * (S < 1 ? 0.6f : 1), 5 * (S < 1 ? 0.6f : 1), 2, T * 0.004f + i, deTeinte(i * 47));
    }
    if (moi != ECR_BOUCHE) {                                              // ^ ^ : il est ravi
      float s = 1 + 0.05f * sinf(T * 0.01f);
      arc(dev, cx, cy + 58, 112 * s, 3.45f, 5.97f, 24, 14, BLANC);
      dev.ovale(cx + (moi == ECR_OEIL_DROIT ? -70 : 70), cy + 116, 46, 26, 0, {255, 120, 150}, 0.7f);
      return;
    }
    float g = ressort(tp / 0.4f), x = cx + 34;
    etoile(dev, cx - 92, cy + 2, 50 * g, 0.15f * sinf(T * 0.004f), OR);
    if (record) {                                                         // une couronne : nouveau record
      dev.boite(cx - 92, cy - 48, 26 * g, 6, 2, 0, {255, 236, 140});
      for (int i = -1; i <= 1; i++) dev.capsule(cx - 92 + i * 20 * g, cy - 52, 7, cx - 92 + i * 24 * g, cy - 70 - (i ? 0 : 6), 3, {255, 236, 140});
    }
    nombre(dev, (int)(e.score * lisse(tp / 0.9f) + 0.5f), x + (e.score > 99 ? 14 : 0), cy, 92 * g, BLANC);
  }
};
