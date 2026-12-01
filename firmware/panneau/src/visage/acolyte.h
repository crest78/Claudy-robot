// =====================================================================
//  acolyte.h — « Pixel », le petit chat qui vit sur la dalle de droite
//
//  Il réagit à l'humeur de Claudy :
//    neutre  : assis, la queue qui balance, il cligne des yeux
//    content : il sautille en rythme, yeux ^^, petit cœur
//    triste  : oreilles basses, il regarde par terre
//    fâché   : poils hérissés, il tremble
//    surpris : grand bond + « ! »
//    endormi : couché en boule, il respire, « z »
//    curieux : tête penchée vers Claudy + « ? »
//
//  Dessiné avec des formes simples : aucune image, quasi rien en RAM.
//  Inclus par main.cpp (utilise image, rgb(), Expression).
// =====================================================================
#pragma once

#define ACOLYTE_ZONE_X   (ECRAN_LARGEUR - DALLE_LARGEUR)   // 128 : début de la dalle de droite
#define ACOLYTE_CX       (ACOLYTE_ZONE_X + DALLE_LARGEUR / 2)
#define ACOLYTE_SOL      62

Expression acolyteHumeur = NEUTRE;
uint32_t acolyteDepuis = 0;          // moment du changement d'humeur
uint32_t acolyteProchainClin = 0;
uint32_t acolyteFinClin = 0;
bool acolyteParle = false;           // pendant sa réplique : il regarde Claudy et ouvre la bouche

void acolyteChangerHumeur(Expression e, uint32_t t) {
  acolyteHumeur = e;
  acolyteDepuis = t;
}

void dessinerCoeur(int x, int y, uint16_t c) {
  image.fillCircle(x - 2, y, 2, c);
  image.fillCircle(x + 2, y, 2, c);
  image.fillTriangle(x - 4, y + 1, x + 4, y + 1, x, y + 5, c);
}

