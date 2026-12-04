// =====================================================================
//  imu_bouche.h — le gyroscope QMI8658 de la carte de la bouche
//
//  La bouche est montée DEBOUT dans la tête (écran vertical, à l'horizontale,
//  USB-C à droite vu de face). La puce est à plat sur le circuit, donc
//  parallèle à l'écran : pencher la tête de côté fait tourner la gravité
//  dans le plan X-Y de la puce. On mesure cet angle par rapport à la
//  position de repos (prise au démarrage, puis qui suit très lentement),
//  comme pour les yeux : peu importe le sens exact du montage.
// =====================================================================
#pragma once
#include <Arduino.h>
#include <Wire.h>

struct ImuBouche {
  bool ok = false;
  uint8_t adr = 0x6B;
  float ax = 0, ay = 0, az = 0, gx = 0, gy = 0, gz = 0, tempC = 0;
  float repos = 0;          // angle de repos (radians)
  bool reposPris = false;
  float roulis = 0;         // inclinaison de côté par rapport au repos (radians, lissée)

  static bool lireReg(uint8_t a, uint8_t reg, uint8_t* d, int n) {
    Wire.beginTransmission(a); Wire.write(reg);
    if (Wire.endTransmission(false) != 0) return false;
    if (Wire.requestFrom(a, (uint8_t)n) != n) return false;
    for (int i = 0; i < n; i++) d[i] = Wire.read();
    return true;
  }
  static void ecrire(uint8_t a, uint8_t reg, uint8_t v) {
    Wire.beginTransmission(a); Wire.write(reg); Wire.write(v); Wire.endTransmission();
  }

  bool demarrer() {
    for (uint8_t a : { (uint8_t)0x6B, (uint8_t)0x6A }) {
      uint8_t id = 0;
      if (lireReg(a, 0x00, &id, 1) && id == 0x05) { adr = a; ok = true; break; }
    }
    if (!ok) return false;
    ecrire(adr, 0x60, 0xB0); delay(20);
    ecrire(adr, 0x02, 0x60);
    ecrire(adr, 0x03, 0x16);   // accéléro ±4 g
    ecrire(adr, 0x04, 0x56);   // gyro ±512 °/s
    ecrire(adr, 0x06, 0x00);
    ecrire(adr, 0x08, 0x03);
    return true;
  }

  bool lire() {
    if (!ok) return false;
    uint8_t d[14];
    if (!lireReg(adr, 0x33, d, 14)) return false;
    auto m = [&](int i) { return (int16_t)(d[i] | (d[i + 1] << 8)); };
    tempC = m(0) / 256.0f;
    ax = m(2) / 8192.0f; ay = m(4) / 8192.0f; az = m(6) / 8192.0f;
    gx = m(8) / 64.0f; gy = m(10) / 64.0f; gz = m(12) / 64.0f;
    return true;
  }

  // Carte posée à plat : l'écran regarde le plafond, pas de roulis mesurable
  bool aPlat() const { return fabsf(az) > 0.85f; }

  static float ecartAngle(float a) {
    while (a > 3.14159265f) a -= 6.2831853f;
    while (a < -3.14159265f) a += 6.2831853f;
    return a;
  }

  // dt en s ; retourSec : temps pour que le repos rattrape une nouvelle position
  void majRoulis(float dt, float retourSec) {
    if (!lire()) return;
    if (aPlat()) { roulis *= 1 - fminf(1, dt * 4); return; }
    float a = atan2f(ax, ay);
    if (!reposPris) { repos = a; reposPris = true; }
    if (retourSec > 0) repos += ecartAngle(a - repos) * fminf(1, dt / retourSec);
    float r = ecartAngle(a - repos);
    roulis += (r - roulis) * fminf(1, dt * 12);
  }

  void prendreRepos() { reposPris = false; roulis = 0; }
};
