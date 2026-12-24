// =====================================================================
//  scenes_yeux.h — les scènes des animations qui remplissent l'œil :
//  dé, flèche, boule à neige, essuie-glace (formes lisses de formes.h)
//
//  Aucune dépendance Arduino.
// =====================================================================
#pragma once
#include "scenes.h"

// ---- Un dé : il roule, change de face, puis s'arrête sur la bonne ----
inline void sceneDe(CoucheVec& c, float ta, float D, int cote, uint32_t graine) {
  const float C = 233;
  int g, d; tirageDes(graine, g, d);
  int face = cote == 0 ? g : d;
  float fin = DES_FIN + (cote == 0 ? 0 : 250);                  // l'un s'arrête juste après l'autre
  float u = ta / fin; u = u > 1 ? 1 : u;
  float reste = (1 - u) * (1 - u), sens = cote == 0 ? 1.0f : -1.0f;
  float angle = sens * (reste * 16 + 0.07f);
  float y = C - 420 * (1 - sceneLisse(ta / 450)) + 520 * sceneLisse((ta - (D - 450)) / 450);
  y -= 70 * reste * fabsf(sinf(ta * 0.011f));                    // il rebondit
  if (ta > fin && ta < fin + 260) angle += sens * 0.07f * sinf((ta - fin) * 0.03f) * (1 - (ta - fin) / 260);
  if (u < 1) { int pas = (int)(9 * (1 - reste)); if (pas < 9) face = 1 + (jeuHasard(graine, 100 + pas * 2 + cote) % 6); }
  float t = 122 * (1 + (ta > fin ? 0.06f * sinf(fminf(1, (ta - fin) / 260) * 3.14159f) : 0));
  bool rouge = cote == 0;
  CoulVec haut = rouge ? CoulVec{ 255, 92, 84 } : CoulVec{ 96, 156, 255 }, bas = rouge ? CoulVec{ 190, 26, 44 } : CoulVec{ 34, 76, 214 };
  float ca = cosf(angle), sa = sinf(angle);
  auto P = [&](float a, float b, float& X, float& Y) { X = C + a * ca - b * sa; Y = y + a * sa + b * ca; };
  c.boite(C + 7, y + 11, t, t, 34, angle, melangeVec(bas, { 0, 0, 0 }, 0.55f));
  c.boite(C, y, t, t, 34, angle, haut); c.versLeBas(bas);
  c.boite(C, y, t - 11, t - 11, 27, angle, melangeVec(haut, { 255, 255, 255 }, 0.14f)); c.versLeBas(melangeVec(bas, haut, 0.4f));
  // les points de la face
  static const uint16_t G[7] = { 0, 0b000010000, 0b001000100, 0b001010100, 0b101000101, 0b101010101, 0b101101101 };
  for (int i = 0; i < 9; i++) if ((G[face] >> i) & 1) {
    float X, Y, q = t * 0.52f; P((i % 3 - 1) * q, (i / 3 - 1) * q, X, Y);
    c.disque(X, Y + 2.5f, 21, melangeVec(bas, { 0, 0, 0 }, 0.35f));
    c.disque(X, Y, 20, { 255, 255, 250 }); c.versLeBas({ 220, 222, 232 });
  }
  float X0, Y0, X1, Y1; P(-t * 0.62f, -t + 15, X0, Y0); P(t * 0.1f, -t + 15, X1, Y1);
  c.capsule(X0, Y0, 4, X1, Y1, 3, { 255, 255, 255 }, 0.45f);
}

