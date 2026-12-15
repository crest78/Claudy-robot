// =====================================================================
//  claudy_corps.h — messages ESP-NOW entre le cerveau (tête) et l'ESP du
//  corps (ESP32 DevKit dans le socle, remplace la PCA9685 depuis le 15 déc.).
//
//  Le cerveau garde toute la logique (réglages, butées, vitesse, presets,
//  suivi radar) : il envoie seulement les impulsions des servos du corps.
//  L'ESP du corps les applique et renvoie les trames du radar LD2450.
//  Dans le cou ne passent plus que le 5 V et la masse.
//
//  Utilisé par : firmware/cerveau_test_web (copie dans src/commun/) et firmware/corps.
// =====================================================================
#pragma once
#include <stdint.h>

#define CLAUDY_SERVOS_MAGIC     0xCE   // cerveau -> corps : impulsions des servos
#define CLAUDY_CORPS_MAGIC      0xCF   // corps -> cerveau : état (2 fois par seconde)
#define CLAUDY_RADAR_MAGIC      0xD0   // corps -> cerveau : une trame brute du LD2450
#define CLAUDY_CORPS_VERSION    1
#define CLAUDY_CORPS_NB_VOIES   8      // voies 0..7 = sorties servo de l'ESP du corps

struct __attribute__((packed)) ClaudyServosMsg {
  uint8_t  magic;                        // CLAUDY_SERVOS_MAGIC
  uint8_t  version;                      // CLAUDY_CORPS_VERSION
  uint16_t us[CLAUDY_CORPS_NB_VOIES];    // impulsion en µs (500..2500), 0 = relâché
};

struct __attribute__((packed)) ClaudyCorpsMsg {
  uint8_t  magic;                        // CLAUDY_CORPS_MAGIC
  uint8_t  version;
  uint8_t  radarRx, radarTx;             // broches du radar trouvées (0 = pas encore)
  uint32_t radarBaud;
  uint16_t radarTramesS;                 // trames radar par seconde
  uint16_t servosRecus;                  // ordres servos reçus depuis 1 s
  uint32_t secondes;                     // depuis le démarrage
};

struct __attribute__((packed)) ClaudyRadarMsg {
  uint8_t magic;                         // CLAUDY_RADAR_MAGIC
  uint8_t version;
  uint8_t trame[30];                     // AA FF 03 00 | 3 cibles × 8 octets | 55 CC
};
