// =====================================================================
//  Claudy — TEST de la carte de la bouche (Waveshare ESP32-S3-Touch-LCD-1.9)
//
//  Six pages. On passe à la suivante avec le bouton BOOT (ou les touches
//  1 à 6 dans le moniteur série à 115200) :
//    1. Écran     : couleurs pures, puis un cadre blanc qui doit toucher les
//                   4 bords sans être coupé (vérifie le décalage de 35 px)
//    2. Tactile   : un trait suit le doigt
//    3. Gyroscope : carte DEBOUT (comme dans la tête) : un fil à plomb et
//                   l'angle quand on la penche de côté ; barres accéléro/gyro
//    4. Bus I2C   : la liste des puces trouvées sur la carte
//    5. Son       : barre du micro (parle ou souffle) ; toucher l'écran = bip
//    6. Bouche    : la bouche de Claudy qui joue ses humeurs et animations,
//                   et qui penche quand on penche la carte (debout)
//  Tout s'affiche aussi dans le moniteur série.
// =====================================================================
#include <Arduino.h>
#include <Wire.h>
#include <driver/i2s.h>
#include <Arduino_GFX_Library.h>
#include "config_bouche.h"
#include "claudy_messages.h"
#include "animations_bouche.h"
#include "imu_bouche.h"

#define PIN_BOOT 0
// Son (d'après le schéma Waveshare ; s'il n'y a ni micro ni ampli sur la
// carte, la page 5 restera simplement à zéro)
#define PIN_AMP_BCLK 15
#define PIN_AMP_WS   16
#define PIN_AMP_DOUT 18
#define PIN_MIC_BCLK 5
#define PIN_MIC_WS   6
#define PIN_MIC_DIN  1

Arduino_DataBus* bus = new Arduino_ESP32SPI(PIN_LCD_DC, PIN_LCD_CS, PIN_LCD_SCK, PIN_LCD_MOSI, GFX_NOT_DEFINED);
Arduino_ST7789* ecran = new Arduino_ST7789(bus, PIN_LCD_RST, ROTATION_ECRAN, true, 170, 320, 35, 0, 35, 0);
Arduino_Canvas* toile = nullptr;
const int L = 320, H = 170;

int page = 1;
uint32_t debutPage = 0;

// ---------------------------------------------------------------------
//  I2C
// ---------------------------------------------------------------------
bool i2cLire(uint8_t adr, uint8_t reg, uint8_t* d, int n) {
  Wire.beginTransmission(adr); Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(adr, (uint8_t)n) != n) return false;
  for (int i = 0; i < n; i++) d[i] = Wire.read();
  return true;
}
bool i2cEcrire(uint8_t adr, uint8_t reg, uint8_t v) {
  Wire.beginTransmission(adr); Wire.write(reg); Wire.write(v);
  return Wire.endTransmission() == 0;
}
const char* nomPuce(uint8_t a) {
  switch (a) {
    case 0x15: return "CST816 tactile";
    case 0x6A: case 0x6B: return "QMI8658 gyroscope";
    case 0x51: return "PCF85063 horloge";
    case 0x34: return "AXP2101 alimentation";
    case 0x18: return "ES8311 son";
    case 0x40: return "ES7210 micros";
    case 0x20: return "TCA9554 extension";
    default: return "?";
  }
}
uint8_t trouvees[32]; int nbTrouvees = 0;
void scannerI2C() {
  nbTrouvees = 0;
  for (uint8_t a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0 && nbTrouvees < 32) trouvees[nbTrouvees++] = a;
  }
  Serial.printf("I2C (SDA %d, SCL %d) : %d puce(s)\n", PIN_TOUCH_SDA, PIN_TOUCH_SCL, nbTrouvees);
  for (int i = 0; i < nbTrouvees; i++) Serial.printf("  0x%02X  %s\n", trouvees[i], nomPuce(trouvees[i]));
}

