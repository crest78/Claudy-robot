// =====================================================================
//  Claudy : PAGE WEB DE TEST de la PCA9685 (cerveau ESP32-S3-DevKitC-1 N16R8)
//
//  Le cerveau crée son propre Wi-Fi :  « Claudy robot »  mot de passe  claudy1234
//  -> connecte le PC (ou le téléphone) dessus, puis ouvre  http://192.168.4.1
//  (optionnel : dans la page, « Wi-Fi de la maison » -> ensuite http://claudy.local
//   ou l'adresse affichée au moniteur série ; BOOT tenu 5 s = oublier ce Wi-Fi)
//
//  Câblage (état du 15 déc.) : PCA9685 en I2C  SDA GPIO 4, SCL GPIO 5, adresse 0x40.
//    servo 0 cou -> voie 1   servo 1 tête -> voie 0   servo 2 bras droit -> voie 2
//    servo 3 bras gauche -> voie 3 (SENS -1)
//  Radar LD2450 : TX radar -> GPIO 10, RX radar <- GPIO 11 (inversion détectée toute seule).
//  Tout se règle dans la page (voie, sens, réglage, butées) et s'enregistre
//  dans la carte (bouton « Enregistrer »), sans recompiler.
//
//  SÉCURITÉ : au démarrage AUCUN servo n'est alimenté en signal (relâchés).
//  Rien ne bouge tant qu'on n'a pas cliqué sur « Activer » ou bougé un curseur.
//
//  Le moniteur série (115200) marche aussi : m, d, x, i, v 40, 0 45 (servo 0 à 45°).
//
//  Bibliothèque : « Adafruit PWM Servo Driver Library ». Cœur ESP32 2.0.17.
// =====================================================================
#include <Wire.h>
#include <WiFi.h>
#include <esp_now.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <array>
#include <Adafruit_PWMServoDriver.h>
#include "page.h"
#include "appli.h"      // l'appli iPhone (onglets Moteurs + Visage) quand Claudy est sans sa base
#include "src/commun/claudy_envoi.h"   // visages, yeux, panneau (copie de firmware/commun, refaite par compiler_arduino_cli.bat)
#define CLAUDY_MAJ_CARTE MAJ_CERVEAU
#include "src/commun/claudy_maj.h"     // mise à jour par Wi-Fi : /maj (et /maj/reveil pour les yeux, la bouche, la télécommande)

#define PIN_SDA   4
#define PIN_SCL   5
#define PCA_ADDR  0x40
#define PIN_BOOT  0                 // bouton BOOT : court = tout relâcher, 5 s = oublier le Wi-Fi maison

const char* AP_NOM = "Claudy robot";   // Wi-Fi de secours : même nom que celui de la base
const char* AP_MDP = "claudy1234";
const int   AP_CANAL = 11;
// Wi-Fi unique de Claudy, créé par la base roulante : le cerveau s'y met en premier, à une adresse fixe
const char* ROBOT_NOM = "Claudy robot";
const char* ROBOT_MDP = "claudy1234";
const IPAddress ROBOT_IP(192, 168, 4, 200), ROBOT_PASSERELLE(192, 168, 4, 1), ROBOT_MASQUE(255, 255, 255, 0);
bool surRobot = false;          // même canal que la box / l'ESP-NOW de Claudy

// ---------------- configuration des 4 servos (modifiable dans la page) ----
struct Config {
  uint32_t version;
  int8_t   voie[4];
  int8_t   sens[4];
  float    reglage[4];               // degrés servo, ajoutés à l'impulsion
  float    mini[4], maxi[4];         // butées en angle de Claudy
  float    vitesse;                  // °/s
};
const uint32_t CFG_VERSION = 0xC1A0D001;
const Config DEFAUT = {
  CFG_VERSION,
  {  1,    0,    2,    3 },          // cou voie 1, tête voie 0, bras D 2, bras G 3
  {  1,    1,    1,   -1 },
  {  0,    0,    0,    0 },
  {-90,  -25, -120, -120 },
  { 90,   25,   10,   10 },
  40
};
const float MILIEU[4] = {0, 0, -55, -55};   // angle de Claudy quand le servo est à mi-course
const char* NOM[4] = {"cou", "tête", "bras droit", "bras gauche"};

Config cfg = DEFAUT;
Preferences prefs;
Adafruit_PWMServoDriver pca(PCA_ADDR);
WebServer serveur(80);

float pos[4] = {0, 0, 0, 0}, cible[4] = {0, 0, 0, 0};
bool  actif[4] = {false, false, false, false};
bool  pcaOk = false;
int   brutUs[16];                    // voie libre : impulsion envoyée (0 = rien)
String ipMaison = "";
bool radarSuivi = false, radarSuiviInv = false;   // le cou suit la personne la plus proche (radar)
bool visageVivant = true, visageInv = false;       // les yeux suivent la personne (radar), voir visage()

