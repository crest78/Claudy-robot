// Test PC de l'écolage (aucune carte) :
//   g++ -std=c++17 -O2 -Wall -o /tmp/te test/test_ecolage.cpp && /tmp/te
#include "../src/ecolage.h"
#include "../src/pisteur.h"
#include <cstdio>
#include <random>
using namespace ecolage;
int rates = 0;
void verifier(bool ok, const char* quoi) { printf("%s %s\n", ok ? "OK  " : "RATÉ", quoi); if (!ok) rates++; }

struct Monde {                                 // comme suiviTrame() du cerveau : écolage, puis suivi
  Ecolage e; pisteur::Pisteur p; uint32_t ms = 1000; std::mt19937 g{1};
  int regarde = 0, trames = 0;
  void trame(const float* x, const float* y, int n, int quand) {
    bool cache[3] = {}; pisteur::Point q[3]; int m = 0;
    e.points(x, y, n, ms, cache);
    for (int k = 0; k < n; k++) if (!cache[k]) q[m++] = {x[k], y[k]};
    p.trame(q, m, ms);
    for (int i = 0; i < pisteur::NP; i++) if (p.valable(i, ms) && ms - p.p[i].radarMs < 200) e.personne(p.p[i].id, p.p[i].x, p.p[i].y, quand, ms);
    trames++; regarde += p.suivie >= 0; ms += 100;
  }
  float br(float s) { return std::normal_distribution<float>(0, s)(g); }
  // meuble figé en (mx, my), et au besoin quelqu'un qui traverse de gauche à droite à 1,5 m en 4 s
  void passage(int quand, bool avecMeuble, float mx, float my) {
    for (int k = 0; k < 40; k++) { float x[3], y[3]; int n = 0; if (avecMeuble) { x[n] = mx; y[n++] = my; } x[n] = roundf(-1500 + 75 * k + br(25)); y[n++] = roundf(1500 + br(25)); trame(x, y, n, quand); }
  }
  void vide(int s, bool avecMeuble, float mx, float my) { for (int k = 0; k < s * 10; k++) trame(&mx, &my, avecMeuble ? 1 : 0, -1); }
};

int main() {
  const int MARDI18 = 2 * 24 + 18;
  { Monde w; w.e.allumer(true);
    for (int k = 0; k < 30; k++) { w.passage(MARDI18, true, 600, 1900); w.vide(30, true, 600, 1900); }
    int v = w.e.m.visites[2][18]; printf("     30 passages comptés %d fois, %d meuble(s)\n", v, w.e.meubles());
    verifier(v >= 28 && v <= 32, "chaque passage compte une fois, à la bonne heure");
    verifier(w.e.meubles() == 1 && w.e.meuble(carre(600, 1900)), "le meuble est reconnu, et lui seul");
    int c = carre(0, 1500); verifier(w.e.m.passe[c] >= 20 || w.e.m.passe[c - NX] >= 10, "le chemin des passages est marqué");
    // la même vie, une fois le meuble appris : quelqu'un devant le meuble est toujours suivi
    w.regarde = w.trames = 0; w.passage(MARDI18, true, 600, 1900);
    verifier(w.regarde > 25, "quelqu'un qui passe est toujours vu, meuble appris");
  }
  { Monde w; w.e.allumer(true);                // quelqu'un assis 40 min : il bouge un peu 1 s sur 4, sinon figé
    float x = 200, y = 1300; for (int k = 0; k < 24000; k++) { if (k % 40 < 10) { x = roundf(200 + w.br(15)); y = roundf(1300 + w.br(15)); } w.trame(&x, &y, 1, MARDI18); }
    printf("     assis 40 min : fixe %d, vivant %d\n", w.e.m.fixe[carre(200, 1300)], w.e.m.vif[carre(200, 1300)]);
    verifier(w.e.meubles() == 0, "quelqu'un assis 40 min n'est pas pris pour un meuble"); }
  { Monde w; w.e.allumer(true); w.vide(900, true, 600, 1900); verifier(w.e.meubles() == 1, "meuble seul, 15 min : appris");
    w.e.visage(600, 1900); verifier(w.e.meubles() == 0, "un visage vu là : plus un meuble"); }
  { Monde w; w.e.allumer(true); w.vide(900, true, 600, 1900); bool c[3]; float x = 600, y = 1900;
    w.e.points(&x, &y, 1, w.ms, c); verifier(c[0], "meuble appris : caché au suivi");
    w.e.allumer(false); w.ms += 100; w.e.points(&x, &y, 1, w.ms, c); verifier(!c[0], "juste après un arrêt : il attend 5 s avant de cacher");
    for (int k = 0; k < 60; k++) { w.ms += 100; w.e.points(&x, &y, 1, w.ms, c); } verifier(c[0], "écolage fini : ce qui est appris sert toujours");
    int f = w.e.m.fixe[carre(600, 1900)]; w.vide(300, true, 600, 1900); verifier(w.e.m.fixe[carre(600, 1900)] == f, "écolage fini : il n'apprend plus");
    w.e.bouge(); w.vide(20, true, 600, 1900); w.e.points(&x, &y, 1, w.ms, c); verifier(!c[0], "Claudy a changé de place : l'ancien plan ne cache plus rien");
    w.e.allumer(true); verifier(w.e.meubles() == 0 && w.e.apprend(), "relancer l'écolage ailleurs : plan neuf"); }
  { Ecolage e; bool c[3]; float x = 5, y = 900; for (int k = 0; k < 9000; k++) e.points(&x, &y, 1, 1000 + 100 * k, c); verifier(!e.utile() && !e.change, "jamais allumé : rien n'est noté"); }
  printf("mémoire : %d octets\n", (int)sizeof(Memoire));
  return rates;
}