// ---------------------------------------------------------------------
//  Gyroscope QMI8658
// ---------------------------------------------------------------------
bool imuOk = false; uint8_t imuAdr = 0x6B;
ImuBouche imu2;
float ax, ay, az, gx, gy, gz, tempC;
void imuDemarrer() {
  for (uint8_t a : { (uint8_t)0x6B, (uint8_t)0x6A }) {
    uint8_t id = 0;
    if (i2cLire(a, 0x00, &id, 1) && id == 0x05) { imuAdr = a; imuOk = true; break; }
  }
  Serial.printf("Gyroscope QMI8658 : %s\n", imuOk ? "OK" : "absent");
  if (!imuOk) return;
  i2cEcrire(imuAdr, 0x60, 0xB0); delay(20);
  i2cEcrire(imuAdr, 0x02, 0x60);
  i2cEcrire(imuAdr, 0x03, 0x16);   // ±4 g
  i2cEcrire(imuAdr, 0x04, 0x56);   // ±512 °/s
  i2cEcrire(imuAdr, 0x06, 0x00);
  i2cEcrire(imuAdr, 0x08, 0x03);
}
bool imuLire() {
  if (!imuOk) return false;
  uint8_t d[14];
  if (!i2cLire(imuAdr, 0x33, d, 14)) return false;
  auto m = [&](int i) { return (int16_t)(d[i] | (d[i + 1] << 8)); };
  tempC = m(0) / 256.0f;
  ax = m(2) / 8192.0f; ay = m(4) / 8192.0f; az = m(6) / 8192.0f;
  gx = m(8) / 64.0f; gy = m(10) / 64.0f; gz = m(12) / 64.0f;
  return true;
}

// ---------------------------------------------------------------------
//  Tactile CST816
// ---------------------------------------------------------------------
bool doigt = false; int tx = 0, ty = 0;      // coordonnées brutes
int ex = 0, ey = 0;                          // à l'écran (paysage)
uint32_t nbTouches = 0;
void tactileLire() {
  uint8_t d[5];
  if (!i2cLire(0x15, 0x02, d, 5)) { doigt = false; return; }
  bool p = (d[0] & 0x0F) > 0;
  if (p) {
    tx = ((d[1] & 0x0F) << 8) | d[2];
    ty = ((d[3] & 0x0F) << 8) | d[4];
    // la puce compte en portrait (170 x 320) ; l'écran est en paysage
    ex = ty; ey = 169 - tx;
    if (ROTATION_ECRAN == 3) { ex = 319 - ex; ey = 169 - ey; }
  }
  if (p && !doigt) nbTouches++;
  doigt = p;
}

// ---------------------------------------------------------------------
//  Son : micro INMP441 (I2S1) et ampli MAX98357 (I2S0)
// ---------------------------------------------------------------------
bool sonPret = false;
float niveauMicro = 0, picMicro = 0;
void sonDemarrer() {
  if (sonPret) return;
  i2s_config_t m = {};
  m.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX);
  m.sample_rate = 16000; m.bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT;
  m.channel_format = I2S_CHANNEL_FMT_ONLY_LEFT; m.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  m.dma_buf_count = 4; m.dma_buf_len = 256;
  i2s_pin_config_t pm = {};
  pm.mck_io_num = I2S_PIN_NO_CHANGE; pm.bck_io_num = PIN_MIC_BCLK; pm.ws_io_num = PIN_MIC_WS;
  pm.data_out_num = I2S_PIN_NO_CHANGE; pm.data_in_num = PIN_MIC_DIN;
  bool ok1 = i2s_driver_install(I2S_NUM_1, &m, 0, NULL) == ESP_OK && i2s_set_pin(I2S_NUM_1, &pm) == ESP_OK;

  i2s_config_t a = {};
  a.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX);
  a.sample_rate = 16000; a.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
  a.channel_format = I2S_CHANNEL_FMT_ONLY_LEFT; a.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  a.dma_buf_count = 4; a.dma_buf_len = 256; a.tx_desc_auto_clear = true;
  i2s_pin_config_t pa = {};
  pa.mck_io_num = I2S_PIN_NO_CHANGE; pa.bck_io_num = PIN_AMP_BCLK; pa.ws_io_num = PIN_AMP_WS;
  pa.data_out_num = PIN_AMP_DOUT; pa.data_in_num = I2S_PIN_NO_CHANGE;
  bool ok0 = i2s_driver_install(I2S_NUM_0, &a, 0, NULL) == ESP_OK && i2s_set_pin(I2S_NUM_0, &pa) == ESP_OK;
  Serial.printf("Son : micro %s, ampli %s\n", ok1 ? "demarre" : "echec", ok0 ? "demarre" : "echec");
  sonPret = true;
}
void microLire() {
  int32_t buf[256]; size_t n = 0;
  if (i2s_read(I2S_NUM_1, buf, sizeof(buf), &n, 0) != ESP_OK || n == 0) { niveauMicro *= 0.9f; return; }
  int k = n / 4; double moy = 0;
  for (int i = 0; i < k; i++) moy += buf[i] >> 14;
  moy /= k;
  double e = 0;
  for (int i = 0; i < k; i++) { double v = (buf[i] >> 14) - moy; e += v * v; }
  float rms = sqrtf(e / k);
  float niv = rms / 3000.0f; if (niv > 1) niv = 1;
  niveauMicro = niv > niveauMicro ? niv : niveauMicro * 0.92f + niv * 0.08f;
  if (niveauMicro > picMicro) picMicro = niveauMicro;
}
void bip(float freq, int ms) {
  int16_t s[256]; size_t w;
  int total = 16000 * ms / 1000, fait = 0; float ph = 0;
  while (fait < total) {
    int n = min(256, total - fait);
    for (int i = 0; i < n; i++) { s[i] = (int16_t)(sinf(ph) * 6000); ph += 6.2831853f * freq / 16000; }
    i2s_write(I2S_NUM_0, s, n * 2, &w, portMAX_DELAY);
    fait += n;
  }
}

