// g++ -std=c++17 -o /tmp/seuil test/test_visage_seuil.cpp && /tmp/seuil   (depuis claudy_camera/)
#include "../src/visage_seuil.h"
#include <cassert>
#include <cstdio>
int main() {
  { SeuilVisage s;                                        // jamais de vrai visage : 2,9 ne passe pas
    for (uint32_t t = 1000; t < 60000; t += 700) assert(!s.garder(160, 120, 45, 2.9f, t)); }
  { SeuilVisage s;                                        // vu une fois, puis notes faibles au même endroit
    assert(s.garder(160, 120, 45, 3.2f, 1000));
    assert(s.garder(168, 122, 48, 2.3f, 1700));
    assert(!s.garder(168, 122, 48, 2.1f, 2400));          // trop faible, même là
    assert(!s.garder(240, 122, 48, 2.9f, 2400));          // ailleurs dans l'image
    assert(!s.garder(168, 122, 90, 2.9f, 2400)); }        // pas la même taille
  { SeuilVisage s; uint32_t dernier = 0;                  // la personne part, un décor à 2,5 reste là
    s.garder(160, 120, 45, 3.5f, 1000);
    for (uint32_t t = 1700; t < 60000; t += 700) if (s.garder(160, 120, 45, 2.5f, t)) dernier = t;
    assert(dernier > 1000 && dernier <= 16000); }
  { SeuilVisage s;                                        // plusieurs visages, chacun sa place ; le 5e prend la plus ancienne
    for (int k = 0; k < 5; k++) assert(s.garder(40 + 60 * k, 120, 40, 3.1f, 1000 + k));
    assert(!s.garder(40, 120, 40, 2.5f, 1100));
    for (int k = 1; k < 5; k++) assert(s.garder(40 + 60 * k, 120, 40, 2.5f, 1100)); }
  { SeuilVisage s; s.garder(160, 120, 45, 3.5f, 1000); s.oublier(); assert(!s.garder(160, 120, 45, 2.9f, 1100)); }
  puts("TOUT EST BON");
}
