// Essai sur PC du suivi allumé tout seul, cou + tête, avec le vrai code du cerveau et un faux Claudy (24 déc.).
//   cd firmware/cerveau_test_web
//   f=cerveau_test_web.ino; (sed -n '/^struct Config {/,/^Config cfg/p' $f; sed -n '/^\/\/ -* servos -*$/,/^void montage/p' $f | sed '$d') > /tmp/servos.h
//   (sed -n '/^\/\/ -* radar LD2450/,/^\/\/ -* visage vivant/p' $f | sed '$d'; sed -n '/^bool suiviLibre() {/,/^bool moteursPris() {/p' $f) > /tmp/suivi.h
//   g++ -w -std=c++17 -I. -I/tmp test/test_suivi_auto.cpp -o /tmp/test_suivi && /tmp/test_suivi
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include "src/pisteur.h"
#include "src/ecolage.h"
namespace ecole { ecolage::Ecolage e; void gens() {} }   // écolage éteint : le suivi doit rester exactement comme avant
using std::max; using std::min;
#define constrain(x, a, b) ((x) < (a) ? (a) : ((x) > (b) ? (b) : (x)))
#define VOIE_TETE 8
#define NB_VOIES 9
#define LEDC_TETE 0
#define CLAUDY_SERVOS_MAGIC 0
#define CLAUDY_CORPS_VERSION 1
#define CLAUDY_CORPS_NB_VOIES 8
#define SERIAL_8N1 0
struct String : std::string {
  String() {} String(const char* s) : std::string(s) {} String(const std::string& s) : std::string(s) {}
  String(int v) : std::string(std::to_string(v)) {}
  String(float v, int n) { char t[32]; snprintf(t, 32, "%.*f", n, v); assign(t); }
};
String operator+(const String& a, const String& b) { return String((const std::string&)a + (const std::string&)b); }
uint32_t horloge = 1000; uint32_t millis() { return horloge; }
void journaliser(const String& s) {}
struct ClaudyServosMsg { uint8_t magic, version; uint16_t us[8]; };
const int CLAUDY_VISAGE_MAX = 3;
struct ClaudyVisageMsg { uint8_t n; uint16_t ageMs; struct { int16_t a10, h10; uint16_t mm; } v[3]; };
const uint8_t DIFFUSION[6] = {}; void esp_now_send(const uint8_t*, const uint8_t*, size_t) {} void ledcWrite(int, uint32_t) {}
struct { void end() {} void setRxBufferSize(int) {} void begin(int, int, int, int) {} int available() { return 0; } int read() { return 0; } } Serial1;
struct { void putFloat(const char*, float) {} } prefs;
float pos[4], cible[4], posGarde[4]; bool actif[4], enRepos[4]; uint32_t bougeMs[4]; uint16_t sortieUs[9]; int brutUs[9];
bool corpsChange, espnowOk = true, pcaOk = true, reposAuto = true, radarSuivi = true, radarSuiviInv = false, teteSuit = true, teteLente = false, couLent = false, radarDistant = false, suiviBase = false, suiviBaseInv = false;
uint8_t trameDistante[30]; int presetJoue = -1; int8_t camSens = 1; uint32_t baseFinMs = 0; const float SEUIL_BASE = 50;
extern int reglageI; void reglageFin(); bool suiviLibre(); bool moteursPris();
pisteur::Pisteur piste; pisteur::SuiviCou suiviCou; pisteur::GesteCou gesteCou; pisteur::SuiviTete suiviTete; pisteur::GesteCou gesteTete(12, 40), gesteCouLent(20, 60);
uint32_t posGardeOk; const uint32_t POS_GARDE = 1, REPOS_MS = 30000, REPOS_SUIVI_MS = 120000;
bool partyEnCours() { return false; } bool jeuEnCours() { return false; } void baseStop() {} bool baseTourne() { return false; } void basePivoter(float) {} void sauverConfig() {}
#include "servos.h"
#include "reglage.h"
#include "suivi.h"