// ---------------------------------------------------------------------
//  Pages
// ---------------------------------------------------------------------
void titre(const char* t, const char* aide) {
  toile->setTextColor(0xFFFF); toile->setTextSize(2); toile->setCursor(8, 8); toile->print(t);
  toile->setTextColor(0x8410); toile->setTextSize(1); toile->setCursor(8, 152); toile->print(aide);
}

void pageEcran(uint32_t t) {
  static const uint16_t C[] = { 0xF800, 0x07E0, 0x001F, 0xFFFF };
  if (t < 4000) { toile->fillScreen(C[t / 1000]); return; }
  toile->fillScreen(0x0000);
  // dégradés, à l'intérieur du cadre
  for (int x = 8; x < L - 8; x++) {
    int v = 40 + (x - 8) * 215 / (L - 17);
    toile->drawFastVLine(x, 36, 22, toile->color565(v, 0, 0));
    toile->drawFastVLine(x, 60, 22, toile->color565(0, v, 0));
    toile->drawFastVLine(x, 84, 22, toile->color565(0, 0, v));
    toile->drawFastVLine(x, 108, 22, toile->color565(v, v, v));
  }
  // le cadre : 1er pixel blanc, 2e rouge. Il doit être entier sur les 4 bords
  toile->drawRect(0, 0, L, H, 0xFFFF);
  toile->drawRect(1, 1, L - 2, H - 2, 0xF800);
  // repères jaunes dans les 4 coins
  for (int i = 0; i < 2; i++) {
    int x = i ? L - 1 : 0;
    for (int j = 0; j < 2; j++) {
      int y = j ? H - 1 : 0;
      toile->fillRect(i ? x - 11 : x, j ? y - 2 : y, 12, 3, 0xFFE0);
      toile->fillRect(i ? x - 2 : x, j ? y - 11 : y, 3, 12, 0xFFE0);
    }
  }
  titre("1 ECRAN", "Cadre + 4 coins jaunes visibles ?  BOOT = suite");
}

void pageTactile(uint32_t t) {
  static int px[200], py[200], n = 0;
  if (t < 50) n = 0;
  toile->fillScreen(0x0000);
  if (doigt) { px[n % 200] = ex; py[n % 200] = ey; n++; }
  int m = n < 200 ? n : 200;
  for (int i = 0; i < m; i++) toile->fillCircle(px[(n - 1 - i) % 200], py[(n - 1 - i) % 200], 5, toile->color565(40, 190, 255));
  if (doigt) toile->drawCircle(ex, ey, 14, 0xFFFF);
  titre("2 TACTILE", "Dessine avec le doigt.  BOOT = suite");
  toile->setTextSize(1); toile->setTextColor(0xFFFF); toile->setCursor(6, 28);
  toile->printf("touches : %lu   brut x=%d y=%d   ecran x=%d y=%d", (unsigned long)nbTouches, tx, ty, ex, ey);
}

void barre(int y, const char* nom, float v, float max, uint16_t c) {
  toile->setTextColor(0xFFFF); toile->setTextSize(1); toile->setCursor(170, y); toile->print(nom);
  int cx = 245, w = 70;
  toile->drawRect(cx - w / 2, y - 1, w, 10, 0x4208);
  int l = (int)(v / max * w / 2); if (l > w / 2) l = w / 2; if (l < -w / 2) l = -w / 2;
  if (l >= 0) toile->fillRect(cx, y, l, 8, c); else toile->fillRect(cx + l, y, -l, 8, c);
}

