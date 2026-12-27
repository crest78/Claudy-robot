// Essai sur PC du retour sur la box pendant que le cou suit quelqu'un, avec le vrai code du cerveau et un faux Wi-Fi (24 déc.).
//   cd firmware/cerveau_test_web
//   sed -n '/^bool auCalme(uint32_t silence) {/,/^void loop() {/p' cerveau_test_web.ino | sed '$d' > /tmp/box.h
//   g++ -w -std=c++17 -I/tmp test/test_retour_box.cpp -o /tmp/test_box && /tmp/test_box && /tmp/test_box 1
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
using std::max; using std::min;
struct String : std::string {
  String() {} String(const char* s) : std::string(s) {} String(const std::string& s) : std::string(s) {}
  bool equalsIgnoreCase(const String& o) const { return *this == o; }
};
uint32_t horloge = 0; uint32_t millis() { return horloge; }
#define WIFI_SCAN_RUNNING -1
#define CLAUDY_BOX_FORTE -70
#define CLAUDY_ROBOT_FORTE -70
#define ROBOT_NOM "Claudy robot"
const int AP_CANAL = 11, CANAL_BOX = 6;
struct { String getString(const char*, const char*) { return "box"; } } prefs;
struct {                                               // un canal à la fois, 150 ms ; la box est sur le canal 6
  uint32_t fin = 0; int etat = -2, canal = 0; bool box = false;
  void scanNetworks(bool, bool, bool, int, int c, const char* nom) { canal = c; box = std::string(nom) == "box"; etat = -1; fin = horloge + 150; }
  int scanComplete() { if (etat == -1 && horloge >= fin) etat = box && canal == CANAL_BOX ? 1 : 0; return etat; }
  void scanDelete() { etat = -2; }
  String SSID(int) { return "box"; } int RSSI(int) { return -50; } String BSSIDstr(int) { return "x"; } String softAPmacAddress() { return "moi"; }
} WiFi;
namespace son { bool joue = false; } namespace tel { enum { RIEN }; int scan = RIEN; bool occupe() { return false; } bool veille() { return false; } }
bool party = false, surRobot = false, surBox = false; int demoPas = -1, presetJoue = -1;
bool partyEnCours() { return party; } bool jeuEnCours() { return false; }
uint32_t derniereDemande = 0, essaiSansBox = 0, pauseRobot = 0;
bool radarSuivi = true, teteLente = false, actif[4] = {true, true, false, false}; float pos[4] = {}, cible[4] = {};
bool suiviLibre() { return radarSuivi && presetJoue < 0 && demoPas < 0 && !party; }
bool arrive() { for (int i = 0; i < 4; i++) if (actif[i] && fabsf(pos[i] - cible[i]) > 0.5f) return false; return true; }
void passerSurRobot() {} void quitterRobot(const char*) { surBox = true; }
bool auCalme(uint32_t silence = 60000);
#include "box.h"

int rates = 0;
// rend le nombre de secondes avant le retour sur la box ; bouge(ms) règle les moteurs. Durée maximale 10 min
template <class F> float retour(F bouge) {
  static uint32_t debut = 0;
  surBox = true; horloge += 1000; chercherRobot(); surBox = false; debut = horloge;      // repart comme si la box venait d'être perdue
  while (!surBox && horloge - debut < 600000) { horloge += 20; bouge(horloge - debut); chercherRobot(); }
  return (horloge - debut) / 1000.0f;
}
void verifier(bool ok, const char* quoi, float s) { printf("%s %s : %.0f s\n", ok ? "OK  " : "RATÉ", quoi, s); if (!ok) rates++; }
int main(int c, char**) {
  if (c > 1) {                                         // un argument : la 1re recherche, le cou suivant quelqu'un
    float t = retour([](uint32_t ms) { cible[0] = 20; pos[0] = ms / 1000 % 2 ? 0 : 20; });
    verifier(t < 70, "le cou suit quelqu'un, 1re recherche", t); return rates;
  }
  float t = retour([](uint32_t) { pos[0] = cible[0] = 0; });
  verifier(t < 70, "cou immobile, 1re recherche après le démarrage", t);
  t = retour([](uint32_t) { pos[0] = cible[0] = 0; });
  const float normal = t; verifier(t < 130, "cou immobile, les suivantes (2 min d'attente, voulu)", t);
  // quelqu'un marche devant lui : le cou bouge 1 s toutes les 2 s
  t = retour([](uint32_t ms) { cible[0] = 20; pos[0] = ms / 1000 % 2 ? 0 : 20; });
  verifier(t <= normal + 1, "le cou suit quelqu'un", t);
  t = retour([](uint32_t) { cible[0] = 20; pos[0] = 0; });
  verifier(t <= normal + 1, "le cou bouge sans arrêt", t);
  cible[0] = pos[0] = 0;
  // un bras qui bouge ou une party : on attend toujours
  t = retour([](uint32_t) { actif[2] = true; cible[2] = 20; pos[2] = 0; }); verifier(t >= 600, "un bras bouge : il attend", t); actif[2] = false;
  t = retour([](uint32_t) { party = true; }); verifier(t >= 600, "party : il attend", t); party = false;
  t = retour([](uint32_t) { radarSuivi = false; cible[0] = 20; pos[0] = 0; }); verifier(t >= 600, "cou bougé par matt, suivi coupé : il attend", t);
  puts(rates ? "RATÉ" : "TOUT EST BON");
  return rates;
}
