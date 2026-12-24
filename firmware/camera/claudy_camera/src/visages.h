// =====================================================================
//  visages.h — où sont les visages devant Claudy (22 déc.)
//
//  Le radar du torse donne bien la distance, mais il est flou en angle et oublie
//  quelqu'un qui ne bouge plus. La caméra, elle, voit l'angle exact. Ici elle cherche
//  les visages 2 à 3 fois par seconde, DANS la carte (voir plus bas) : gratuit, sans Internet, aucune photo gardée ni envoyée, et elle ne
//  sait pas QUI c'est, seulement OÙ. Le résultat part au cerveau en ESP-NOW
//  (ClaudyVisageMsg), qui le mélange au radar (cerveau_test_web/src/pisteur.h).
//
//  Détecteur : pico (src/pico, licence MIT), 210 Ko de modèle : tient dans la mise à jour
//  par Wi-Fi. (Le modèle d'Espressif, 700 Ko, demandait un flash USB, or la caméra est collée.)
//
//  Garde-fou : si la carte plante pendant la 1re minute de détection, elle redémarre SANS
//  les visages, pour rester joignable. /reglages?visages=1 pour réessayer.
// =====================================================================
#pragma once
#include "img_converters.h"
#include "commun/claudy_corps.h"
#include "pico/pico.h"
#include "visage_seuil.h"

// largeur annoncée par l'en-tête du JPEG (bloc SOF), 0 si illisible
int largeurJpeg(const uint8_t* b, size_t n) {
  for (size_t i = 2; i + 9 < n && b[i] == 0xFF;) {
    if (b[i + 1] >= 0xC0 && b[i + 1] <= 0xC2) return (b[i + 7] << 8) | b[i + 8];
    i += 2 + ((b[i + 2] << 8) | b[i + 3]);
  }
  return 0;
}

const int VIS_L = 320, VIS_H = 240;      // photo VGA réduite de moitié au décodage
const float VISAGE_PX_MM = 67500;        // distance (mm) = ça / côté du carré de pico en pixels (mesuré : 45 px à 1,5 m) ; ne dépend pas de fov
// Balayage mesuré le 24 déc. sur PC (700 photos, visage de 28 à 75 px) : pas de 1,15 au lieu de 1,1 et rien sous 27 px = 2,3 fois moins
// de calcul pour presque autant de visages (67 % au lieu de 68 %), donc plus d'essais par seconde
const float VISAGE_PAS = 1.15f;
const int   VISAGE_MIN = 27;             // px : 2,5 m, la portée du suivi ; une image sur deux part de 29, pour essayer d'autres tailles

void tacheVisages(void*) {
  uint8_t* im565 = (uint8_t*)ps_malloc(VIS_L * VIS_H * 2);
  uint8_t* gris = (uint8_t*)ps_malloc(VIS_L * VIS_H);
  uint8_t* travail = (uint8_t*)ps_malloc(PICO_PYR1 + PICO_PYR2);
  float* r = (float*)ps_malloc(4 * PICO_BRUTES_MAX * sizeof(float));
  if (!im565 || !gris || !travail || !r) { Serial.println("visages : pas assez de mémoire"); vTaskDelete(nullptr); return; }
  pico_memoire(travail);
  visages.dispo = true;
  SeuilVisage seuil;
  uint32_t debut = millis(); bool essai = true;
  for (;;) {
    delay(120);
    if (essai && millis() - debut > 60000) { essai = false; prefs.putBool("visEssai", false); }   // 1 min sans planter
    if (!visages.actif || !camOk || vision.tourEtape >= 0) { visages.n = 0; seuil.oublier(); delay(300); continue; }
    uint32_t t = millis();
    Photo p = prendrePhoto();
    if (!p.buf) continue;
    // la taille est vérifiée dans l'en-tête : le décodage écrit directement dans im565
    bool ok = largeurJpeg(p.buf, p.len) == VIS_L * 2 && jpg2rgb565(p.buf, p.len, im565, JPG_SCALE_2X);
    libererPhoto(p);
    visages.photoMs = millis() - t;
    if (!ok) { delay(500); continue; }
    for (int k = 0; k < VIS_L * VIS_H; k++) {          // gris = 0,30 R + 0,59 V + 0,11 B
      uint16_t c = im565[2 * k] | (im565[2 * k + 1] << 8);
      gris[k] = ((c >> 11) * 8 * 77 + ((c >> 5) & 0x3F) * 4 * 150 + (c & 0x1F) * 8 * 29) >> 8;
    }
    int n = find_objects(r, PICO_BRUTES_MAX, (void*)pico_visages, 0, gris, VIS_H, VIS_L, VIS_L, VISAGE_PAS, 0.1f, VISAGE_MIN + 2 * (visages.images & 1), VIS_H);
    n = cluster_detections(r, n);
    ClaudyVisageMsg m = {}; m.magic = CLAUDY_VISAGE_MAGIC; m.version = CLAUDY_CORPS_VERSION;
    float f = VIS_L / 2.0f / tanf(visages.fov / 2 / 57.2958f);          // focale en pixels
    float note = 0;
    for (int k = 0; k < n; k++) {
      float cy = r[4 * k], cx = r[4 * k + 1], l = r[4 * k + 2], q = r[4 * k + 3];
      if (q > note) note = q;
      if (m.n >= CLAUDY_VISAGE_MAX || !seuil.garder(cx, cy, l, q, t)) continue;
      auto& v = m.v[m.n++];
      v.a10 = (int16_t)lroundf(atanf((cx - VIS_L / 2) / f) * 572.958f);
      v.h10 = (int16_t)lroundf(atanf((VIS_H / 2 - cy) / f) * 572.958f);
      v.mm = (uint16_t)constrain(VISAGE_PX_MM / l, 100.0f, 6000.0f);
    }
    int b = 0; for (int k = 1; k < m.n; k++) if (m.v[k].mm < m.v[b].mm) b = k;
    if (m.n) { visages.angle = m.v[b].a10 / 10.0f; visages.haut = m.v[b].h10 / 10.0f; visages.mm = m.v[b].mm; }
    visages.n = m.n; visages.note = note; visages.ms = millis(); visages.dureeMs = millis() - t; visages.images++;
    m.ageMs = min(visages.dureeMs, (uint32_t)5000);
    esp_now_send(CLAUDY_DIFFUSION, (const uint8_t*)&m, sizeof m);
  }
}

void visagesDemarrer() {
  visages.actif = prefs.getBool("visages", true);
  visages.fov = prefs.getFloat("fov", 67);      // mesuré le 24 déc. : cou tourné de 10°, image de 8,2° avec 55
  esp_reset_reason_t raison = esp_reset_reason();
  bool plante = raison == ESP_RST_PANIC || raison == ESP_RST_INT_WDT || raison == ESP_RST_TASK_WDT ||
                raison == ESP_RST_WDT || raison == ESP_RST_BROWNOUT;
  if (prefs.getBool("visEssai", false) && plante) {
    Serial.println("visages : la carte a planté pendant la détection, elle reste coupée");
    visages.bloque = true; return;                       // /reglages?visages=1 ou couper le courant : nouvel essai
  }
  prefs.putBool("visEssai", true);
  // priorité 0 : le reste (page web, Wi-Fi, réactions) passe toujours avant le calcul
  xTaskCreatePinnedToCore(tacheVisages, "visages", 10240, nullptr, 0, nullptr, 1);
}