void pageGyro(uint32_t t) {
  toile->fillScreen(0x0000);
  titre("3 GYROSCOPE", "Carte debout, penche-la de cote.  BOOT = suite");
  if (!imuOk) { toile->setTextSize(2); toile->setTextColor(0xF800); toile->setCursor(10, 70); toile->print("QMI8658 absent"); return; }
  imuLire();
  // fil à plomb : la carte est tenue DEBOUT, comme dans la tête
  static uint32_t dernier = 0; uint32_t m = millis();
  float dt = (m - dernier) / 1000.0f; dernier = m; if (dt > 0.1f) dt = 0.1f;
  if (t < 50) imu2.prendreRepos();               // zéro = position en arrivant sur la page
  imu2.majRoulis(dt, 0);
  int cx = 80, cy = 92, R = 55;
  toile->drawCircle(cx, cy, R, 0x8410);
  if (imu2.aPlat()) {
    toile->setTextSize(1); toile->setTextColor(0xFFE0); toile->setCursor(18, 86); toile->print("mets la carte debout");
  } else {
    float a = imu2.roulis;
    int lx = cx + (int)(sinf(a) * (R - 6)), ly = cy + (int)(cosf(a) * (R - 6));
    toile->drawLine(cx, cy, lx, ly, 0xFFFF); toile->drawLine(cx + 1, cy, lx + 1, ly, 0xFFFF);
    toile->fillCircle(lx, ly, 7, toile->color565(70, 235, 170));
    toile->drawFastVLine(cx, cy, R, 0x4208);
    toile->setTextSize(2); toile->setTextColor(0xFFFF); toile->setCursor(cx - 30, cy - 40);
    toile->printf("%+3d", (int)(a * 57.3f)); toile->setTextSize(1); toile->print(" deg");
  }
  barre(40, "acc X", ax, 1.2f, 0xF800); barre(54, "acc Y", ay, 1.2f, 0x07E0); barre(68, "acc Z", az, 1.2f, 0x041F);
  barre(90, "gyr X", gx, 300, 0xF800); barre(104, "gyr Y", gy, 300, 0x07E0); barre(118, "gyr Z", gz, 300, 0x041F);
  toile->setCursor(170, 138); toile->setTextColor(0xFFFF);
  toile->printf("%.2f %.2f %.2f g  %.1f C", ax, ay, az, tempC);
}

void pageI2C(uint32_t t) {
  toile->fillScreen(0x0000);
  titre("4 BUS I2C", "Puces trouvees sur SDA 47 / SCL 48.  BOOT = suite");
  toile->setTextSize(1);
  for (int i = 0; i < nbTrouvees && i < 10; i++) {
    toile->setCursor(10, 34 + i * 12); toile->setTextColor(0xFFFF);
    toile->printf("0x%02X  %s", trouvees[i], nomPuce(trouvees[i]));
  }
  if (!nbTrouvees) { toile->setCursor(10, 40); toile->setTextColor(0xF800); toile->print("aucune puce trouvee"); }
}

void pageSon(uint32_t t) {
  sonDemarrer();
  microLire();
  toile->fillScreen(0x0000);
  titre("5 SON", "Parle ou souffle : la barre monte. Touche = bip.  BOOT = suite");
  toile->drawRect(20, 60, 280, 30, 0x8410);
  toile->fillRect(22, 62, (int)(276 * niveauMicro), 26, toile->color565(70, 235, 170));
  int xp = 22 + (int)(276 * picMicro); toile->drawFastVLine(xp, 58, 34, 0xFFE0);
  toile->setTextSize(1); toile->setTextColor(0xFFFF); toile->setCursor(20, 100);
  toile->printf("micro : %3d %%   (pic %3d %%)", (int)(niveauMicro * 100), (int)(picMicro * 100));
  toile->setCursor(20, 116); toile->print("Sans micro ni ampli sur la carte, rien ne bouge : c'est normal.");
  static bool avant = false;
  if (doigt && !avant) { toile->flush(); bip(880, 200); bip(1320, 200); Serial.println("Bip !"); }
  avant = doigt;
}

