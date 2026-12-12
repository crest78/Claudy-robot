// =====================================================================
//  Claudy : roues pilotées par la SKR Mini E3 (Marlin), côté ESP32-S3
//
//  Même logique que pilote/claudy_roues.py, mais depuis le cerveau, par le
//  port « TFT » de la SKR (UART à 3,3 V, 115200 bauds) :
//
//     cerveau GPIO 17 (TX)  ->  RX du port TFT de la SKR
//     cerveau GPIO 18 (RX)  <-  TX du port TFT de la SKR
//     GND                   --  GND du port TFT   (masse commune obligatoire)
//     (ne PAS relier le 5 V du port TFT au cerveau)
//
//  Broches 17/18 = UART1 par défaut de l'ESP32-S3, à changer ci-dessous si
//  le plan de broches du cerveau les donne à autre chose.
//
//  Utilisation :
//    #include "claudy_roues_skr.h"
//    ClaudyRoues roues(Serial1);
//    setup() { roues.demarrer(); }
//    roues.avancer(20); roues.tourner(90); roues.attendre(); roues.stop();
//
//  Roue gauche = X, roue droite = Y. Angles positifs = vers la gauche.
// =====================================================================
#pragma once
#include <Arduino.h>
#include <math.h>

#ifndef ROUES_TX
#define ROUES_TX 17
#endif
#ifndef ROUES_RX
#define ROUES_RX 18
#endif

class ClaudyRoues {
public:
  // À mesurer sur le robot (mêmes valeurs que dans claudy_roues.py)
  float diametreRoueMm = 80.0f;    // roues de la base v2.0 (docs/base_roulante.md)
  float entraxeMm      = 203.0f;   // voie de la base v2.0
  int   micropas       = 16;
  float vitesseMmS     = 80.0f;
  float vitesseRotMmS  = 50.0f;
  float accelMmS2      = 300.0f;

  explicit ClaudyRoues(HardwareSerial &port) : _p(port) {}

  bool demarrer(uint32_t baud = 115200) {
    _p.begin(baud, SERIAL_8N1, ROUES_RX, ROUES_TX);
    delay(200);
    while (_p.available()) _p.read();
    float pasMm = 200.0f * micropas / (PI * diametreRoueMm);
    char l[64];
    snprintf(l, sizeof l, "M92 X%.4f Y%.4f", pasMm, pasMm);
    bool ok = envoyer(l);
    snprintf(l, sizeof l, "M204 T%.0f P%.0f", accelMmS2, accelMmS2);
    ok &= envoyer(l);
    ok &= envoyer("G92 X0 Y0");
    ok &= envoyer("G91");
    ok &= envoyer("M17 X Y");
    return ok;   // false = la SKR ne répond pas (câble, alim, baud)
  }

  // Envoie une ligne G-code et attend « ok » (false si erreur ou délai).
  bool envoyer(const char *gcode, uint32_t attenteMs = 3000) {
    _p.print(gcode);
    _p.print('\n');
    uint32_t t0 = millis();
    String ligne;
    while (millis() - t0 < attenteMs) {
      while (_p.available()) {
        char c = _p.read();
        if (c == '\n') {
          if (ligne.startsWith("ok")) return true;
          if (ligne.startsWith("Error") || ligne.startsWith("!!")) return false;
          if (ligne.indexOf("busy") >= 0) t0 = millis();   // Marlin travaille encore
          ligne = "";
        } else if (c != '\r') {
          ligne += c;
        }
      }
      delay(1);
    }
    return false;
  }

  bool roues(float gaucheMm, float droiteMm, float vitesse) {
    float plusGrand = fmaxf(fabsf(gaucheMm), fabsf(droiteMm));
    if (plusGrand < 0.01f) return true;
    // Marlin applique F à la longueur du vecteur (X,Y) : on corrige.
    float f = vitesse * hypotf(gaucheMm, droiteMm) / plusGrand * 60.0f;
    char l[64];
    snprintf(l, sizeof l, "G1 X%.2f Y%.2f F%.0f", gaucheMm, droiteMm, f);
    return envoyer(l);
  }

  // vitesse en mm/s, 0 = valeur par défaut ci-dessus
  bool avancer(float cm, float v = 0)  { return roues(cm * 10, cm * 10, v > 0 ? v : vitesseMmS); }
  bool reculer(float cm, float v = 0)  { return avancer(-cm, v); }
  bool tourner(float deg, float v = 0) {          // sur place, + = gauche
    float arc = PI * entraxeMm * deg / 360.0f;
    return roues(-arc, arc, v > 0 ? v : vitesseRotMmS);
  }
  bool virage(float rayonCm, float deg, float v = 0) {   // arc, + = gauche
    float a = fabsf(deg) * PI / 180.0f, r = rayonCm * 10;
    float in = (r - entraxeMm / 2) * a, ex = (r + entraxeMm / 2) * a;
    if (v <= 0) v = vitesseMmS;
    return deg > 0 ? roues(in, ex, v) : roues(ex, in, v);
  }
  bool attendre()  { return envoyer("M400", 120000); }   // fin des mouvements
  bool stop()      { return envoyer("M410") && envoyer("G92 X0 Y0"); }
  bool roueLibre() { return envoyer("M18 X Y"); }

private:
  HardwareSerial &_p;
};