// ---------------- base roulante (ESP-NOW) : « cou puis base » ----------------
// Option : quand la personne sort de la plage du cou (> SEUIL_BASE°), la base tourne
// lentement sur place vers elle et le cou revient au centre. Coupée par défaut, STOP l'arrête.
// Message = copie de firmware/commun/claudy_roues.h (ordre ROUES_TOURNER, + = gauche).
struct __attribute__((packed)) RouesMsg { uint8_t magic, version, ordre, numero; int16_t a, b; uint16_t vitesse; };
const uint8_t DIFFUSION[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
const float SEUIL_BASE = 50;          // degrés : au-delà, la base aide
const uint16_t VITESSE_BASE = 60;     // mm/s par roue : ≈ 34 °/s sur place (voie 203 mm)
bool suiviBase = false, suiviBaseInv = false, espnowOk = false;
uint32_t baseFinMs = 0;               // la base tourne jusqu'à cette heure : on n'écoute pas le radar
bool baseTourne() { return baseFinMs && (int32_t)(millis() - baseFinMs) < 0; }
void roues(uint8_t ordre, int16_t a = 0, uint16_t v = 0) {
  static uint8_t numero = 0;
  if (!espnowOk) return;
  RouesMsg m = {0xCA, 1, ordre, ++numero, a, 0, v};
  esp_now_send(DIFFUSION, (const uint8_t*)&m, sizeof m);
}
void basePivoter(float deg) {         // + = vers la gauche de Claudy
  deg = constrain(deg, -90, 90);
  roues(2, (int16_t)lroundf(deg * 10), VITESSE_BASE);
  baseFinMs = millis() + (uint32_t)(fabs(deg) / 34.0f * 1000) + 1200;
  if (!baseFinMs) baseFinMs = 1;
}
void baseStop() { if (baseFinMs) { roues(0); baseFinMs = 0; } }
int presetJoue = -1;                 // preset en cours (-1 = aucun)

// ---------------- journal (affiché dans la page) ----------------
String journal[30];
int journalN = 0;
uint32_t journalNum = 0;
void journaliser(const String& s) {
  Serial.println(s);
  char t[12]; snprintf(t, sizeof t, "%5lus ", millis() / 1000);
  journal[journalN % 30] = String(t) + s;
  journalN++; journalNum++;
}

// ---------------- servos ----------------
float limite(int i, float a) {
  float mn = cfg.mini[i], mx = cfg.maxi[i];
  if (i == 1 && fabs(cible[0]) > 30) { mn = max(mn, -20.0f); mx = min(mx, 20.0f); }
  return constrain(a, mn, mx);
}

// angle de Claudy -> impulsion MG90S (500..2500 µs pour 180°)
int microsecondes(int i, float a) {
  float servo = cfg.sens[i] * (a - MILIEU[i]) + cfg.reglage[i];
  servo = constrain(servo, -90, 90);
  return 1500 + (int)(servo * 1000.0f / 90.0f);
}

bool voieOk(int v) { return v >= 0 && v < 16; }

void ecrire(int i) {
  if (!actif[i] || !voieOk(cfg.voie[i])) return;
  pca.writeMicroseconds(cfg.voie[i], microsecondes(i, pos[i]));
}

void relacherServo(int i) {
  if (voieOk(cfg.voie[i])) pca.setPWM(cfg.voie[i], 0, 4096);
  actif[i] = false;
}

void relacherTout() {
  for (int v = 0; v < 16; v++) { pca.setPWM(v, 0, 4096); brutUs[v] = 0; }
  for (int i = 0; i < 4; i++) actif[i] = false;
}

void activerServo(int i) {
  if (actif[i]) return;
  actif[i] = true;
  pos[i] = cible[i];               // position inconnue : le servo y va directement
  ecrire(i);
}

void aller(int i, float a) { cible[i] = limite(i, a); activerServo(i); }

bool arrive() {
  for (int i = 0; i < 4; i++) if (actif[i] && fabs(pos[i] - cible[i]) > 0.5) return false;
  return true;
}

void rampe() {                       // toutes les 20 ms, vitesse constante
  static uint32_t t0 = 0;
  if (millis() - t0 < 20) return;
  t0 = millis();
  float pas = cfg.vitesse * 0.02f;
  for (int i = 0; i < 4; i++) {
    if (!actif[i]) continue;
    float e = cible[i] - pos[i];
    if (fabs(e) < 0.01f) continue;
    pos[i] += constrain(e, -pas, pas);
    ecrire(i);
  }
}

// ---------------- démo (sans bloquer la page) ----------------
struct Pas { int8_t i; float a; };   // i = -1 : attendre l'arrivée
const Pas DEMO[] = {
  {0, 0}, {1, 0}, {2, 0}, {3, 0}, {-1, 0},
  {1, 15}, {-1, 0}, {1, -10}, {-1, 0}, {1, 15}, {-1, 0}, {1, -10}, {-1, 0}, {1, 0},   // oui
  {0, 40}, {-1, 0}, {0, -40}, {-1, 0}, {0, 40}, {-1, 0}, {0, -40}, {-1, 0}, {0, 0}, {-1, 0}, // non
  {2, -110}, {-1, 0}, {2, -80}, {-1, 0}, {2, -110}, {-1, 0}, {2, -80}, {-1, 0}, {2, 0}, {-1, 0}, // coucou
  {2, -120}, {3, -120}, {1, 10}, {-1, 0},                                              // bras levés
  {0, 0}, {1, 0}, {2, 0}, {3, 0}, {-1, 0}
};
const int DEMO_N = sizeof(DEMO) / sizeof(DEMO[0]);
int demoPas = -1;

void demo() {
  if (demoPas >= 0) return;
  presetJoue = -1;
  demoPas = 0;
  journaliser("démo : oui, non, coucou, bras levés");
}

void demoAvance() {
  while (demoPas >= 0 && demoPas < DEMO_N) {
    const Pas& p = DEMO[demoPas];
    if (p.i < 0) { if (!arrive()) return; demoPas++; continue; }
    aller(p.i, p.a); demoPas++;
  }
  if (demoPas >= DEMO_N) { demoPas = -1; journaliser("démo finie"); }
}

void montage() {
  demoPas = -1; presetJoue = -1;
  for (int i = 0; i < 4; i++) aller(i, 0);
  journaliser("position de montage : cou 0, tête 0, bras le long du corps");
}

// ---------------- presets (positions ou petits mouvements, rejoués d'un bouton) ----------------
// 8 cases enregistrées dans la carte. Une case = un nom + jusqu'à 8 poses (cou, tête, bras D, bras G).
// -128 = ce servo ne bouge pas. Entre deux poses : on attend l'arrivée puis 150 ms.
// Pendant un preset le suivi radar est en pause, il reprend tout seul à la fin. STOP arrête tout.
const int N_PRESETS = 8, N_POSES = 8;
const int8_t RIEN = -128;
struct Preset { char nom[16]; uint8_t n; int8_t a[N_POSES][4]; };
struct Presets { uint32_t version; Preset p[N_PRESETS]; };
const uint32_t PRESETS_VERSION = 0xC1A0E001;
Presets presets;
int presetPas = 0;
uint32_t presetAttente = 0;
bool suiviAvantPreset = false;

void presetsDefaut() {
  memset(&presets, 0, sizeof presets);
  presets.version = PRESETS_VERSION;
  for (int k = 0; k < N_PRESETS; k++) for (int j = 0; j < N_POSES; j++) for (int i = 0; i < 4; i++) presets.p[k].a[j][i] = RIEN;
  auto mettre = [](int k, const char* nom, std::initializer_list<std::array<int8_t, 4>> poses) {
    strncpy(presets.p[k].nom, nom, 15);
    int j = 0;
    for (auto& q : poses) { if (j >= N_POSES) break; for (int i = 0; i < 4; i++) presets.p[k].a[j][i] = q[i]; j++; }
    presets.p[k].n = j;
  };
  const int8_t R = RIEN;
  mettre(0, "Oui",       {{R, 15, R, R}, {R, -10, R, R}, {R, 15, R, R}, {R, -10, R, R}, {R, 0, R, R}});
  mettre(1, "Non",       {{40, R, R, R}, {-40, R, R, R}, {40, R, R, R}, {-40, R, R, R}, {0, R, R, R}});
  mettre(2, "Coucou",    {{R, R, -110, R}, {R, R, -80, R}, {R, R, -110, R}, {R, R, -80, R}, {R, R, 0, R}});
  mettre(3, "Curieux",   {{35, 12, R, R}, {-35, 12, R, R}, {0, 0, R, R}});
  mettre(4, "Tout droit", {{0, 0, 0, 0}});
}

void chargerPresets() {
  if (prefs.getBytes("presets", &presets, sizeof presets) == sizeof presets && presets.version == PRESETS_VERSION) {
    for (int k = 0; k < N_PRESETS; k++) { presets.p[k].nom[15] = 0; presets.p[k].n = min<uint8_t>(presets.p[k].n, N_POSES); }
  } else presetsDefaut();
}
void sauverPresets() { prefs.putBytes("presets", &presets, sizeof presets); }

void finPreset() {
  if (presetJoue >= 0) journaliser(String("preset « ") + presets.p[presetJoue].nom + " » fini");
  presetJoue = -1;
}

void jouerPreset(int k) {
  if (k < 0 || k >= N_PRESETS || !presets.p[k].n) return;
  if (presetJoue < 0) suiviAvantPreset = radarSuivi;
  demoPas = -1; radarSuivi = false;
  presetJoue = k; presetPas = 0; presetAttente = 0;
  journaliser(String("preset « ") + presets.p[k].nom + " »");
}

void presetAvance() {
  if (presetJoue < 0) return;
  const Preset& p = presets.p[presetJoue];
  if (presetPas > 0) {                       // pose précédente : arrivée + petite pause
    if (!arrive()) return;
    if (!presetAttente) presetAttente = millis();
    if (millis() - presetAttente < 150) return;
  }
  if (presetPas >= p.n) { finPreset(); radarSuivi = suiviAvantPreset; return; }
  for (int i = 0; i < 4; i++) if (p.a[presetPas][i] != RIEN) aller(i, p.a[presetPas][i]);
  presetPas++; presetAttente = 0;
}

// STOP : plus rien ne bouge (démo, preset, suivi coupés), les servos actifs tiennent leur position
void piecesStop();                   // pieces.h
void stopTout() {
  demoPas = -1; presetJoue = -1; radarSuivi = false; baseStop();
  for (int i = 0; i < 4; i++) cible[i] = pos[i];
  piecesStop();                      // le son se tait aussi
}

// ---------------- I2C / PCA ----------------
String scanI2C() {
  String r = "";
  for (int a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) { char b[8]; snprintf(b, sizeof b, " 0x%02X", a); r += b; }
  }
  if (!r.length()) r = " rien (vérifie SDA 4 / SCL 5, VCC 3,3 V, GND commun)";
  journaliser("scan I2C :" + r);
  Wire.beginTransmission(PCA_ADDR);
  pcaOk = (Wire.endTransmission() == 0);
  return r;
}

