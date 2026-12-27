// =====================================================================
//  Claudy : box assez forte, ou « Claudy robot » ? (24 déc. 2026)
//
//  Avant, une carte restait accrochée à la box même captée très faiblement
//  (Claudy descendu dans la cuisine) : le cerveau ne créait pas « Claudy
//  robot » et l'appli n'avait plus rien. Maintenant :
//   - on n'entre sur la box que si elle est bien captée (CLAUDY_BOX_FORTE) ;
//   - on la quitte si elle est faible ou coupée pendant CLAUDY_BOX_FAIBLE_S.
//  L'écart entre les deux seuils évite les allers-retours.
//  Qui crée « Claudy robot » : la base si elle est là, sinon le cerveau.
// =====================================================================
#pragma once
#include <Arduino.h>
#include <WiFi.h>

#define CLAUDY_BOX_FORTE    -76     // dBm : en dessous, on n'entre pas sur la box
#define CLAUDY_BOX_DIRECTE  0       // dBm : au-dessus, le cerveau et la base iraient sur la box dès l'allumage. 0 = jamais : matt a choisi (24 déc.) « Claudy robot » d'abord, la box après 1 min
#define CLAUDY_BOX_FAIBLE   -82     // dBm : en dessous, elle ne compte plus
#define CLAUDY_BOX_FAIBLE_S 30      // secondes (cumulées) faibles ou coupées avant de la quitter
#define CLAUDY_ROBOT_FORTE  -82     // « Claudy robot » d'une autre carte, à rejoindre
#define CLAUDY_ROBOT_CANAL  11      // la base et le cerveau le créent toujours là

// 5G avec la base (27 déc.) : quand le cerveau part sur l'iPhone, « Claudy robot » devient le sien et la base y entre.
#define CLAUDY_SUIVRE_MAGIC 0xDB
enum ClaudySuivre : uint8_t {
  SUIVRE_CERVEAU = 1,               // cerveau -> base : je pars sur l'iPhone, rejoins mon « Claudy robot »
  SUIVRE_TEL_PARTI,                 // base -> cerveau : un téléphone vient de quitter mon Wi-Fi (il ouvre peut-être son partage)
  SUIVRE_BASE_OCCUPEE,              // base -> cerveau : on se sert de moi, ne pars pas maintenant
};
struct __attribute__((packed)) ClaudySuivreMsg { uint8_t magic, version, quoi; };
#define CLAUDY_BASE_SUIVIE  192, 168, 100, 121    // adresse de la base chez le cerveau

// Meilleur signal (dBm) de ce Wi-Fi, -127 s'il n'est pas là. Bloque 0,2 s sur un seul canal, 2 s sur tous.
// « sauf » : adresse à ignorer (notre propre Wi-Fi porte le même nom).
inline int claudyForceWifi(const String& nom, int canal = 0, const String& sauf = "") {
  int mieux = -127;
  if (!nom.length()) return mieux;
  int n = WiFi.scanNetworks(false, false, false, 150, canal, nom.c_str());
  for (int k = 0; k < n; k++)
    if (WiFi.SSID(k) == nom && !(sauf.length() && WiFi.BSSIDstr(k).equalsIgnoreCase(sauf))) mieux = max(mieux, (int)WiFi.RSSI(k));
  WiFi.scanDelete();
  return mieux;
}
// La box vaut-elle le coup ? Deux recherches : une seule peut la rater.
inline bool claudyBoxForte(const String& box, int* force = nullptr) {
  int f = claudyForceWifi(box);
  if (f < CLAUDY_BOX_FORTE) f = max(f, claudyForceWifi(box));
  if (force) *force = f;
  return f >= CLAUDY_BOX_FORTE;
}
// À appeler souvent quand on est sur la box : true = trop faible ou coupée depuis trop longtemps.
// Compteur qui monte et descend : une box qui revient une seconde sur deux finit quand même par être quittée.
inline bool claudyBoxPerdue(bool surBox) {
  static uint32_t t = 0;
  static int mauvais = 0;
  if (!surBox) { mauvais = 0; t = millis(); return false; }
  if (millis() - t < 1000) return false;
  t = millis();
  bool bon = WiFi.status() == WL_CONNECTED && WiFi.RSSI() >= CLAUDY_BOX_FAIBLE;
  mauvais = bon ? max(0, mauvais - 1) : mauvais + 2;
  if (mauvais < 2 * CLAUDY_BOX_FAIBLE_S) return false;
  mauvais = 0;
  return true;
}
