// Essai des jeux tactiles sur PC, sans aucune carte : des enfants simulés jouent des parties entières,
// avec des messages radio perdus, et on fabrique les images d'aperçu.
//   g++ -O2 -std=c++17 -I../commun test_jeux.cpp -o test_jeux && ./test_jeux            (règles)
//   ./test_jeux apercu dossier                                                          (images .ppm)
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include "jeux_regles.h"
#include "jeux_dessin.h"

static int erreurs = 0;
#define VERIFIER(c) do { if (!(c)) { printf("  RATÉ ligne %d : %s\n", __LINE__, #c); erreurs++; } } while (0)

struct Visage {                                  // les trois écrans et la radio
  JeuArbitre a; JeuEcran s[3];
  uint8_t touches[3] = {}; uint32_t t = 1000; int perte = 0; uint8_t suiviSon = 0; int sons = 0;
  Visage(int pertePct = 0) : perte(pertePct) {
    s[0].demarrer(0, 466, 466, 11); s[1].demarrer(1, 466, 466, 22); s[2].demarrer(2, 320, 170, 33);
    a.alea = 0x1234 + pertePct; diffuser(true);
  }
  void diffuser(bool force = false) {
    if (!a.envoyer && !force && t % 50) return;
    a.envoyer = false;
    if (a.e.sonSeq != suiviSon) { suiviSon = a.e.sonSeq; sons++; }
    s[0].recevoir(a.e, t);
    for (int i = 1; i < 3; i++) if (rand() % 100 >= perte) s[i].recevoir(a.e, t);
  }
  void pas(int ms = 10) {
    t += ms;
    for (int i = 0; i < 3; i++) a.present(i, t);
    if (a.e.ouvert && t % 100 == 0) for (int i = 0; i < 3; i++) if (!i || rand() % 100 >= perte) a.totalBulles(i, s[i].e.partie, s[i].points, t);
    a.tic(t); diffuser();
  }
  void toucher(int i) {                          // un appui : 3 envois, un seul doit compter
    s[i].poser(s[i].e.jeu ? 0 : 1, 0, t);
    if (i && perte && (rand() % 100 < perte) && (rand() % 100 < perte) && (rand() % 100 < perte)) return;
    a.toucher(i, s[i].e.evtSeq, t); diffuser();
  }
  void attendre(int ms) { for (int k = 0; k < ms; k += 10) pas(); }
};

static void attrape(int reaction, int perte, const char* nom) {
  Visage v(perte); v.a.ouvrirMenu(v.t); v.attendre(1000); v.toucher(1);
  VERIFIER(v.a.e.jeu == JEU_ATTRAPE && v.a.e.phase == PH_COMPTE);
  uint8_t seq = 0; uint32_t vuA = 0; int apparus = 0; uint32_t debut = v.t;
  while (v.a.e.phase != PH_FIN && v.t - debut < 90000) {
    v.pas();
    for (int i = 0; i < 3; i++) if ((v.s[i].e.evt == EV_SOURIS || v.s[i].e.evt == EV_CADEAU) && v.s[i].e.cible == i) {
      if (v.s[i].e.evtSeq != seq) { seq = v.s[i].e.evtSeq; vuA = v.t; apparus++; }
      if (v.t - vuA >= (uint32_t)reaction && v.t - vuA < (uint32_t)reaction + 10) v.toucher(i);
    }
  }
  printf("  souris, %s : %d points, %d apparitions, %.0f s\n", nom, v.a.e.score, apparus, (v.t - debut) / 1000.0);
  VERIFIER(v.a.e.phase == PH_FIN); VERIFIER(v.t - debut < 52000); VERIFIER(v.a.e.score > 5);
  if (v.a.e.score) VERIFIER(v.a.records[JEU_ATTRAPE] == v.a.e.score);
  v.attendre(500); v.toucher(0); VERIFIER(v.a.e.phase == PH_FIN);      // un appui de trop ne saute pas le score
  v.attendre(9000); VERIFIER(v.a.e.phase == PH_MENU && v.a.ouvert());
  v.attendre(26000); VERIFIER(!v.a.ouvert() && !v.s[1].e.ouvert && !v.s[2].e.ouvert);
}

static void couleurs(int faute, int perte) {      // faute : se trompe à la n-ième longueur
  Visage v(perte); v.a.ouvrirMenu(v.t); v.attendre(1000); v.toucher(0);
  VERIFIER(v.a.e.jeu == JEU_COULEURS);
  std::vector<int> suite; uint8_t vuSeq = 0; size_t k = 0; uint32_t debut = v.t, appui = 0;
  while (v.a.e.phase != PH_FIN && v.t - debut < 600000) {
    v.pas();
    const ClaudyJeuEtat& e = v.a.e;
    if (e.phase != PH_JOUE) continue;
    if (e.evt == EV_MONTRE && e.evtSeq != vuSeq) { if (!e.pas) suite.clear(); vuSeq = e.evtSeq; suite.push_back(e.cible); k = 0; }
    if ((e.evt == EV_ECOUTE || e.evt == EV_JUSTE) && k < suite.size() && v.t - appui > 400) {
      VERIFIER((int)suite.size() == e.longueur);
      appui = v.t; int c = suite[k];
      if ((int)suite.size() >= faute && k + 1 == suite.size()) c = (c + 1) % 3;
      v.toucher(c); k = v.a.e.pas; if (v.a.e.evt == EV_FAUX) k = 99;
    }
  }
  printf("  couleurs, faute à %d : suite de %d, %.0f s\n", faute, v.a.e.score, (v.t - debut) / 1000.0);
  VERIFIER(v.a.e.phase == PH_FIN); VERIFIER(v.a.e.score == (faute > 30 ? 30 : faute == 2 ? 0 : faute - 1));
}