void initPCA() {
  pca.begin();
  pca.setOscillatorFrequency(27000000);
  pca.setPWMFreq(50);
  relacherTout();
}

// ---------------- configuration enregistrée ----------------
void chargerConfig() {
  prefs.begin("claudy", false);
  Config c;
  if (prefs.getBytes("cfg", &c, sizeof c) == sizeof c && c.version == CFG_VERSION) { cfg = c; journaliser("réglages enregistrés chargés"); }
  else journaliser("réglages par défaut");
  visageVivant = prefs.getBool("vivant", true); visageInv = prefs.getBool("vinv", false);
  cfg.vitesse = constrain(cfg.vitesse, 5, 240);
}
void sauverConfig() { prefs.putBytes("cfg", &cfg, sizeof cfg); journaliser("réglages enregistrés dans la carte"); }


// ---------------- radar LD2450 (façade du torse) ----------------
// Câble : radar TX (fil blanc) -> GPIO 10, radar RX <- GPIO 11, 5 V, GND.
// Si rien n'arrive, on essaie tout seul les broches inversées et 115200 bauds.
// Trame : AA FF 03 00 | 3 cibles × 8 octets | 55 CC   (x, y, vitesse, résolution)
struct Cible { int16_t x, y, v; uint16_t res; };
struct ModeRadar { int8_t rx, tx; uint32_t baud; };
const ModeRadar MODES_RADAR[] = { {10, 11, 256000}, {11, 10, 256000}, {10, 11, 115200}, {11, 10, 115200} };
const int N_MODES_RADAR = 4;
int radarMode = 0;
Cible cibles[3];
uint8_t trame[30]; int trameN = 0;
uint32_t radarOctets = 0, radarTrames = 0, radarTrameMs = 0, radarModeMs = 0;
float octetsS = 0, tramesS = 0;
// suivi : une seule personne verrouillée, position lissée (≈1 s), zone morte en degrés
int suiviK = -1;
float sx = 0, sy = 0, zoneMorte = 8;
uint32_t suiviVuMs = 0, horsZoneMs = 0;
void suiviTrame() {
  if (suiviK >= 0 && cibles[suiviK].y <= 0) suiviK = -1;   // perdue
  if (suiviK < 0) {                                         // on prend la plus proche
    for (int k = 0; k < 3; k++) if (cibles[k].y > 0 && (suiviK < 0 || cibles[k].y < cibles[suiviK].y)) suiviK = k;
    if (suiviK < 0) return;
    sx = cibles[suiviK].x; sy = cibles[suiviK].y;
  } else {
    sx += 0.12f * (cibles[suiviK].x - sx);                  // ~11 trames/s : lissage ≈ 0,8 s
    sy += 0.12f * (cibles[suiviK].y - sy);
  }
  suiviVuMs = millis();
}

