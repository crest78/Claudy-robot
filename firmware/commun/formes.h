// =====================================================================
//  formes.h — des formes lisses (traits effilés, ovales, boîtes arrondies,
//  anneaux) posées sur une image, dans l'ordre où on les ajoute
//
//  Sert aux accessoires (lunettes, cils, tétine...) et aux scènes des
//  animations (dés, bulle de chewing-gum, boule à neige...), sur les yeux
//  comme sur la bouche. Les bords sont calculés à la fraction de pixel près
//  (pas d'escaliers), et l'intérieur se remplit vite, sans calcul par point.
//
//  Utilisation : vider(), puis capsule()/ovale()/boite()/anneau(), puis
//  ligne(y, ...) pour chaque ligne de l'image. ligne() ne modifie rien :
//  les deux cœurs peuvent dessiner en même temps.
//
//  Aucune dépendance Arduino (sert aussi aux aperçus sur PC).
// =====================================================================
#pragma once
#include <stdint.h>
#include <math.h>

struct CoulVec { uint8_t r, v, b; };

static inline CoulVec coulVec(float r, float v, float b) {
  auto o = [](float a) { return (uint8_t)(a < 0 ? 0 : (a > 255 ? 255 : a)); };
  return { o(r), o(v), o(b) };
}
static inline CoulVec melangeVec(CoulVec a, CoulVec b, float k) {
  return coulVec(a.r + (b.r - a.r) * k, a.v + (b.v - a.v) * k, a.b + (b.b - a.b) * k);
}

class CoucheVec {
public:
  static const int MAX = 72;
  void vider() { n = 0; dx = dy = 0; }
  int nombre() const { return n; }
  void decaler(float x, float y) { dx = x; dy = y; }     // s'ajoute aux formes suivantes

  // Trait arrondi, de rayon ra (en a) à rb (en b)
  void capsule(float ax, float ay, float ra, float bx, float by, float rb, CoulVec c, float alpha = 1) {
    Forme* f = nouvelle(CAPSULE, c, alpha); if (!f) return;
    f->ax = ax + dx; f->ay = ay + dy; f->ra = ra; f->bx = bx - ax; f->by = by - ay; f->rb = rb;
    float l2 = f->bx * f->bx + f->by * f->by;
    f->inv = l2 > 1e-6f ? 1 / l2 : 0;
    float m = (ra > rb ? ra : rb) + 1;
    bornes(f, fminf(f->ax, f->ax + f->bx) - m, fminf(f->ay, f->ay + f->by) - m, fmaxf(f->ax, f->ax + f->bx) + m, fmaxf(f->ay, f->ay + f->by) + m);
  }
  void disque(float x, float y, float r, CoulVec c, float alpha = 1) { ovale(x, y, r, r, 0, c, alpha); }
  void ovale(float x, float y, float rx, float ry, float angle, CoulVec c, float alpha = 1) {
    if (rx < 0.3f || ry < 0.3f) return;
    Forme* f = nouvelle(OVALE, c, alpha); if (!f) return;
    f->ax = x + dx; f->ay = y + dy; f->bx = rx; f->by = ry;
    f->ca = cosf(angle); f->sa = sinf(angle); f->droit = angle == 0;
    float ex = f->droit ? rx : sqrtf(rx * rx * f->ca * f->ca + ry * ry * f->sa * f->sa);
    float ey = f->droit ? ry : sqrtf(rx * rx * f->sa * f->sa + ry * ry * f->ca * f->ca);
    bornes(f, f->ax - ex - 1, f->ay - ey - 1, f->ax + ex + 1, f->ay + ey + 1);
  }
  // Boîte aux coins arrondis : demi-largeur, demi-hauteur, rayon des coins
  void boite(float x, float y, float hw, float hh, float rayon, float angle, CoulVec c, float alpha = 1) {
    if (hw < 0.3f || hh < 0.3f) return;
    Forme* f = nouvelle(BOITE, c, alpha); if (!f) return;
    if (rayon > hw) rayon = hw;
    if (rayon > hh) rayon = hh;
    f->ax = x + dx; f->ay = y + dy; f->bx = hw - rayon; f->by = hh - rayon; f->ra = rayon;
    f->ca = cosf(angle); f->sa = sinf(angle); f->droit = angle == 0;
    float ex = fabsf(hw * f->ca) + fabsf(hh * f->sa), ey = fabsf(hw * f->sa) + fabsf(hh * f->ca);
    bornes(f, f->ax - ex - 1, f->ay - ey - 1, f->ax + ex + 1, f->ay + ey + 1);
  }
  void anneau(float x, float y, float r, float epaisseur, CoulVec c, float alpha = 1) {
    Forme* f = nouvelle(ANNEAU, c, alpha); if (!f) return;
    f->ax = x + dx; f->ay = y + dy; f->ra = r; f->rb = epaisseur * 0.5f;
    float m = r + f->rb + 1;
    bornes(f, f->ax - m, f->ay - m, f->ax + m, f->ay + m);
  }
  // La dernière forme passe de sa couleur (en haut) à celle-ci (en bas)
  void versLeBas(CoulVec c) { if (n) f_[n - 1].c1 = c; }

