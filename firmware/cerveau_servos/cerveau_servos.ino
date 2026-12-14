// =====================================================================
//  Claudy : TEST DES SERVOS (cerveau ESP32-S3-DevKitC-1 N16R8, dans la tête)
//
//   S0 cou (rotation)      -> PCA9685 voie 0   (servo debout dans le torse)
//   S1 tête (inclinaison)  -> PCA9685 voie 1   (mettre -1 dans VOIE[] pour le GPIO 4)
//   S2 bras droit          -> PCA9685 voie 2   (épaule droite du torse)
//   S3 bras gauche         -> PCA9685 voie 3   (épaule gauche du torse)
//   PCA9685 en I2C : SDA GPIO 8, SCL GPIO 9, adresse 0x40 (bus partagé plus
//   tard avec le VL53L5CX, adresse 0x29 : pas de conflit).
//
//  Moniteur série 115200, fin de ligne "Nouvelle ligne" :
//    m          position de MONTAGE (cou 0, tête 0, bras le long du corps)
//    d          démo douce (oui, non, coucou, bras levés)
//    0 45       S0 à +45°   (1 30 = tête, 2 -90 = bras droit, 3 -90 = bras gauche)
//    v 120      vitesse en °/s (max 240)
//    t 2 5      réglage fin : S2 décalé de +5° (à reporter dans REGLAGE[])
//    x          relâche tous les servos (plus de couple)
//    i          scan du bus I2C
//  Bouton BOOT de la carte (après le démarrage) = démo, sans moniteur série.
//
//  Angles de Claudy (limites du firmware/README) :
//    cou −90..+90, tête −25..+25 (±20 si le cou dépasse 30°), bras −120..+10
//    (bras : 0 = le long du corps, −120 = levé devant, +10 = un peu en arrière)
//
//  Bibliothèques : "Adafruit PWM Servo Driver Library", "ESP32Servo".
//  Cœur ESP32 2.0.17. Voir compiler_arduino_cli.bat.
// =====================================================================
#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>
#include <ESP32Servo.h>

#define PIN_SDA   8
#define PIN_SCL   9
#define PIN_S1    4
#define PCA_ADDR  0x40
#define PIN_BOOT  0          // bouton BOOT de la carte : lance la démo

// ---- configuration des 4 servos ----
//                         cou    tête   bras D  bras G
const int   VOIE[4]     = {  0,     1,     2,      3   };   // -1 = sur le GPIO 4 du cerveau
const float MINI[4]     = {-90,   -25,  -120,   -120   };
const float MAXI[4]     = { 90,    25,    10,     10   };
const float MILIEU[4]   = {  0,     0,   -55,    -55   };   // angle de Claudy quand le servo est à mi-course
const int   SENS[4]     = {  1,     1,     1,     -1   };   // bras gauche monté en miroir
float       REGLAGE[4]  = {  0,     0,     0,      0   };   // réglage fin en degrés servo (commande t)

const char* NOM[4] = {"cou", "tete", "bras droit", "bras gauche"};

Adafruit_PWMServoDriver pca(PCA_ADDR);
Servo s1;
float pos[4] = {0, 0, 0, 0}, cible[4] = {0, 0, 0, 0};
float vitesse = 120;          // °/s
bool actif = false;

float limite(int i, float a) {
  float mn = MINI[i], mx = MAXI[i];
  if (i == 1 && fabs(cible[0]) > 30) { mn = -20; mx = 20; }
  return constrain(a, mn, mx);
}

// angle de Claudy -> impulsion MG90S (500..2500 µs pour 180°)
int microsecondes(int i, float a) {
  float servo = SENS[i] * (a - MILIEU[i]) + REGLAGE[i];          // −90..+90
  servo = constrain(servo, -90, 90);
  return 1500 + (int)(servo * 1000.0f / 90.0f);
}

void ecrire(int i) {
  int us = microsecondes(i, pos[i]);
  if (VOIE[i] < 0) s1.writeMicroseconds(us);
  else pca.writeMicroseconds(VOIE[i], us);
}