int16_t ld(uint8_t lo, uint8_t hi) {          // bit 15 = 1 : positif, 0 : négatif
  uint16_t r = lo | (hi << 8);
  return (r & 0x8000) ? (int16_t)(r - 0x8000) : -(int16_t)r;
}

void radarOuvrir(int m) {
  radarMode = m;
  Serial1.end();
  Serial1.setRxBufferSize(1024);
  Serial1.begin(MODES_RADAR[m].baud, SERIAL_8N1, MODES_RADAR[m].rx, MODES_RADAR[m].tx);
  trameN = 0; radarModeMs = millis();
  static int essais = 0;
  if (essais++ < N_MODES_RADAR) journaliser("radar : écoute sur RX GPIO " + String(MODES_RADAR[m].rx) + ", TX GPIO " + String(MODES_RADAR[m].tx) + ", " + String(MODES_RADAR[m].baud) + " bauds");
}

void radarTrame() {
  for (int k = 0; k < 3; k++) {
    const uint8_t* b = trame + 4 + 8 * k;
    cibles[k].x = ld(b[0], b[1]); cibles[k].y = ld(b[2], b[3]); cibles[k].v = ld(b[4], b[5]);
    cibles[k].res = b[6] | (b[7] << 8);
    if (!cibles[k].res && !(b[0] | b[1] | b[2] | b[3])) cibles[k] = {0, 0, 0, 0};
  }
  if (!radarTrames || millis() - radarTrameMs > 3000)
    journaliser("radar OK : RX GPIO " + String(MODES_RADAR[radarMode].rx) + ", TX GPIO " + String(MODES_RADAR[radarMode].tx) + ", " + String(MODES_RADAR[radarMode].baud) + " bauds");
  radarTrames++; radarTrameMs = millis();
  suiviTrame();
}

bool cibleOk(int k) { return cibles[k].y > 0 && millis() - radarTrameMs < 1000; }

void radar() {
  static const uint8_t ENTETE[4] = {0xAA, 0xFF, 0x03, 0x00};
  while (Serial1.available()) {
    uint8_t c = Serial1.read(); radarOctets++;
    if (trameN < 4) { trameN = (c == ENTETE[trameN]) ? trameN + 1 : (c == 0xAA ? 1 : 0); if (trameN) trame[trameN - 1] = c; continue; }
    trame[trameN++] = c;
    if (trameN == 30) { if (trame[28] == 0x55 && trame[29] == 0xCC) radarTrame(); trameN = 0; }
  }
  static uint32_t t0 = 0, o0 = 0, n0 = 0;          // débits, chaque seconde
  if (millis() - t0 >= 1000) { octetsS = radarOctets - o0; tramesS = radarTrames - n0; o0 = radarOctets; n0 = radarTrames; t0 = millis(); }
  // rien de valable depuis 2,5 s : on essaie le réglage suivant
  if (millis() - radarTrameMs > 2500 && millis() - radarModeMs > 2500) radarOuvrir((radarMode + 1) % N_MODES_RADAR);
  // option : le cou suit la personne (lissée, verrouillée, avec zone morte)
  static uint32_t ts = 0;
  if (!radarSuivi && baseFinMs) baseStop();
  if (radarSuivi && baseTourne()) { horsZoneMs = 0; suiviK = -1; }   // la base pivote : le radar tourne avec elle
  else if (radarSuivi && millis() - ts > 100) {
    if (baseFinMs) baseFinMs = 0;
    ts = millis();
    if (suiviK >= 0 && millis() - suiviVuMs < 1500) {
      float a = atan2f(sx, sy) * 57.2958f * (radarSuiviInv ? -1 : 1);
      if (fabs(a - cible[0]) > zoneMorte) {           // il faut sortir de la zone morte
        if (!horsZoneMs) horsZoneMs = millis();       // ... pendant 0,6 s d'affilée
        else if (millis() - horsZoneMs > 600) {
          horsZoneMs = 0;
          if (suiviBase && fabs(a) > SEUIL_BASE) {      // trop loin pour le cou : la base tourne, le cou revient au centre
            basePivoter(suiviBaseInv ? -a : a);
            aller(0, 0);
            journaliser("la base tourne de " + String(a, 0) + "° vers la personne");
          } else aller(0, a);
        }
      } else horsZoneMs = 0;
    } else horsZoneMs = 0;                            // personne : la tête reste où elle est
  }
}

// ---------------- visage vivant (radar -> yeux) ----------------
// Les yeux regardent la personne suivie par le radar (même quand le cou ne la suit pas),
// avec leurs petits coups d'œil ailleurs. Et Claudy réagit :
//   quelqu'un arrive après 20 s sans personne -> sursaut puis content
//   quelqu'un très près (< 35 cm) pendant 1,5 s -> il louche
//   personne pendant 5 min -> il s'endort (Zzz), réveillé en sursaut par le suivant
void visage() {
  static uint32_t t = 0, absentDepuis = 0, presentDepuis = 0, prochainLouche = 0, dernierEnvoi = 0;
  static bool present = false, dort = false, libre = true;
  static int8_t dernierX = 0, dernierY = 0;
  if (!visageVivant || !espnowOk || millis() - t < 150) return;
  t = millis();
  bool vu = suiviK >= 0 && millis() - suiviVuMs < 1500 && millis() - radarTrameMs < 1000;
  if (vu && !present) {                                   // quelqu'un arrive
    present = true; presentDepuis = millis();
    if (dort) { claudyEnvoyerAnimation(ANIM_AUCUNE); claudyEnvoyerAnimation(ANIM_SURSAUT); dort = false; journaliser("visage : réveillé !"); }
    else if (absentDepuis && millis() - absentDepuis > 20000) { claudyEnvoyerAnimation(ANIM_SURSAUT); journaliser("visage : quelqu'un arrive"); }
  }
  if (!vu && present) { present = false; absentDepuis = millis(); }
  if (!absentDepuis) absentDepuis = millis();
  if (!present) {
    if (!libre && millis() - absentDepuis > 3000) { claudyRegardLibre(CIBLE_YEUX); libre = true; }
    if (!dort && millis() - absentDepuis > 300000UL) { claudyEnvoyerAnimation(ANIM_DODO, CLAUDY_ANIM_EN_BOUCLE); dort = true; journaliser("visage : personne depuis 5 min, il s'endort"); }
    return;
  }
  // où est la personne, vue de la tête (le cou a peut-être déjà tourné vers elle)
  float a = atan2f(sx, sy) * 57.2958f * (radarSuiviInv ? -1 : 1) - pos[0];
  float x = constrain(a * 2.5f, -100.0f, 100.0f) * (visageInv ? -1 : 1);
  float y = -15 - 25 * constrain((1500 - sy) / 1200.0f, 0.0f, 1.0f);     // tout près : il lève les yeux
  int8_t gx = (int8_t)x, gy = (int8_t)y;
  if (abs(gx - dernierX) > 3 || abs(gy - dernierY) > 3 || millis() - dernierEnvoi > 1000) {
    claudyEnvoyerRegard(gx, gy, CIBLE_YEUX);
    dernierX = gx; dernierY = gy; dernierEnvoi = millis(); libre = false;
  }
  if (sy < 350 && millis() - presentDepuis > 1500 && millis() > prochainLouche) {
    claudyEnvoyerAnimation(ANIM_LOUCHE); prochainLouche = millis() + 20000;
  }
}

