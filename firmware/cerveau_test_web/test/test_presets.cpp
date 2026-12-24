// Essai sur PC du rangement des presets (presets.h) : anciens presets de la carte relus, angles au-delà de -127° gardés.
//   cd firmware/cerveau_test_web && g++ -std=c++17 test/test_presets.cpp -o /tmp/tp && /tmp/tp
#include <cassert>
#include <cstdio>
const int N_PRESETS = 8, N_POSES = 8;
#include "../presets.h"
int main() {
  static PresetsV1 v; memset(&v, 0, sizeof v); v.version = PRESETS_VERSION_V1;
  strcpy(v.p[5].nom, "Bravo"); v.p[5].n = 2;
  for (auto& q : v.p) for (auto& l : q.a) for (auto& a : l) a = RIEN_V1;
  v.p[5].a[0][2] = -110; v.p[5].a[1][3] = 36; v.p[5].a[1][0] = 0;
  static Presets r;
  assert(lirePresets((const uint8_t*)&v, sizeof v, r));
  assert(r.version == PRESETS_VERSION && !strcmp(r.p[5].nom, "Bravo") && r.p[5].n == 2 && r.p[0].n == 0);
  assert(r.p[5].a[0][2] == -110 && r.p[5].a[0][0] == RIEN && r.p[5].a[1][3] == 36 && r.p[5].a[1][0] == 0);
  r.p[5].a[0][2] = -144; r.p[5].a[0][3] = -128; r.p[6].n = 99;
  static Presets s;
  assert(lirePresets((const uint8_t*)&r, sizeof r, s));
  assert(s.p[5].a[0][2] == -144 && s.p[5].a[0][3] == -128 && s.p[6].n == N_POSES);
  assert(!lirePresets((const uint8_t*)&r, sizeof r - 1, s) && !lirePresets((const uint8_t*)&r, 0, s));
  r.version = 7; assert(!lirePresets((const uint8_t*)&r, sizeof r, s));
  puts("presets : tout est bon");
}
