// =====================================================================
//  parole.h — la bouche qui parle
//
//  Deux façons de la faire parler :
//   - le cerveau envoie le volume du son (ClaudyParoleMsg) ~25 fois par
//     seconde pendant que Claudy parle : la bouche s'ouvre avec la voix ;
//   - « blabla » : la bouche fait semblant (démo, ou touche p au clavier).
//  La forme de la bouche garde l'humeur : un Claudy triste parle triste.
// =====================================================================
#pragma once
#include "dessin_bouche.h"

class Parole {
public:
  // Message du cerveau. maintenant en ms.
  void recevoir(uint8_t ouverture, uint8_t voyelle, bool parle, uint32_t maintenant) {
    if (!parle) { distantJusqua = 0; cibleA = 0; return; }
    distantJusqua = maintenant + 300;
    cibleA = ouverture / 255.0f;
    voy = voyelle;
  }

  // Faire semblant de parler pendant dureeMs
  void blabla(uint32_t maintenant, uint32_t dureeMs) {
    blablaJusqua = maintenant + dureeMs;
    prochaineSyllabe = maintenant;
  }
  void silence() { blablaJusqua = 0; distantJusqua = 0; cibleA = 0; }

  bool parle(uint32_t maintenant) const {
    return (int32_t)(distantJusqua - maintenant) > 0 || (int32_t)(blablaJusqua - maintenant) > 0;
  }

  // dt en secondes. Modifie la forme de la bouche.
  void appliquer(uint32_t maintenant, float dt, ImageBouche& im) {
    bool distant = (int32_t)(distantJusqua - maintenant) > 0;
    bool faux = !distant && (int32_t)(blablaJusqua - maintenant) > 0;
    if (!distant && !faux) cibleA = 0;
    if (faux && (int32_t)(maintenant - prochaineSyllabe) >= 0) syllabe(maintenant);

    // ouverture lissée : s'ouvre vite, se referme un peu moins vite
    float k = cibleA > a ? 1 - expf(-dt / 0.035f) : 1 - expf(-dt / 0.07f);
    a += (cibleA - a) * k;
    // présence de la parole (fondu d'entrée / sortie)
    float p = (distant || faux) ? 1.0f : 0.0f;
    presence += (p - presence) * (1 - expf(-dt / 0.12f));
    if (presence < 0.01f && a < 0.01f) return;

    FormeBouche f = im.forme;
    uint8_t v = voy;
    if (v == VOY_AUTO) v = a > 0.62f ? VOY_A : (a > 0.3f ? VOY_E : VOY_O);
    // on part d'une bouche « au repos » de la même humeur, puis on ouvre
    float sourire = f.sourire * 0.7f;
    float larg = f.largeur < 50 ? 50 : (f.largeur > 100 ? 100 : f.largeur);
    f.sourire = sourire; f.penche *= 0.5f; f.fossettes *= 0.6f;
    switch (v) {
      case VOY_A:
        f.largeur = larg * (1 - 0.12f * a); f.ouvHaut = 5 + 8 * a; f.ouvBas = 14 + 40 * a;
        f.rondeur = 0.75f; f.dents = 0.45f; f.langue = 0.65f; break;
      case VOY_E:
        f.largeur = larg * (1 + 0.08f * a); f.ouvHaut = 3 + 5 * a; f.ouvBas = 12 + 22 * a;
        f.rondeur = 0.6f; f.dents = 0.9f; f.langue = 0.3f; break;
      case VOY_O:
        f.largeur = 22 + 10 * a; f.ouvHaut = 6 + 16 * a; f.ouvBas = 8 + 20 * a;
        f.rondeur = 0.5f; f.dents = 0; f.langue = 0.3f; f.sourire = 0; f.fossettes = 0; break;
      case VOY_M:
        f.largeur = larg * 0.9f; f.ouvHaut = 0; f.ouvBas = 0; f.rondeur = 1; break;
      case VOY_F:
        f.largeur = larg * 0.85f; f.ouvHaut = 2; f.ouvBas = 9 + 6 * a;
        f.rondeur = 0.6f; f.dents = 1; f.langue = 0; break;
    }
    melangerForme(im.forme, f, presence);
  }

private:
  uint32_t distantJusqua = 0, blablaJusqua = 0, prochaineSyllabe = 0;
  float cibleA = 0, a = 0, presence = 0;
  uint8_t voy = VOY_AUTO;
  uint32_t alea = 0x2545F491;
  int syllabesMot = 0;

  float hasard(float x, float y) {
    alea ^= alea << 13; alea ^= alea >> 17; alea ^= alea << 5;
    return x + (y - x) * ((alea & 0xFFFFFF) / 16777216.0f);
  }

  void syllabe(uint32_t maintenant) {
    if (syllabesMot <= 0) {                  // nouveau mot, après une petite pause
      syllabesMot = (int)hasard(1, 4.99f);
      cibleA = 0; voy = VOY_M;
      prochaineSyllabe = maintenant + (uint32_t)hasard(60, 220);
      return;
    }
    syllabesMot--;
    float r = hasard(0, 1);
    voy = r < 0.38f ? VOY_A : (r < 0.66f ? VOY_E : (r < 0.86f ? VOY_O : (r < 0.94f ? VOY_F : VOY_M)));
    cibleA = hasard(0.35f, 1.0f);
    prochaineSyllabe = maintenant + (uint32_t)hasard(110, 210);
  }
};