// ---- La flèche qui désigne quelqu'un ----
inline void sceneFleche(CoucheVec& c, float ta, float D, uint32_t graine) {
  const float C = 233;
  float s = sceneLisse(ta / 350) * (1 - sceneLisse((ta - (D - 350)) / 350));
  if (s < 0.05f) return;
  float a = angleFleche(graine, ta), ca = cosf(a), sa = sinf(a);
  bool finie = ta > FLECHE_FIN;
  float bat = finie ? 1 + 0.05f * sinf((ta - FLECHE_FIN) * 0.012f) : 1;
  c.disque(C, C, 206 * s, { 30, 34, 62 }); c.versLeBas({ 16, 16, 34 });
  c.anneau(C, C, 200 * s, 9, finie ? CoulVec{ 255, 206, 70 } : CoulVec{ 90, 110, 190 });
  for (int i = 0; i < 24; i++) {                                 // les crans de la roue, qui s'allument à son passage
    float b = i * (6.2831853f / 24), diff = cosf(b - a);
    float k = diff > 0.93f ? 1 : 0.25f;
    c.disque(C + cosf(b) * 176 * s, C + sinf(b) * 176 * s, (i % 2 ? 4 : 7) * s, { 255, 220, 120 }, k);
  }
  // la flèche : ombre, puis couleur
  for (int passe = 0; passe < 2; passe++) {
    float dy = passe ? 0 : 7, l = 138 * s * bat, e = 19 * s;
    CoulVec k = passe ? (finie ? CoulVec{ 255, 84, 84 } : CoulVec{ 255, 150, 60 }) : CoulVec{ 8, 8, 18 };
    float bx = C + ca * l, by = C + sa * l + dy;
    c.capsule(C - ca * 92 * s, C - sa * 92 * s + dy, e * 0.8f, C + ca * (l - 40 * s), C + sa * (l - 40 * s) + dy, e, k);
    for (int q = -1; q <= 1; q += 2) {
      float b = a + 3.14159f + q * 0.62f;
      c.capsule(bx, by, e * 0.55f, bx + cosf(b) * 92 * s, by + sinf(b) * 92 * s, e, k);
    }
    c.capsule(bx, by, e * 0.55f, C + ca * (l - 66 * s), C + sa * (l - 66 * s) + dy, e * 1.7f, k);
  }
  c.disque(C, C, 22 * s, { 255, 236, 190 }); c.versLeBas({ 206, 150, 70 });
}

// ---- La boule à neige : un sapin dans un œil, un bonhomme dans l'autre ----
inline void sceneBouleNeige(CoucheVec& c, float ta, float D, int cote, float dx, float dy) {
  const float C = 233;
  float y0 = 480 * (1 - sceneLisse(ta / 500)) + 480 * sceneLisse((ta - (D - 450)) / 450);
  c.decaler(dx, dy + y0);
  c.disque(C, 214, 196, { 14, 26, 74 }); c.versLeBas({ 74, 120, 190 });
  c.disque(C + (cote ? 84 : -84), 110, 24, { 255, 246, 210 }, 0.95f);           // la lune
  c.ovale(C - 70, 372, 130, 60, 0, { 206, 222, 246 });
  c.ovale(C + 60, 380, 150, 66, 0, { 238, 245, 255 }); c.versLeBas({ 176, 198, 230 });
  if (cote == 0) {                                                             // le sapin
    c.boite(C, 326, 12, 26, 3, 0, { 104, 62, 34 });
    static const float E[3][3] = { { 300, 82, 222 }, { 246, 64, 172 }, { 194, 45, 122 } };
    for (int i = 0; i < 3; i++) {                                               // trois étages : des traits effilés
      for (int q = -1; q <= 1; q += 2) c.capsule(C, E[i][2], 5, C + q * E[i][1] * 0.72f, E[i][0], 12, { 20, 104, 62 });
      c.capsule(C, E[i][2] - 4, 4, C, E[i][0] - 14, E[i][1] * 0.62f, { 30, 142, 82 });
      for (int q = -2; q <= 2; q++) c.disque(C + q * E[i][1] * 0.36f, E[i][0] + 6 - q * q, 9, { 240, 247, 255 });
    }
    for (int i = 0; i < 9; i++) {                                               // les lumières clignotent
      static const int16_t B[9][2] = { { -34, 288 }, { 10, 274 }, { 42, 292 }, { -22, 236 }, { 24, 240 }, { 2, 218 }, { -12, 186 }, { 16, 180 }, { 0, 156 } };
      static const CoulVec K[3] = { { 255, 80, 80 }, { 255, 214, 80 }, { 110, 200, 255 } };
      bool on = (((int)(ta / 260)) + i) % 3 != 0;
      c.disque(C + B[i][0], B[i][1], on ? 7 : 5, K[i % 3], on ? 1 : 0.45f);
    }
    for (int i = 0; i < 5; i++) { float a = -1.5708f + i * 1.2566f; c.capsule(C, 108, 7, C + cosf(a) * 17, 108 + sinf(a) * 17, 1.5f, { 255, 224, 100 }); }
  } else {                                                                      // le bonhomme de neige
    c.disque(C, 296, 60, { 250, 252, 255 }); c.versLeBas({ 188, 206, 234 });
    c.disque(C, 204, 43, { 255, 255, 255 }); c.versLeBas({ 200, 216, 240 });
    c.capsule(C - 52, 276, 4, C - 100, 236, 3, { 104, 66, 40 }); c.capsule(C + 52, 276, 4, C + 98, 226 + 8 * sinf(ta * 0.008f), 3, { 104, 66, 40 });
    c.boite(C, 170, 44, 6, 3, 0, { 34, 34, 46 }); c.boite(C, 142, 28, 28, 4, 0, { 44, 44, 58 }); c.boite(C, 161, 28, 5, 1, 0, { 214, 50, 60 });
    c.disque(C - 15, 196, 5, { 26, 26, 34 }); c.disque(C + 15, 196, 5, { 26, 26, 34 });
    c.capsule(C, 208, 6, C + 34, 215, 1.5f, { 255, 140, 40 });
    for (int i = -2; i <= 2; i++) c.disque(C + i * 8, 229 - i * i * 1.6f, 2.6f, { 26, 26, 34 });
    c.capsule(C - 34, 246, 9, C + 34, 246, 9, { 214, 50, 60 }); c.capsule(C + 22, 248, 9, C + 30, 292, 8, { 184, 36, 50 });
    for (int i = 0; i < 3; i++) c.disque(C - 4, 274 + i * 22, 4.5f, { 26, 26, 34 });
  }
  // le verre et le socle
  c.anneau(C, 214, 199, 9, { 176, 214, 255 }, 0.55f);
  c.capsule(C - 146, 150, 9, C - 100, 88, 5, { 255, 255, 255 }, 0.55f);
  c.disque(C - 156, 178, 7, { 255, 255, 255 }, 0.5f);
  c.boite(C, 436, 150, 40, 18, 0, { 196, 60, 58 }); c.versLeBas({ 116, 22, 34 });
  c.boite(C, 404, 134, 11, 8, 0, { 255, 214, 110 }); c.versLeBas({ 180, 124, 36 });
  c.decaler(0, 0);
}

