// =====================================================================
//  capteurs.h — les capteurs de la carte Waveshare ESP32-S3-Touch-AMOLED-1.43
//  (tous sur le même bus I2C que le tactile : SDA 47, SCL 48)
//
//  - QMI8658 : accéléromètre + gyroscope (adresse 0x6B, ou 0x6A)
//  - PCF85063 : horloge (adresse 0x51). Elle garde l'heure tant que la carte
//    est alimentée ; le cerveau (ou le clavier) la remet à l'heure.
//  - FT3168 : tactile, avec la position du doigt (adresse 0x38)
// =====================================================================
#pragma once
#include <Arduino.h>
#include <Wire.h>

static bool i2cEcrire(uint8_t adr, uint8_t reg, const uint8_t* d, int n) {
  Wire.beginTransmission(adr);
  Wire.write(reg);
  for (int i = 0; i < n; i++) Wire.write(d[i]);
  return Wire.endTransmission() == 0;
}

static bool i2cLire(uint8_t adr, uint8_t reg, uint8_t* d, int n) {
  Wire.beginTransmission(adr);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(adr, (uint8_t)n) != n) return false;
  for (int i = 0; i < n; i++) d[i] = Wire.read();
  return true;
}

// ---------------------------------------------------------------------
//  Accéléromètre + gyroscope QMI8658
// ---------------------------------------------------------------------
struct Imu {
  bool ok = false;
  uint8_t adr = 0x6B;
  float ax = 0, ay = 0, az = 0;     // en g
  float gx = 0, gy = 0, gz = 0;     // en degrés / s

  bool demarrer() {
    const uint8_t adrs[2] = { 0x6B, 0x6A };
    for (uint8_t a : adrs) {
      uint8_t id = 0;
      if (i2cLire(a, 0x00, &id, 1) && id == 0x05) { adr = a; ok = true; break; }
    }
    if (!ok) return false;
    uint8_t v;
    v = 0xB0; i2cEcrire(adr, 0x60, &v, 1);   // remise à zéro
    delay(20);
    v = 0x60; i2cEcrire(adr, 0x02, &v, 1);   // CTRL1 : adresses auto-incrémentées (comme Waveshare)
    v = 0x16; i2cEcrire(adr, 0x03, &v, 1);   // CTRL2 : accéléro ±4 g, ~117 Hz
    v = 0x56; i2cEcrire(adr, 0x04, &v, 1);   // CTRL3 : gyro ±512 °/s, ~117 Hz
    v = 0x00; i2cEcrire(adr, 0x06, &v, 1);   // CTRL5 : pas de filtre spécial
    v = 0x03; i2cEcrire(adr, 0x08, &v, 1);   // CTRL7 : accéléro + gyro en marche
    return true;
  }

  bool lire() {
    if (!ok) return false;
    uint8_t d[12];
    if (!i2cLire(adr, 0x35, d, 12)) return false;
    auto m = [&](int i) { return (int16_t)(d[i] | (d[i + 1] << 8)); };
    ax = m(0) / 8192.0f; ay = m(2) / 8192.0f; az = m(4) / 8192.0f;
    gx = m(6) / 64.0f;   gy = m(8) / 64.0f;   gz = m(10) / 64.0f;
    return true;
  }
};

// ---------------------------------------------------------------------
//  Horloge PCF85063
// ---------------------------------------------------------------------
struct Heure { int annee, mois, jour, heure, minute, seconde; bool valide; };

struct Horloge {
  static const uint8_t ADR = 0x51;
  bool ok = false;

  static uint8_t bcd(int v) { return (uint8_t)(((v / 10) << 4) | (v % 10)); }
  static int dec(uint8_t b) { return (b >> 4) * 10 + (b & 15); }

  bool demarrer() {
    uint8_t c;
    ok = i2cLire(ADR, 0x00, &c, 1);
    return ok;
  }

  Heure lire() {
    Heure h = {0, 0, 0, 0, 0, 0, false};
    uint8_t d[7];
    if (!ok || !i2cLire(ADR, 0x04, d, 7)) return h;
    h.seconde = dec(d[0] & 0x7F); h.minute = dec(d[1] & 0x7F); h.heure = dec(d[2] & 0x3F);
    h.jour = dec(d[3] & 0x3F); h.mois = dec(d[5] & 0x1F); h.annee = 2000 + dec(d[6]);
    // bit 7 des secondes = l'horloge s'est arrêtée (coupure) : heure inconnue
    h.valide = !(d[0] & 0x80) && h.annee >= 2025 && h.mois >= 1 && h.mois <= 12;
    return h;
  }

  bool regler(int annee, int mois, int jour, int heure, int minute, int seconde) {
    if (!ok) return false;
    uint8_t d[7] = { bcd(seconde), bcd(minute), bcd(heure), bcd(jour), 0, bcd(mois), bcd(annee % 100) };
    return i2cEcrire(ADR, 0x04, d, 7);
  }
};

// ---------------------------------------------------------------------
//  Tactile FT3168 : doigt posé et position
// ---------------------------------------------------------------------
struct Tactile {
  static const uint8_t ADR = 0x38;
  bool ok = false;
  bool pose = false;
  int x = 0, y = 0;

  bool demarrer() {
    uint8_t v = 0;
    ok = i2cEcrire(ADR, 0x00, &v, 1);          // mode normal
    return ok;
  }

  bool lire() {
    if (!ok) return false;
    uint8_t d[5];
    if (!i2cLire(ADR, 0x02, d, 5)) { pose = false; return false; }
    pose = (d[0] & 0x0F) > 0;
    if (pose) {
      x = ((d[1] & 0x0F) << 8) | d[2];
      y = ((d[3] & 0x0F) << 8) | d[4];
    }
    return true;
  }
};
