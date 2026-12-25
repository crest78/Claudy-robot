// Essai sur PC du réglage des moteurs (reglage.h, butées, essai, gestes agrandis), avec le vrai code et une fausse carte.
//   cd firmware/cerveau_test_web
//   (sed -n '/^struct Config {/,/^Config cfg/p' cerveau_test_web.ino; sed -n '/^\/\/ -* servos -*$/,/^void montage/p' cerveau_test_web.ino | sed '$d') > /tmp/servos.h
//   g++ -w -std=c++17 -I. -I/tmp test/test_reglage.cpp -o /tmp/test_reglage && /tmp/test_reglage
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
using std::max; using std::min;
#define constrain(x, a, b) ((x) < (a) ? (a) : ((x) > (b) ? (b) : (x)))
#define VOIE_TETE 8
#define NB_VOIES 9
#define LEDC_TETE 0
#define CLAUDY_SERVOS_MAGIC 0
#define CLAUDY_CORPS_VERSION 1
#define CLAUDY_CORPS_NB_VOIES 8
struct String : std::string {
  String() {} String(const char* s) : std::string(s) {} String(const std::string& s) : std::string(s) {}
  String(float v, int n) { char t[32]; snprintf(t, 32, "%.*f", n, v); assign(t); }
};
String operator+(const String& a, const String& b) { return String((const std::string&)a + (const std::string&)b); }
uint32_t horloge = 1000; uint32_t millis() { return horloge; }
void journaliser(const String& s) { fprintf(stderr, "   [%.1f s] %s\n", horloge / 1000.0, s.c_str()); }
struct ClaudyServosMsg { uint8_t magic, version; uint16_t us[8]; };
const uint8_t DIFFUSION[6] = {}; void esp_now_send(const uint8_t*, const uint8_t*, size_t) {} void ledcWrite(int, uint32_t) {}
float pos[4], cible[4], posGarde[4]; bool actif[4], enRepos[4]; uint32_t bougeMs[4]; uint16_t sortieUs[9]; int brutUs[9]; bool corpsChange, espnowOk = true;
bool radarSuivi = false, reposAuto = true; int presetJoue = -1; extern int reglageI; void reglageFin();
struct { float v = 0; float pas(float p, float, float) { return p; } } gesteCou;
uint32_t posGardeOk; const uint32_t POS_GARDE = 1; const uint32_t REPOS_MS = 30000;
bool enfantJoue = false; bool jeuEnCours() { return enfantJoue; } bool partyEnCours() { return false; } bool personneLa() { return false; } void baseStop() {}
int sauves = 0; void sauverConfig() { sauves++; }
const uint32_t REPOS_SUIVI_MS = 120000; bool teteLente = false, couLent = false; auto& gesteTete = gesteCou; auto& gesteCouLent = gesteCou; bool suiviLibre() { return false; }   // le suivi : test_suivi_auto.cpp
#include "servos.h"
#include "reglage.h"