void acolyteDessiner(uint32_t t) {
  const uint16_t pelage = rgb(255, 120, 10);
  const uint16_t clair  = rgb(255, 190, 120);
  const uint16_t noir   = 0;
  uint32_t dt = t - acolyteDepuis;

  // ---- posture selon l'humeur ----
  int saut = 0, tremble = 0, teteDx = 0, teteDy = 0;
  bool couche = false, oreillesBasses = false, herisse = false;
  float queue = sinf(t / 500.0f) * 0.6f;   // angle de la queue

  switch (acolyteHumeur) {
    case CONTENT:
      saut = -(int)(fabsf(sinf(t / 180.0f)) * 7);
      queue = sinf(t / 120.0f) * 0.9f;
      break;
    case TRISTE:
      oreillesBasses = true; teteDy = 3; queue = 1.3f;    // queue tombante
      break;
    case FACHE:
      herisse = true; tremble = (t / 40) % 2 ? 1 : -1; queue = -1.2f;  // queue dressée
      break;
    case SURPRIS:
      if (dt < 600) { float p = dt / 600.0f; saut = -(int)(4 * 14 * p * (1 - p)); }
      queue = -1.4f;
      break;
    case ENDORMI:
      couche = true; queue = 1.5f;
      break;
    case CURIEUX:
      teteDx = -4; teteDy = 1;                          // penché vers Claudy
      break;
    default: break;
  }
  int cx = ACOLYTE_CX + tremble;
  int sol = ACOLYTE_SOL + saut;

  // ---- clignement ----
  if (t > acolyteProchainClin) { acolyteFinClin = t + 130; acolyteProchainClin = t + random(2500, 7000); }
  bool yeuxFermes = (t < acolyteFinClin) || couche;

  // ---- corps ----
  int corpsH = couche ? 10 + (int)(sinf(t / 700.0f) * 1.5f) : 16;
  int corpsW = couche ? 32 : 22;
  int corpsY = sol - corpsH;
  image.fillRoundRect(cx - corpsW / 2, corpsY, corpsW, corpsH, 6, pelage);
  image.fillRoundRect(cx - corpsW / 2 + 5, corpsY + 4, corpsW - 10, corpsH - 5, 4, clair);   // ventre
  if (!couche) {                                             // pattes avant
    image.fillRect(cx - 7, sol - 3, 4, 3, pelage);
    image.fillRect(cx + 3, sol - 3, 4, 3, pelage);
  }
  if (herisse) {                                             // poils hérissés sur le dos
    for (int i = -8; i <= 8; i += 4)
      image.fillTriangle(cx + i - 2, corpsY + 1, cx + i + 2, corpsY + 1, cx + i, corpsY - 3, pelage);
  }

  // ---- queue (3 segments qui suivent l'angle) ----
  float qx = cx + corpsW / 2 - 2, qy = sol - 4;
  for (int s = 0; s < 3; s++) {
    float a = -1.2f + queue + s * 0.35f * (queue > 0 ? 1 : -1);
    float nx = qx + cosf(a) * 5, ny = qy + sinf(a) * 5;
    image.drawLine((int)qx, (int)qy, (int)nx, (int)ny, pelage);
    image.drawLine((int)qx, (int)qy - 1, (int)nx, (int)ny - 1, pelage);
    qx = nx; qy = ny;
  }

  // ---- tête ----
  int tx = cx + teteDx + (couche ? -12 : 0);
  int ty = (couche ? sol - 9 : corpsY - 7) + teteDy;
  image.fillCircle(tx, ty, 9, pelage);
  if (oreillesBasses) {
    image.fillTriangle(tx - 9, ty - 3, tx - 4, ty - 7, tx - 13, ty + 1, pelage);
    image.fillTriangle(tx + 9, ty - 3, tx + 4, ty - 7, tx + 13, ty + 1, pelage);
  } else {
    image.fillTriangle(tx - 9, ty - 4, tx - 2, ty - 8, tx - 8, ty - 15, pelage);
    image.fillTriangle(tx + 9, ty - 4, tx + 2, ty - 8, tx + 8, ty - 15, pelage);
    image.fillTriangle(tx - 7, ty - 6, tx - 4, ty - 8, tx - 7, ty - 11, clair);
    image.fillTriangle(tx + 7, ty - 6, tx + 4, ty - 8, tx + 7, ty - 11, clair);
  }

  // ---- yeux : regardent vers Claudy (à gauche) ----
  int ox = (acolyteParle || acolyteHumeur == CURIEUX) ? -2 : -1;
  int oy = (acolyteHumeur == TRISTE) ? 1 : 0;
  if (yeuxFermes) {
    image.drawFastHLine(tx - 6, ty + 1, 4, noir);
    image.drawFastHLine(tx + 2, ty + 1, 4, noir);
  } else if (acolyteHumeur == CONTENT) {                     // yeux ^^
    image.drawLine(tx - 6, ty + 1, tx - 4, ty - 1, noir); image.drawLine(tx - 4, ty - 1, tx - 2, ty + 1, noir);
    image.drawLine(tx + 2, ty + 1, tx + 4, ty - 1, noir); image.drawLine(tx + 4, ty - 1, tx + 6, ty + 1, noir);
  } else {
    int h = (acolyteHumeur == SURPRIS) ? 4 : (acolyteHumeur == FACHE ? 2 : 3);
    image.fillRect(tx - 5 + ox, ty - 1 + oy, 2, h, noir);
    image.fillRect(tx + 3 + ox, ty - 1 + oy, 2, h, noir);
    if (acolyteHumeur == FACHE) {                            // sourcils froncés
      image.drawLine(tx - 7, ty - 4, tx - 2, ty - 2, noir);
      image.drawLine(tx + 7, ty - 4, tx + 2, ty - 2, noir);
    }
  }
  // museau + bouche
  image.drawPixel(tx, ty + 3, rgb(255, 60, 120));
  if (acolyteParle && (t / 150) % 2) image.fillRect(tx - 1, ty + 5, 3, 2, noir);
  else image.drawFastHLine(tx - 2, ty + 5, 5, rgb(120, 50, 0));
  // moustaches
  image.drawFastHLine(tx - 13, ty + 3, 5, clair);
  image.drawFastHLine(tx + 9, ty + 3, 5, clair);

  // ---- petits signes au-dessus de la tête ----
  int sx = tx + 10, sy = ty - 22;
  image.setTextSize(1);
  switch (acolyteHumeur) {
    case CONTENT: if ((t / 600) % 2) dessinerCoeur(sx, sy + 4, rgb(255, 40, 90)); break;
    case SURPRIS: image.setTextColor(rgb(255, 255, 0)); image.setCursor(sx, sy); image.print('!'); break;
    case CURIEUX: image.setTextColor(rgb(255, 255, 255)); image.setCursor(sx, sy); image.print('?'); break;
    case ENDORMI: image.setTextColor(rgb(120, 120, 255)); image.setCursor(tx + 6, ty - 12 - (int)((t / 120) % 8)); image.print('z'); break;
    case FACHE:   image.setTextColor(rgb(255, 0, 0)); image.setCursor(sx, sy); image.print('#'); break;
    default: break;
  }
}
