// =====================================================================
//  dessin_oeil.h — dessin de l'œil, bande par bande (aucune dépendance
//  Arduino : le même code sert aussi à fabriquer les aperçus sur PC)
//
//  Plutôt que de dessiner l'image entière en mémoire (466 x 466 x 2 octets
//  = 434 Ko), on calcule une bande de quelques lignes à la fois et on
//  l'envoie aussitôt à l'écran.
// =====================================================================
#pragma once
#include <stdint.h>
#include <string.h>
#include <math.h>
#include "humeurs.h"

#ifndef ECRAN_TAILLE
#define ECRAN_TAILLE 466
#endif

// Tout ce qu'il faut pour dessiner une image
struct ImageOeil {
  FormeOeil forme;      // humeur en cours (déjà mélangée pendant les transitions)
  float regardX, regardY; // décalage de l'iris en pixels
  float fermeture;      // 0 = ouvert, 1 = paupières fermées
  float respiration;    // petit +- sur la pupille (pixels)
  int   cote;           // 0 = œil gauche de Claudy, 1 = droit
  bool  retourne;       // image tournée de 180°
};

static inline uint16_t rgb565(float r, float v, float b) {
  int R = r < 0 ? 0 : (r > 255 ? 255 : (int)r);
  int V = v < 0 ? 0 : (v > 255 ? 255 : (int)v);
  int B = b < 0 ? 0 : (b > 255 ? 255 : (int)b);
  return (uint16_t)(((R & 0xF8) << 8) | ((V & 0xFC) << 3) | (B >> 3));
}

class DessinOeil {
public:
  static const int N = ECRAN_TAILLE;

  // À appeler une fois par image, avant les bandes
  void preparer(const ImageOeil& im) {
    const FormeOeil& f = im.forme;
    const float c = N / 2.0f;
    cx = c + im.regardX;
    cy = c + im.regardY;
    rI = f.rayonIris;
    // Pupille : "respire" doucement (quelques pixels)
    float rP = f.rayonPupille + im.respiration;
    rI2 = (int32_t)(rI * rI);
    rAnneau2 = (int32_t)((rI - 16) * (rI - 16));
    rInt2 = (int32_t)((rP + 22) * (rP + 22));
    rP2 = (int32_t)(rP * rP);
    // Reflets : fixes par rapport à la lumière (en haut à gauche de l'iris)
    r1x = cx - rI * 0.36f; r1y = cy - rI * 0.38f; r1 = rI * 0.17f;
    r2x = cx + rI * 0.30f; r2y = cy + rI * 0.27f; r2 = rI * 0.075f;
    r12 = (int32_t)(r1 * r1); r22 = (int32_t)(r2 * r2);

    // Couleurs (et leur version dans l'ombre de la paupière)
    float R = f.r, V = f.v, B = f.b;
    coul[0] = rgb565(R * 0.42f, V * 0.42f, B * 0.42f);                     // anneau extérieur
    coul[1] = rgb565(R, V, B);                                              // iris
    coul[2] = rgb565(R + (255 - R) * 0.35f, V + (255 - V) * 0.35f, B + (255 - B) * 0.35f); // couronne claire
    coul[3] = rgb565(R * 0.06f + 4, V * 0.06f + 4, B * 0.06f + 8);         // pupille
    coul[4] = rgb565(255, 255, 255);                                        // reflets
    for (int i = 0; i < 5; i++) {
      uint16_t k = coul[i];
      int r5 = (k >> 11) & 31, g6 = (k >> 5) & 63, b5 = k & 31;
      ombre[i] = (uint16_t)(((r5 * 2 / 5) << 11) | ((g6 * 2 / 5) << 5) | (b5 * 2 / 5));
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
  }

  // Remplit tampon (largeur N, nbLignes lignes) pour les lignes y0..y0+nbLignes-1.
  // Retourne false si toute la bande est noire.
  bool bande(uint16_t* tampon, int y0, int nbLignes) {
    bool allume = false;
    memset(tampon, 0, (size_t)N * nbLignes * 2);
    for (int l = 0; l < nbLignes; l++) {
      int yEcran = y0 + l;
      int y = retourne ? (N - 1 - yEcran) : yEcran;
      uint16_t* ligne = tampon + (size_t)l * N;
      float dy = y - cy;
      if (dy * dy >= rI2) continue;
      float demi = sqrtf((float)rI2 - dy * dy);
      int xa = (int)ceilf(cx - demi), xb = (int)floorf(cx + demi);
      if (xa < 0) xa = 0;
      if (xb > N - 1) xb = N - 1;
      int32_t dy2 = (int32_t)(dy * dy);
      int32_t d1y = (int32_t)(y - r1y), d2y = (int32_t)(y - r2y);
      d1y *= d1y; d2y *= d2y;
      for (int x = xa; x <= xb; x++) {
        int hx = haut[x], bx = bas[x];
        if (y < hx || y >= bx) continue;          // caché par une paupière
        float dxf = x - cx;
        int32_t d2 = (int32_t)(dxf * dxf) + dy2;
        int k;
        int32_t e1 = (int32_t)((x - r1x) * (x - r1x)) + d1y;
        int32_t e2 = (int32_t)((x - r2x) * (x - r2x)) + d2y;
        if (e1 < r12 || e2 < r22) k = 4;
        else if (d2 < rP2) k = 3;
        else if (d2 < rInt2) k = 2;
        else if (d2 < rAnneau2) k = 1;
        else k = 0;
        // Fine ombre sous la paupière du haut et au-dessus de celle du bas
        bool dansOmbre = (y - hx < 7) || (bx - y <= 5);
        int xe = retourne ? (N - 1 - x) : x;
        ligne[xe] = dansOmbre ? ombre[k] : coul[k];
        allume = true;
      }
    }
    return allume;
  }

private:
  float cx = 0, cy = 0, rI = 0;
  int32_t rI2 = 0, rAnneau2 = 0, rInt2 = 0, rP2 = 0;
  float r1x = 0, r1y = 0, r1 = 0, r2x = 0, r2y = 0, r2 = 0;
  int32_t r12 = 0, r22 = 0;
  uint16_t coul[5] = {0}, ombre[5] = {0};
  int16_t haut[ECRAN_TAILLE], bas[ECRAN_TAILLE];
  bool retourne = false;
};