static void bulles(int perte) {
  Visage v(perte); v.a.ouvrirMenu(v.t); v.attendre(1000); v.toucher(2);
  VERIFIER(v.a.e.jeu == JEU_BULLES && v.a.e.phase == PH_JOUE);
  for (int k = 0; k < 6000; k++) {
    v.pas(); if (k % 2) for (int i = 0; i < 3; i++) v.s[i].preparer(v.t, 0.02f);
    if (k % 40 == 0) { int i = k / 40 % 3; v.s[i].poser(rand() % (i == 2 ? 320 : 466), rand() % (i == 2 ? 170 : 466), v.t); v.s[i].lever(); }
  }
  v.attendre(1500);
  int total = v.s[0].points + v.s[1].points + v.s[2].points;
  printf("  ballons, %d %% de messages perdus : %d éclatés, l'arbitre en compte %d\n", perte, total, v.a.e.score);
  VERIFIER(total > 10 && total == v.a.e.score);
  v.attendre(26000); VERIFIER(v.a.e.phase == PH_FIN);
}

static void gestes() {
  Visage v;
  v.a.doigtsTenus(30, 0, v.t); VERIFIER(!v.a.ouvert());                  // un seul œil : rien
  v.a.doigtsTenus(11, 30, v.t); VERIFIER(!v.a.ouvert());
  v.a.doigtsTenus(12, 30, v.t); VERIFIER(v.a.ouvert());
  v.a.doigtsTenus(40, 40, v.t); VERIFIER(v.a.ouvert());                  // tant qu'il ne lâche pas, on ne referme pas
  v.a.doigtsTenus(0, 0, v.t); v.a.doigtsTenus(19, 25, v.t); VERIFIER(v.a.ouvert());
  v.a.doigtsTenus(20, 25, v.t); VERIFIER(!v.a.ouvert());
  v.a.lancer(JEU_ATTRAPE, v.t); v.attendre(200); v.a.fermer(v.t); v.diffuser(true);
  VERIFIER(!v.s[1].ouvert(v.t));
  // l'œil droit et la bouche éteints : la souris ne sort que sur l'œil gauche
  JeuArbitre a; a.lancer(JEU_ATTRAPE, 0);
  for (uint32_t t = 10; t < 40000; t += 10) { a.tic(t); if (a.e.evt == EV_SOURIS) VERIFIER(a.e.cible == ECR_OEIL_GAUCHE); }
  // plus de nouvelles de l'arbitre : l'écran revient au visage
  JeuEcran s; s.demarrer(1, 466, 466, 1); s.recevoir(a.e, 5000); VERIFIER(s.ouvert(6000)); VERIFIER(!s.ouvert(7100));
  // compteur de millisecondes qui repasse par zéro (49 jours)
  Visage w; w.t = 0xFFFFFF00u - 0xFFFFFF00u % 10; w.a.lancer(JEU_ATTRAPE, w.t); w.attendre(60000); VERIFIER(w.a.e.phase == PH_MENU || w.a.e.phase == PH_FIN);
}

static void image(Visage& v, const std::string& f) {
  // yeux et bouche côte à côte, comme vus de face : œil droit à gauche. La bouche est agrandie à la vraie échelle (12,8 / 7,4)
  const int G = 40, W = 466 * 2 + G, Hy = 466, Lb = 554, Hb = 294, Ht = Hy + 30 + Hb;
  std::vector<uint8_t> p(W * Ht * 3, 14);
  auto put = [&](int x, int y, uint16_t c) { uint8_t* q = &p[(y * W + x) * 3]; q[0] = (c >> 8 & 0xF8) | (c >> 13); q[1] = (c >> 3 & 0xFC) | (c >> 9 & 3); q[2] = (c << 3 & 0xF8) | (c >> 2 & 7); };
  std::vector<uint16_t> b(466 * 466);
  for (int i = 0; i < 2; i++) {
    for (int y = 0; y < 466; y += 16) v.s[i].bande(&b[y * 466], y, y + 16 > 466 ? 466 - y : 16);
    int x0 = i ? 0 : 466 + G;
    for (int y = 0; y < 466; y++) for (int x = 0; x < 466; x++) if (hypot(x - 232.5, y - 232.5) < 233) put(x0 + x, y, b[y * 466 + x]);
  }
  v.s[2].bande(b.data(), 0, 170);
  for (int y = 0; y < Hb; y++) for (int x = 0; x < Lb; x++) put((W - Lb) / 2 + x, Hy + 30 + y, b[(y * 170 / Hb) * 320 + x * 320 / Lb]);
  FILE* o = fopen(f.c_str(), "wb"); fprintf(o, "P6\n%d %d\n255\n", W, Ht); fwrite(p.data(), 1, p.size(), o); fclose(o);
}