// le faux monde : une personne à un angle et une hauteur donnés ; la caméra bouge avec la tête, 1 image/s, photo vieille de 700 ms
bool la = false, visible = true; float persA = 0, persH = 0, persD = 1700; int teteSensVrai = 1, couSensVrai = 1;   // -1 : le cou compte à l'envers du radar et de la caméra (le vrai Claudy, 24 déc.)
int gestesTete = 0; float teteMax = 0, vitMax = 0; uint32_t dernierGeste = 0, ecartMin = 1e9; float couPhoto[40], tetePhoto[40];
void avancer(uint32_t ms) {
  static float cibleAvant = 0, posAvant = 0;
  for (uint32_t f = horloge + ms; horloge < f; horloge += 20) {
    int k = horloge / 20;
    couPhoto[k % 40] = pos[0]; tetePhoto[k % 40] = pos[1];
    if (k % 5 == 0) {
      float b = (k * 7919 % 41 - 20) / 20.0f * 25;                              // le radar tremble de 25 mm
      cibles[0] = la ? Cible{(int16_t)(persD * sinf(persA / 57.3f) + b), (int16_t)(persD * cosf(persA / 57.3f) - 58 + b), 0, 360} : Cible{};
      radarTrames++; radarTrameMs = horloge; suiviTrame();
    }
    if (k % 50 == 0) {                                                             // photo prise il y a 700 ms (35 pas)
      ClaudyVisageMsg m = {}; m.ageMs = 700;
      float a = persA - couSensVrai * couPhoto[(k + 5) % 40], h = persH - teteSensVrai * tetePhoto[(k + 5) % 40] + (k / 50 * 37 % 11 - 5) / 5.0f * 1.2f;   // ±1,2° de bruit
      if (la && visible && fabsf(a) < 27 && fabsf(h) < 21) { m.n = 1; m.v[0] = {(int16_t)(a * 10), (int16_t)(h * 10), (uint16_t)persD}; }
      visageRecu = m; visageNouveau = true;
    }
    radar(); demoAvance(); reglageBoucle(); rampe(); reposer();
    if (cible[1] != cibleAvant && teteLente) { gestesTete++; if (dernierGeste) ecartMin = min(ecartMin, horloge - dernierGeste); dernierGeste = horloge; }
    cibleAvant = cible[1]; teteMax = max(teteMax, fabsf(pos[1])); vitMax = max(vitMax, fabsf(pos[1] - posAvant) / 0.02f); posAvant = pos[1];
  }
}
void personne(float a, float h, float d = 1700) { la = true; persA = a; persH = h; persD = d; }