uint16_t usAvant[9]; float sautMax = 0;
void avancer(uint32_t ms) {
  for (uint32_t f = horloge + ms; horloge < f; horloge += 20) {
    demoAvance(); reglageBoucle(); rampe(); reposer();
    for (int v = 0; v < 9; v++) { if (sortieUs[v] && usAvant[v]) sautMax = max(sautMax, (float)abs(sortieUs[v] - usAvant[v])); usAvant[v] = sortieUs[v]; }
  }
}
void tenir(int i, int d, uint32_t ms) { for (uint32_t f = horloge + ms; horloge < f;) { pousser(i, d * 2); avancer(100); } }
#ifndef SANS_MAIN
int main() {
  // les réglages de matt le 23 déc.
  const Config M = {CFG_VERSION, {0, 8, 2, 3}, {1, 1, -1, 1}, {5, 5.5, 10, 0}, {-40, -10, -120, -120}, {40, 10, 10, 10}, 40};
  cfg = M;
  for (int i = 0; i < 4; i++) aller(i, 0);
  avancer(500);
  // 1) pousser le cou au-delà de sa butée ; doigt levé = il s'arrête à moins de 6°
  tenir(0, 1, 3500); float a = pos[0]; avancer(1000); printf("cou poussé à %.0f°, arrêt %.1f° plus loin\n", pos[0], pos[0] - a);
  assert(pos[0] > 50 && pos[0] - a <= 6);
  a = pos[0]; assert(buteeIci(0, 1) && cfg.maxi[0] == roundf(a - 2) && cfg.mini[0] == -40 && sauves == 1);
  assert(!buteeIci(0, 1) && cfg.maxi[0] == roundf(a - 2));              // 2e appui : ne rogne pas
  avancer(500); assert(fabsf(pos[0] - cfg.maxi[0]) < 0.6f);
  // 2) jusqu'au bout du servo : jamais au-delà de 500..2500 µs, et 10° de marge (tout au bout il force)
  tenir(0, 1, 8000); assert(sortieUs[0] == 2500); buteeIci(0, 1); assert(cfg.maxi[0] == 75);
  // 3) la tête s'arrête à 20°, le bras à la fin de sa course
  tenir(1, -1, 4000); assert(pos[1] == -20); buteeIci(1, -1); assert(cfg.mini[1] == -20);
  tenir(2, -1, 15000); assert(fabsf(pos[2] + 135) < 0.1f);
  // 4) sans appui pendant 15 s il rentre dans sa butée enregistrée
  avancer(18000); assert(reglageI < 0 && fabsf(pos[2] + 120) < 0.6f);
  // 5) « Droit ici » : le servo ne bouge pas, les butées restent au même endroit en vrai (sens normal et inversé)
  for (int i : {0, 2}) {
    aller(i, -6); avancer(4000); int us = microsecondes(i, pos[i]), usMin = microsecondes(i, cfg.mini[i]);
    droitIci(i); assert(pos[i] == 0 && abs(microsecondes(i, 0) - us) <= 1 && abs(microsecondes(i, cfg.mini[i]) - usMin) <= 6);
    avancer(1000); assert(fabsf(pos[i]) < 0.1f);
  }
  // 6) l'essai va aux deux butées puis revient droit
  cfg = M; for (int i = 0; i < 4; i++) aller(i, 0); avancer(6000);
  essai(3); float mn = 0, mx = 0; while (demoPas >= 0) { avancer(20); mn = min(mn, pos[3]); mx = max(mx, pos[3]); }
  assert(mn < -119 && mx > 9 && fabsf(pos[3]) < 0.6f);
  // 7) les gestes : pareils avec les butées d'aujourd'hui, plus larges si le cou a plus de place, jamais plus petits
  assert(ample(0, 40) == 40 && ample(1, 15) == 15 && ample(2, -110) == -110 && ample(2, 10) == 10);
  cfg.maxi[0] = 60; cfg.mini[0] = -85; assert(ample(0, 40) == 60 && ample(0, -40) == -80 && ample(0, 20) == 30);
  // 8) relâché ou figé pendant un réglage : il ne repart pas tout seul
  pousser(2, -5); relacherTout(); avancer(20000); assert(!actif[2] && !sortieUs[2]);
  // 9) un enfant joue sur le visage : rien ne bouge, même en plein geste, et rien ne repart tout seul après
  cfg = M; for (int i = 0; i < 4; i++) aller(i, 0); avancer(8000);
  aller(0, 30); aller(2, -90); avancer(400); enfantJoue = true; float p0 = pos[0], p2 = pos[2]; assert(p0 > 2 && p0 < 28);
  aller(0, -30); aller(1, 8); avancer(5000); assert(pos[0] == p0 && pos[2] == p2 && fabsf(pos[1]) < 0.1f);
  enfantJoue = false; avancer(3000); assert(pos[0] == p0 && pos[2] == p2);
  printf("plus grand saut : %.0f µs en 20 ms\n", sautMax); assert(sautMax <= 14);
  puts("TOUT EST BON");
}
#endif