static void apercu(const std::string& d) {
  auto prep = [](Visage& v) { for (auto& s : v.s) s.preparer(v.t, 0.02f); };
  auto vivre = [&](Visage& v, int ms) { for (int k = 0; k < ms; k += 20) { v.pas(20); prep(v); } };
  { Visage v; v.a.ouvrirMenu(v.t); vivre(v, 900); image(v, d + "/1_menu.ppm"); }
  { Visage v; v.a.lancer(JEU_ATTRAPE, v.t); vivre(v, 300); image(v, d + "/2_compte.ppm");
    int f = 0; bool lut[3] = {}, cad = false;
    for (int k = 0; k < 2100 && f < 5; k++) {
      vivre(v, 20); auto& e = v.a.e;
      if (e.evt == EV_SOURIS && e.evtMs > 500 && !lut[e.cible]) { lut[e.cible] = true; image(v, d + "/3_souris_" + char('0' + e.cible) + ".ppm"); f++; v.toucher(e.cible); vivre(v, 240); if (f == 1) image(v, d + "/4_attrape.ppm"); }
      else if (e.evt == EV_CADEAU && e.evtMs > 500 && !cad) { cad = true; image(v, d + "/5_cadeau.ppm"); }
      else if (e.evt == EV_SOURIS && e.evtMs > 700) { v.toucher(e.cible); }
    }
    while (v.a.e.phase != PH_FIN) vivre(v, 20);
    vivre(v, 1500); image(v, d + "/9_fin.ppm"); }
  { Visage v; v.a.lancer(JEU_COULEURS, v.t); bool vu[3] = {};
    for (int k = 0; k < 3000; k++) { vivre(v, 20); auto& e = v.a.e;
      if (e.evt == EV_MONTRE && e.evtMs > 200 && !vu[e.cible]) { vu[e.cible] = true; image(v, d + "/6_couleur_" + char('0' + e.cible) + ".ppm"); }
      if (e.evt == EV_ECOUTE && e.evtMs == 200) image(v, d + "/7_a_toi.ppm"); } }
  { Visage v; v.a.lancer(JEU_BULLES, v.t); vivre(v, 6500);
    for (int i = 0; i < 24; i++) { float x = 130 + i * 9; v.s[1].poser(130, 330, v.t - 1000); v.s[1].glisser(x, 330 - i * 5); v.t += 8; }
    prep(v); prep(v); image(v, d + "/8_ballons.ppm"); }
}

// Images qui se suivent (25 par seconde) : ./test_jeux film dossier
static void film(const std::string& d) {
  int k = 0;
  auto vivre = [&](Visage& v, int ms, int doigt = 0) {
    for (int m = 0; m < ms; m += 40) {
      v.pas(20); v.pas(20);
      const ClaudyJeuEtat& e = v.a.e;
      if (doigt == 1 && (e.evt == EV_SOURIS || e.evt == EV_CADEAU) && e.evtMs > 550) { v.s[e.cible].poser(e.cible == 2 ? 160 : 233, e.cible == 2 ? 100 : 260, v.t); v.a.toucher(e.cible, e.evtSeq, v.t); v.diffuser(true); }
      if (doigt == 3 && m % 480 == 0) { int i = m / 480 % 3; for (int q = 0; q < 40; q++) { int av = v.s[i].points; v.s[i].poser(rand() % (i == 2 ? 320 : 466), rand() % (i == 2 ? 170 : 466), v.t); if (v.s[i].points > av) break; } v.s[i].lever(); }
      for (auto& s : v.s) s.preparer(v.t, 0.04f);
      char f[16]; snprintf(f, sizeof f, "/%04d.ppm", k++); image(v, d + f);
    }
  };
  Visage v; v.a.ouvrirMenu(v.t); vivre(v, 2400);
  v.toucher(1); vivre(v, 10500, 1);
  v.a.lancer(JEU_COULEURS, v.t); vivre(v, 6500);
  v.a.lancer(JEU_BULLES, v.t); vivre(v, 9000, 3);
}

int main(int n, char** arg) {
  if (n > 2 && !strcmp(arg[1], "film")) { film(arg[2]); return 0; }
  if (n > 2) { apercu(arg[2]); return 0; }
  gestes();
  attrape(400, 0, "enfant rapide"); attrape(1100, 0, "petit"); attrape(2300, 0, "tout-petit"); attrape(700, 30, "30 % de messages perdus");
  couleurs(2, 0); couleurs(5, 0); couleurs(9, 30); couleurs(99, 0);
  bulles(0); bulles(30);
  printf(erreurs ? "%d ERREUR(S)\n" : "Tout est bon.\n", erreurs);
  return erreurs != 0;
}
