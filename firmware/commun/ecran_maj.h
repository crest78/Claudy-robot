// =====================================================================
//  ecran_maj.h — écrire en gros « MISE À JOUR » sur les yeux et la bouche (claudy_pause.h, claudy_maj.h)
//
//  Les yeux sont montés tournés d'un quart de tour : le texte passe par rect(x, y, l, h), que chaque écran
//  tourne à sa façon. Lettres 5 x 7 classiques, coins coupés pour qu'elles restent douces en grand.
//  Seulement les lettres utiles. '`' = À. Aucune dépendance Arduino (sert aussi à l'aperçu sur PC).
// =====================================================================
#pragma once
#include <stdint.h>
#include <string.h>
#include <math.h>
#include "claudy_pause.h"

namespace ecranmaj {
inline const uint8_t* lettre(char c) {       // une colonne par octet, bit 0 en haut
  static const struct { char c; uint8_t v[5]; } L[] = {
    {'A', {0x7E, 0x11, 0x11, 0x11, 0x7E}}, {'B', {0x7F, 0x49, 0x49, 0x49, 0x36}}, {'C', {0x3E, 0x41, 0x41, 0x41, 0x22}},
    {'D', {0x7F, 0x41, 0x41, 0x41, 0x3E}}, {'E', {0x7F, 0x49, 0x49, 0x49, 0x41}}, {'F', {0x7F, 0x09, 0x09, 0x09, 0x01}},
    {'G', {0x3E, 0x41, 0x49, 0x49, 0x7A}}, {'H', {0x7F, 0x08, 0x08, 0x08, 0x7F}}, {'I', {0x00, 0x41, 0x7F, 0x41, 0x00}},
    {'J', {0x20, 0x40, 0x41, 0x3F, 0x01}}, {'K', {0x7F, 0x08, 0x14, 0x22, 0x41}}, {'L', {0x7F, 0x40, 0x40, 0x40, 0x40}},
    {'M', {0x7F, 0x02, 0x0C, 0x02, 0x7F}}, {'N', {0x7F, 0x04, 0x08, 0x10, 0x7F}}, {'O', {0x3E, 0x41, 0x41, 0x41, 0x3E}},
    {'P', {0x7F, 0x09, 0x09, 0x09, 0x06}}, {'R', {0x7F, 0x09, 0x19, 0x29, 0x46}}, {'S', {0x26, 0x49, 0x49, 0x49, 0x32}},
    {'T', {0x01, 0x01, 0x7F, 0x01, 0x01}}, {'U', {0x3F, 0x40, 0x40, 0x40, 0x3F}}, {'V', {0x1F, 0x20, 0x40, 0x20, 0x1F}},
    {'W', {0x3F, 0x40, 0x38, 0x40, 0x3F}}, {'0', {0x3E, 0x51, 0x49, 0x45, 0x3E}}, {'1', {0x00, 0x42, 0x7F, 0x40, 0x00}},
    {'2', {0x42, 0x61, 0x51, 0x49, 0x46}}, {'3', {0x21, 0x41, 0x45, 0x4B, 0x31}}, {'4', {0x18, 0x14, 0x12, 0x7F, 0x10}},
    {'5', {0x27, 0x45, 0x45, 0x45, 0x39}}, {'6', {0x3C, 0x4A, 0x49, 0x49, 0x30}}, {'7', {0x01, 0x71, 0x09, 0x05, 0x03}},
    {'8', {0x36, 0x49, 0x49, 0x49, 0x36}}, {'9', {0x06, 0x49, 0x49, 0x29, 0x1E}}, {'%', {0x23, 0x13, 0x08, 0x64, 0x62}},
    {'-', {0x08, 0x08, 0x08, 0x08, 0x08}}, {'.', {0x00, 0x60, 0x60, 0x00, 0x00}}, {'!', {0x00, 0x00, 0x5F, 0x00, 0x00}},
  };
  if (c == '`') c = 'A';
  for (auto& l : L) if (l.c == c) return l.v;
  return nullptr;                            // espace
}
inline int largeur(const char* t, int e) { int n = (int)strlen(t); return n ? n * 6 * e - e : 0; }
// Texte centré sur cx, haut des lettres en y ; e = taille d'un point. rect(x, y, l, h) allume un rectangle.
template <class R> void texte(R rect, int cx, int y, int e, const char* t) {
  int x = cx - largeur(t, e) / 2;
  for (; *t; t++, x += 6 * e) {
    const uint8_t* v = lettre(*t);
    if (!v) continue;
    auto on = [&](int i, int j) { return i >= 0 && i < 5 && j >= 0 && j < 7 && (v[i] >> j & 1); };
    for (int j = 0; j < 7; j++) for (int i = 0; i < 5;) {        // une ligne de points à la fois : peu de rectangles
      if (!on(i, j)) { i++; continue; }
      int a = i; while (on(i, j)) i++;
      const int c = e >= 4 ? e / 4 : 0;                          // coins extérieurs coupés
      const bool g = c && !on(a, j - 1) && !on(a - 1, j - 1) && !on(a - 1, j) , d = c && !on(i - 1, j - 1) && !on(i, j - 1);
      const bool gb = c && !on(a, j + 1) && !on(a - 1, j + 1), db = c && !on(i - 1, j + 1) && !on(i, j + 1);
      const int X = x + a * e, Y = y + j * e, W = (i - a) * e;
      if (g || d) rect(X + (g ? c : 0), Y, W - (g ? c : 0) - (d ? c : 0), c);
      const int h0 = g || d ? c : 0, h1 = gb || db ? c : 0;
      rect(X, Y + h0, W, e - h0 - h1);
      if (h1) rect(X + (gb ? c : 0), Y + e - c, W - (gb ? c : 0) - (db ? c : 0), c);
    }
    if (*t == '`') { rect(x + e, y - 3 * e, e + e / 2, e); rect(x + 2 * e, y - 2 * e - e / 4, e + e / 2, e); }   // l'accent
  }
}
// Morceau d'anneau de r1 à r2, de « de » à « a » (en %, depuis l'angle « haut » en degrés, sens des aiguilles),
// par carrés de 2 x 2 : le contrôleur des yeux veut des fenêtres paires.
template <class R> void anneau(R rect, int n, int r1, int r2, float haut, float de, float a) {
  const int c = n / 2;
  const float k = 100 / (2 * (float)M_PI), h = haut * (float)M_PI / 180;
  for (int y = 0; y < n; y += 2) {
    int debut = -1;
    for (int x = 0; x <= n; x += 2) {
      const int X = x + 1 - c, Y = y + 1 - c, d = X * X + Y * Y;
      bool on = x < n && d >= r1 * r1 && d < r2 * r2;
      if (on && a - de < 100) {
        float p = (atan2f(Y, X) - h) * k;
        p -= 100 * floorf(p / 100);
        on = p >= de && p < a;
      }
      if (on && debut < 0) debut = x;
      if (!on && debut >= 0) { rect(debut, y, x - debut, 2); debut = -1; }
    }
  }
}
// Quelle carte reçoit (numéros MAJ_xxx de claudy_maj.h)
inline const char* nomCarte(uint8_t c) {
  static const char* const N[] = {"CERVEAU", "BASE", "CAMERA", "OEIL GAUCHE", "OEIL DROIT", "BOUCHE", "TELECOMMANDE", "CORPS"};
  return c < 8 ? N[c] : "";
}
}  // namespace ecranmaj
