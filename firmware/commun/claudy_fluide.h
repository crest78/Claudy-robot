// =====================================================================
//  claudy_fluide.h — compte les images par seconde d'un écran et les
//  envoie au cerveau toutes les 5 secondes (ClaudyFluideMsg), qui les
//  montre dans /qui. Pour les yeux et la bouche.
//
//    fluide.dessin(us);  fluide.envoi(us);     // durées de l'image, en microsecondes
//    fluide.image(millis(), source);           // une fois par image
// =====================================================================
#pragma once
#include <esp_now.h>
#include "claudy_messages.h"
#include "claudy_envoi.h"

class ClaudyFluide {
public:
  void dessin(uint32_t us) { usDessin += us; }
  void envoi(uint32_t us) { usEnvoi += us; }
  float ips() const { return derniere; }        // moyenne des 5 dernières secondes
  // Renvoie true quand un nouveau résultat vient d'être envoyé
  bool image(uint32_t t, uint8_t source) {
    if (!debut) { debut = seconde = t; return false; }
    n++; nSeconde++;
    if (t - seconde >= 1000) {
      float s = nSeconde * 1000.0f / (t - seconde);
      if (s < pire) pire = s;
      seconde = t; nSeconde = 0;
    }
    if (t - debut < 5000) return false;
    derniere = n * 1000.0f / (t - debut);
    auto court = [](uint32_t a) { return (uint16_t)(a > 65535 ? 65535 : a); };
    ClaudyFluideMsg m = { CLAUDY_FLUIDE_MAGIC, CLAUDY_FLUIDE_VERSION, source, court((uint32_t)(derniere * 10)),
                          court((uint32_t)(fminf(pire, derniere) * 10)), court(usDessin / n), court(usEnvoi / n) };
    esp_now_send(CLAUDY_DIFFUSION, (const uint8_t*)&m, sizeof(m));
    debut = seconde = t; n = nSeconde = 0; pire = 1e6f; usDessin = usEnvoi = 0;
    return true;
  }
private:
  uint32_t debut = 0, seconde = 0, n = 0, nSeconde = 0, usDessin = 0, usEnvoi = 0;
  float pire = 1e6f, derniere = 0;
};
