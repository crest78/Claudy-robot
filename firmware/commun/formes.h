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
#include <string.h>

struct CoulVec { uint8_t r, v, b; };

static inline CoulVec coulVec(float r, float v, float b) {
  auto o = [](float a) { return (uint8_t)(a < 0 ? 0 : (a > 255 ? 255 : a)); };
  return { o(r), o(v), o(b) };
}
static inline CoulVec melangeVec(CoulVec a, CoulVec b, float k) {
  return coulVec(a.r + (b.r - a.r) * k, a.v + (b.v - a.v) * k, a.b + (b.b - a.b) * k);
}

// Racine carrée rapide (erreur < 0,001 %) : sqrtf est un appel lent sur l'ESP32
static inline float racine(float x) {
  if (x <= 1e-9f) return 0;
  union { float f; uint32_t i; } u = { x };
  u.i = 0x5F375A86u - (u.i >> 1);
  float y = u.f, h = 0.5f * x;
  y = y * (1.5f - h * y * y);
  y = y * (1.5f - h * y * y);
  return x * y;
}

// Un trait arrondi vu ligne par ligne : quel morceau de la ligne couvre-t-il ?
// Évite de tester un par un tous les points du rectangle qui l'entoure.
struct PorteeCapsule {
  float bx, by, l2, lg, il2, ix, iy;
  PorteeCapsule() {}
  PorteeCapsule(float bx_, float by_) : PorteeCapsule(bx_, by_, racine(bx_ * bx_ + by_ * by_)) {}
  PorteeCapsule(float bx_, float by_, float longueur) : bx(bx_), by(by_) {       // (0, 0) -> (bx, by)
    lg = longueur; l2 = lg * lg; il2 = l2 > 1e-6f ? 1 / l2 : 0;
    ix = fabsf(bx) > 1e-3f ? 1 / bx : 0; iy = fabsf(by) > 1e-3f ? 1 / by : 0;
  }
  // Morceau [a, b] de la ligne Y à moins de r du trait ; false : aucun
  __attribute__((noinline)) bool ligne(float Y, float r, float& a, float& b) const {
    a = 1e9f; b = -1e9f;
    if (r <= 0) return false;
    float h = r * r - Y * Y;
    if (h > 0) { h = racine(h); a = -h; b = h; }
    h = r * r - (Y - by) * (Y - by);
    if (h > 0) { h = racine(h); if (bx - h < a) a = bx - h; if (bx + h > b) b = bx + h; }
    if (l2 < 1e-6f) return a <= b;
    float p0 = -1e9f, p1 = 1e9f, u, v;                           // le corps, entre les deux bouts
    if (iy != 0) { u = (Y * bx - r * lg) * iy; v = (Y * bx + r * lg) * iy; if (u > v) { float t = u; u = v; v = t; } p0 = u; p1 = v; }
    else if (fabsf(Y) > r) return a <= b;
    if (ix != 0) { u = -Y * by * ix; v = (l2 - Y * by) * ix; if (u > v) { float t = u; u = v; v = t; } if (u > p0) p0 = u; if (v < p1) p1 = v; }
    else if (Y * by < 0 || Y * by > l2) return a <= b;
    if (p0 <= p1) { if (p0 < a) a = p0; if (p1 > b) b = p1; }
    return a <= b;
  }
};
static inline int entierHaut(float x) { int i = (int)x; return i < x ? i + 1 : i; }
static inline int entierBas(float x) { int i = (int)x; return i > x ? i - 1 : i; }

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

  // poser(x, r, v, b, k) : k = couverture 0..256. Si poser a aussi une fonction
  // plage(xa, xb, r, v, b), elle remplit d'un coup les morceaux opaques (bien plus rapide),
  // et voile(xa, xb, r, v, b, k) les morceaux transparents.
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
      switch (f.type) {                                 // une fonction par forme : toutes ensemble, le compilateur de l'ESP32 plante
        case CAPSULE: ligneCapsule(f, Y, xa, xb, c, plein, poser); break;
        case OVALE:   ligneOvale(f, Y, xa, xb, c, plein, poser); break;
        case BOITE:   ligneBoite(f, Y, xa, xb, c, plein, poser); break;
        case ANNEAU:  ligneAnneau(f, Y, xa, xb, c, plein, poser); break;
      }
    }
  }
  // Agrandit le rectangle [x0..x1] x [y0..y1] de toutes les formes, ou seulement de celles qui diffèrent d'avant
  void etendue(int& x0, int& y0, int& x1, int& y1) const { for (int i = 0; i < n; i++) f_[i].dans(x0, y0, x1, y1); }
  void differences(const CoucheVec& avant, int& x0, int& y0, int& x1, int& y1) const {
    for (int i = 0; i < n || i < avant.n; i++) {
      if (i < n && i < avant.n && !memcmp(&f_[i], &avant.f_[i], sizeof(Forme))) continue;
      if (i < n) f_[i].dans(x0, y0, x1, y1);
      if (i < avant.n) avant.f_[i].dans(x0, y0, x1, y1);
    }
  }
  // Une boîte opaque et droite cache-t-elle tout le morceau [a, b] de la ligne y ?
  bool cache(int y, float a, float b) const {
    for (int i = 0; i < n; i++) {
      const Forme& f = f_[i];
      if (f.type != BOITE || !f.droit || f.alpha < 256 || y < f.y0 || y > f.y1) continue;
      const float qy = fabsf(y - f.ay) - f.by, r = f.ra - 0.5f;
      if (qy > r) continue;
      const float l = f.bx + (qy <= 0 ? r : racine(r * r - qy * qy));
      if (a >= f.ax - l && b <= f.ax + l) return true;
    }
    return false;
  }
  bool touche(int y) const { for (int i = 0; i < n; i++) if (y >= f_[i].y0 && y <= f_[i].y1) return true; return false; }

