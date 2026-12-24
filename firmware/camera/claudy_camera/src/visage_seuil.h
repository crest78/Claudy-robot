// =====================================================================
//  visage_seuil.h — quelle note faut-il pour croire à un visage (24 déc.)
//
//  Mesuré le 24 déc., matt assis en face : 6 images retenues sur 48. Ses visages acceptés
//  avaient 3,1 à 3,8, et beaucoup d'images voisines 2,2 à 2,9, juste sous le seuil de 3.
//  Un NOUVEAU visage doit donc toujours atteindre 3 (rien au-dessus sans visage). Mais là où
//  un visage vient d'être vu, à la même taille, 2,2 suffit, pendant 15 s au plus après la
//  dernière vraie note de 3 : un bout de mur ne peut pas garder la place indéfiniment.
//
//  Aucune dépendance Arduino : testé sur PC par ../test/test_visage_seuil.cpp.
// =====================================================================
#pragma once
#include <math.h>
#include <stdint.h>

const float VISAGE_NOTE = 3;             // nouveau visage (rien au-dessus sans visage : essais PC et 900 images sur Claudy)
const float VISAGE_NOTE_SUITE = 2.2f;    // visage déjà vu là
const uint32_t VISAGE_SUITE_MS = 15000;  // depuis la dernière note de 3
const float VISAGE_PLACE = 0.6f;         // même place : écart du centre, en part de la largeur du visage
const float VISAGE_TAILLE = 1.35f;       // même taille : rapport au plus

class SeuilVisage {
 public:
  // cx, cy, l = centre et côté du carré (pixels), note de pico, ms = heure de l'image
  bool garder(float cx, float cy, float l, float note, uint32_t ms) {
    int b = -1;
    for (int k = 0; k < N; k++) if (v[k].pris) {
      if (ms - v[k].sureMs > VISAGE_SUITE_MS) { v[k].pris = false; continue; }
      if (hypotf(cx - v[k].x, cy - v[k].y) < VISAGE_PLACE * v[k].l && l < v[k].l * VISAGE_TAILLE && l * VISAGE_TAILLE > v[k].l) b = k;
    }
    if (note < (b >= 0 ? VISAGE_NOTE_SUITE : VISAGE_NOTE)) return false;
    if (b < 0) {                         // nouveau : une place libre, sinon la plus ancienne
      b = 0;
      for (int k = 1; k < N && v[b].pris; k++) if (!v[k].pris || ms - v[k].sureMs > ms - v[b].sureMs) b = k;
    }
    v[b].pris = true; v[b].x = cx; v[b].y = cy; v[b].l = l;
    if (note >= VISAGE_NOTE) v[b].sureMs = ms;
    return true;
  }
  void oublier() { for (auto& q : v) q.pris = false; }
 private:
  static const int N = 4;
  struct Vu { bool pris = false; float x = 0, y = 0, l = 0; uint32_t sureMs = 0; } v[N];
};
