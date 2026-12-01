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
// !!! À ADAPTER au brochage de l'adaptateur HUB75 reçu !!!
// Valeurs provisoires, choisies pour un N16R8 :
//   - on évite GPIO 26 à 37 (flash + PSRAM octal, INUTILISABLES sur N16R8),
//   - on évite 0, 3, 45, 46 (broches de démarrage), 19/20 (USB), 43/44 (UART).
// La ligne E est OBLIGATOIRE pour des dalles 64x64 en 1/32 scan.
// Sur certains adaptateurs DevKitC-1 la ligne E est sur GPIO 8 : vérifie.
#define PIN_R1   4
#define PIN_G1   5
#define PIN_B1   6
#define PIN_R2   7
#define PIN_G2   15
#define PIN_B2   16
#define PIN_A    9
#define PIN_B    10
#define PIN_C    11
#define PIN_D    12
#define PIN_E    13
#define PIN_LAT  21
#define PIN_OE   47
#define PIN_CLK  14

// ---------- Réglages si l'image est bizarre ----------
// Image décalée d'un pixel / pixels "fantômes" : passe à true.
#define CLK_PHASE_INVERSEE  false
// Écran noir alors que tout est bien câblé : certaines dalles ont une
// puce FM6126A qui demande une init spéciale. Mets à 1 pour essayer.
#define DRIVER_FM6126A      0
// Dalles montées à l'envers (tête en bas) : mets à 1.
// (appliqué par le programme visage ; la mire de test reste non retournée)
#define ECRAN_RETOURNE      0

// ---------- Création de l'afficheur ----------
inline MatrixPanel_I2S_DMA* creerAfficheur() {
  HUB75_I2S_CFG::i2s_pins broches = {
    PIN_R1, PIN_G1, PIN_B1, PIN_R2, PIN_G2, PIN_B2,
    PIN_A, PIN_B, PIN_C, PIN_D, PIN_E,
    PIN_LAT, PIN_OE, PIN_CLK
  };
  HUB75_I2S_CFG cfg(DALLE_LARGEUR, DALLE_HAUTEUR, NB_DALLES, broches);
  cfg.clkphase = CLK_PHASE_INVERSEE;
#if DRIVER_FM6126A
  cfg.driver = HUB75_I2S_CFG::FM6126A;
#endif
  auto* d = new MatrixPanel_I2S_DMA(cfg);
  if (!d->begin()) {
    Serial.println("ERREUR : impossible d'initialiser les dalles (mémoire ?)");
    return d;
  }
  d->setBrightness8(LUMINOSITE_DEFAUT);
  d->clearScreen();
  return d;
}