private:
  template <class P> static auto remplir(const P& p, int a, int b, CoulVec c, int k, int) -> decltype(p.plage(a, b, 0, 0, 0)) {
    if (k >= 256) p.plage(a, b, c.r, c.v, c.b); else voiler(p, a, b, c, k, 0);
  }
  template <class P> static auto voiler(const P& p, int a, int b, CoulVec c, int k, int) -> decltype(p.voile(a, b, 0, 0, 0, 0)) { p.voile(a, b, c.r, c.v, c.b, k); }
  template <class P> static void voiler(const P& p, int a, int b, CoulVec c, int k, long) { for (; a <= b; a++) p(a, c.r, c.v, c.b, k); }
  template <class P> static void remplir(const P& p, int a, int b, CoulVec c, int k, long) {
    for (; a <= b; a++) p(a, c.r, c.v, c.b, k);
  }
  enum Type : uint8_t { CAPSULE, OVALE, BOITE, ANNEAU };
  struct Forme {
    Type type; bool droit; uint16_t alpha;
    CoulVec c0, c1;
    int16_t x0, y0, x1, y1;
    float ax, ay, bx, by, ra, rb, ca, sa, inv;
    void dans(int& a, int& b, int& c, int& d) const { if (x0 < a) a = x0; if (y0 < b) b = y0; if (x1 > c) c = x1; if (y1 > d) d = y1; }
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
  // Resserre xa..xb aux points entiers de [a, b]
  static inline void borner(float a, float b, int& xa, int& xb) {
    if (a > xa) xa = entierHaut(a);
    if (b < xb) xb = entierBas(b);
  }
  static int16_t borne(float a) { return (int16_t)(a < -3000 ? -3000 : (a > 3000 ? 3000 : a)); }
  static void bornes(Forme* f, float x0, float y0, float x1, float y1) {
    f->x0 = borne(floorf(x0)); f->y0 = borne(floorf(y0)); f->x1 = borne(ceilf(x1)); f->y1 = borne(ceilf(y1));
  }
  // Les deux morceaux pleins (g, h) d'un anneau sur la ligne Y ; à part aussi à cause du compilateur
  static __attribute__((noinline)) void pleinAnneau(const Forme& f, float Y, int xa, int xb, int& g0, int& g1, int& h0, int& h1) {
    g0 = h0 = 1; g1 = h1 = 0;
    const float pe = f.ra + f.rb - 0.5f, pi = f.ra - f.rb + 0.5f;
    if (pe <= pi || pe <= 0 || pe * pe <= Y * Y) return;
    const float de = racine(pe * pe - Y * Y), di = pi > 0 && pi * pi > Y * Y ? racine(pi * pi - Y * Y) : -1;
    g0 = xa; g1 = xb;
    if (di < 0) { borner(f.ax - de, f.ax + de, g0, g1); return; }
    h0 = xa; h1 = xb;
    borner(f.ax - de, f.ax - di, g0, g1); borner(f.ax + di, f.ax + de, h0, h1);
    if (h0 <= g1) h0 = g1 + 1;
  }
  // dist : distance signée au bord (négative dedans)
  template <class P> static inline void bord(const P& poser, int x, CoulVec c, int plein, float dist) {
    if (dist >= 0.5f) return;
    poser(x, c.r, c.v, c.b, dist <= -0.5f ? plein : (int)(plein * (0.5f - dist)));
  }
  template <class P> static __attribute__((noinline)) void ligneCapsule(const Forme& f, float Y, int xa, int xb, CoulVec c, int plein, const P& poser) {
    float a, b;
    if (!porteeEffilee(f, Y, 0.5f, a, b)) return;
    borner(f.ax + a, f.ax + b, xa, xb);
    int p0 = 1, p1 = 0;                              // le milieu de la ligne est plein
    if (porteeEffilee(f, Y, -0.5f, a, b)) { p0 = xa; p1 = xb; borner(f.ax + a, f.ax + b, p0, p1); }
    for (int x = xa; x <= xb; x++) {
      if (x == p0 && p0 <= p1) { remplir(poser, p0, p1, c, plein, 0); x = p1 + 1; if (x > xb) break; }
      bord(poser, x, c, plein, distCapsule(f, x - f.ax, Y));
    }
  }
  template <class P> static __attribute__((noinline)) void ligneOvale(const Forme& f, float Y, int xa, int xb, CoulVec c, int plein, const P& poser) {
    // q(X) = A.X² + 2.B.X + C : 1 sur le bord ; d'où le morceau de ligne touché, et sa partie pleine
    float ia = 1 / f.bx, ib = 1 / f.by, ux = f.ca * ia, uy = f.sa * ia, vx = -f.sa * ib, vy = f.ca * ib;
    float A = ux * ux + vx * vx, B = (ux * uy + vx * vy) * Y, C = (uy * uy + vy * vy) * Y * Y, iA = 1 / A;
    float m = 1 + 1.0f * (ia > ib ? ia : ib), dedans = 1 - 1.5f * (ia > ib ? ia : ib);
    const bool rond = f.bx == f.by;
    if (rond) { m = 1 + 0.5f * ia; dedans = 1 - 0.5f * ia; }
    float D = B * B - A * (C - m * m);
    if (D <= 0) return;
    D = racine(D); borner(f.ax + (-B - D) * iA, f.ax + (-B + D) * iA, xa, xb);
    int p0 = 1, p1 = 0;
    if (dedans > 0) {
      D = B * B - A * (C - dedans * dedans);
      if (D > 0) { D = racine(D); p0 = xa; p1 = xb; borner(f.ax + (-B - D) * iA, f.ax + (-B + D) * iA, p0, p1); }
    }
    for (int x = xa; x <= xb; x++) {
      if (x == p0 && p0 <= p1) { remplir(poser, p0, p1, c, plein, 0); x = p1 + 1; if (x > xb) break; }
      float X = x - f.ax;
      if (rond) { bord(poser, x, c, plein, racine(X * X + Y * Y) - f.bx); continue; }
      float nx = X * ux + Y * uy, ny = X * vx + Y * vy;
      bord(poser, x, c, plein, distOvale(nx, ny, ia, ib, nx * nx + ny * ny));
    }
  }
  // Boîte penchée : le morceau [a, b] de la ligne Y où la distance au bord est sous e. Elle est faite
  // d'une croix (deux rectangles) et de quatre disques aux coins ; arrondie partout, le morceau est d'un seul tenant.
  static __attribute__((noinline)) bool porteeBoite(const Forme& f, float Y, float e, float& a, float& b) {
    const float r = f.ra + e, sy = f.sa * Y, cy = f.ca * Y;       // lx = X.ca + sy, ly = -X.sa + cy
    a = 1e9f; b = -1e9f;
    if (r <= 0) return false;
    for (int i = 0; i < 2; i++) {
      const float mx = f.bx + (i ? 0 : r), my = f.by + (i ? r : 0);
      float p = -1e6f, q = 1e6f;
      couper(f.ca, mx + sy, p, q); couper(-f.ca, mx - sy, p, q);
      couper(-f.sa, my + cy, p, q); couper(f.sa, my - cy, p, q);
      if (p <= q) { if (p < a) a = p; if (q > b) b = q; }
    }
    for (int i = 0; i < 4; i++) {
      const float lx = i & 1 ? f.bx : -f.bx, ly = i & 2 ? f.by : -f.by, y = Y - (lx * f.sa + ly * f.ca);
      if (r * r <= y * y) continue;
      const float x = lx * f.ca - ly * f.sa, h = racine(r * r - y * y);
      if (x - h < a) a = x - h; if (x + h > b) b = x + h;
    }
    return a <= b;
  }
  template <class P> static __attribute__((noinline)) void ligneBoite(const Forme& f, float Y, int xa, int xb, CoulVec c, int plein, const P& poser) {
    int p0 = 1, p1 = 0;
    if (f.droit) {                                 // le milieu de la ligne est plein
      float qy = fabsf(Y) - f.by, l = -1;
      if (qy <= 0) l = f.bx + f.ra - 0.5f; else if (qy <= f.ra - 0.5f) l = f.bx;
      if (l > 0) { p0 = xa; p1 = xb; borner(f.ax - l, f.ax + l, p0, p1); }
    } else {
      float a, b;
      if (!porteeBoite(f, Y, 0.5f, a, b)) return;
      borner(f.ax + a, f.ax + b, xa, xb);
      if (porteeBoite(f, Y, -0.5f, a, b)) { p0 = xa; p1 = xb; borner(f.ax + a, f.ax + b, p0, p1); }
    }
    for (int x = xa; x <= xb; x++) {
      if (x == p0 && p0 <= p1) { remplir(poser, p0, p1, c, plein, 0); x = p1 + 1; if (x > xb) break; }
      float X = x - f.ax, lx = X, ly = Y;
      if (!f.droit) { lx = X * f.ca + Y * f.sa; ly = -X * f.sa + Y * f.ca; }
      float qx = fabsf(lx) - f.bx, qy = fabsf(ly) - f.by, d;
      if (qx <= 0 && qy <= 0) d = (qx > qy ? qx : qy) - f.ra;
      else if (qx <= 0) d = qy - f.ra;
      else if (qy <= 0) d = qx - f.ra;
      else d = racine(qx * qx + qy * qy) - f.ra;
      bord(poser, x, c, plein, d);
    }
  }
  template <class P> static __attribute__((noinline)) void ligneAnneau(const Forme& f, float Y, int xa, int xb, CoulVec c, int plein, const P& poser) {
    float re = f.ra + f.rb + 0.5f, ri = f.ra - f.rb - 0.5f;
    float re2 = re * re, ri2 = ri > 0 ? ri * ri : -1;
    int s0 = 1, s1 = 0;                            // le trou : on le saute
    if (ri2 > Y * Y) { float d = racine(ri2 - Y * Y) - 1; s0 = (int)ceilf(f.ax - d); s1 = (int)floorf(f.ax + d); }
    // l'épaisseur du trait est pleine : un morceau de chaque côté du trou, ou un seul au-dessus et en dessous
    int g0, g1, h0, h1;
    pleinAnneau(f, Y, xa, xb, g0, g1, h0, h1);
    for (int x = xa; x <= xb; x++) {
      if (x == g0 && g0 <= g1) { remplir(poser, g0, g1, c, plein, 0); x = g1; continue; }
      if (x == h0 && h0 <= h1) { remplir(poser, h0, h1, c, plein, 0); x = h1; continue; }
      if (x >= s0 && x <= s1) { x = s1; continue; }
      float X = x - f.ax, d2 = X * X + Y * Y;
      if (d2 >= re2 || d2 <= ri2) continue;
      bord(poser, x, c, plein, fabsf(racine(d2) - f.ra) - f.rb);
    }
  }
  // Garde de [a, b] les X où p.X + q >= 0
  static inline void couper(float p, float q, float& a, float& b) {
    if (fabsf(p) < 1e-5f) { if (q < 0) b = a - 1; return; }
    float x = -q / p;
    if (p > 0) { if (x > a) a = x; } else if (x < b) b = x;
  }
  // Morceau [a, b] de la ligne Y où la distance au bord du trait est sous e (X compté depuis le point a).
  // e > 0 : tout ce qui est touché ; e < 0 : seulement ce qui est plein d'un seul tenant.
  static __attribute__((noinline)) bool porteeEffilee(const Forme& f, float Y, float e, float& a, float& b) {
    const float ra = f.ra + e, rb = f.rb + e, ux = f.bx * f.inv, uy = Y * f.by * f.inv;     // avancée le long du trait : ux.X + uy
    a = 1e9f; b = -1e9f;
    if (f.inv > 0) {                                       // le corps, entre les deux bouts
      const float il = racine(f.inv), sx = f.by * il, sy = -Y * f.bx * il, d = f.rb - f.ra;
      float p = -1e6f, q = 1e6f;
      couper(ux, uy, p, q); couper(-ux, 1 - uy, p, q);
      if (p <= q) { couper(d * ux - sx, ra + d * uy - sy, p, q); couper(d * ux + sx, ra + d * uy + sy, p, q); }
      if (p <= q) { a = p; b = q; }
    }
    for (int i = 0; i < (f.inv > 0 ? 2 : 1); i++) {        // puis chaque bout, un demi-disque (longueur nulle : un disque)
      const float r = i ? rb : ra, y = i ? Y - f.by : Y, cx = i ? f.bx : 0;
      if (r <= 0 || r * r <= y * y) continue;
      const float h = racine(r * r - y * y);
      float p = cx - h, q = cx + h;
      if (f.inv > 0) { if (i) couper(ux, uy - 1, p, q); else couper(-ux, -uy, p, q); }
      if (p > q) continue;
      if (a > b || e > 0 || (p <= b + 0.01f && q >= a - 0.01f)) { if (p < a) a = p; if (q > b) b = q; }
      else if (q - p > b - a) { a = p; b = q; }
    }
    return a <= b;
  }
  // Distance au bord d'un trait effilé (à part : dans ligne(), le compilateur de l'ESP32 plante)
  static __attribute__((noinline)) float distCapsule(const Forme& f, float X, float Y) {
    float t = (X * f.bx + Y * f.by) * f.inv;
    t = t < 0 ? 0 : (t > 1 ? 1 : t);
    float ex = X - f.bx * t, ey = Y - f.by * t;
    return racine(ex * ex + ey * ey) - (f.ra + (f.rb - f.ra) * t);
  }
  // Distance (approchée) au bord d'un ovale, exacte près du bord
  static float distOvale(float nx, float ny, float ia, float ib, float q) {
    if (q < 1e-6f) return -1;
    float gx = nx * ia, gy = ny * ib, s = racine(q);
    float g = racine(gx * gx + gy * gy);
    return g > 1e-6f ? s * (s - 1) / g : -1;
  }
};