  // poser(x, r, v, b, k) : k = couverture 0..256
  template <class Poser> void ligne(int y, int largeur, Poser poser) const {
    for (int i = 0; i < n; i++) {
      const Forme& f = f_[i];
      if (y < f.y0 || y > f.y1) continue;
      int xa = f.x0 < 0 ? 0 : f.x0, xb = f.x1 > largeur - 1 ? largeur - 1 : f.x1;
      if (xa > xb) continue;
      CoulVec c = f.c0;
      if (f.c1.r != c.r || f.c1.v != c.v || f.c1.b != c.b) c = melangeVec(c, f.c1, (float)(y - f.y0) / (f.y1 - f.y0 + 1));
      const int plein = f.alpha;
      float Y = y - f.ay;
      auto bord = [&](int x, float dist) {              // dist : distance signée au bord (négative dedans)
        if (dist >= 0.5f) return;
        poser(x, c.r, c.v, c.b, dist <= -0.5f ? plein : (int)(plein * (0.5f - dist)));
      };
      switch (f.type) {
        case CAPSULE:
          for (int x = xa; x <= xb; x++) {
            float X = x - f.ax, t = (X * f.bx + Y * f.by) * f.inv;
            t = t < 0 ? 0 : (t > 1 ? 1 : t);
            float ex = X - f.bx * t, ey = Y - f.by * t, d2 = ex * ex + ey * ey, r = f.ra + (f.rb - f.ra) * t;
            if (d2 >= (r + 0.5f) * (r + 0.5f)) continue;
            if (r > 0.5f && d2 <= (r - 0.5f) * (r - 0.5f)) poser(x, c.r, c.v, c.b, plein);
            else bord(x, sqrtf(d2) - r);
          }
          break;
        case OVALE: {
          float ia = 1 / f.bx, ib = 1 / f.by;
          if (f.droit) {                                 // le milieu de la ligne est plein
            float ny = Y * ib, dedans = 1 - Y * Y / ((f.by - 1) * (f.by - 1));
            int p0 = 1, p1 = 0;
            if (f.bx > 3 && f.by > 3 && dedans > 0) {
              float d = (f.bx - 1.5f) * sqrtf(dedans);
              p0 = (int)ceilf(f.ax - d); p1 = (int)floorf(f.ax + d);
              if (p0 < xa) p0 = xa;
              if (p1 > xb) p1 = xb;
            }
            for (int x = xa; x <= xb; x++) {
              if (x == p0 && p0 <= p1) { for (; x <= p1; x++) poser(x, c.r, c.v, c.b, plein); if (x > xb) break; }
              float nx = (x - f.ax) * ia, q = nx * nx + ny * ny;
              bord(x, distOvale(nx, ny, ia, ib, q));
            }
          } else for (int x = xa; x <= xb; x++) {
            float X = x - f.ax, nx = (X * f.ca + Y * f.sa) * ia, ny = (-X * f.sa + Y * f.ca) * ib;
            bord(x, distOvale(nx, ny, ia, ib, nx * nx + ny * ny));
          }
          break;
        }
        case BOITE:
          for (int x = xa; x <= xb; x++) {
            float X = x - f.ax, lx = X, ly = Y;
            if (!f.droit) { lx = X * f.ca + Y * f.sa; ly = -X * f.sa + Y * f.ca; }
            float qx = fabsf(lx) - f.bx, qy = fabsf(ly) - f.by, d;
            if (qx <= 0 && qy <= 0) d = (qx > qy ? qx : qy) - f.ra;
            else if (qx <= 0) d = qy - f.ra;
            else if (qy <= 0) d = qx - f.ra;
            else d = sqrtf(qx * qx + qy * qy) - f.ra;
            bord(x, d);
          }
          break;
        case ANNEAU: {
          float re = f.ra + f.rb + 0.5f, ri = f.ra - f.rb - 0.5f;
          float re2 = re * re, ri2 = ri > 0 ? ri * ri : -1;
          int s0 = 1, s1 = 0;                            // le trou : on le saute
          if (ri2 > Y * Y) { float d = sqrtf(ri2 - Y * Y) - 1; s0 = (int)ceilf(f.ax - d); s1 = (int)floorf(f.ax + d); }
          for (int x = xa; x <= xb; x++) {
            if (x >= s0 && x <= s1) { x = s1; continue; }
            float X = x - f.ax, d2 = X * X + Y * Y;
            if (d2 >= re2 || d2 <= ri2) continue;
            bord(x, fabsf(sqrtf(d2) - f.ra) - f.rb);
          }
          break;
        }
      }
    }
  }
  bool touche(int y) const { for (int i = 0; i < n; i++) if (y >= f_[i].y0 && y <= f_[i].y1) return true; return false; }

private:
  enum Type : uint8_t { CAPSULE, OVALE, BOITE, ANNEAU };
  struct Forme {
    Type type; bool droit; uint16_t alpha;
    CoulVec c0, c1;
    int16_t x0, y0, x1, y1;
    float ax, ay, bx, by, ra, rb, ca, sa, inv;
  };
  Forme f_[MAX];
  int n = 0;
  float dx = 0, dy = 0;

  Forme* nouvelle(Type t, CoulVec c, float alpha) {
    if (n >= MAX || alpha <= 0.01f) return nullptr;
    Forme* f = &f_[n++];
    f->type = t; f->c0 = f->c1 = c; f->alpha = (uint16_t)((alpha > 1 ? 1 : alpha) * 256); f->droit = false;
    return f;
  }
  static int16_t borne(float a) { return (int16_t)(a < -3000 ? -3000 : (a > 3000 ? 3000 : a)); }
  static void bornes(Forme* f, float x0, float y0, float x1, float y1) {
    f->x0 = borne(floorf(x0)); f->y0 = borne(floorf(y0)); f->x1 = borne(ceilf(x1)); f->y1 = borne(ceilf(y1));
  }
  // Distance (approchée) au bord d'un ovale, exacte près du bord
  static float distOvale(float nx, float ny, float ia, float ib, float q) {
    if (q < 1e-6f) return -1;
    float gx = nx * ia, gy = ny * ib, s = sqrtf(q);
    float g = sqrtf(gx * gx + gy * gy);
    return g > 1e-6f ? s * (s - 1) / g : -1;
  }
};