String jsonRadar() {
  String s = "{\"rx\":" + String(MODES_RADAR[radarMode].rx) + ",\"tx\":" + String(MODES_RADAR[radarMode].tx);
  s += ",\"baud\":" + String(MODES_RADAR[radarMode].baud) + ",\"octets_s\":" + String(octetsS, 0) + ",\"trames_s\":" + String(tramesS, 0);
  s += ",\"trames\":" + String(radarTrames) + ",\"ok\":"; s += (millis() - radarTrameMs < 1000 && radarTrames) ? "true" : "false";
  s += ",\"suivi\":"; s += radarSuivi ? "true" : "false";
  s += ",\"inv\":"; s += radarSuiviInv ? "true" : "false";
  s += ",\"base\":"; s += suiviBase ? "true" : "false";
  s += ",\"binv\":"; s += suiviBaseInv ? "true" : "false";
  s += ",\"espnow\":"; s += espnowOk ? "true" : "false";
  s += ",\"vivant\":"; s += visageVivant ? "true" : "false";
  s += ",\"vinv\":"; s += visageInv ? "true" : "false";
  s += ",\"zone\":" + String(zoneMorte, 0) + ",\"suivie\":" + String(suiviK + 1);
  s += ",\"cibles\":[";
  bool premier = true;
  for (int k = 0; k < 3; k++) {
    if (!cibleOk(k)) continue;
    if (!premier) s += ",";
    premier = false;
    s += "{\"n\":" + String(k + 1) + ",\"x\":" + cibles[k].x + ",\"y\":" + cibles[k].y + ",\"v\":" + cibles[k].v + "}";
  }
  return s + "]}";
}

void oublierWifi();
// ---------------- page web ----------------
String jsonEtat() {
  String s = "{\"pca\":"; s += pcaOk ? "true" : "false";
  s += ",\"vitesse\":" + String(cfg.vitesse, 0);
  s += ",\"demo\":"; s += demoPas >= 0 ? "true" : "false";
  s += ",\"ip\":\"" + ipMaison + "\"";
  s += ",\"joue\":" + String(presetJoue) + ",\"presets\":[";
  for (int k = 0; k < N_PRESETS; k++) {
    if (k) s += ",";
    String nom = presets.p[k].nom; nom.replace("\\", "/"); nom.replace("\"", "'");
    s += "{\"nom\":\"" + nom + "\",\"poses\":\"";
    for (int j = 0; j < presets.p[k].n; j++) {
      if (j) s += ";";
      for (int i = 0; i < 4; i++) { if (i) s += ","; int8_t a = presets.p[k].a[j][i]; s += a == RIEN ? String("x") : String(a); }
    }
    s += "\"}";
  }
  s += "]";
  s += ",\"servos\":[";
  for (int i = 0; i < 4; i++) {
    if (i) s += ",";
    s += "{\"nom\":\"" + String(NOM[i]) + "\",\"voie\":" + cfg.voie[i] + ",\"sens\":" + cfg.sens[i];
    s += ",\"reglage\":" + String(cfg.reglage[i], 1) + ",\"mini\":" + String(cfg.mini[i], 0) + ",\"maxi\":" + String(cfg.maxi[i], 0);
    s += ",\"pos\":" + String(pos[i], 1) + ",\"cible\":" + String(cible[i], 1);
    s += ",\"us\":" + String(microsecondes(i, pos[i]));
    s += ",\"actif\":"; s += actif[i] ? "true" : "false";
    s += "}";
  }
  s += "],\"brut\":[";
  for (int v = 0; v < 16; v++) { if (v) s += ","; s += brutUs[v]; }
  s += "],\"radar\":" + jsonRadar();
  s += ",\"lognum\":" + String(journalNum) + ",\"log\":[";
  int n = min(journalN, 30);
  for (int k = 0; k < n; k++) {
    String l = journal[(journalN - n + k) % 30]; l.replace("\\", "/"); l.replace("\"", "'");
    if (k) s += ",";
    s += "\"" + l + "\"";
  }
  s += "]}";
  return s;
}

float arg(const char* n, float d = 0) { return serveur.hasArg(n) ? serveur.arg(n).toFloat() : d; }
int servoArg() { int i = (int)arg("i", -1); return (i >= 0 && i < 4) ? i : -1; }

