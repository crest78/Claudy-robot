// =====================================================================
//  Claudy : TEST DES SERVOS (cerveau ESP32-S3-DevKitC-1 N16R8, dans la tête)
//
//   S0 cou (rotation)      -> PCA9685 voie 0   (servo debout dans le torse)
//   S1 tête (inclinaison)  -> PCA9685 voie 1
//   S2 bras droit          -> PCA9685 voie 2   (épaule droite du torse)
//   S3 bras gauche         -> PCA9685 voie 3   (épaule gauche du torse)
//   PCA9685 en I2C : SDA GPIO 4, SCL GPIO 5, adresse 0x40 (15 déc. : 8/9 abîmées) (bus partagé plus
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
//  Réglages mesurés par matt avec la page de test (15 déc.) :
//    cou (Emax ES08MA II) −90..+74, tête zéro −61 butées −19..+25 (±20 si le cou dépasse 30°),
//    vitesse 45 °/s. Bras : servos HS → PRESENT = false (bras fixes en attendant), −120..+10
//  Démarre RELÂCHÉ (pas de saut au démarrage) : m = position de montage.
//    (bras : 0 = le long du corps, −120 = levé devant, +10 = un peu en arrière)
//
//  Bibliothèque : "Adafruit PWM Servo Driver Library".
//  Cœur ESP32 2.0.17. Voir compiler_arduino_cli.bat.
// =====================================================================
#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

#define PIN_SDA   4
#define PIN_SCL   5
#define PCA_ADDR  0x40
#define PIN_BOOT  0          // bouton BOOT de la carte : lance la démo

// ---- configuration des 4 servos ----
//                         cou    tête   bras D  bras G
const int   VOIE[4]     = {  0,     1,     2,      3   };
const bool  PRESENT[4]  = {true, true, false,  false  };   // bras : servos HS, à remettre à true
const float MINI[4]     = {-90,   -19,  -120,   -120   };
const float MAXI[4]     = { 74,    25,    10,     10   };
const float MILIEU[4]   = {  0,     0,   -55,    -55   };   // angle de Claudy quand le servo est à mi-course
const int   SENS[4]     = {  1,     1,     1,     -1   };   // bras gauche monté en miroir
float       REGLAGE[4]  = {  0,   -61,     0,      0   };   // réglage fin en degrés servo (commande t)

const char* NOM[4] = {"cou", "tete", "bras droit", "bras gauche"};

Adafruit_PWMServoDriver pca(PCA_ADDR);
float pos[4] = {0, 0, 0, 0}, cible[4] = {0, 0, 0, 0};
float vitesse = 45;           // °/s
bool actif = false;

float limite(int i, float a) {
  float mn = MINI[i], mx = MAXI[i];
  if (i == 1 && fabs(cible[0]) > 30) { mn = max(mn, -20.0f); mx = min(mx, 20.0f); }
  return constrain(a, mn, mx);
}

// angle de Claudy -> impulsion MG90S (500..2500 µs pour 180°)
int microsecondes(int i, float a) {
  float servo = SENS[i] * (a - MILIEU[i]) + REGLAGE[i];          // −90..+90
  servo = constrain(servo, -90, 90);
  return 1500 + (int)(servo * 1000.0f / 90.0f);
}

void ecrire(int i) {
  if (!PRESENT[i]) return;
  pca.writeMicroseconds(VOIE[i], microsecondes(i, pos[i]));
}

void relacher() {
  for (int i = 0; i < 4; i++) pca.setPWM(VOIE[i], 0, 4096);
  actif = false;
  Serial.println("servos relâchés");
}

void activer() {
  if (actif) return;
  for (int i = 0; i < 4; i++) ecrire(i);
  actif = true;
}

void aller(int i, float a) { if (!PRESENT[i]) return; activer(); cible[i] = limite(i, a); }

bool arrive() { for (int i = 0; i < 4; i++) if (PRESENT[i] && fabs(pos[i] - cible[i]) > 0.5) return false; return true; }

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
  relacher();                            // démarre relâché : m pour la position de montage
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
