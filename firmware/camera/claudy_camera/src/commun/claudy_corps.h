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

// Ruban LED du torse et du socle (sur l'ESP du corps, GPIO 23). Le cerveau garde les
// réglages (appli, onglet Pièces) : zone 0 = auréole (cerveau, GPIO 18), zones 1..3 ici.
#define CLAUDY_LEDS_MAGIC  0xD1   // cerveau -> corps : réglages des zones 1..3 (au changement + 1 fois/s)
#define CLAUDY_MPU_MAGIC   0xD2   // corps -> cerveau : mesures brutes du MPU6050 (50 fois/s)
#define CLAUDY_LEDS_NZ     3

struct __attribute__((packed)) ClaudyLedsMsg {
  uint8_t  magic;                        // CLAUDY_LEDS_MAGIC
  uint8_t  version;
  uint8_t  lum;                          // luminosité 0..255
  int16_t  compte;                       // test « trouver les LED » : n° dans CE ruban, -1 = non
  uint8_t  n[CLAUDY_LEDS_NZ];            // nombre de LED : torse, socle gauche, socle droit
  uint8_t  effet[CLAUDY_LEDS_NZ];        // 0 éteint, 1 fixe, 2 respire, 3 arc-en-ciel, 4 chenillard, 5 scintille
  uint8_t  rgb[CLAUDY_LEDS_NZ][3];
};

struct __attribute__((packed)) ClaudyMpuMsg {
  uint8_t  magic;                        // CLAUDY_MPU_MAGIC
  uint8_t  version;
  uint8_t  ok;                           // 1 = MPU6050 présent
  uint8_t  id;                           // registre WHO_AM_I
  int16_t  v[7];                         // ax ay az temp gx gy gz (±4 g, ±500 °/s)
};

// Ce qui se passe autour, pour que les LED vivent avec (claudy_lumieres.h). 25 fois/s pendant un son,
// sinon 5 fois/s, et tout de suite quand quelque chose change. Un corps plus ancien l'ignore.
#define CLAUDY_AMBIANCE_MAGIC 0xD4     // cerveau -> corps
enum ClaudyAmbianceDrap : uint8_t {
  AMB_PARLE = 1, AMB_SON = 2,            // une phrase / n'importe quel son en cours
  AMB_TRASH = 4, AMB_PARTY = 8, AMB_JEU = 16, AMB_PERSONNE = 32,
};
struct __attribute__((packed)) ClaudyAmbianceMsg {
  uint8_t  magic;                        // CLAUDY_AMBIANCE_MAGIC
  uint8_t  version;                      // CLAUDY_CORPS_VERSION
  uint8_t  drap;                         // ClaudyAmbianceDrap
  uint8_t  voix;                         // force du son en ce moment, 0..255
  uint8_t  distDm;                       // distance de la personne, en décimètres
  uint8_t  evt, evtSeq;                  // jeu tactile : dernier JeuSon joué, evtSeq + 1 à chaque nouveau
  uint32_t horloge;                      // millis() du cerveau : la tête et le corps restent en rythme
};

// Visages vus par la caméra du nez (détection dans la carte, sans Internet). Seulement OÙ ils
// sont, jamais QUI : aucune photo ne circule. Le cerveau s'en sert pour corriger le radar.
#define CLAUDY_VISAGE_MAGIC 0xD3  // caméra -> cerveau, après chaque image analysée (2 à 3 fois/s)
#define CLAUDY_VISAGE_MAX   3

struct __attribute__((packed)) ClaudyVisageMsg {
  uint8_t  magic;                        // CLAUDY_VISAGE_MAGIC
  uint8_t  version;
  uint8_t  n;                            // nombre de visages (0 = personne)
  struct __attribute__((packed)) {
    int16_t  a10;                        // angle de côté, dixièmes de degré, + = à droite de l'image
    int16_t  h10;                        // angle en hauteur, dixièmes de degré, + = vers le haut
    uint16_t mm;                         // distance estimée d'après la taille du visage
  } v[CLAUDY_VISAGE_MAX];
  uint16_t ageMs;                        // temps écoulé entre la photo et cet envoi
};