void pageCommande() {
  serveur.sendHeader("Access-Control-Allow-Origin", "*");   // l'appli iPhone (servie par la base) appelle le cerveau
  String c = serveur.arg("c");
  int i = servoArg();
  if (c == "angle" && i >= 0) {
    demoPas = -1; presetJoue = -1;
    if (i == 0 && radarSuivi) { radarSuivi = false; journaliser("cou bougé à la main : suivi coupé"); }
    aller(i, arg("a"));
  }
  else if (c == "stop") { stopTout(); journaliser("STOP : tout s'arrête, les servos tiennent"); }
  else if (c == "jouer") jouerPreset((int)arg("p", -1));
  else if (c == "preset") {               // p=0..7, nom=..., poses="cou,tete,brasD,brasG;..." (x = ne bouge pas)
    int k = (int)arg("p", -1);
    if (k < 0 || k >= N_PRESETS) { serveur.send(400, "text/plain", "case 0..7"); return; }
    if (presetJoue == k) presetJoue = -1;
    Preset q; memset(&q, 0, sizeof q);
    for (int j = 0; j < N_POSES; j++) for (int m = 0; m < 4; m++) q.a[j][m] = RIEN;
    strncpy(q.nom, serveur.arg("nom").c_str(), 15);
    String t = serveur.arg("poses"); t += ";";
    int j = 0, m = 0; String v = "";
    for (unsigned int n = 0; n < t.length() && j < N_POSES; n++) {
      char ch = t[n];
      if (ch == ',' || ch == ';') {
        v.trim();
        if (m < 4) q.a[j][m] = (v.length() && v != "x") ? (int8_t)constrain(v.toInt(), -127, 127) : RIEN;
        m++; v = "";
        if (ch == ';') { if (m > 1 || q.a[j][0] != RIEN) j++; m = 0; }
      } else v += ch;
    }
    q.n = j;
    presets.p[k] = q; sauverPresets();
    journaliser(q.n ? String("preset ") + (k + 1) + " « " + q.nom + " » enregistré (" + q.n + " poses)" : String("case ") + (k + 1) + " vidée");
  }
  else if (c == "activer") { if (i >= 0) activerServo(i); else for (int k = 0; k < 4; k++) activerServo(k); journaliser(i >= 0 ? String(NOM[i]) + " activé" : "servos activés"); }
  else if (c == "relacher") {
    demoPas = -1;
    if (i >= 0) { relacherServo(i); journaliser(String(NOM[i]) + " relâché"); }
    else { radarSuivi = false; presetJoue = -1; baseStop(); relacherTout(); journaliser("TOUT relâché"); }
  }
  else if (c == "montage") montage();
  else if (c == "demo") demo();
  else if (c == "vitesse") { cfg.vitesse = constrain(arg("v", 40), 5, 240); journaliser("vitesse " + String(cfg.vitesse, 0) + " °/s"); }
  else if (c == "scan") scanI2C();
  else if (c == "config" && i >= 0) {
    int v = (int)arg("voie", cfg.voie[i]);
    if (v != cfg.voie[i]) { relacherServo(i); cfg.voie[i] = constrain(v, -1, 15); }
    cfg.sens[i] = arg("sens", cfg.sens[i]) < 0 ? -1 : 1;
    cfg.reglage[i] = constrain(arg("reglage", cfg.reglage[i]), -90, 90);
    float mn = constrain(arg("mini", cfg.mini[i]), -180, 180), mx = constrain(arg("maxi", cfg.maxi[i]), -180, 180);
    if (mn > mx) { float t = mn; mn = mx; mx = t; }
    cfg.mini[i] = mn; cfg.maxi[i] = mx;
    cible[i] = limite(i, cible[i]);
    ecrire(i);
    journaliser(String(NOM[i]) + " : voie " + cfg.voie[i] + ", sens " + cfg.sens[i] + ", réglage " + String(cfg.reglage[i], 1) +
        ", butées " + String(cfg.mini[i], 0) + ".." + String(cfg.maxi[i], 0) + " (pas encore enregistré)");
  }
  else if (c == "sauver") sauverConfig();
  else if (c == "defaut") { relacherTout(); cfg = DEFAUT; for (int k = 0; k < 4; k++) cible[k] = 0; sauverConfig(); journaliser("réglages d'usine remis"); }
  else if (c == "brut") {
    int v = (int)arg("voie", -1), us = (int)arg("us", 1500);
    if (voieOk(v)) {
      us = constrain(us, 500, 2500); brutUs[v] = us;
      for (int k = 0; k < 4; k++) if (cfg.voie[k] == v) actif[k] = false;   // la voie libre prend la main
      pca.writeMicroseconds(v, us);
    }
  }
  else if (c == "brutoff") { int v = (int)arg("voie", -1); if (voieOk(v)) { pca.setPWM(v, 0, 4096); brutUs[v] = 0; journaliser("voie " + String(v) + " relâchée"); } }
  else if (c == "suivi") { radarSuivi = arg("on") > 0; radarSuiviInv = arg("inv") > 0; zoneMorte = constrain(arg("z", zoneMorte), 2, 30); horsZoneMs = 0;
    suiviBase = arg("b", suiviBase) > 0; suiviBaseInv = arg("binv", suiviBaseInv) > 0; if (!radarSuivi || !suiviBase) baseStop();
    if (radarSuivi) { activerServo(0); demoPas = -1; } presetJoue = -1;
    journaliser(radarSuivi ? "le cou suit la personne (zone morte " + String(zoneMorte, 0) + "°)" : "suivi coupé"); }
  else if (c == "vivant") { visageVivant = arg("on") > 0; visageInv = arg("inv") > 0;
    prefs.putBool("vivant", visageVivant); prefs.putBool("vinv", visageInv);
    if (!visageVivant && espnowOk) claudyRegardLibre(CIBLE_YEUX);
    journaliser(visageVivant ? "les yeux suivent la personne" : "regard libre"); }
  else if (c == "oublierwifi") { serveur.send(200, "application/json", jsonEtat()); oublierWifi(); }
  else if (c == "wifi") {
    prefs.putString("ssid", serveur.arg("ssid")); prefs.putString("mdp", serveur.arg("mdp"));
    journaliser("Wi-Fi maison enregistré : redémarre la carte (bouton RST)");
  }
  else { serveur.send(400, "text/plain", "commande inconnue"); return; }
  serveur.send(200, "application/json", jsonEtat());
}

void oublierWifi() {
  prefs.remove("ssid"); prefs.remove("mdp");
  journaliser("Wi-Fi maison oublié : redémarrage, seul Claudy robot restera");
  delay(500); ESP.restart();
}

#include "pieces.h"     // pièces du 19 déc. : son, micros, LED par zone, MPU6050

