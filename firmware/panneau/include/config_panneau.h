// =====================================================================
//  config_panneau.h — TOUT ce qui dépend du matériel est ici.
//  Les deux programmes (test et visage) utilisent ce fichier.
// =====================================================================
#pragma once
#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>

// ---------- Dalles ----------
#define DALLE_LARGEUR   64     // pixels par dalle (largeur)
#define DALLE_HAUTEUR   64     // pixels par dalle (hauteur)
#define NB_DALLES       3      // dalles chaînées côte à côte
#define ECRAN_LARGEUR   (DALLE_LARGEUR * NB_DALLES)   // 192
#define ECRAN_HAUTEUR   DALLE_HAUTEUR                 // 64

// ---------- Luminosité ----------
// 0..255. Par défaut ~16 % pour ménager l'alim 5 V.
// Repère : une dalle P3 64x64 tout en blanc à 100 % tire ~4 A,
// donc 3 dalles ~12 A. À 40/255, on reste largement sous 3 A.
#define LUMINOSITE_DEFAUT  40

// ---------- Broches HUB75 -> GPIO de l'ESP32-S3 ----------
// Adaptateur SEENGREAT « RGB Matrix Adapter Board (E) » pour ESP32-S3-DevKitC-1,
// VERSION V2.x (numéro imprimé sur la carte).
// Source : https://seengreat.com/wiki/186/rgb-matrix-adapter-board-e
//
// ATTENTION : la version V1.x de cette carte relie R1/B1/R2 aux GPIO 37/36/35,
// réservés à la PSRAM octale du N16R8 -> V1.x INUTILISABLE avec un N16R8.
// Brochage V2.x : aucune broche de la PSRAM, ligne E câblée sur GPIO 2.
#define PIN_R1   18
#define PIN_G1   8
#define PIN_B1   17
#define PIN_R2   16
#define PIN_G2   1
#define PIN_B2   15
#define PIN_A    7
#define PIN_B    48
#define PIN_C    6
#define PIN_D    47
#define PIN_E    2      // ligne E obligatoire (dalles 1/32 scan)
#define PIN_LAT  21
#define PIN_OE   4
#define PIN_CLK  5

// ---------- Puces des dalles (réglages de base) ----------
// Tes dalles P3-64*64-32S-V1.0 (étiquette « 5125/7262 ») ont :
//   - des drivers de colonnes DP5125D : simple registre à décalage,
//     aucune init spéciale -> SHIFTREG, avec la phase d'horloge à false ;
//   - un décodeur de lignes 7262 (TC7262), câblé comme un 74HC138 -> TYPE138.
// Source : tableau des dalles de la librairie (doc/VirtualMatrixPanel_T.md),
// qui donne clkphase = false pour toutes les dalles DP5125D listées.
//
// Si l'image n'est pas bonne, inutile de recompiler : la mire de test sait
// essayer d'autres réglages (touche « k », voir README). Le réglage choisi est
// gardé en mémoire et le visage l'utilise automatiquement.
#define PUCE_COLONNES    HUB75_I2S_CFG::SHIFTREG   // autres : FM6126A, FM6124, ICN2038S, MBI5124, DP3246
#define DECODEUR_LIGNES  HUB75_I2S_CFG::TYPE138    // autre : TYPE595
#define PHASE_HORLOGE    false                     // DP5125D : false
#define VITESSE_HORLOGE  HUB75_I2S_CFG::HZ_10M     // repli : HZ_8M
#define LATCH_BLANKING   0                         // 0 = auto ; repli : 4

// Dalles montées à l'envers (tête en bas) : mets à 1.
// (appliqué par le programme visage ; la mire de test reste non retournée)
#define ECRAN_RETOURNE      0

// ---------- Préréglages de secours ----------
// Le n°0 correspond aux réglages ci-dessus. Les suivants sont les solutions de
// repli connues pour des dalles 64x64 1/32 avec DP5125D ou cousines.
#include <Preferences.h>

struct ReglagePanneau {
  const char* nom;
  HUB75_I2S_CFG::shift_driver puce;
  HUB75_I2S_CFG::line_driver lignes;
  bool phase;
  HUB75_I2S_CFG::clk_speed vitesse;
  uint8_t latch;
};

const ReglagePanneau REGLAGES[] = {
  { "0 DP5125D standard (138, phase false, 10 MHz)", PUCE_COLONNES, DECODEUR_LIGNES, PHASE_HORLOGE, VITESSE_HORLOGE, LATCH_BLANKING },
  { "1 Horloge lente (8 MHz, latch 4)",              HUB75_I2S_CFG::SHIFTREG, HUB75_I2S_CFG::TYPE138, false, HUB75_I2S_CFG::HZ_8M,  4 },
  { "2 Decodeur de lignes TYPE595",                  HUB75_I2S_CFG::SHIFTREG, HUB75_I2S_CFG::TYPE595, false, HUB75_I2S_CFG::HZ_10M, 0 },
  { "3 Phase d'horloge true",                        HUB75_I2S_CFG::SHIFTREG, HUB75_I2S_CFG::TYPE138, true,  HUB75_I2S_CFG::HZ_10M, 0 },
  { "4 Init FM6126A",                                HUB75_I2S_CFG::FM6126A,  HUB75_I2S_CFG::TYPE138, false, HUB75_I2S_CFG::HZ_10M, 0 },
  { "5 Init FM6124",                                 HUB75_I2S_CFG::FM6124,   HUB75_I2S_CFG::TYPE138, false, HUB75_I2S_CFG::HZ_10M, 0 },
};
const int NB_REGLAGES = sizeof(REGLAGES) / sizeof(REGLAGES[0]);

// Numéro du réglage gardé en mémoire (0 si rien n'a été choisi)
inline int reglageMemorise() {
  Preferences p;
  p.begin("panneau", true);
  int n = p.getUChar("reglage", 0);
  p.end();
  return (n < NB_REGLAGES) ? n : 0;
}

inline void memoriserReglage(int n) {
  Preferences p;
  p.begin("panneau", false);
  p.putUChar("reglage", (uint8_t)n);
  p.end();
}

// ---------- Création de l'afficheur ----------
inline MatrixPanel_I2S_DMA* creerAfficheur() {
  HUB75_I2S_CFG::i2s_pins broches = {
    PIN_R1, PIN_G1, PIN_B1, PIN_R2, PIN_G2, PIN_B2,
    PIN_A, PIN_B, PIN_C, PIN_D, PIN_E,
    PIN_LAT, PIN_OE, PIN_CLK
  };
  const ReglagePanneau& r = REGLAGES[reglageMemorise()];
  Serial.printf("Reglage des dalles : %s\n", r.nom);
  HUB75_I2S_CFG cfg(DALLE_LARGEUR, DALLE_HAUTEUR, NB_DALLES, broches,
                    r.puce, r.lignes, false /* double tampon */, r.vitesse,
                    r.latch, r.phase);
  auto* d = new MatrixPanel_I2S_DMA(cfg);
  if (!d->begin()) {
    Serial.println("ERREUR : impossible d'initialiser les dalles (mémoire ?)");
    return d;
  }
  d->setBrightness8(LUMINOSITE_DEFAUT);
  d->clearScreen();
  return d;
}
