// =====================================================================
//  tele_ir.h — LED infrarouge (G19, partagée avec la LED rouge)
//  Pour l'instant : bouton « marche/arrêt » des télés courantes.
//  Plus tard, le cerveau pourra demander d'autres codes (ex. « Claudy,
//  allume la télé ») : il suffira d'ajouter des marques/touches ici.
// =====================================================================
#pragma once
#include <IRremoteESP8266.h>
#include <IRsend.h>

#define BROCHE_IR 19

struct MarqueTele { const char* nom; };
static const MarqueTele MARQUES[] = {
  { "Toutes" }, { "Samsung" }, { "LG" }, { "Philips" }, { "Sony" }, { "Panasonic" },
};
static const uint8_t NB_MARQUES = sizeof(MARQUES) / sizeof(MARQUES[0]);

static IRsend irEmetteur(BROCHE_IR);
static bool irPret = false;

inline void irPreparer() {
  // M5Unified peut avoir attaché G19 au PWM de la LED rouge : on le libère.
  ledcDetachPin(BROCHE_IR);
  pinMode(BROCHE_IR, OUTPUT);
  if (!irPret) { irEmetteur.begin(); irPret = true; }
}

static void irMarque(uint8_t m) {
  static uint8_t basculeRC = 0;
  switch (m) {
    case 1: irEmetteur.sendSAMSUNG(0xE0E040BF); break;
    case 2: irEmetteur.sendNEC(0x20DF10EF); break;
    case 3:  // Philips : RC6 et RC5 (les deux familles existent)
      basculeRC ^= 1;
      irEmetteur.sendRC6(basculeRC ? 0x1000C : 0x0C, kRC6Mode0Bits);
      delay(60);
      irEmetteur.sendRC5(basculeRC ? 0x80C : 0x00C, kRC5Bits);
      break;
    case 4: irEmetteur.sendSony(0xA90, 12, 2); break;
    case 5: irEmetteur.sendPanasonic(0x4004, 0x100BCBD); break;
  }
}

// Envoie « marche/arrêt » pour la marque choisie (0 = toutes, l'une après l'autre)
inline void irAllumerTele(uint8_t marque) {
  irPreparer();
  if (marque == 0) {
    for (uint8_t m = 1; m < NB_MARQUES; m++) { irMarque(m); delay(120); }
  } else {
    irMarque(marque);
  }
  digitalWrite(BROCHE_IR, LOW);
}