void routesVisage();
void initWifi() {
  String ssid = prefs.getString("ssid", ""), mdp = prefs.getString("mdp", "");
  WiFi.setHostname("claudy");
  int canal = AP_CANAL;
  // 1) le Wi-Fi « Claudy robot » de la base (adresse fixe 192.168.4.200)
  WiFi.mode(WIFI_STA);
  WiFi.config(ROBOT_IP, ROBOT_PASSERELLE, ROBOT_MASQUE);
  WiFi.begin(ROBOT_NOM, ROBOT_MDP);
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 10000) delay(200);
  if (WiFi.status() == WL_CONNECTED) {
    surRobot = true; ipMaison = WiFi.localIP().toString(); canal = WiFi.channel();
    WiFi.setAutoReconnect(true);
    journaliser(String("Wi-Fi « ") + ROBOT_NOM + " » OK : http://" + ipMaison);
  } else {
    WiFi.disconnect(true, false);
    WiFi.config(INADDR_NONE, INADDR_NONE, INADDR_NONE);   // box : adresse donnée par la box
    journaliser(String("pas de Wi-Fi « ") + ROBOT_NOM + " » (base éteinte ?)");
  }
  // 2) sinon la box (si enregistrée), 3) sinon son propre Wi-Fi de secours « Claudy robot » (appli sur http://192.168.4.1, page de test sur /test)
  if (!surRobot && ssid.length()) {
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid.c_str(), mdp.c_str());
    uint32_t t = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t < 15000) delay(200);
    if (WiFi.status() == WL_CONNECTED) {
      ipMaison = WiFi.localIP().toString();
      canal = WiFi.channel();
      journaliser("Wi-Fi maison OK : http://" + ipMaison + "  ou  http://claudy.local");
    } else {
      // échec : on coupe complètement la connexion à la box, sinon elle
      // change de canal sans arrêt et rend le Wi-Fi de secours introuvable
      WiFi.disconnect(true, false);
      journaliser("Wi-Fi maison « " + ssid + " » refusé ou introuvable : seul Claudy robot marche");
    }
  }
  if (!surRobot) {
    WiFi.mode(WIFI_AP_STA);            // STA gardé pour chercher « Claudy robot »
    WiFi.softAP(AP_NOM, AP_MDP, canal);
    journaliser(String("Wi-Fi de secours « ") + AP_NOM + " » (mot de passe " + AP_MDP + ") -> http://192.168.4.1");
  }
  if (MDNS.begin("claudy")) MDNS.addService("http", "tcp", 80);
  serveur.on("/", [] { serveur.send_P(200, "text/html; charset=utf-8", APPLI); });     // appli iPhone
  serveur.on("/test", [] { serveur.send_P(200, "text/html; charset=utf-8", PAGE); }); // page de test complète
  serveur.on("/etat", [] { serveur.sendHeader("Access-Control-Allow-Origin", "*"); serveur.send(200, "application/json", jsonEtat()); });
  serveur.on("/cmd", pageCommande);
  routesVisage();
  piecesRoutes();
  claudyMajRoutes(serveur);          // mise à jour par Wi-Fi depuis l'appli (onglet 🔄)
  serveur.begin();
  // ESP-NOW (même canal que le Wi-Fi : celui de la box, sinon 11) pour faire pivoter la base
  espnowOk = esp_now_init() == ESP_OK;
  if (espnowOk) { esp_now_peer_info_t pair = {}; memcpy(pair.peer_addr, DIFFUSION, 6); pair.channel = 0; pair.ifidx = ipMaison.length() ? WIFI_IF_STA : WIFI_IF_AP; esp_now_add_peer(&pair); }
  journaliser(espnowOk ? "ESP-NOW prêt (base roulante)" : "ESP-NOW indisponible");
}

// ---------------- visage sans la base : mêmes routes que l'appli servie par la base ----------------
void visageOk() { serveur.sendHeader("Access-Control-Allow-Origin", "*"); serveur.send(200, "text/plain", "ok"); }
void routesVisage() {
  serveur.on("/humeur", [] { claudyEnvoyerHumeur((ClaudyExpression)(int)arg("n", 0)); visageOk(); });
  serveur.on("/anim", [] { claudyEnvoyerAnimation((uint8_t)arg("n", 0)); visageOk(); });
  serveur.on("/style", [] { claudyEnvoyerStyle((uint8_t)arg("n", CLAUDY_STYLE_SUIVANT)); visageOk(); });
  serveur.on("/cligne", [] { claudyEnvoyerAction(ACTION_CLIGNER); visageOk(); });
  serveur.on("/demo", [] { claudyEnvoyerAction(arg("on", 1) ? ACTION_DEMO_ON : ACTION_DEMO_OFF); visageOk(); });
  serveur.on("/regard", [] {
    if (arg("libre", 0)) claudyRegardLibre();
    else claudyEnvoyerRegard((int8_t)constrain((int)arg("x", 0), -100, 100), (int8_t)constrain((int)arg("y", 0), -100, 100));
    visageOk();
  });
  serveur.on("/feu", [] { claudyEnvoyerAnimation(ANIM_SURSAUT); visageOk(); });
  serveur.on("/scene", [] { claudyEnvoyerScene((uint8_t)arg("n", SCENE_AUTO), (uint8_t)arg("p", 0)); visageOk(); });
  serveur.on("/texte", [] { claudyEnvoyerTexte(serveur.arg("t").c_str()); visageOk(); });
  serveur.on("/panlum", [] { claudyEnvoyerLuminosite((uint8_t)constrain((int)arg("l", 128), 1, 255)); visageOk(); });
  // ordres de la base (conduire, figures, néons) : rien à faire sans elle
  for (const char* r : {"/j", "/stop", "/libre", "/figure", "/neons"}) serveur.on(r, visageOk);
}

// ---------------- moniteur série (comme l'ancien firmware) ----------------
void serie() {
  if (!Serial.available()) return;
  String l = Serial.readStringUntil('\n'); l.trim();
  if (!l.length()) return;
  char c = l[0];
  if (c == 'm') montage();
  else if (c == 'd') demo();
  else if (c == 'x') { relacherTout(); journaliser("TOUT relâché"); }
  else if (c == 'i') scanI2C();
  else if (c == 'w') { if (l.indexOf('-') > 0) oublierWifi(); journaliser("Wi-Fi maison : " + (ipMaison.length() ? "http://" + ipMaison : String("non connecté")) + " ; Claudy robot : http://192.168.4.1"); }
  else if (c == 'v') { cfg.vitesse = constrain(l.substring(1).toFloat(), 5, 240); journaliser("vitesse " + String(cfg.vitesse, 0) + " °/s"); }
  else if (c >= '0' && c <= '3') { int i = c - '0'; aller(i, l.substring(1).toFloat()); journaliser(String(NOM[i]) + " -> " + String(cible[i], 0) + "°"); }
  else Serial.println("? commandes : m, d, x, i, v 40, 0 45");
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BOOT, INPUT_PULLUP);
  delay(800);
  journaliser("Claudy - page web de test PCA9685");
  chargerConfig();
  chargerPresets();
  Wire.begin(PIN_SDA, PIN_SCL, 100000);
  scanI2C();
  initPCA();
  piecesDemarrer();
  journaliser(pcaOk ? "PCA9685 OK (0x40). Servos relâchés : rien ne bouge avant un clic." : "PCA9685 ABSENTE en 0x40 !");
  initWifi();
  radarOuvrir(0);
}

