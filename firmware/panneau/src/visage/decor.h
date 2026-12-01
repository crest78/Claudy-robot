// =====================================================================
//  decor.h — décor animé derrière Claudy, selon son humeur
//
//    triste  : pluie            endormi : étoiles qui scintillent + « z »
//    fâché   : flammes          content : confettis
//    surpris : gerbe d'étincelles   curieux : « ? » qui flottent
//    neutre  : rien (écran calme)
//
//  Léger : 48 particules max (~1 Ko de RAM), dessinées en couleurs
//  sombres pour que les yeux restent bien lisibles.
//  Inclus par main.cpp (utilise image, rgb(), Expression).
// =====================================================================
#pragma once

#define DECOR_MAX_PARTICULES 48

struct Particule {
  float x, y, vx, vy;
  uint8_t vie;        // 0 = libre
  uint8_t teinte;     // utilisé pour les confettis / étincelles
};

Particule particules[DECOR_MAX_PARTICULES];
Expression decorExpression = NEUTRE;
int decorLargeur = ECRAN_LARGEUR;   // zone couverte (réduite si l'acolyte est là)

// Étoiles fixes (position tirée au hasard une fois)
const int NB_ETOILES = 24;
uint8_t etoileX[NB_ETOILES], etoileY[NB_ETOILES], etoilePhase[NB_ETOILES];

Particule* nouvelleParticule() {
  for (auto& p : particules) if (p.vie == 0) return &p;
  return nullptr;
}

uint16_t teinteVersCouleur(uint8_t h, uint8_t lum) {
  // petite roue de couleurs, lum 0..255
  uint8_t r, g, b;
  if (h < 85)       { r = 255 - h * 3; g = h * 3;         b = 0; }
  else if (h < 170) { h -= 85; r = 0;  g = 255 - h * 3;   b = h * 3; }
  else              { h -= 170; r = h * 3; g = 0;         b = 255 - h * 3; }
  return rgb(r * lum / 255, g * lum / 255, b * lum / 255);
}

void decorChangerHumeur(Expression e, int largeurZone) {
  decorExpression = e;
  decorLargeur = largeurZone;
  for (auto& p : particules) p.vie = 0;
  if (e == ENDORMI) {
    for (int i = 0; i < NB_ETOILES; i++) {
      etoileX[i] = random(0, ECRAN_LARGEUR);
      etoileY[i] = random(0, 40);
      etoilePhase[i] = random(0, 256);
    }
  }
  if (e == SURPRIS) {             // gerbe d'étincelles depuis le centre
    for (int i = 0; i < 28; i++) {
      Particule* p = nouvelleParticule(); if (!p) break;
      float a = random(0, 628) / 100.0f, v = random(15, 40) / 10.0f;
      *p = { decorLargeur / 2.0f, 30, cosf(a) * v, sinf(a) * v, (uint8_t)random(20, 40), (uint8_t)random(20, 60) };
    }
  }
}

void decorMettreAJourEtDessiner(uint32_t t) {
  // ---- naissance de nouvelles particules ----
  Particule* p = nullptr;
  switch (decorExpression) {
    case TRISTE:
      for (int k = 0; k < 2; k++) if ((p = nouvelleParticule()))
        *p = { (float)random(0, decorLargeur), -3, -0.3f, random(18, 28) / 10.0f, 60, 0 };
      break;
    case FACHE:
      if ((p = nouvelleParticule()))
        *p = { (float)random(0, decorLargeur), 64, random(-3, 4) / 10.0f, -random(6, 14) / 10.0f, (uint8_t)random(25, 45), 0 };
      break;
    case CONTENT:
      if (random(3) == 0 && (p = nouvelleParticule()))
        *p = { (float)random(0, decorLargeur), -2, random(-3, 4) / 10.0f, random(4, 9) / 10.0f, 140, (uint8_t)random(0, 256) };
      break;
    case ENDORMI:
      if (random(70) == 0 && (p = nouvelleParticule()))   // un « z » de temps en temps
        *p = { decorLargeur / 2.0f + 30, 14, 0.25f, -0.2f, 90, 0 };
      break;
    case CURIEUX:
      if (random(60) == 0 && (p = nouvelleParticule()))
        *p = { (float)random(4, decorLargeur - 8), 50, 0, -0.3f, 100, 0 };
      break;
    default: break;
  }

  // ---- étoiles (endormi) ----
  if (decorExpression == ENDORMI) {
    for (int i = 0; i < NB_ETOILES; i++) {
      uint8_t l = 30 + (uint8_t)(40 * (1 + sinf(t / 400.0f + etoilePhase[i])));
      image.drawPixel(etoileX[i], etoileY[i], rgb(l, l, l * 3 / 4));
    }
  }

  // ---- mouvement + dessin ----
  for (auto& q : particules) {
    if (q.vie == 0) continue;
    q.x += q.vx; q.y += q.vy; q.vie--;
    if (q.y > ECRAN_HAUTEUR + 2 || q.y < -10 || q.x < -4 || q.x > ECRAN_LARGEUR + 4) { q.vie = 0; continue; }
    int x = (int)q.x, y = (int)q.y;
    switch (decorExpression) {
      case TRISTE:                                   // goutte = petit trait bleu
        image.drawFastVLine(x, y, 3, rgb(20, 40, 110));
        break;
      case FACHE: {                                  // flamme : jaune -> rouge -> braise
        uint8_t v = q.vie * 6 > 255 ? 255 : q.vie * 6;
        image.drawPixel(x, y, rgb(v, v * v / 600, 0));
        image.drawPixel(x, y + 1, rgb(v / 2, 0, 0));
        q.vx += random(-2, 3) / 20.0f;
        break;
      }
      case CONTENT:
        image.drawPixel(x, y, teinteVersCouleur(q.teinte, 120));
        break;
      case SURPRIS:
        image.drawPixel(x, y, rgb(q.vie * 6, q.vie * 6, q.vie * 2));
        q.vx *= 0.94f; q.vy *= 0.94f;
        break;
      case ENDORMI:                                  // « z » qui monte
        image.setTextSize(1);
        image.setTextColor(rgb(60, 60, 120));
        image.setCursor(x, y);
        image.print('z');
        break;
      case CURIEUX:
        image.setTextSize(1);
        image.setTextColor(rgb(90, 70, 0));
        image.setCursor(x, y);
        image.print('?');
        break;
      default: q.vie = 0; break;
    }
  }
}
