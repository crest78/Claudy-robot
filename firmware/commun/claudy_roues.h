// =====================================================================
//  claudy_roues.h — faire rouler Claudy (base roulante v2.0) par ESP-NOW
//
//  N'importe quel ESP32 de Claudy (cerveau, télécommande…) peut envoyer
//  ces ordres ; l'ESP32 de la base (firmware/base_roues) les exécute.
//  Fichier propre à la base : le panneau LED n'en a pas besoin (pas à
//  recopier dans dalle-led-). Magic 0xCA (0xC1…0xC9 sont déjà pris).
//
//  Utilisation (après claudyEnvoiDemarrer()) :
//    claudyRouesVitesse(50, 50);       // avance à 50 % ; à répéter au moins toutes les 0,5 s
//    claudyRouesVitesse(-30, 30);      // tourne sur place vers la gauche
//    claudyRouesAvancer(200);          // avance de 20 cm puis s'arrête
//    claudyRouesTourner(90);           // quart de tour vers la gauche (négatif = droite)
//    claudyRouesStop();                // arrêt en douceur
//    claudyRouesUrgence();             // arrêt immédiat
// =====================================================================
#pragma once
#include <stdint.h>

#define CLAUDY_ROUES_MAGIC    0xCA
#define CLAUDY_ROUES_VERSION  1
#define CLAUDY_ROUES_CHIEN_MS 500     // ROUES_VITESSE sans nouvel ordre pendant ce temps = arrêt

enum ClaudyRouesOrdre : uint8_t {
  ROUES_STOP    = 0,   // arrêt en douceur (fin des segments en cours)
  ROUES_VITESSE = 1,   // a = roue gauche, b = roue droite, en % de la vitesse max (-100..100)
  ROUES_AVANCER = 2,   // a = distance en mm (négatif = recule), vitesse en mm/s (0 = par défaut)
  ROUES_TOURNER = 3,   // a = angle en degrés (positif = vers la gauche), vitesse en mm/s (0 = par défaut)
  ROUES_URGENCE = 4,   // arrêt immédiat (M410)
};

struct __attribute__((packed)) ClaudyRouesMsg {
  uint8_t  magic;      // CLAUDY_ROUES_MAGIC
  uint8_t  version;    // CLAUDY_ROUES_VERSION
  uint8_t  ordre;      // ClaudyRouesOrdre
  int16_t  a;
  int16_t  b;
  uint16_t vitesse;    // mm/s (0 = vitesse par défaut de la base)
};

#ifdef ARDUINO
#include <esp_now.h>
inline bool claudyRouesEnvoyer(uint8_t ordre, int16_t a = 0, int16_t b = 0, uint16_t vitesse = 0) {
  static const uint8_t diffusion[6] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
  ClaudyRouesMsg m = { CLAUDY_ROUES_MAGIC, CLAUDY_ROUES_VERSION, ordre, a, b, vitesse };
  return esp_now_send(diffusion, (const uint8_t*)&m, sizeof(m)) == ESP_OK;
}
inline bool claudyRouesVitesse(int8_t gauche, int8_t droite) { return claudyRouesEnvoyer(ROUES_VITESSE, gauche, droite); }
inline bool claudyRouesAvancer(int16_t mm, uint16_t vitesse = 0) { return claudyRouesEnvoyer(ROUES_AVANCER, mm, 0, vitesse); }
inline bool claudyRouesTourner(int16_t degres, uint16_t vitesse = 0) { return claudyRouesEnvoyer(ROUES_TOURNER, degres, 0, vitesse); }
inline bool claudyRouesStop() { return claudyRouesEnvoyer(ROUES_STOP); }
inline bool claudyRouesUrgence() { return claudyRouesEnvoyer(ROUES_URGENCE); }
#endif