// La base a la priorité : si le cerveau a démarré avant elle (Wi-Fi de secours ou box), il regarde
// toutes les 30 s si le Wi-Fi « Claudy robot » de la base est apparu, et la rejoint sans redémarrer
// (les servos restent tenus par la PCA). Son propre Wi-Fi de secours porte le même nom : on l'ignore par son adresse.
void pairEspnow(wifi_interface_t ifx);
void passerSurRobot() {
  journaliser(String("« ") + ROBOT_NOM + " » de la base trouvé : le cerveau la rejoint");
  WiFi.softAPdisconnect(true);
  WiFi.disconnect(false, false);
  WiFi.mode(WIFI_STA);
  WiFi.config(ROBOT_IP, ROBOT_PASSERELLE, ROBOT_MASQUE);
  WiFi.begin(ROBOT_NOM, ROBOT_MDP);
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 10000) { serveur.handleClient(); delay(50); }
  if (WiFi.status() != WL_CONNECTED) { journaliser("connexion à la base ratée : redémarrage"); delay(300); ESP.restart(); }
  surRobot = true; ipMaison = WiFi.localIP().toString();
  WiFi.setAutoReconnect(true);
  pairEspnow(WIFI_IF_STA);
  journaliser(String("Wi-Fi « ") + ROBOT_NOM + " » OK : http://" + ipMaison);
}
void pairEspnow(wifi_interface_t ifx) {   // ESP-NOW : diffusion par l'interface Wi-Fi active
  if (!espnowOk) return;
  if (esp_now_is_peer_exist(DIFFUSION)) esp_now_del_peer(DIFFUSION);
  esp_now_peer_info_t pair = {}; memcpy(pair.peer_addr, DIFFUSION, 6); pair.channel = 0; pair.ifidx = ifx;
  esp_now_add_peer(&pair);
}
// La base a disparu (éteinte, ou passée sur la box) : sans redémarrer, le cerveau retourne sur la box
// si elle est enregistrée, sinon recrée son Wi-Fi de secours « Claudy robot ». Il continue ensuite de guetter la base.
void quitterRobot() {
  journaliser(String("« ") + ROBOT_NOM + " » de la base perdu : le cerveau reprend la main");
  surRobot = false; ipMaison = "";
  if (espnowOk) esp_now_deinit();
  WiFi.disconnect(false, false);       // false : le Wi-Fi reste démarré (sinon le cœur 2.0.17 le désinitialise)
  WiFi.config(INADDR_NONE, INADDR_NONE, INADDR_NONE);
  String ssid = prefs.getString("ssid", ""), mdp = prefs.getString("mdp", "");
  int canal = AP_CANAL;
  if (ssid.length()) {
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid.c_str(), mdp.c_str());
    uint32_t t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) { serveur.handleClient(); delay(50); }
    if (WiFi.status() == WL_CONNECTED) {
      ipMaison = WiFi.localIP().toString(); canal = WiFi.channel();
      journaliser("Wi-Fi maison OK : http://" + ipMaison + "  ou  http://claudy.local");
    } else WiFi.disconnect(false, false);
  }
  WiFi.mode(WIFI_AP_STA);              // comme au démarrage : Wi-Fi de secours en plus (et STA pour guetter la base)
  WiFi.softAP(AP_NOM, AP_MDP, canal);
  journaliser(String("Wi-Fi de secours « ") + AP_NOM + " » -> http://192.168.4.1");
  espnowOk = esp_now_init() == ESP_OK;
  pairEspnow(ipMaison.length() ? WIFI_IF_STA : WIFI_IF_AP);
  journaliser(espnowOk ? "ESP-NOW prêt" : "ESP-NOW indisponible");
}
void surveillerRobot() {               // sur la base : 20 s sans connexion = elle n'est plus là
  static uint32_t perdu = 0;
  if (!surRobot || WiFi.status() == WL_CONNECTED) { perdu = 0; return; }
  if (!perdu) perdu = millis();
  if (millis() - perdu > 20000) { perdu = 0; quitterRobot(); }
}
void chercherRobot() {
  static uint32_t t = 0;
  if (surRobot || millis() - t < 30000) return;
  int n = WiFi.scanComplete();
  if (n == WIFI_SCAN_RUNNING) return;
  if (n >= 0) {
    bool vu = false;
    String moi = WiFi.softAPmacAddress();
    for (int k = 0; k < n; k++) if (WiFi.SSID(k) == ROBOT_NOM && !WiFi.BSSIDstr(k).equalsIgnoreCase(moi)) vu = true;
    WiFi.scanDelete();
    t = millis();
    if (vu) passerSurRobot();
    return;
  }
  t = millis();
  WiFi.scanNetworks(true);
}

void loop() {
  serveur.handleClient();
  chercherRobot();
  surveillerRobot();
  demoAvance();
  presetAvance();
  rampe();
  radar();
  visage();
  piecesBoucle();
  serie();
  if (digitalRead(PIN_BOOT) == LOW) {               // BOOT court = STOP, BOOT 5 s = oublier le Wi-Fi maison
    delay(30);
    if (digitalRead(PIN_BOOT) == LOW) {
      demoPas = -1; presetJoue = -1; radarSuivi = false; baseStop(); relacherTout(); journaliser("bouton BOOT : TOUT relâché");
      uint32_t t = millis();
      while (digitalRead(PIN_BOOT) == LOW) { delay(10); if (millis() - t > 5000) oublierWifi(); }
    }
  }
}
