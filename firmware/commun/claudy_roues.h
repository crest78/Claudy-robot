// =====================================================================
//  claudy_roues.h — ordres de déplacement envoyés à la base roulante par ESP-NOW
//
//  Le cerveau (ou la télécommande) envoie un ClaudyRouesMsg ; l'ESP32 de la
//  base le reçoit et le transmet à la SKR Mini E3 (Marlin) par son port TFT
//  (voir firmware/base_roulante/). La base répond par un ClaudyRouesEtat.
//
//  Magics 0xCA et 0xCB : les yeux, la bouche et le panneau les ignorent,
//  rien à recopier dans dalle-led- (claudy_messages.h ne change pas).
//
//  Utilisation (côté cerveau) :
//    #include "claudy_roues.h"
//    setup() { claudyEnvoiDemarrer(); }
//    claudyRouesAvancer(200);        // 20 cm (négatif = recule)
//    claudyRouesTourner(90);         // 90° à gauche (négatif = à droite)
//    claudyRouesVirage(300, -90);    // quart de cercle de 30 cm de rayon, à droite
//    claudyRouesStop();              // arrêt immédiat
// =====================================================================
#pragma once
#include "claudy_envoi.h"

#define CLAUDY_ROUES_MAGIC    0xCA
#define CLAUDY_ROUES_VERSION  1
#define CLAUDY_ROUES_ETAT_MAGIC 0xCB

enum ClaudyRouesOrdre : uint8_t {
  ROUES_STOP = 0,     // arrêt immédiat, les mouvements en file sont annulés
  ROUES_AVANCER,      // a = distance en mm (négatif = reculer)
  ROUES_TOURNER,      // a = angle en dixièmes de degré, sur place (+ = gauche)
  ROUES_VIRAGE,       // a = rayon en mm, b = angle en dixièmes de degré (+ = gauche)
  ROUES_LIBRE,        // moteurs sans courant : on peut pousser le robot
};

struct __attribute__((packed)) ClaudyRouesMsg {
  uint8_t  magic;     // CLAUDY_ROUES_MAGIC
  uint8_t  version;   // CLAUDY_ROUES_VERSION
  uint8_t  ordre;     // ClaudyRouesOrdre
  uint8_t  numero;    // +1 à chaque ordre (la base ignore les doublons)
  int16_t  a;
  int16_t  b;
  uint16_t vitesse;   // mm/s de la roue la plus rapide, 0 = vitesse par défaut de la base
};

// Réponse de la base après chaque ordre
struct __attribute__((packed)) ClaudyRouesEtat {
  uint8_t magic;      // CLAUDY_ROUES_ETAT_MAGIC
  uint8_t version;    // CLAUDY_ROUES_VERSION
  uint8_t numero;     // numéro de l'ordre traité
  uint8_t ok;         // 1 = la SKR a accepté l'ordre
  uint8_t skr;        // 1 = la SKR répond, 0 = muette (câble, alim, interrupteur)
};

inline bool claudyRouesEnvoyer(uint8_t ordre, int16_t a = 0, int16_t b = 0, uint16_t vitesse = 0) {
  static uint8_t numero = 0;
  ClaudyRouesMsg m = { CLAUDY_ROUES_MAGIC, CLAUDY_ROUES_VERSION, ordre, ++numero, a, b, vitesse };
  return esp_now_send(CLAUDY_DIFFUSION, (const uint8_t*)&m, sizeof(m)) == ESP_OK;
}

inline bool claudyRouesAvancer(int16_t mm, uint16_t vitesse = 0) { return claudyRouesEnvoyer(ROUES_AVANCER, mm, 0, vitesse); }
inline bool claudyRouesReculer(int16_t mm, uint16_t vitesse = 0) { return claudyRouesAvancer(-mm, vitesse); }
inline bool claudyRouesTourner(float degres, uint16_t vitesse = 0) {
  return claudyRouesEnvoyer(ROUES_TOURNER, (int16_t)lroundf(degres * 10), 0, vitesse);
}
inline bool claudyRouesVirage(int16_t rayonMm, float degres, uint16_t vitesse = 0) {
  return claudyRouesEnvoyer(ROUES_VIRAGE, rayonMm, (int16_t)lroundf(degres * 10), vitesse);
}
inline bool claudyRouesStop()  { return claudyRouesEnvoyer(ROUES_STOP); }
inline bool claudyRouesLibre() { return claudyRouesEnvoyer(ROUES_LIBRE); }