// page 6 : la bouche
DessinBouche dessinB; AnimateurBouche animB;
FormeBouche formeB; uint8_t humeurB = 0; uint32_t prochHumeur = 0, prochAnim = 0, dernierB = 0;
void pageBouche(uint32_t t) {
  uint32_t m = millis();
  float dt = (m - dernierB) / 1000.0f; if (dt > 0.1f) dt = 0.1f; dernierB = m;
  if (t < 50) { formeB = formeBouche(0); prochHumeur = m + 3000; prochAnim = m + 6000; }
  if (m > prochHumeur) { humeurB = (humeurB + 1) % EXPR_NB; prochHumeur = m + 4000; Serial.printf("Bouche : %s\n", NOMS_HUMEURS_BOUCHE[humeurB]); }
  if (m > prochAnim) {
    static uint8_t a = 0; a = a % (ANIM_NB - 1) + 1;
    animB.lancer(a, m); prochAnim = m + DUREES_ANIM[a] + 2500;
    Serial.printf("Animation %d : %s\n", a, NOMS_ANIMS[a]);
  }
  melangerForme(formeB, formeBouche(humeurB), 1 - expf(-dt / 0.09f));
  ImageBouche im; imageBoucheParDefaut(im);
  im.forme = formeB;
  if (humeurB == EXPR_FACHE) im.modeDents = DENTS_SEPAREES;
  if (imu2.ok) { if (t < 50) imu2.prendreRepos(); imu2.majRoulis(dt, 6); im.angle = imu2.roulis * 0.6f; }   // penche avec la tête
  if (doigt) animB.lancer(ANIM_RIRE, m);
  animB.appliquer(m, dt, im);
  im.y += DECALAGE_Y; agrandirBouche(im, ECHELLE_BOUCHE);
  dessinB.dessiner(toile->getFramebuffer(), im);
}

void changerPage(int p) {
  page = p; debutPage = millis();
  static const char* N[] = { "", "ecran", "tactile", "gyroscope", "bus I2C", "son", "bouche" };
  Serial.printf("--- Page %d : %s\n", page, N[page]);
}

void setup() {
  Serial.begin(115200);
  delay(400);
  Serial.printf("\nClaudy : TEST de la carte de la bouche (messages rev %d)\n", CLAUDY_MESSAGES_REVISION);
  pinMode(PIN_BOOT, INPUT_PULLUP);
  ledcSetup(0, 5000, 8); ledcAttachPin(PIN_LCD_BL, 0);
  ledcWrite(0, RETRO_ACTIF_BAS ? 255 - LUMINOSITE_DEPART : LUMINOSITE_DEPART);
  if (!ecran->begin(VITESSE_SPI)) Serial.println("Ecran : echec d'initialisation");
  toile = new Arduino_Canvas(L, H, ecran);
  if (!toile->begin(GFX_SKIP_OUTPUT_BEGIN)) Serial.println("Memoire : echec de l'image");
  Serial.printf("Ecran : ST7789 %dx%d, SPI %d MHz, retroeclairage actif %s\n", L, H, VITESSE_SPI / 1000000,
                RETRO_ACTIF_BAS ? "bas" : "haut");
  pinMode(PIN_TOUCH_RST, OUTPUT); digitalWrite(PIN_TOUCH_RST, LOW); delay(10); digitalWrite(PIN_TOUCH_RST, HIGH); delay(60);
  Wire.begin(PIN_TOUCH_SDA, PIN_TOUCH_SCL, 400000);
  scannerI2C();
  imuDemarrer();
  imu2.ok = imuOk; imu2.adr = imuAdr;
  Serial.printf("Memoire libre : %u octets, PSRAM : %u octets\n", (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getPsramSize());
  changerPage(1);
}

void loop() {
  // bouton BOOT : page suivante
  static bool avant = true; static uint32_t tBouton = 0;
  bool b = digitalRead(PIN_BOOT);
  if (!b && avant && millis() - tBouton > 250) { tBouton = millis(); changerPage(page % 6 + 1); }
  avant = b;
  while (Serial.available()) { char c = Serial.read(); if (c >= '1' && c <= '6') changerPage(c - '0'); }

  tactileLire();
  static bool doigtAvant = false;
  if (doigt && !doigtAvant) Serial.printf("Touche : brut x=%d y=%d -> ecran x=%d y=%d\n", tx, ty, ex, ey);
  doigtAvant = doigt;

  uint32_t t = millis() - debutPage;
  switch (page) {
    case 1: pageEcran(t); break;
    case 2: pageTactile(t); break;
    case 3: pageGyro(t); break;
    case 4: pageI2C(t); break;
    case 5: pageSon(t); break;
    case 6: pageBouche(t); break;
  }
  toile->flush();

  static uint32_t journal = 0;
  if (page == 3 && imuOk && millis() - journal > 500) {
    journal = millis();
    Serial.printf("acc %.2f %.2f %.2f g  gyr %.0f %.0f %.0f dps  %.1f C\n", ax, ay, az, gx, gy, gz, tempC);
  }
  delay(15);
}
