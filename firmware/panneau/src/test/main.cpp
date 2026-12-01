// =====================================================================
//  Claudy — programme de TEST des 3 dalles (192x64)
//
//  Les étapes défilent toutes seules (environ 4 s chacune) :
//    1. Numéro de chaque dalle (1, 2, 3) + cadre : vérifie l'ordre
//    2. Rouge plein, 3. Vert plein, 4. Bleu plein, 5. Blanc (luminosité réduite)
//       -> un pixel qui reste noir ou d'une autre couleur = pixel mort
//    6. Dégradés R/V/B + arc-en-ciel : vérifie la profondeur de couleur
//    7. Grille tous les 8 px : vérifie qu'aucune ligne n'est décalée
//       (si les lignes 32-63 recopient 0-31 -> problème de ligne E)
//    8. Balayage ligne par ligne puis colonne par colonne
//
//  Moniteur série (115200) : tape  n = étape suivante,  p = pause/reprise,
//                                 + / - = luminosité,
//                                 k = essayer le réglage de dalles suivant
//                                     (la carte redémarre avec ce réglage),
//                                 0 = revenir au réglage standard DP5125D
//  Le réglage choisi reste en mémoire : le programme visage l'utilise aussi.
// =====================================================================
#include <Arduino.h>
#include "config_panneau.h"

MatrixPanel_I2S_DMA* ecran = nullptr;
uint8_t luminosite = LUMINOSITE_DEFAUT;
int etape = 0;
bool enPause = false;
const int NB_ETAPES = 8;

uint16_t c565(uint8_t r, uint8_t g, uint8_t b) { return ecran->color565(r, g, b); }

// Roue de couleurs 0..255 -> RVB
uint16_t roue(uint8_t p) {
  if (p < 85)  return c565(255 - p * 3, p * 3, 0);
  if (p < 170) { p -= 85;  return c565(0, 255 - p * 3, p * 3); }
  p -= 170;    return c565(p * 3, 0, 255 - p * 3);
}

void titre(const char* t) {
  Serial.printf("Etape %d/%d : %s\n", etape + 1, NB_ETAPES, t);
}

void etapeNumeros() {
  titre("ordre des dalles (doit lire 1 2 3 de gauche a droite)");
  ecran->clearScreen();
  const uint16_t couleurs[3] = { c565(255, 0, 0), c565(0, 255, 0), c565(0, 80, 255) };
  for (int i = 0; i < NB_DALLES; i++) {
    int x0 = i * DALLE_LARGEUR;
    uint16_t c = couleurs[i % 3];
    ecran->drawRect(x0, 0, DALLE_LARGEUR, DALLE_HAUTEUR, c);
    ecran->setTextSize(5);
    ecran->setTextColor(c);
    ecran->setCursor(x0 + 18, 14);
    ecran->print(i + 1);
    // petit repère en haut à gauche de chaque dalle
    ecran->fillRect(x0 + 1, 1, 4, 4, c565(255, 255, 255));
  }
  // numéro du réglage de dalles en cours, en bas à gauche (R0, R1...)
  ecran->setTextSize(1);
  ecran->setTextColor(c565(255, 255, 255));
  ecran->setCursor(3, 55);
  ecran->printf("R%d", reglageMemorise());
}

void etapePlein(const char* nom, uint8_t r, uint8_t g, uint8_t b) {
  titre(nom);
  ecran->fillScreenRGB888(r, g, b);
}

void etapeDegrades() {
  titre("degrades R / V / B + arc-en-ciel");
  for (int x = 0; x < ECRAN_LARGEUR; x++) {
    uint8_t v = x * 255 / (ECRAN_LARGEUR - 1);
    for (int y = 0; y < 16; y++) {
      ecran->drawPixelRGB888(x, y, v, 0, 0);
      ecran->drawPixelRGB888(x, y + 16, 0, v, 0);
      ecran->drawPixelRGB888(x, y + 32, 0, 0, v);
      ecran->drawPixel(x, y + 48, roue(x * 255 / ECRAN_LARGEUR));
    }
  }
}

void etapeGrille() {
  titre("grille 8 px (lignes droites, rien de decale)");
  ecran->clearScreen();
  uint16_t gris = c565(120, 120, 120);
  for (int x = 0; x < ECRAN_LARGEUR; x += 8) ecran->drawFastVLine(x, 0, ECRAN_HAUTEUR, gris);
  for (int y = 0; y < ECRAN_HAUTEUR; y += 8) ecran->drawFastHLine(0, y, ECRAN_LARGEUR, gris);
  ecran->drawRect(0, 0, ECRAN_LARGEUR, ECRAN_HAUTEUR, c565(255, 255, 0));
  // marqueur haut / bas pour repérer une moitié recopiée (ligne E)
  ecran->fillRect(2, 2, 6, 6, c565(255, 0, 0));                         // haut-gauche rouge
  ecran->fillRect(2, ECRAN_HAUTEUR - 8, 6, 6, c565(0, 0, 255));         // bas-gauche bleu
}

void etapeBalayage() {
  titre("balayage lignes puis colonnes");
  uint16_t blanc = c565(255, 255, 255);
  for (int y = 0; y < ECRAN_HAUTEUR; y++) {
    ecran->clearScreen();
    ecran->drawFastHLine(0, y, ECRAN_LARGEUR, blanc);
    delay(25);
  }
  for (int x = 0; x < ECRAN_LARGEUR; x++) {
    ecran->clearScreen();
    ecran->drawFastVLine(x, 0, ECRAN_HAUTEUR, blanc);
    delay(10);
  }
}

void afficherEtape() {
  switch (etape) {
    case 0: etapeNumeros(); break;
    case 1: etapePlein("rouge plein (pixels morts ?)", 255, 0, 0); break;
    case 2: etapePlein("vert plein (pixels morts ?)", 0, 255, 0); break;
    case 3: etapePlein("bleu plein (pixels morts ?)", 0, 0, 255); break;
    case 4: etapePlein("blanc (pixels morts ?)", 255, 255, 255); break;
    case 5: etapeDegrades(); break;
    case 6: etapeGrille(); break;
    case 7: etapeBalayage(); break;
  }
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println("\n=== Claudy : test des dalles 192x64 ===");
  Serial.println("Touche k = essayer le reglage de dalles suivant, 0 = standard");
  ecran = creerAfficheur();
  afficherEtape();
}

uint32_t dernierChangement = 0;

void loop() {
  bool suivant = false;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == 'n') suivant = true;
    if (c == 'k' || c == '0') {
      int n = (c == '0') ? 0 : (reglageMemorise() + 1) % NB_REGLAGES;
      memoriserReglage(n);
      Serial.printf("Nouveau reglage : %s -> redemarrage\n", REGLAGES[n].nom);
      delay(200);
      ESP.restart();
    }
    if (c == 'p') { enPause = !enPause; Serial.println(enPause ? "Pause" : "Reprise"); }
    if (c == '+' || c == '-') {
      int v = luminosite + (c == '+' ? 10 : -10);
      luminosite = constrain(v, 5, 255);
      ecran->setBrightness8(luminosite);
      Serial.printf("Luminosite : %d/255\n", luminosite);
    }
  }
  if (!enPause && millis() - dernierChangement > 4000) suivant = true;
  if (suivant) {
    etape = (etape + 1) % NB_ETAPES;
    afficherEtape();
    dernierChangement = millis();
  }
}
