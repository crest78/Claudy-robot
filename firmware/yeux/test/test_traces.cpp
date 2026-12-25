// Rien ne doit rester à l'écran quand on change de visage. On rejoue ici, sur PC, le VRAI code d'affichage de
// main.cpp (bandes, image en mémoire, rectangle envoyé) et on compare l'écran, qui garde ce qu'on ne lui
// renvoie pas, avec la même image dessinée en entier.
// Depuis firmware/yeux/test :
//   (sed -n '/^static const int PAS_IMAGE/,/^uint16_t\* image /p' ../src/main.cpp; sed -n '/^struct Fenetre/,/^Fenetre fenetres/p' ../src/main.cpp;
//    sed -n '/^uint8_t rotationDessin/,/^\/\/ Tâche du cœur 0/p' ../src/main.cpp; sed -n '/^void preparerRectangle/,/^}/p' ../src/main.cpp) > /tmp/affichage.inc
//   g++ -std=c++17 -O2 -w -I/tmp -I../src -I../../commun test_traces.cpp -o /tmp/test_traces && /tmp/test_traces
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
using std::min; using std::max;
#include "animations.h"
static const int LIGNES_BANDE = 16, NB_BANDES = (ECRAN_TAILLE + LIGNES_BANDE - 1) / LIGNES_BANDE;
static DessinOeil dessin, entier;
static bool jeuAffiche = false, toutRedessiner = false;
static struct { void bande(uint16_t*, int, int) {} } jeu;
uint16_t* tamponDessin[2];
#include "affichage.inc"

static uint16_t ecran[466 * 466], attendu[466 * 466];
static Animateur anime;

static void afficher(const ImageOeil& im, int rot) {
  if (rotationDessin != rot || !image) {
    rotationDessin = rot; image = memoireImage + (rot == 1 ? 14 : 0);
    memset(memoireImage, 0, TAILLE_IMAGE); toutRedessiner = true; dessin.toutRefaire();
    for (int i = 0; i < NB_BANDES; i++) { bandeX0[i] = ECRAN_TAILLE; bandeX1[i] = -1; }
  }
  dessin.preparer(im);
  prochaineBande = 0; dessinerBandes(0);
  prochaineBande = NB_BANDES; dessinerBandes(1);                 // l'autre cœur, arrivé trop tard : rien à faire
  preparerRectangle();
  for (int n = 0; n < nbBandesEnvoi; n++) {
    preparerEnvoi(n, 0);
    const Fenetre f = fenetres[0];
    for (int r = 0; r < f.h; r++) memcpy(ecran + (f.y + r) * 466 + f.x, tamponDessin[0] + r * f.w, f.w * 2);
  }
}
static int differences(const ImageOeil& im, int rot, int& yMin, int& yMax) {
  const int N = 466; int k = 0; yMin = N; yMax = -1;
  entier.toutRefaire(); entier.preparer(im);
  for (int y = 0; y < N; y += 16) entier.bande(attendu + y * N, y, min(16, N - y));
  for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {
    const int X = rot == 1 ? N - 1 - y : rot == 3 ? y : x, Y = rot == 1 ? x : rot == 3 ? N - 1 - x : y;
    if (ecran[Y * N + X] != versEcran(attendu[y * N + x])) { k++; yMin = min(yMin, y); yMax = max(yMax, y); }
  }
  return k;
}

int main() {
  memoireImage = (uint16_t*)aligned_alloc(32, (TAILLE_IMAGE + 31) / 32 * 32);
  for (auto& b : tamponDessin) b = (uint16_t*)aligned_alloc(16, ECRAN_TAILLE * LIGNES_BANDE * 2);
  uint8_t* t = (uint8_t*)malloc(DessinOeil::TAILLE_TEXTURE); dessin.texture(t); entier.texture(t);
  srand(7);
  int T = 1000, images = 0, partielles = 0, fausses = 0;
  float gx = 0, gy = 0, cx = 0, cy = 0;
  // chaque style, puis retour à un visage normal : c'est là qu'une trace se voit
  for (int rot : {1, 3, 0}) for (int cote = 0; cote < 2; cote++) for (int s = 0; s < 2 * NB_STYLES; s++) {
    const int style = s & 1 ? 2 : s / 2;
    const int nb = s & 1 ? 4 : 14, animA = !(s & 1) && s % 3 == 0 ? 3 : -1;
    for (int i = 0; i < nb; i++, images++) {
      T += 20 + rand() % 90;                                     // images irrégulières, comme sur la carte
      ImageOeil im; imageParDefaut(im);
      im.cote = cote; im.style = style; im.temps = T; im.forme = formePour(s / 2 % 7, cote);
      if (i % 5 == 0) { cx = rand() % 120 - 60; cy = rand() % 100 - 50; }
      gx += (cx - gx) * .5f; gy += (cy - gy) * .5f;
      im.regardX = gx; im.regardY = gy; im.respiration = sinf(T * .0016f) * 3;
      if (i % 9 > 6) im.fermeture = .7f;
      if (i == animA) anime.lancer(1 + rand() % (ANIM_NB - 1), T, 0, i);
      anime.appliquer(T, .033f, im, cote);
      afficher(im, rot);
      partielles += dessin.partielle();
      int y0, y1, k = differences(im, rot, y0, y1);
      if (k) {
        if (fausses++ < 6) printf("  trace : sens %d, oeil %d, style %d apres le %d, image %d : %d points, lignes %d a %d\n", rot, cote, style, s ? (s & 1 ? s / 2 : 2) : -1, i, k, y0, y1);
      }
    }
  }
  printf("%d images, %d partielles, %d avec une trace : %s\n", images, partielles, fausses, fausses ? "RATE" : "tout est bon");
  return fausses != 0;
}