int main() {
  setvbuf(stdout, nullptr, _IONBF, 0);
  cfg = {CFG_VERSION, {0, 8, 2, 3}, {1, 1, -1, 1}, {1, 6.5, 11, -8}, {-91, -10, -134, -137}, {85, 10, 46, 43}, 40};
  aller(1, 0);                                                                     // comme au démarrage : tête tenue, cou et bras relâchés
  // 1) personne : rien ne bouge, rien n'est activé
  avancer(10000); assert(!actif[0] && pos[0] == 0 && pos[1] == 0);
  // 2) quelqu'un arrive de côté, debout : sans rien toucher, le cou le trouve, la tête se lève un peu
  personne(30, 15); avancer(12000); printf("debout à 30° : cou %.1f°, tête %.1f°, %d gestes de tête\n", pos[0], pos[1], gestesTete);
  assert(fabsf(pos[0] - 30) < 4 && pos[1] > 4 && pos[1] <= 10 && gestesTete <= 2);
  // 3) il reste là 10 min : la tête ne gigote pas, le cou se repose, et il repart quand la personne bouge
  gestesTete = 0; avancer(600000); printf("10 min sans bouger : %d gestes de tête, cou %s\n", gestesTete, actif[0] ? "tenu" : "au repos"); assert(gestesTete <= 2 && !actif[0]);
  personne(-20, 15); avancer(6000); assert(actif[0] && fabsf(pos[0] + 20) < 4);
  // 4) visage à hauteur : la tête reste droite. Trop bas (enfant) : elle se baisse. Très haut : jamais plus de 10°
  la = false; avancer(20000); assert(fabsf(pos[1]) < 0.1f); gestesTete = 0; personne(0, 3); avancer(20000); assert(!gestesTete && fabsf(pos[1]) < 0.1f);
  personne(0, -12); avancer(20000); assert(pos[1] < -3); personne(0, 18); avancer(40000); assert(pos[1] > 4);
  // 5) un va-et-vient fou de 5 min : jamais plus d'un geste toutes les 6 s, 10° au plus, 12 °/s au plus
  for (int k = 0; k < 100; k++) { personne(k * 37 % 80 - 40, k * 53 % 34 - 14); avancer(3000); }
  printf("tête : %.1f° au plus, %.0f °/s au plus, %.1f s au moins entre deux gestes\n", teteMax, vitMax, ecartMin / 1000.0f);
  assert(teteMax <= 10.01f && vitMax <= 16 && ecartMin >= 5900);
  // 6) sans visage (de dos) elle se remet droite ; le cou, lui, suit au radar
  personne(20, 15); avancer(15000); assert(pos[1] > 3); visible = false; avancer(12000); assert(fabsf(pos[1]) < 0.1f && fabsf(pos[0] - 20) < 5); visible = true;
  // 7) réglage des moteurs, démo ou preset : le suivi ne s'en mêle pas
  pousser(0, 3); assert(!radarSuivi); radarSuivi = true; float a = cible[0]; personne(-35, 15); avancer(2000); assert(cible[0] == a);
  avancer(40000); assert(fabsf(pos[0] + 35) < 5);
  demo(); while (demoPas >= 0) { avancer(20); assert(!teteLente); } avancer(12000); assert(fabsf(pos[0] + 35) < 5);
  presetJoue = 2; aller(0, 10); aller(1, 9); avancer(15000); assert(fabsf(pos[0] - 10) < 0.1f && fabsf(pos[1] - 9) < 0.1f); presetJoue = -1;
  // 8) la tête posée par un preset n'est pas remise droite par le suivi quand il n'y a personne
  la = false; aller(1, 9); suiviTete.stop(); avancer(30000); assert(fabsf(pos[1] - 9) < 0.1f); aller(1, 0);
  // 9) coupé : plus rien ne suit, et la tête ne reste pas penchée
  personne(0, 15); avancer(15000); assert(pos[1] > 3); radarSuivi = false; teteDroite(); personne(40, 15); avancer(10000); assert(fabsf(pos[0]) < 5 && fabsf(pos[1]) < 0.1f);
  // 10) option tête coupée : le cou suit seul. ESP du corps muet : on n'avance pas dans le vide
  radarSuivi = true; teteSuit = false; avancer(10000); assert(fabsf(pos[0] - 40) < 5 && fabsf(pos[1]) < 0.1f);
  pcaOk = false; personne(-40, 15); avancer(5000); assert(fabsf(pos[0] - 40) < 5); pcaOk = true; teteSuit = true;
  // 11) si le haut était inversé sur le vrai Claudy : elle part du mauvais côté mais reste à 10° et ne s'agite pas (à régler avec sens=-1)
  teteSensVrai = -1; gestesTete = 0; personne(0, 10); avancer(120000); printf("sens inversé : tête %.1f°, %d gestes en 2 min\n", pos[1], gestesTete); assert(fabsf(pos[1]) <= 10.01f && gestesTete <= 4);
  suiviTete.sens = -1; avancer(30000); assert(pos[1] < 0);
  // 12) plus personne : le cou reste 1 min là où il l'a vue, puis revient au centre doucement, une seule fois
  suiviTete.sens = teteSensVrai = 1; personne(45, 0); avancer(15000); assert(fabsf(pos[0] - 45) < 4);
  la = false; avancer(55000); assert(fabsf(pos[0] - 45) < 4);
  float vm = 0; int departs = 0; bool route = false; uint32_t debut = horloge, fin = 0;
  for (int k = 0; k < 15000; k++) { float av = pos[0]; avancer(20); float v = fabsf(pos[0] - av) / 0.02f; vm = max(vm, v); if (v > 0 && !route) departs++; route = v > 0; if (route) fin = horloge; }
  printf("plus personne : cou à %.1f°, %.0f °/s au plus, %d mouvement(s), fini %.0f s après, %s\n", pos[0], vm, departs, (fin - debut) / 1000.0f + 55, actif[0] ? "tenu" : "au repos");
  assert(fabsf(pos[0]) < 0.5f && vm <= 22 && departs == 1 && !actif[0]);
  // quelqu'un revient pendant le retour : il le suit aussitôt, à la vitesse normale
  personne(45, 0); avancer(15000); la = false; for (int k = 0; k < 6000 && !couLent; k++) avancer(20); assert(couLent); avancer(500);
  personne(-30, 0); avancer(6000); assert(!couLent && fabsf(pos[0] + 30) < 4);
  // une pose voulue (preset) n'est pas défaite, et un preset en cours n'est pas dérangé
  la = false; presetJoue = 1; aller(0, 25); avancer(90000); assert(fabsf(pos[0] - 25) < 0.1f); presetJoue = -1; avancer(90000); assert(fabsf(pos[0] - 25) < 0.1f);
  // 13) le vrai Claudy (mesuré le 24 déc.) : cou à l'envers du radar et de la caméra. inv + sens=-1 : il va droit sur la personne, des deux côtés
  la = false; aller(0, 0); avancer(5000); couSensVrai = -1; radarSuiviInv = true; camSens = -1;
  for (float a : {25.0f, -20.0f, 12.0f, -30.0f}) {
    float depart = pos[0], pire = 0; personne(a, 0); int sens = -a > depart ? 1 : -1;
    for (int k = 0; k < 600; k++) { avancer(20); pire = min(pire, sens * (pos[0] - depart)); }
    printf("cou à l'envers, personne à %.0f° : cou %.1f°, départ à l'opposé %.1f°\n", a, pos[0], -pire); assert(fabsf(pos[0] + a) < 4 && pire > -3);
  }
  // 14) « tête chercheuse » : matt debout (1,80 m), Claudy sur un tabouret. Le radar le sent, la caméra ne voit pas son visage tête droite
  auto repos = [&] { la = false; visible = true; avancer(200000); assert(fabsf(pos[1]) < 0.1f); gestesTete = 0; teteMax = vitMax = 0; };
  repos(); personne(10, 28, 1600); avancer(14000);
  printf("debout, visage 28° plus haut : tête %.1f°, %d geste(s)\n", pos[1], gestesTete); assert(pos[1] > 6.5f && gestesTete <= 2);
  avancer(120000); assert(pos[1] > 6.5f && gestesTete <= 3);                          // elle reste levée tant qu'elle le voit
  visible = false; avancer(20000); assert(pos[1] > 6.5f); avancer(20000); assert(fabsf(pos[1]) < 0.1f); visible = true;
  repos(); personne(10, 45, 1000); visible = false; avancer(600000);                   // introuvable (trop près, de dos) : un essai toutes les 2 min au plus
  printf("visage introuvable, 10 min : %d gestes, %.1f° au plus, %.0f °/s au plus\n", gestesTete, teteMax, vitMax); assert(gestesTete >= 2 && gestesTete <= 10 && teteMax <= 10.01f && vitMax <= 16);
  repos(); personne(10, 3); avancer(60000); assert(!gestesTete);                       // visage déjà vu : elle ne cherche pas
  repos(); teteSuit = false; personne(10, 28); avancer(30000); assert(!gestesTete); teteSuit = true;
  repos(); cfg.maxi[1] = 5; personne(10, 28); visible = false; avancer(30000); assert(teteMax <= 5.01f && fabsf(pos[1]) < 0.1f);   // butée plus basse : respectée, et elle redescend
  puts("TOUT EST BON");
}
