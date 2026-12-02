// =====================================================================
//  visage.h — le petit Claudy dessiné sur l'écran de la télécommande
//  (tête blanche, visage noir, deux yeux qui reprennent l'humeur envoyée)
// =====================================================================
#pragma once
#include <M5Unified.h>
#include "claudy_messages.h"

enum StylePupille : uint8_t { PUP_NORMALE, PUP_COEUR, PUP_SPIRALE, PUP_ETOILE, PUP_LARME, PUP_FLOCON };

struct EtatVisage {
  uint8_t expression = EXPR_NEUTRE;
  uint8_t pupille = PUP_NORMALE;
  float regardX = 0, regardY = 0;   // -1..1
  float ouverture = 1;              // 1 = ouvert, 0 = fermé (clignement)
  float tremble = 0;                // secousse de l'écran (tournis)
};

static const uint16_t COUL_TETE   = 0xFFFF;
static const uint16_t COUL_VISAGE = 0x0000;
static const uint16_t COUL_OREILLE = 0xD8A3;   // rouge Claudy
static const uint16_t COUL_IRIS   = 0x2D7F;    // bleu clair
static const uint16_t COUL_PUPILLE = 0x0010;

inline void dessinerCoeur(M5Canvas& c, int x, int y, int r, uint16_t coul) {
  c.fillCircle(x - r / 2, y - r / 3, r / 2 + 1, coul);
  c.fillCircle(x + r / 2, y - r / 3, r / 2 + 1, coul);
  c.fillTriangle(x - r, y - r / 4, x + r, y - r / 4, x, y + r, coul);
}

inline void dessinerEtoile(M5Canvas& c, int x, int y, int r, uint16_t coul, float a0) {
  for (int i = 0; i < 5; i++) {
    float a = a0 + i * 2 * PI / 5;
    float b1 = a + PI / 5, b2 = a - PI / 5;
    c.fillTriangle(x + cosf(a) * r, y + sinf(a) * r,
                   x + cosf(b1) * r * 0.4f, y + sinf(b1) * r * 0.4f,
                   x + cosf(b2) * r * 0.4f, y + sinf(b2) * r * 0.4f, coul);
  }
  c.fillCircle(x, y, r * 0.42f, coul);
}

inline void dessinerSpirale(M5Canvas& c, int x, int y, int r, uint16_t coul, float a0) {
  float px = x, py = y;
  for (int i = 1; i < 60; i++) {
    float t = i / 60.0f;
    float a = a0 + t * 3.5f * 2 * PI;
    float nx = x + cosf(a) * r * t, ny = y + sinf(a) * r * t;
    c.drawLine(px, py, nx, ny, coul);
    c.drawLine(px + 1, py, nx + 1, ny, coul);
    px = nx; py = ny;
  }
}