void relacher() {
  for (int i = 0; i < 4; i++) if (VOIE[i] >= 0) pca.setPWM(VOIE[i], 0, 4096);
  s1.detach();
  actif = false;
  Serial.println("servos relâchés");
}

void activer() {
  if (actif) return;
  if (!s1.attached()) s1.attach(PIN_S1, 500, 2500);
  for (int i = 0; i < 4; i++) ecrire(i);
  actif = true;
}

void aller(int i, float a) { activer(); cible[i] = limite(i, a); }

bool arrive() { for (int i = 0; i < 4; i++) if (fabs(pos[i] - cible[i]) > 0.5) return false; return true; }

void miseAJour() {                       // toutes les 20 ms, rampe à vitesse constante
  static uint32_t t0 = 0;
  if (millis() - t0 < 20) return;
  t0 = millis();
  if (!actif) return;
  float pas = vitesse * 0.02f;
  for (int i = 0; i < 4; i++) {
    float e = cible[i] - pos[i];
    if (fabs(e) < 0.01f) continue;
    pos[i] += constrain(e, -pas, pas);
    ecrire(i);
  }
}

void attendre() { while (!arrive()) { miseAJour(); delay(1); } delay(150); }

void montage() {
  for (int i = 0; i < 4; i++) aller(i, 0);
  attendre();
  Serial.println("position de montage : cou 0, tête 0, bras le long du corps");
}

void demo() {
  Serial.println("démo...");
  montage();
  for (int k = 0; k < 2; k++) { aller(1, 15); attendre(); aller(1, -10); attendre(); }   // oui
  aller(1, 0);
  for (int k = 0; k < 2; k++) { aller(0, 40); attendre(); aller(0, -40); attendre(); }   // non
  aller(0, 0); attendre();
  aller(2, -110); attendre();                                                           // coucou du bras droit
  for (int k = 0; k < 3; k++) { aller(2, -80); attendre(); aller(2, -110); attendre(); }
  aller(2, 0); attendre();
  aller(2, -120); aller(3, -120); aller(1, 10); attendre(); delay(500);                // bras levés
  montage();
}

void scanI2C() {
  Serial.print("I2C :");
  for (int a = 1; a < 127; a++) { Wire.beginTransmission(a); if (Wire.endTransmission() == 0) Serial.printf(" 0x%02X", a); }
  Serial.println();
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BOOT, INPUT_PULLUP);
  delay(1500);
  Serial.println("\nClaudy - test des servos");
  Wire.begin(PIN_SDA, PIN_SCL, 400000);
  scanI2C();
  pca.begin();
  pca.setOscillatorFrequency(27000000);
  pca.setPWMFreq(50);
  ESP32PWM::allocateTimer(0);
  s1.setPeriodHertz(50);
  montage();
  Serial.println("commandes : m, d, 0..3 angle, v vitesse, t servo degrés, x, i");
}

void loop() {
  miseAJour();
  if (digitalRead(PIN_BOOT) == LOW) { delay(50); if (digitalRead(PIN_BOOT) == LOW) { demo(); while (digitalRead(PIN_BOOT) == LOW) delay(10); } }
  if (!Serial.available()) return;
  String l = Serial.readStringUntil('\n'); l.trim();
  if (!l.length()) return;
  char c = l[0];
  if (c == 'm') montage();
  else if (c == 'd') demo();
  else if (c == 'x') relacher();
  else if (c == 'i') scanI2C();
  else if (c == 'v') { vitesse = constrain(l.substring(1).toFloat(), 10, 240); Serial.printf("vitesse %.0f °/s\n", vitesse); }
  else if (c == 't') {
    int i = -1; float r = 0;
    if (sscanf(l.c_str() + 1, "%d %f", &i, &r) == 2 && i >= 0 && i < 4) {
      REGLAGE[i] = r; activer(); ecrire(i);
      Serial.printf("réglage %s = %.1f° (à recopier dans REGLAGE[])\n", NOM[i], r);
    }
  } else if (c >= '0' && c <= '3') {
    int i = c - '0';
    aller(i, l.substring(1).toFloat());
    Serial.printf("%s -> %.0f°\n", NOM[i], cible[i]);
  } else Serial.println("?");
}