// ---- L'essuie-glace : de la buée, puis deux coups de balai ----
struct EtatEssuie { float buee, x, pente; int8_t cote; float angle; bool balai; };
static const float ESSUIE_BUEE = 1500, ESSUIE_1 = 2300, ESSUIE_2 = 3500, ESSUIE_3 = 4700;
inline EtatEssuie etatEssuie(float ta) {
  EtatEssuie e = { 0, 0, 0, 0, -1.25f, ta > ESSUIE_BUEE && ta < ESSUIE_3 + 600 };
  float k1 = sceneLisse((ta - ESSUIE_1) / 750), k2 = sceneLisse((ta - ESSUIE_2) / 750);
  e.angle = -1.25f + 2.5f * (k1 - k2);                           // -1,25 : couché à gauche ; 1,25 : à droite
  e.buee = 0.88f * sceneLisse((ta - 250) / 1200);
  if (ta > ESSUIE_2 + 750) e.buee = 0;
  else if (ta > ESSUIE_2) { e.buee = 0.30f; e.cote = 1; }          // le 2e passage enlève les traces
  else if (ta > ESSUIE_1 + 750) e.buee = 0.30f;                   // 1er passage : il reste un voile
  else if (ta > ESSUIE_1) e.cote = -1;
  e.pente = tanf(e.angle);
  e.x = 233 - e.pente * 16;                                      // le pivot est en bas, au milieu
  return e;
}
inline void sceneEssuie(CoucheVec& c, float ta, const EtatEssuie& e) {
  if (!e.balai) return;
  float monte = 70 * (1 - sceneLisse((ta - ESSUIE_BUEE) / 350)) + 70 * sceneLisse((ta - ESSUIE_3) / 350);
  float s = sinf(e.angle), k = cosf(e.angle), px = 233, py = 450 + monte;
  c.capsule(px, py, 9, px + s * 150, py - k * 150, 6, { 60, 64, 76 });
  c.capsule(px + s * 90, py - k * 90, 9, px + s * 408, py - k * 408, 7, { 26, 28, 36 });
  c.capsule(px + s * 92 - 3, py - k * 92, 3, px + s * 404 - 3, py - k * 404, 2, { 130, 138, 156 });
  c.disque(px, py, 19, { 120, 126, 144 }); c.versLeBas({ 50, 54, 66 });
}
