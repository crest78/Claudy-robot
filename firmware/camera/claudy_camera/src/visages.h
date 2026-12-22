// =====================================================================
//  visages.h — où sont les visages devant Claudy (22 déc.)
//
//  Le radar du torse donne bien la distance, mais il est flou en angle et oublie
//  quelqu'un qui ne bouge plus. La caméra, elle, voit l'angle exact. Ici elle cherche
//  les visages 2 à 3 fois par seconde, DANS la carte (modèle d'Espressif livré avec le
//  cœur ESP32) : gratuit, sans Internet, aucune photo gardée ni envoyée, et elle ne
//  sait pas QUI c'est, seulement OÙ. Le résultat part au cerveau en ESP-NOW
//  (ClaudyVisageMsg), qui le mélange au radar (cerveau_test_web/src/pisteur.h).
//
//  Le modèle pèse ~700 Ko : il faut la partition « 16 Mo, 3 Mo d'appli » (à flasher une
//  fois par USB, voir LISEZMOI.md). VISAGES 0 = version sans, pour l'ancienne partition.
// =====================================================================
#pragma once
#ifndef VISAGES
#define VISAGES 1
#endif


// largeur annoncée par l'en-tête du JPEG (bloc SOF), 0 si illisible
int largeurJpeg(const uint8_t* b, size_t n) {
  for (size_t i = 2; i + 9 < n && b[i] == 0xFF;) {
    if (b[i + 1] >= 0xC0 && b[i + 1] <= 0xC2) return (b[i + 7] << 8) | b[i + 8];
    i += 2 + ((b[i + 2] << 8) | b[i + 3]);
  }
  return 0;
}

#if VISAGES
#include <list>
#include <vector>
#include "human_face_detect_msr01.hpp"
#include "human_face_detect_mnp01.hpp"
#include "img_converters.h"
#include "commun/claudy_corps.h"

const int VIS_L = 320, VIS_H = 240;      // photo VGA réduite de moitié au décodage
const float VISAGE_LARGE_MM = 150;       // largeur d'un visage dans le cadre du détecteur

void tacheVisages(void*) {
  uint8_t* im565 = (uint8_t*)ps_malloc(VIS_L * VIS_H * 2);
  uint8_t* im = (uint8_t*)ps_malloc(VIS_L * VIS_H * 3);
  if (!im565 || !im) { Serial.println("visages : pas assez de mémoire"); vTaskDelete(nullptr); return; }
  // image entière à pleine taille (échelle 1) : un visage à 2 m ne fait qu'une vingtaine de pixels
  HumanFaceDetectMSR01 chercher(0.15F, 0.5F, 10, 1.0F);
  HumanFaceDetectMNP01 confirmer(0.5F, 0.3F, 5);
  visages.dispo = true;
  for (;;) {
    delay(120);
    if (!visages.actif || !camOk || vision.tourEtape >= 0) { visages.n = 0; delay(300); continue; }
    uint32_t t = millis();
    Photo p = prendrePhoto();
    if (!p.buf) continue;
    // la taille est vérifiée dans l'en-tête : le décodage écrit directement dans im565
    bool ok = largeurJpeg(p.buf, p.len) == VIS_L * 2 && jpg2rgb565(p.buf, p.len, im565, JPG_SCALE_2X);
    libererPhoto(p);
    if (!ok) { delay(500); continue; }
    for (int k = 0; k < VIS_L * VIS_H; k++) {          // vers bleu-vert-rouge 8 bits, le format du modèle
      uint16_t c = im565[2 * k] | (im565[2 * k + 1] << 8);
      im[3 * k] = (c & 0x1F) << 3; im[3 * k + 1] = (c >> 3) & 0xFC; im[3 * k + 2] = (c >> 8) & 0xF8;
    }
    std::list<dl::detect::result_t>& cand = chercher.infer(im, {VIS_H, VIS_L, 3});
    std::list<dl::detect::result_t>& res = confirmer.infer(im, {VIS_H, VIS_L, 3}, cand);
    ClaudyVisageMsg m = {}; m.magic = CLAUDY_VISAGE_MAGIC; m.version = CLAUDY_CORPS_VERSION;
    float f = VIS_L / 2.0f / tanf(visages.fov / 2 / 57.2958f);          // focale en pixels
    for (auto& r : res) {
      if (m.n >= CLAUDY_VISAGE_MAX || r.box.size() < 4) break;
      float l = r.box[2] - r.box[0]; if (l < 6) continue;
      float cx = (r.box[0] + r.box[2]) / 2.0f, cy = (r.box[1] + r.box[3]) / 2.0f;
      auto& v = m.v[m.n++];
      v.a10 = (int16_t)lroundf(atanf((cx - VIS_L / 2) / f) * 572.958f);
      v.h10 = (int16_t)lroundf(atanf((VIS_H / 2 - cy) / f) * 572.958f);
      v.mm = (uint16_t)constrain(VISAGE_LARGE_MM * f / l, 100.0f, 6000.0f);
    }
    int b = 0; for (int k = 1; k < m.n; k++) if (m.v[k].mm < m.v[b].mm) b = k;
    if (m.n) { visages.angle = m.v[b].a10 / 10.0f; visages.haut = m.v[b].h10 / 10.0f; visages.mm = m.v[b].mm; }
    visages.n = m.n; visages.ms = millis(); visages.dureeMs = millis() - t;
    esp_now_send(CLAUDY_DIFFUSION, (const uint8_t*)&m, sizeof m);
  }
}
#endif

void visagesDemarrer() {
  visages.actif = prefs.getBool("visages", true);
  visages.fov = prefs.getFloat("fov", 55);
#if VISAGES
  // priorité 0 : le reste (page web, Wi-Fi, réactions) passe toujours avant le calcul
  xTaskCreatePinnedToCore(tacheVisages, "visages", 12288, nullptr, 0, nullptr, 1);
#endif
}