// cote : -1 = œil à gauche de l'écran, +1 = à droite
inline void dessinerOeil(M5Canvas& c, int ex, int ey, int cote, const EtatVisage& v, uint32_t t) {
  int r = 23;
  uint8_t e = v.expression;
  if (e == EXPR_SURPRIS) r = 27;
  if (e == EXPR_CURIEUX && cote > 0) r = 27;

  if (e == EXPR_ENDORMI) {                       // yeux fermés
    c.fillRoundRect(ex - r, ey - 2, 2 * r, 5, 2, COUL_TETE);
    return;
  }

  c.fillCircle(ex, ey, r, COUL_TETE);
  int rp = (e == EXPR_SURPRIS) ? 8 : 12;
  int dx = (int)(v.regardX * (r - rp - 3));
  int dy = (int)(v.regardY * (r - rp - 3));
  int px = ex + dx, py = ey + dy;
  float a = t / 180.0f;

  switch (v.pupille) {
    case PUP_COEUR: {
      int s = 13 + (int)(2 * sinf(t / 90.0f));   // le cœur bat
      dessinerCoeur(c, px, py, s, 0xF8A6);
      break;
    }
    case PUP_SPIRALE: dessinerSpirale(c, ex, ey, r - 3, COUL_PUPILLE, a * 3 * cote); break;
    case PUP_ETOILE:  dessinerEtoile(c, px, py, 14, 0xFE60, a); break;
    case PUP_FLOCON:
      for (int i = 0; i < 3; i++) {
        float b = a * 0.3f + i * PI / 3;
        c.drawWideLine(px - cosf(b) * 12, py - sinf(b) * 12, px + cosf(b) * 12, py + sinf(b) * 12, 2, 0x5DFF);
      }
      break;
    default:
      c.fillCircle(px, py, rp + 4, COUL_IRIS);
      c.fillCircle(px, py, rp, COUL_PUPILLE);
      c.fillCircle(px - rp / 2, py - rp / 2, 3, COUL_TETE);   // reflet
      break;
  }
  if (v.pupille == PUP_LARME) {
    int ly = ey + r + 4 + (int)((t / 8) % 30);
    c.fillCircle(ex + cote * 8, ly, 4, 0x5DFF);
    c.fillTriangle(ex + cote * 8 - 4, ly - 1, ex + cote * 8 + 4, ly - 1, ex + cote * 8, ly - 9, 0x5DFF);
  }

  // Paupières (dessinées en noir par-dessus)
  int inte = -cote, exte = cote;                 // côté nez / côté oreille
  int hx = ex - r - 2, hy = ey - r - 2, w = 2 * r + 4;
  switch (e) {
    case EXPR_CONTENT:                           // yeux qui sourient
      c.fillCircle(ex, ey + r + 6, r + 4, COUL_VISAGE);
      break;
    case EXPR_TRISTE:                            // coins extérieurs qui tombent
      c.fillTriangle(ex + exte * (r + 2), ey - 2, ex + exte * (r + 2), hy, ex + inte * (r + 2), hy, COUL_VISAGE);
      break;
    case EXPR_FACHE:                             // sourcils froncés vers le nez
      c.fillTriangle(ex + inte * (r + 2), ey - 1, ex + inte * (r + 2), hy, ex + exte * (r + 2), hy, COUL_VISAGE);
      break;
    case EXPR_CURIEUX:
      if (cote < 0) c.fillRect(hx, hy, w, r - 2, COUL_VISAGE);   // un œil plissé
      break;
    default: break;
  }
  // Clignement
  if (v.ouverture < 0.99f) {
    int h = (int)((2 * r + 4) * (1 - v.ouverture) / 2);
    c.fillRect(hx, hy, w, h, COUL_VISAGE);
    c.fillRect(hx, ey + r + 2 - h, w, h + 1, COUL_VISAGE);
  }
}

// Dessine la tête dans le rectangle (x, y, w, h) du canevas
inline void dessinerVisage(M5Canvas& c, int x, int y, int w, int h, const EtatVisage& v, uint32_t t) {
  int ox = (int)(v.tremble * sinf(t / 25.0f) * 4);
  x += ox;
  c.fillRoundRect(x, y + h / 3, 6, h / 3, 2, COUL_OREILLE);           // oreilles rouges
  c.fillRoundRect(x + w - 6, y + h / 3, 6, h / 3, 2, COUL_OREILLE);
  c.fillRoundRect(x + 5, y, w - 10, h, 18, COUL_TETE);                 // tête blanche
  c.fillRoundRect(x + 11, y + 8, w - 22, h - 16, 14, COUL_VISAGE);     // visage noir
  int cy = y + h / 2 - 4;
  int cx = x + w / 2;
  dessinerOeil(c, cx - 27, cy, -1, v, t);
  dessinerOeil(c, cx + 27, cy, +1, v, t);
  if (v.expression == EXPR_ENDORMI) {
    int z = (t / 400) % 3;
    c.setTextColor(COUL_TETE);
    c.setFont(&fonts::Font2);
    c.drawString("z", cx + 22, cy - 22 - z * 3);
    if (z > 0) c.drawString("Z", cx + 32, cy - 34 - z * 3);
  }
}
