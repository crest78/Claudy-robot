// =====================================================================
//  Claudy : les presets (poses enregistrées) et leur rangement dans la carte
//
//  24 déc. : angles sur 16 bits. Depuis que matt règle ses butées, un bras va jusqu'à -144°, et les angles
//  étaient coupés à -127° : la pose rejouée n'était pas celle enregistrée. Les presets déjà dans la carte
//  sont relus et convertis.
//  Aucune dépendance Arduino : essayé sur PC (test/test_presets.cpp).
// =====================================================================
#pragma once
#include <stdint.h>
#include <string.h>

const int16_t RIEN = -1000;           // ce moteur ne bouge pas
struct Preset { char nom[16]; uint8_t n; int16_t a[N_POSES][4]; };
struct Presets { uint32_t version; Preset p[N_PRESETS]; };
const uint32_t PRESETS_VERSION = 0xC1A0E002;

const int8_t RIEN_V1 = -128;
struct PresetV1 { char nom[16]; uint8_t n; int8_t a[N_POSES][4]; };
struct PresetsV1 { uint32_t version; PresetV1 p[N_PRESETS]; };
const uint32_t PRESETS_VERSION_V1 = 0xC1A0E001;

inline bool lirePresets(const uint8_t* d, size_t taille, Presets& r) {
  uint32_t version;
  if (taille < sizeof version) return false;
  memcpy(&version, d, sizeof version);
  if (version == PRESETS_VERSION && taille == sizeof(Presets)) memcpy(&r, d, sizeof r);
  else if (version == PRESETS_VERSION_V1 && taille == sizeof(PresetsV1)) {
    static PresetsV1 v;
    memcpy(&v, d, sizeof v);
    r.version = PRESETS_VERSION;
    for (int k = 0; k < N_PRESETS; k++) {
      memcpy(r.p[k].nom, v.p[k].nom, sizeof r.p[k].nom);
      r.p[k].n = v.p[k].n;
      for (int j = 0; j < N_POSES; j++) for (int i = 0; i < 4; i++) r.p[k].a[j][i] = v.p[k].a[j][i] == RIEN_V1 ? RIEN : v.p[k].a[j][i];
    }
  } else return false;
  for (int k = 0; k < N_PRESETS; k++) { r.p[k].nom[15] = 0; if (r.p[k].n > N_POSES) r.p[k].n = N_POSES; }
  return true;
}
