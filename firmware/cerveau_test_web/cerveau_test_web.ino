// =====================================================================
//  Claudy : PAGE WEB DE TEST de la PCA9685 (cerveau ESP32-S3-DevKitC-1 N16R8)
//
//  Le cerveau crée son propre Wi-Fi :  « Claudy robot »  mot de passe  claudy1234
//  -> connecte le PC (ou le téléphone) dessus, puis ouvre  http://192.168.100.164
//  (optionnel : dans la page, « Wi-Fi de la maison » -> ensuite http://claudy.local
//   ou l'adresse affichée au moniteur série ; BOOT tenu 5 s = oublier ce Wi-Fi)
//
//  Câblage (16 déc. : la PCA9685 est remplacée par l'ESP DU CORPS, firmware/corps) :
//    voies 0..7 = sorties de l'ESP du corps (socle), commandées par ESP-NOW :
//      cou S0 -> voie 0 (GPIO 25 du corps), bras droit S2 -> voie 2 (GPIO 32), bras gauche S3 -> voie 3 (GPIO 33)
//    voie 8 = GPIO 6 du cerveau : servo de la TÊTE S1, branché directement dans la tête
//  Radar LD2450 : sur l'ESP du corps (il renvoie les trames) ; encore lu ici s'il est
//  branché sur le cerveau (TX radar -> GPIO 10, RX radar <- GPIO 11).
//  Dans le cou ne passent plus que le 5 V et la masse.
//  Tout se règle dans la page (voie, sens, réglage, butées) et s'enregistre
//  dans la carte (bouton « Enregistrer »), sans recompiler.
//
//  SÉCURITÉ : au démarrage le cou et les bras sont relâchés, rien ne bouge avant un clic.
//  Sauf la TÊTE (23 déc.) : trop lourde, elle tombait à chaque redémarrage ; elle se tient droite toute seule.
//
//  Le moniteur série (115200) marche aussi : m, d, x, i, v 40, 0 45 (servo 0 à 45°).
//
//  Cœur ESP32 2.0.17, bibliothèque FastLED 3.7.8 (LED de l'auréole).
// =====================================================================
#include <Wire.h>
#include <WiFi.h>
#include <esp_now.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <array>
#include "appli.h"      // l'appli iPhone (onglets Moteurs + Visage) quand Claudy est sans sa base
#include "src/commun/claudy_envoi.h"   // visages, yeux, panneau (copie de firmware/commun, refaite par compiler_arduino_cli.bat)
#include "src/commun/claudy_canal.h"   // balise : les yeux et la bouche suivent le canal Wi-Fi du cerveau
#include "src/pisteur.h"                // qui est devant, et où (radar + caméra)
#include "src/ecolage.h"                // il apprend la pièce : où et quand les gens passent, les meubles
#include "src/commun/claudy_jeu.h"      // jeux tactiles : le cerveau fait les sons et bloque les moteurs
#include "src/commun/claudy_corps.h"    // servos du corps et radar par ESP-NOW (ESP du socle)
#include <FastLED.h>
#include "src/commun/claudy_lumieres.h" // les LED suivent le visage (effet « Vivant »)
lumieres::Visage visageLum;
#define CLAUDY_MAJ_CARTE MAJ_CERVEAU
#include "src/commun/claudy_box.h"     // box assez forte, ou « Claudy robot » ?
#include "src/commun/claudy_maj.h"     // mise à jour par Wi-Fi : /maj (et /maj/reveil pour les yeux, la bouche, la télécommande)
#define CLAUDY_COTE 3                   // une liaison de moins de côté : le relais de la base en a besoin (relais.h)
#include "src/commun/claudy_serveur.h" // serveur web plus vif : n'attend pas une liaison muette, page compressée

#define PIN_TETE  6                 // servo de la tête, en direct (voie 8)
#define VOIE_TETE 8                 // voies 0..7 = ESP du corps, 8 = GPIO 6 du cerveau
#define NB_VOIES  9
#define LEDC_TETE 0                 // canal LEDC du servo de la tête (50 Hz, 14 bits)
#define PIN_BOOT  0                 // bouton BOOT : court = tout relâcher, 5 s = oublier le Wi-Fi maison

const char* AP_NOM = "Claudy robot";   // Wi-Fi de secours : même nom que celui de la base
const char* AP_MDP = "claudy1234";
const int   AP_CANAL = 11;
// Wi-Fi unique de Claudy, créé par la base roulante : le cerveau s'y met en premier, à une adresse fixe
const char* ROBOT_NOM = "Claudy robot";
const char* ROBOT_MDP = "claudy1234";
const IPAddress SANS_IP(0, 0, 0, 0);        // = adresse donnée par la box (pas INADDR_NONE : voir src/relais.h)
const IPAddress ROBOT_IP(192, 168, 100, 164), ROBOT_PASSERELLE(192, 168, 100, 1), ROBOT_MASQUE(255, 255, 255, 0);
bool surRobot = false;          // même canal que la box / l'ESP-NOW de Claudy
bool surBox = false;            // sur la box de la maison (prioritaire depuis le 20 déc.)
uint32_t essaiSansBox = 0;      // essai « comme dans la cuisine » : jusqu'à quand (millis) faire comme si la box n'existait pas
int boxForce = -127;            // dernier signal de la box mesuré avant d'y entrer (dBm)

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
  {  0,    8,    2,    3 },          // cou voie 0, tête voie 8 (cerveau), bras D 2, bras G 3
  {  1,    1,   -1,    1 },          // bras v1.18 (baïonnette) : D -1, G +1 (testé le 20 déc.)
  {  0,    0,    0,    0 },
  {-90,  -25, -120, -120 },
  { 90,   25,   10,   10 },
  40
};
const float MILIEU[4] = {0, 0, -55, -55};   // angle de Claudy quand le servo est à mi-course
const char* NOM[4] = {"cou", "tête", "bras droit", "bras gauche"};

Config cfg = DEFAUT;
Preferences prefs;
ClaudyServeur serveur(80);

float pos[4] = {0, 0, 0, 0}, cible[4] = {0, 0, 0, 0};
bool  actif[4] = {false, false, false, false};
// Repos automatique : un servo immobile qui ne porte rien est relâché (il ne chauffe plus, ne grogne plus), et
// repart en douceur de là où il était. Jamais la tête : son poids la ferait tomber. /cmd?c=repos&on=0 pour couper.
const uint32_t REPOS_MS = 30000, REPOS_SUIVI_MS = 120000;
bool reposAuto = true;
bool enRepos[4] = {false, false, false, false};      // relâché par le repos automatique (pas par matt)
uint32_t bougeMs[4] = {0, 0, 0, 0};                  // dernier ordre ou mouvement
// Dernières positions, gardées pendant un redémarrage (pas une coupure de courant) : pas de sursaut au 1er geste
RTC_NOINIT_ATTR uint32_t posGardeOk;
RTC_NOINIT_ATTR float posGarde[4];
const uint32_t POS_GARDE = 0xC1A0B05E;
bool  pcaOk = false;                 // = ESP du corps entendu depuis moins de 1,5 s (nom gardé pour l'appli)
int   brutUs[NB_VOIES];              // voie libre : impulsion envoyée (0 = rien)
uint16_t sortieUs[NB_VOIES];         // ce que chaque voie reçoit (0 = relâchée)
bool  corpsChange = true;
volatile uint32_t corpsVuMs = 0;     // dernier état reçu de l'ESP du corps
ClaudyCorpsMsg corpsEtat = {};
String ipMaison = "";
bool radarSuivi = false, radarSuiviInv = true;   // Claudy suit la personne (radar + caméra) : allumé à la fin de setup(), à chaque démarrage
bool suiviLibre();                   // suivi allumé ET rien d'autre ne tient les moteurs (réglage, démo, preset, jeu)
namespace ecole { extern ecolage::Ecolage e; void gens(); }   // écolage : ecole.h
pisteur::Pisteur piste;               // les personnes devant Claudy (radar + caméra)
pisteur::SuiviCou suiviCou;
pisteur::GesteCou gesteCou;          // vitesse du cou pendant le suivi : /cmd?c=vif&v=130
pisteur::SuiviTete suiviTete;        // la tête (haut/bas) participe un peu, rarement : /cmd?c=tete&on=0|1&sens=1|-1
pisteur::GesteCou gesteTete(12, 40); // et tout doucement : elle est lourde
pisteur::GesteCou gesteCouLent(20, 60);   // retour au centre
bool teteSuit = true, teteLente = false;
bool couLent = false;                // le cou revient au centre : doucement
int8_t camSens = -1;                 // sens de l'image par rapport au COU (24 déc. : le cou compte à l'envers du radar et de la caméra, d'où radarSuiviInv et -1 ici). Pas appris avec le radar :
                                     // son écart de 10° passait pour un miroir. Réglable : /cmd?c=camera&sens=1|-1&dec=0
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
volatile uint32_t baseAutreFin = 0;   // pareil quand c'est la caméra qui l'a demandé
bool baseTourne() {
  return (baseFinMs && (int32_t)(millis() - baseFinMs) < 0) || (baseAutreFin && (int32_t)(millis() - baseAutreFin) < 0);
}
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
namespace tel { void recuSuivre(uint8_t quoi); bool occupe(); }
void baseStop() { if (baseFinMs) { roues(0); baseFinMs = 0; } }
// 🎉 mode party (party.h)
bool partyEnCours(); bool partyOccupe(); void partyStop(bool ranger); void partyDanse(bool suivi); void tetePassage(bool vite); void partySpectacle(bool on); void changerMode(bool trash); String partyJson();
void jeuSansSuivi();
bool jeuEnCours();                   // un enfant touche le visage : aucun moteur ne bouge (jeux_tactiles.h)
bool majEnPause(); String majModeJson(); void majModeRecu(const uint8_t* d);   // une carte se met à jour : Claudy ne fait plus rien (mode_maj.h)
bool aleaMuet(); bool aleaEnCours(); void aleaArreter();   // 🎲 aléatoire (aleatoire.h)
namespace bruit { extern bool trash; }   // 😇/😈 (bruitages.h)
int presetJoue = -1;                 // preset en cours (-1 = aucun)
extern int demoPas;
bool depuisCamera();                 // la demande en cours vient de la caméra (plus bas)
int brasCamera[2] = {0, 0};          // dernier angle de chaque bras voulu par la caméra
bool brasARendre[2] = {false, false};   // son « redescends » est arrivé pendant un preset, une démo ou un réglage : à faire après
extern int reglageI; void reglageFin();   // reglage.h : moteur poussé à la main depuis l'appli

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
// Jusqu'où le servo peut vraiment aller (±90° autour de son milieu), en angle de Claudy. Tête : ±20° au plus (son poids, le visage).
void course(int i, float& lo, float& hi) {
  float a = MILIEU[i] + cfg.sens[i] * (-90 - cfg.reglage[i]), b = MILIEU[i] + cfg.sens[i] * (90 - cfg.reglage[i]);
  lo = min(a, b); hi = max(a, b);
  if (i == 1) { lo = max(lo, -20.0f); hi = min(hi, 20.0f); }
}
float limite(int i, float a) {
  float lo, hi; course(i, lo, hi);
  return constrain(constrain(a, cfg.mini[i], cfg.maxi[i]), lo, hi);
}
// Les gestes tout faits (démo, party, presets d'usine) grandissent avec les butées : si matt donne plus de place
// au cou, le « non » est plus large (2 fois au plus). Jamais plus petit qu'avant : aller() coupe aux butées.
const float GESTE_MAX[4] = {40, 15, 120, 120};       // le plus grand angle des gestes d'usine
float ample(int i, float a) {
  float b = a < 0 ? -cfg.mini[i] : cfg.maxi[i];
  return a * constrain(b / GESTE_MAX[i], 1.0f, 2.0f);
}

// angle de Claudy -> impulsion MG90S (500..2500 µs pour 180°)
int microsecondes(int i, float a) {
  float servo = cfg.sens[i] * (a - MILIEU[i]) + cfg.reglage[i];
  servo = constrain(servo, -90, 90);
  return 1500 + (int)(servo * 1000.0f / 90.0f);
}

bool voieOk(int v) { return v >= 0 && v < NB_VOIES; }

// Sorties : voie 8 = GPIO 6 du cerveau (tête), voies 0..7 = ESP du corps (envoyées par corpsEnvoi())
void sortie(int v, int us) {
  if (!voieOk(v)) return;
  us = us ? constrain(us, 500, 2500) : 0;
  if (sortieUs[v] == us) return;
  sortieUs[v] = us;
  if (v == VOIE_TETE) ledcWrite(LEDC_TETE, us ? (uint32_t)us * 16384UL / 20000UL : 0);   // 0 = plus d'impulsion
  else corpsChange = true;
}
void corpsEnvoi() {                  // dès qu'une voie change (au plus 50 fois/s), et 5 fois/s quoi qu'il arrive
  static uint32_t t = 0;
  if (!espnowOk) return;
  uint32_t dt = millis() - t;
  if (!(corpsChange && dt >= 20) && dt < 200) return;
  ClaudyServosMsg m = {CLAUDY_SERVOS_MAGIC, CLAUDY_CORPS_VERSION, {}};
  for (int v = 0; v < CLAUDY_CORPS_NB_VOIES; v++) m.us[v] = sortieUs[v];
  esp_now_send(DIFFUSION, (const uint8_t*)&m, sizeof m);
  corpsChange = false; t = millis();
}

void ecrire(int i) {
  if (!actif[i] || !voieOk(cfg.voie[i])) return;
  sortie(cfg.voie[i], microsecondes(i, pos[i]));
}

void relacherServo(int i) {
  sortie(cfg.voie[i], 0);
  actif[i] = enRepos[i] = false;
}

void relacherTout() {
  for (int v = 0; v < NB_VOIES; v++) { sortie(v, 0); brutUs[v] = 0; }
  for (int i = 0; i < 4; i++) actif[i] = enRepos[i] = false;
}

void activerServo(int i) {
  bougeMs[i] = millis();
  if (actif[i]) return;
  actif[i] = true; enRepos[i] = false;
  if (i == 0) gesteCou.v = 0;
  ecrire(i);                       // il reprend où il était, puis rampe() l'amène à la cible sans à-coup
}

void aller(int i, float a) { cible[i] = limite(i, a); if (i == 1) teteLente = false; if (i == 0) couLent = false; activerServo(i); }
void allerTete(float a) { aller(1, a); teteLente = true; gesteTete.v = 0; }     // geste du suivi
void allerCentre() { aller(0, 0); couLent = true; gesteCouLent.v = gesteCou.v = 0; }     // plus personne depuis un moment

bool arrive() {
  for (int i = 0; i < 4; i++) if (actif[i] && fabs(pos[i] - cible[i]) > 0.5) return false;
  return true;
}

void rampe() {                       // toutes les 20 ms, vitesse constante
  static uint32_t t0 = 0;
  if (millis() - t0 < 20) return;
  t0 = millis();
  if (jeuEnCours()) { for (int i = 0; i < 4; i++) cible[i] = pos[i]; gesteCou.v = 0; return; }   // ils tiennent, sans bouger
  float pas = cfg.vitesse * 0.02f;
  for (int i = 0; i < 4; i++) {
    if (!actif[i]) continue;
    float e = cible[i] - pos[i];
    if (fabs(e) < 0.01f) continue;
    bougeMs[i] = t0;
    if (i == 0 && couLent) pos[0] = gesteCouLent.pas(pos[0], cible[0], 0.02f);
    else if (i == 0 && suiviLibre()) pos[0] = gesteCou.pas(pos[0], cible[0], 0.02f);   // il suit quelqu'un : geste vif
    else if (i == 1 && teteLente) pos[1] = gesteTete.pas(pos[1], cible[1], 0.02f);
    else { float p = i >= 2 && partyEnCours() ? max(pas, 90 * 0.02f) : pas;   // 🎉 bras plus vifs
      if (i == 1) p = min(p, 45 * 0.02f);                                        // la tête est lourde
      if (i == reglageI) p = min(p, 30 * 0.02f);                                 // poussé à la main : doucement
      pos[i] += constrain(e, -p, p); if (i == 0) gesteCou.v = 0; }
    ecrire(i);
    posGarde[i] = pos[i];
  }
}

void chargerPositions() {            // au démarrage, avant tout mouvement
  if (posGardeOk != POS_GARDE) { for (int i = 0; i < 4; i++) posGarde[i] = 0; posGardeOk = POS_GARDE; }
  for (int i = 0; i < 4; i++) {
    if (!(posGarde[i] >= -180 && posGarde[i] <= 180)) posGarde[i] = 0;
    pos[i] = cible[i] = limite(i, posGarde[i]);
  }
}

bool personneLa();
extern int demoPas;
void reposer() {
  static uint32_t t = 0;
  if (!reposAuto || millis() - t < 500) return;
  t = millis();
  if (demoPas >= 0 || presetJoue >= 0 || partyEnCours() || jeuEnCours()) return;      // un enfant joue : la tête reste tenue
  for (int i : {0, 2, 3}) {
    // il regarde quelqu'un : le cou tient 2 min, puis se repose aussi (le suivi est toujours allumé, un meuble peut passer
    // pour quelqu'un). Rien ne pèse sur lui, il reste en place, et repart dès que la personne bouge.
    uint32_t attente = i == 0 && radarSuivi && personneLa() ? REPOS_SUIVI_MS : REPOS_MS;
    if (!actif[i] || fabsf(pos[i] - cible[i]) > 0.5f || t - bougeMs[i] < attente) continue;
    if (i >= 2 && fabsf(pos[i]) > 10) continue;               // bras levé : il tomberait
    relacherServo(i); enRepos[i] = true;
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
const Pas* demoTab = DEMO; int demoFin = DEMO_N;
Pas essaiTab[6];

void demo() {
  if (demoPas >= 0) return;
  presetJoue = -1;
  demoTab = DEMO; demoFin = DEMO_N; demoPas = 0;
  journaliser("démo : oui, non, coucou, bras levés");
}

void essai(int i) {                  // d'une butée à l'autre, pour voir l'amplitude réglée
  const Pas t[6] = {{(int8_t)i, cfg.mini[i]}, {-1, 0}, {(int8_t)i, cfg.maxi[i]}, {-1, 0}, {(int8_t)i, 0}, {-1, 0}};
  memcpy(essaiTab, t, sizeof t);
  presetJoue = -1; radarSuivi = false; reglageFin();
  demoTab = essaiTab; demoFin = 6; demoPas = 0;
  journaliser(String("essai : ") + NOM[i] + " d'une butée à l'autre");
}

void demoAvance() {
  while (demoPas >= 0 && demoPas < demoFin) {
    const Pas& p = demoTab[demoPas];
    if (p.i < 0) { if (!arrive()) return; demoPas++; continue; }
    aller(p.i, demoTab == DEMO ? ample(p.i, p.a) : p.a); demoPas++;
  }
  if (demoPas >= demoFin) { demoPas = -1; journaliser("démo finie"); }
}

void montage() {
  demoPas = -1; presetJoue = -1; radarSuivi = false;   // on y visse des palonniers : il ne doit pas repartir
  for (int i = 0; i < 4; i++) aller(i, 0);
  journaliser("position de montage : cou 0, tête 0, bras le long du corps");
}

// ---------------- presets (positions ou petits mouvements, rejoués d'un bouton) ----------------
// 8 cases enregistrées dans la carte. Une case = un nom + jusqu'à 8 poses (cou, tête, bras D, bras G).
// -128 = ce servo ne bouge pas. Entre deux poses : on attend l'arrivée puis 150 ms.
// Pendant un preset le suivi radar est en pause, il reprend tout seul à la fin. STOP arrête tout.
const int N_PRESETS = 8, N_POSES = 8;
#include "presets.h"
Presets presets, presetsUsine;       // usine : pour reconnaître les gestes tout faits (voir ample())
int presetPas = 0;
uint32_t presetAttente = 0;
bool suiviAvantPreset = false;

void presetsDefaut() {
  memset(&presets, 0, sizeof presets);
  presets.version = PRESETS_VERSION;
  for (int k = 0; k < N_PRESETS; k++) for (int j = 0; j < N_POSES; j++) for (int i = 0; i < 4; i++) presets.p[k].a[j][i] = RIEN;
  auto mettre = [](int k, const char* nom, std::initializer_list<std::array<int16_t, 4>> poses) {
    strncpy(presets.p[k].nom, nom, 15);
    int j = 0;
    for (auto& q : poses) { if (j >= N_POSES) break; for (int i = 0; i < 4; i++) presets.p[k].a[j][i] = q[i]; j++; }
    presets.p[k].n = j;
  };
  const int16_t R = RIEN;
  mettre(0, "Oui",       {{R, 15, R, R}, {R, -10, R, R}, {R, 15, R, R}, {R, -10, R, R}, {R, 0, R, R}});
  mettre(1, "Non",       {{40, R, R, R}, {-40, R, R, R}, {40, R, R, R}, {-40, R, R, R}, {0, R, R, R}});
  mettre(2, "Coucou",    {{R, R, -110, R}, {R, R, -80, R}, {R, R, -110, R}, {R, R, -80, R}, {R, R, 0, R}});
  mettre(3, "Curieux",   {{35, 12, R, R}, {-35, 12, R, R}, {0, 0, R, R}});
  mettre(4, "Tout droit", {{0, 0, 0, 0}});
}

void chargerPresets() {
  presetsDefaut(); presetsUsine = presets;
  static uint8_t lu[sizeof(Presets)];
  size_t n = prefs.getBytesLength("presets");
  if (n > sizeof lu || prefs.getBytes("presets", lu, sizeof lu) != n || !lirePresets(lu, n, presets)) presets = presetsUsine;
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
  bool usine = p.n == presetsUsine.p[presetJoue].n && !memcmp(p.a, presetsUsine.p[presetJoue].a, p.n * 4);   // ceux de matt : exactement ses angles
  for (int i = 0; i < 4; i++) if (p.a[presetPas][i] != RIEN) aller(i, usine ? ample(i, p.a[presetPas][i]) : p.a[presetPas][i]);
  presetPas++; presetAttente = 0;
}

// STOP : plus rien ne bouge (démo, preset, suivi coupés), les servos actifs tiennent leur position
void piecesStop();                   // pieces.h
void stopTout() {
  jeuSansSuivi();
  reglageFin();
  partyStop(false);
  demoPas = -1; presetJoue = -1; radarSuivi = false; baseStop();
  if (tel::occupe()) roues(0);        // en 5G, le STOP de la base passe par un relais : il part aussi tout droit, par la radio
  for (int i = 0; i < 4; i++) cible[i] = pos[i];
  piecesStop();                      // le son se tait aussi
}

// ---------------- ESP du corps (remplace la PCA9685) ----------------
// « scan » de la page : dit si l'ESP du corps répond, et ce qu'il voit.
String scanI2C() {
  String r;
  if (!corpsVuMs) r = "ESP du corps jamais entendu (allumé ? sur « Claudy robot » ? LED bleue ?)";
  else if (!pcaOk) r = "ESP du corps perdu depuis " + String((millis() - corpsVuMs) / 1000) + " s";
  else {
    r = "ESP du corps OK (allumé depuis " + String(corpsEtat.secondes) + " s, " + String(corpsEtat.servosRecus) + " ordres/s)";
    r += corpsEtat.radarRx ? ", radar OK (RX " + String(corpsEtat.radarRx) + ", " + String(corpsEtat.radarTramesS) + " trames/s)" : ", radar pas trouvé";
  }
  journaliser(r);
  return r;
}

void initPCA() {                     // servo de la tête en direct sur le cerveau
  ledcSetup(LEDC_TETE, 50, 14);
  ledcAttachPin(PIN_TETE, LEDC_TETE);
  ledcWrite(LEDC_TETE, 0);
  relacherTout();
}

// Réception ESP-NOW (tâche Wi-Fi) : état du corps et trames radar, traitées dans loop()
volatile bool radarDistant = false;
uint8_t trameDistante[30];
volatile bool mpuNouveau = false;    // mesures du MPU6050 de l'ESP du corps (pieces.h)
ClaudyMpuMsg mpuDistant = {};
void jeuRecu(const uint8_t* d, int n);         // jeux_tactiles.h
void bruitagesRecu(const uint8_t* d, int n);   // bruitages.h : le cerveau écoute les yeux
// « Qui est là ? » (onglet Réglages de l'appli) : dernière fois qu'on a entendu chaque carte
ClaudyFluideMsg fluide[3] = {};      // images par seconde de l'œil gauche, du droit et de la bouche (/qui)
volatile uint32_t vuOeilG = 0, vuOeilD = 0, vuBouche = 0, vuTeleco = 0, vuBase = 0, vuManette = 0;
String ipManette;
uint32_t derniereDemande = 0;        // dernière demande d'une page ou de l'appli : quelqu'un se sert de Claudy
extern volatile bool visageNouveau; extern ClaudyVisageMsg visageRecu;   // visages de la caméra, plus bas
void recuEspnow(const uint8_t* mac, const uint8_t* d, int n) {
  if (n == (int)sizeof(ClaudyBaliseMsg) && d[0] == CLAUDY_BALISE_MAGIC) {      // balise de canal (claudy_canal.h)
    uint8_t r = ((const ClaudyBaliseMsg*)d)->role;
    if (r == BALISE_TELECOMMANDE) vuTeleco = millis();
    else if (r == BALISE_BASE) vuBase = millis();
    return;
  }
  if (claudyPauseValide(d, n)) { majModeRecu(d); return; }
  if (n == (int)sizeof(ClaudySuivreMsg) && d[0] == CLAUDY_SUIVRE_MAGIC) { tel::recuSuivre(d[2]); return; }     // la base (tel5g.h)
  if (n == (int)sizeof(ClaudyTelecoMsg) && d[0] == CLAUDY_TELECO_MAGIC) vuTeleco = millis();
  if (n == (int)sizeof(ClaudyYeuxSync) && d[0] == CLAUDY_SYNC_MAGIC) {
    uint8_t src = ((const ClaudyYeuxSync*)d)->source;
    (src == 0 ? vuOeilG : src == 1 ? vuOeilD : vuBouche) = millis();
    ClaudyYeuxSync s; memcpy(&s, d, sizeof s);
    if (s.version == CLAUDY_SYNC_VERSION) lumieres::recuSync(visageLum, s, millis());
    bruitagesRecu(d, n);                       // les bruitages écoutent aussi l'œil meneur
  } else if (n >= 3 && d[0] == CLAUDY_JEU_MAGIC) {
    // pendant un jeu, la bouche n'envoie que ses touches : elles valent un signe de vie pour /qui
    if (n == (int)sizeof(ClaudyJeuTouche) && d[2] == JEU_MSG_TOUCHE && d[3] == ECR_BOUCHE) vuBouche = millis();
    jeuRecu(d, n);
  } else if (n == (int)sizeof(ClaudyFluideMsg) && d[0] == CLAUDY_FLUIDE_MAGIC && d[1] == CLAUDY_FLUIDE_VERSION && d[2] < 3) {
    memcpy(&fluide[d[2]], d, sizeof(ClaudyFluideMsg));
  } else if (n == (int)sizeof(ClaudyCorpsMsg) && d[0] == CLAUDY_CORPS_MAGIC && d[1] == CLAUDY_CORPS_VERSION) {
    memcpy(&corpsEtat, d, sizeof corpsEtat); corpsVuMs = millis();
  } else if (n == (int)sizeof(ClaudyRadarMsg) && d[0] == CLAUDY_RADAR_MAGIC && d[1] == CLAUDY_CORPS_VERSION && !radarDistant) {
    memcpy(trameDistante, ((const ClaudyRadarMsg*)d)->trame, 30); radarDistant = true;
  } else if (n == (int)sizeof(ClaudyMpuMsg) && d[0] == CLAUDY_MPU_MAGIC && d[1] == CLAUDY_CORPS_VERSION) {
    memcpy(&mpuDistant, d, sizeof mpuDistant); mpuNouveau = true;
  } else if (n == (int)sizeof(ClaudyVisageMsg) && d[0] == CLAUDY_VISAGE_MAGIC && d[1] == CLAUDY_CORPS_VERSION) {
    if (!visageNouveau) { memcpy(&visageRecu, d, sizeof visageRecu); visageNouveau = true; }
  } else if (n == (int)sizeof(RouesMsg) && d[0] == 0xCA && d[1] == 1 && d[2] == 2) {   // la caméra fait tourner la base
    RouesMsg r; memcpy(&r, d, sizeof r);
    baseAutreFin = millis() + (uint32_t)(abs(r.a) / 10.0f / 34.0f * 1000) + 1200;
  }
}
void corpsSurveiller() {
  bool ok = corpsVuMs && millis() - corpsVuMs < 1500;
  if (ok != pcaOk) {
    pcaOk = ok;
    journaliser(ok ? "ESP du corps OK : les servos du corps répondent" : "ESP du corps PERDU : cou et bras gardent leur position");
    if (ok) corpsChange = true;      // il vient (re)démarrer : on lui redonne tout de suite les positions
  }
}

// ---------------- configuration enregistrée ----------------
void chargerConfig() {
  prefs.begin("claudy", false);
  Config c;
  if (prefs.getBytes("cfg", &c, sizeof c) == sizeof c && c.version == CFG_VERSION) { cfg = c; journaliser("réglages enregistrés chargés"); }
  else journaliser("réglages par défaut");
  if (!prefs.getBool("corps1", false)) {   // une seule fois : la PCA est remplacée par l'ESP du corps
    if (cfg.voie[1] == 1 || cfg.voie[1] == 0) cfg.voie[1] = VOIE_TETE;   // tête : GPIO 6 du cerveau
    for (int i = 0; i < 4; i++) if (cfg.voie[i] > 8) cfg.voie[i] = -1;
    prefs.putBytes("cfg", &cfg, sizeof cfg); prefs.putBool("corps1", true);
    journaliser("réglages passés à l'ESP du corps : tête sur GPIO 6 (voie 8), cou voie " + String(cfg.voie[0]));
  }
  visageVivant = prefs.getBool("vivant", true); visageInv = prefs.getBool("vinv", false);
  camSens = prefs.getChar("camSens2", -1); radarSuiviInv = prefs.getBool("suiviInv", true); piste.portee = prefs.getFloat("portee", 2500); gesteCou.vmax = prefs.getFloat("vif", 130); piste.decalage = prefs.getFloat("camDec2", 10);
  reposAuto = prefs.getBool("repos", true);
  teteSuit = prefs.getBool("teteSuit", true); suiviTete.sens = prefs.getChar("teteSens", 1);
  cfg.vitesse = constrain(cfg.vitesse, 5, 240);
  chargerPositions();
}
void sauverConfig() { prefs.putBytes("cfg", &cfg, sizeof cfg); journaliser("réglages enregistrés dans la carte"); }
#include "reglage.h"    // butées et zéro réglés à la main depuis l'appli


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
// Suivi des personnes : src/pisteur.h (pistes lissées, une seule personne regardée, caméra en renfort)
float zoneMorte = 4;                 // degrés : le cou ne bouge pas pour moins que ça
const uint32_t CENTRE_MS = 60000;    // sans personne depuis ça : le cou revient au centre
uint32_t horsZoneMs = 0;             // personne trop loin sur le côté pour le cou : depuis quand
bool personneLa() { return piste.suivie >= 0; }
float personneAngle() { return piste.angle(piste.suivie) * (radarSuiviInv ? -1 : 1); }   // comme le cou, depuis l'axe du corps
float personneDist() { return piste.distance(piste.suivie); }
void suiviTrame() {
  pisteur::Point m[3]; int n = 0;
  float x[3], y[3]; bool cache[3] = {}; int nb = 0;
  for (int k = 0; k < 3; k++) if (cibles[k].y > 0) { x[nb] = cibles[k].x; y[nb++] = cibles[k].y; }
  ecole::e.points(x, y, nb, millis(), cache);                    // les meubles qu'il a appris ne passent plus pour des gens
  for (int k = 0; k < nb; k++) if (!cache[k]) m[n++] = {x[k], y[k]};
  piste.trame(m, n, millis());
  ecole::gens();
}
int cibleSuivie() {                  // numéro du point radar le plus proche de la personne suivie (-1 = aucun), pour les dessins
  int b = -1; float bd = 400;
  if (personneLa()) for (int k = 0; k < 3; k++) if (cibles[k].y > 0) {
    float d = hypotf(cibles[k].x - piste.p[piste.suivie].srcX, cibles[k].y - piste.p[piste.suivie].srcY);
    if (d < bd) { bd = d; b = k; }
  }
  return b;
}

// ---------------- visages vus par la caméra du nez (ESP-NOW) ----------------
// La caméra tourne avec la tête : angle du corps = cou + angle dans l'image. Le sens (image miroir
// ou non) et l'écart du radar sont réglés à la main (c=camera&sens=&dec=) et gardés en mémoire, jamais appris.
volatile bool visageNouveau = false;
ClaudyVisageMsg visageRecu = {}, visageCopie = {};
uint32_t camVuMs = 0, visageVuMs = 0;
const int COU_N = 40;                // positions du cou des 4 dernières secondes
float couA[COU_N] = {}; uint32_t couT[COU_N] = {}; int couN = 0;
float couAvant(uint32_t t) {
  int b = 0; uint32_t bd = 0xFFFFFFFF;
  for (int k = 0; k < COU_N; k++) { uint32_t d = couT[k] > t ? couT[k] - t : t - couT[k]; if (d < bd) { bd = d; b = k; } }
  return couA[b];
}
float visageHaut = 0;                // degrés, + = au-dessus de la caméra
int visagesN = 0;
void visagesTraiter() {
  static uint32_t noteMs = 0;
  if (millis() - noteMs >= 100) { noteMs = millis(); couA[couN] = pos[0]; couT[couN] = noteMs; couN = (couN + 1) % COU_N; }
  if (!visageNouveau) return;
  visageCopie = visageRecu; visageNouveau = false;
  camVuMs = millis(); visagesN = min((int)visageCopie.n, CLAUDY_VISAGE_MAX);
  uint32_t age = visageCopie.ageMs;
  float cou = couAvant(millis() - age);          // où regardait la tête au moment de la photo
  if (!visagesN || baseTourne() || fabsf(couAvant(millis() - age + 150) - couAvant(millis() - age - 150)) > 4) return;   // photo prise en pleine rotation : floue, angle douteux
  float inv = radarSuiviInv ? -1 : 1;
  for (int k = 0; k < visagesN; k++)
    piste.visage((cou + camSens * visageCopie.v[k].a10 / 10.0f) * inv, visageCopie.v[k].mm, millis(), age);
  if (personneLa() && piste.p[piste.suivie].visage) {        // hauteur du visage le plus proche de la direction suivie
    float be = 1e9f;
    for (int k = 0; k < visagesN; k++) {
      float e = fabsf(cou + camSens * visageCopie.v[k].a10 / 10.0f - personneAngle());
      if (e < be) { be = e; visageHaut = visageCopie.v[k].h10 / 10.0f; }
    }
    if (be < 18) {
      visageVuMs = millis();
      float a;                                                 // la tête ne bougeait plus au moment de la photo : la hauteur est juste
      if (teteSuit && suiviLibre() && actif[1] && (int32_t)(millis() - age - bougeMs[1]) > 100 && suiviTete.visage(visageHaut, pos[1], millis(), a)) { allerTete(a); suiviTete.posee(cible[1]); }
    }
  }
}

int16_t ld(uint8_t lo, uint8_t hi) {          // bit 15 = 1 : positif, 0 : négatif
  uint16_t r = lo | (hi << 8);
  return (r & 0x8000) ? (int16_t)(r - 0x8000) : -(int16_t)r;
}

// 16 déc. (revue électrique) : le radar est câblé sur l'ESP du corps ; GPIO 10/11 du cerveau ne sont plus ouvertes
// (fils retirés). Mettre 1 seulement si on rebranche un radar directement sur le cerveau.
#define RADAR_LOCAL 0
void radarOuvrir(int m) {
  radarMode = m;
  radarModeMs = millis();
  if (!RADAR_LOCAL) return;
  Serial1.end();
  Serial1.setRxBufferSize(1024);
  Serial1.begin(MODES_RADAR[m].baud, SERIAL_8N1, MODES_RADAR[m].rx, MODES_RADAR[m].tx);
  trameN = 0; radarModeMs = millis();
  static int essais = 0;
  if (essais++ < N_MODES_RADAR) journaliser("radar : écoute sur RX GPIO " + String(MODES_RADAR[m].rx) + ", TX GPIO " + String(MODES_RADAR[m].tx) + ", " + String(MODES_RADAR[m].baud) + " bauds");
}

bool radarDuCorps = false;           // true : les trames viennent de l'ESP du corps
void radarTrame() {
  for (int k = 0; k < 3; k++) {
    const uint8_t* b = trame + 4 + 8 * k;
    cibles[k].x = ld(b[0], b[1]); cibles[k].y = ld(b[2], b[3]); cibles[k].v = ld(b[4], b[5]);
    cibles[k].res = b[6] | (b[7] << 8);
    if (!cibles[k].res && !(b[0] | b[1] | b[2] | b[3])) cibles[k] = {0, 0, 0, 0};
  }
  if (radarDuCorps && (!radarTrames || millis() - radarTrameMs > 3000)) journaliser("radar OK (par l'ESP du corps)");
  else if (!radarTrames || millis() - radarTrameMs > 3000)
    journaliser("radar OK : RX GPIO " + String(MODES_RADAR[radarMode].rx) + ", TX GPIO " + String(MODES_RADAR[radarMode].tx) + ", " + String(MODES_RADAR[radarMode].baud) + " bauds");
  radarTrames++; radarTrameMs = millis();
  suiviTrame();
}

bool cibleOk(int k) { return cibles[k].y > 0 && millis() - radarTrameMs < 1000; }

void radar() {
  static const uint8_t ENTETE[4] = {0xAA, 0xFF, 0x03, 0x00};
  if (radarDistant) {                // trame envoyée par l'ESP du corps
    memcpy(trame, trameDistante, 30); radarDistant = false; radarDuCorps = true;
    radarOctets += 30; radarTrame(); trameN = 0;
  }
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
  piste.entretenir(millis());
  visagesTraiter();
  // la base tourne (nous, ou la caméra qui le lui demande) : le radar tourne avec elle, on repart de zéro après
  if (!radarSuivi && baseFinMs) baseStop();
  if (baseTourne()) { piste.oublier(); ecole::e.bouge(); suiviCou.stop(); horsZoneMs = 0; return; }
  if (baseFinMs) baseFinMs = 0;
  // plus personne depuis 1 min : le cou revient au centre, une fois. Jamais une pose voulue par matt ou un preset
  static float couSuivi = cible[0];  // dernier ordre du suivi (au démarrage : la position gardée)
  static uint32_t seulMs = 0;
  if (!suiviLibre() || personneLa()) seulMs = millis();
  else if (millis() - seulMs > CENTRE_MS && fabsf(cible[0] - limite(0, 0)) > 1 && fabsf(cible[0] - couSuivi) < 0.2f) {
    allerCentre(); couSuivi = cible[0];
    journaliser("plus personne depuis 1 min : le cou revient au centre");
  }
  // option : le cou suit la personne, en continu dès qu'elle sort de la zone morte
  static uint32_t ts = 0;
  if (!suiviLibre() || millis() - ts < 50) return;
  ts = millis();
  if (suiviTete.retour(cible[1], millis())) allerTete(0);           // plus de visage : elle se remet droite
  if (!personneLa()) { suiviCou.stop(); horsZoneMs = 0; return; }   // personne : la tête reste où elle est
  float a = personneAngle();
  if (suiviBase && fabsf(a) > SEUIL_BASE) {          // trop loin pour le cou : la base tourne, le cou revient au centre
    if (!horsZoneMs) horsZoneMs = millis();
    else if (millis() - horsZoneMs > 600) {
      horsZoneMs = 0;
      basePivoter(suiviBaseInv ? -a : a);
      aller(0, 0);
      journaliser("la base tourne de " + String(a, 0) + "° vers la personne");
      return;
    }
  } else horsZoneMs = 0;
  a = limite(0, a);
  float h;                                           // quelqu'un, mais aucun visage : la tête se lève une fois pour le chercher
  bool pret = teteSuit && actif[1] && camVuMs && millis() - camVuMs < 4000 && !piste.p[piste.suivie].visage && personneDist() > 700 && fabsf(pos[0] - cible[0]) < 1;
  if (suiviTete.chercher(pret, cible[1], visageVuMs, millis(), h)) {
    allerTete(h); suiviTete.posee(cible[1]);
    journaliser("quelqu'un, mais pas de visage : la tête se lève pour le chercher");
  }
  if (suiviCou.pas(a, cible[0], zoneMorte, personneDist(), millis(), piste.p[piste.suivie].visage)) { aller(0, a); couSuivi = cible[0]; }
}

// ---------------- visage vivant (radar -> yeux) ----------------
#include "ecole.h"                     // écolage : /ecolage, mémoire, heure
// Les yeux regardent la personne suivie par le radar (même quand le cou ne la suit pas),
// avec leurs petits coups d'œil ailleurs. Et Claudy réagit :
//   quelqu'un arrive après 20 s sans personne -> sursaut puis content
//   quelqu'un très près (< 35 cm) pendant 1,5 s -> il louche
//   personne pendant 5 min -> il s'endort (Zzz), réveillé en sursaut par le suivant
void visage() {
  static uint32_t t = 0, absentDepuis = 0, presentDepuis = 0, prochainLouche = 0, dernierEnvoi = 0;
  static bool present = false, dort = false, libre = true;
  static int8_t dernierX = 0, dernierY = 0;
  if (partyEnCours() || aleaMuet() || jeuEnCours()) { dort = false; absentDepuis = millis(); return; }      // elle l'a réveillé : il se rendormira 5 min après
  if (!visageVivant || !espnowOk || millis() - t < 100) return;
  t = millis();
  bool vu = personneLa();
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
  float a = personneAngle() - pos[0], sy = personneDist() - pisteur::DEPORT;
  float x = constrain(a * 2.5f, -100.0f, 100.0f) * (visageInv ? -1 : 1);
  float y = -15 - 25 * constrain((1500 - sy) / 1200.0f, 0.0f, 1.0f);     // tout près : il lève les yeux
  if (visageVuMs && millis() - visageVuMs < 1500) y = constrain(-visageHaut * 3.0f, -80.0f, 60.0f);     // la caméra voit le visage : droit dans les yeux
  else if (suiviTete.enRecherche()) y = -70;                              // il cherche un visage plus haut : les yeux se lèvent aussi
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
  bool c = radarDuCorps && corpsEtat.radarRx;   // radar sur l'ESP du corps : ses broches à lui
  String s = "{\"rx\":" + String(c ? corpsEtat.radarRx : MODES_RADAR[radarMode].rx) + ",\"tx\":" + String(c ? corpsEtat.radarTx : MODES_RADAR[radarMode].tx);
  s += ",\"corps\":"; s += radarDuCorps ? "true" : "false";
  s += ",\"baud\":" + String(c ? corpsEtat.radarBaud : MODES_RADAR[radarMode].baud) + ",\"octets_s\":" + String(octetsS, 0) + ",\"trames_s\":" + String(tramesS, 0);
  s += ",\"trames\":" + String(radarTrames) + ",\"ok\":"; s += (millis() - radarTrameMs < 1000 && radarTrames) ? "true" : "false";
  s += ",\"suivi\":"; s += radarSuivi ? "true" : "false";
  s += ",\"tete\":"; s += teteSuit ? "true" : "false";
  s += ",\"tsens\":" + String(suiviTete.sens) + ",\"haut\":"; s += visageVuMs && millis() - visageVuMs < 3000 ? String(visageHaut, 1) : String("null");   // hauteur du visage dans l'image
  s += ",\"inv\":"; s += radarSuiviInv ? "true" : "false";
  s += ",\"base\":"; s += suiviBase ? "true" : "false";
  s += ",\"binv\":"; s += suiviBaseInv ? "true" : "false";
  s += ",\"espnow\":"; s += espnowOk ? "true" : "false";
  s += ",\"vivant\":"; s += visageVivant ? "true" : "false";
  s += ",\"vinv\":"; s += visageInv ? "true" : "false";
  s += ",\"zone\":" + String(zoneMorte, 0) + ",\"suivie\":" + String(cibleSuivie() + 1) + ",\"portee\":" + String(piste.portee, 0);
  s += ",\"personne\":";                       // la personne regardée, lissée (angle comme le cou, distance en mm)
  if (personneLa()) { s += "{\"a\":" + String(personneAngle(), 1) + ",\"d\":" + String(personneDist(), 0) + ",\"visage\":"; s += piste.p[piste.suivie].visage ? "true}" : "false}"; }
  else s += "null";
  s += ",\"camera\":{\"ok\":"; s += camVuMs && millis() - camVuMs < 3000 ? "true" : "false";
  s += ",\"visages\":" + String(visagesN) + ",\"sens\":" + String(camSens) + ",\"decalage\":" + String(piste.decalage, 1) + "}";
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
// ---------------- « Qui est là ? » ----------------
// Secondes depuis le dernier signe de vie de chaque carte (-1 = jamais depuis le démarrage du cerveau).
bool telInternet();
uint32_t telHeure();
String jsonTel();
String jsonQui() {
  auto age = [](uint32_t t) { return String(t ? (long)((millis() - t) / 1000) : -1L); };
  String s = "{\"oeil_gauche\":" + age(vuOeilG) + ",\"oeil_droit\":" + age(vuOeilD) + ",\"bouche\":" + age(vuBouche);
  s += ",\"corps\":" + age(corpsVuMs) + ",\"camera\":" + age(camVuMs) + ",\"telecommande\":" + age(vuTeleco) + ",\"base\":" + age(vuBase);
  s += ",\"manette\":" + age(vuManette) + ",\"manette_ip\":\"" + ipManette + "\"";
  s += ",\"ips\":[";                          // [moyenne, pire seconde, calcul µs, envoi µs] par écran ; 0 = pas de nouvelles
  for (int i = 0; i < 3; i++) s += String(i ? "," : "") + "[" + String(fluide[i].ips10 / 10.0f, 1) + "," + String(fluide[i].pire10 / 10.0f, 1) + "," + String(fluide[i].dessinUs) + "," + String(fluide[i].envoiUs) + "]";
  s += "],\"radar\":"; s += (radarTrames && millis() - radarTrameMs < 3000) ? "true" : "false";
  s += ",\"espnow\":"; s += espnowOk ? "true" : "false";
  s += ",\"tel\":"; s += telInternet() ? "true" : "false";              // Internet par l'iPhone : la caméra passe par nous (port 8443)
  s += ",\"heure\":" + String(telHeure());
  s += ",\"ip\":\"" + ipMaison + "\",\"reseau\":\""; s += surBox ? "box" : (surRobot ? "claudy" : "secours");
  return s + "\",\"signal\":" + String(WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : 0) + ",\"canal\":" + String(WiFi.channel()) + ",\"depuis_s\":" + String(millis() / 1000) + "}";
}
// La caméra signe « ESP32HTTPClient », ou « Claudy-geste » quand elle réagit à un geste précis (vision.h)
bool depuisCamera() { const String u = serveur.header("User-Agent"); return u.startsWith("ESP32") || u.startsWith("Claudy-geste"); }
// La manette RG351V (script Python) interroge /etat toutes les quelques secondes : on la reconnaît à son nom
void noterManette() {
  if (!depuisCamera()) derniereDemande = millis();   // la caméra interroge sans arrêt : elle ne compte pas
  if (!serveur.header("User-Agent").startsWith("Python-urllib")) return;
  vuManette = millis(); ipManette = serveur.client().remoteIP().toString();
}

// ---------------- page web ----------------
String jsonEtat() {
  String s = "{\"pca\":"; s += pcaOk ? "true" : "false";      // = ESP du corps OK
  s += ",\"corps\":{\"ok\":"; s += pcaOk ? "true" : "false";
  s += ",\"vu_s\":" + String(corpsVuMs ? (millis() - corpsVuMs) / 1000 : -1) + ",\"ordres_s\":" + String(corpsEtat.servosRecus);
  s += ",\"radar_rx\":" + String(corpsEtat.radarRx) + ",\"radar_trames_s\":" + String(corpsEtat.radarTramesS) + "}";
  s += ",\"vitesse\":" + String(cfg.vitesse, 0);
  s += ",\"reglage\":" + String(reglageI);
  s += ",\"demo\":"; s += demoPas >= 0 ? "true" : "false";
  s += ",\"party\":"; s += partyEnCours() || jeuEnCours() || majEnPause() ? "true" : "false";      // la caméra se tait pendant la party, les jeux et les mises à jour
  if (majEnPause()) s += ",\"maj\":" + majModeJson();
  s += ",\"trash\":"; s += bruit::trash ? "true" : "false";        // et ses textes suivent 😇/😈 tout de suite
  s += ",\"ip\":\"" + ipMaison + "\"";
  s += ",\"reseau\":\""; s += surBox ? "box" : (surRobot ? "claudy" : "secours"); s += "\"";
  s += ",\"tel\":" + jsonTel();
  s += ",\"joue\":" + String(presetJoue) + ",\"presets\":[";
  for (int k = 0; k < N_PRESETS; k++) {
    if (k) s += ",";
    String nom = presets.p[k].nom; nom.replace("\\", "/"); nom.replace("\"", "'");
    s += "{\"nom\":\"" + nom + "\",\"poses\":\"";
    for (int j = 0; j < presets.p[k].n; j++) {
      if (j) s += ";";
      for (int i = 0; i < 4; i++) { if (i) s += ","; int a = presets.p[k].a[j][i]; s += a == RIEN ? String("x") : String(a); }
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
    float lo, hi; course(i, lo, hi);
    s += ",\"course\":[" + String(lo, 0) + "," + String(hi, 0) + "]";
    s += ",\"actif\":"; s += actif[i] || enRepos[i] ? "true" : "false";   // au repos = prêt à bouger (presets de l'appli)
    s += ",\"repos\":"; s += enRepos[i] ? "true" : "false";
    s += "}";
  }
  s += "],\"brut\":[";
  for (int v = 0; v < NB_VOIES; v++) { if (v) s += ","; s += brutUs[v]; }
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

bool moteursPris();
bool suiviLibre() { return radarSuivi && pcaOk && !moteursPris(); }
void teteDroite() { if (suiviTete.aMoi(cible[1]) && actif[1] && !moteursPris()) allerTete(0); suiviTete.stop(); }   // suivi coupé : elle ne reste pas penchée

// La caméra a levé un bras, puis matt a lancé un preset, une démo ou un réglage : elle ne les coupe plus (24 déc.).
// Si le bras est resté là où elle l'avait mis, il redescend après.
bool moteursPris() { return demoPas >= 0 || presetJoue >= 0 || reglageRecent() || jeuEnCours(); }
void rendreBras() {
  for (int k = 0; k < 2; k++) {
    if (!brasARendre[k] || moteursPris() || partyEnCours()) continue;
    brasARendre[k] = false;
    if (actif[k + 2] && fabsf(cible[k + 2] - limite(k + 2, brasCamera[k])) < 0.5f) aller(k + 2, 0);
  }
}

void pageCommande() {
  if (!depuisCamera()) derniereDemande = millis();
  serveur.sendHeader("Access-Control-Allow-Origin", "*");   // l'appli iPhone (servie par la base) appelle le cerveau
  String c = serveur.arg("c");
  int i = servoArg();
  if (majEnPause() && c != "stop" && c != "relacher") { serveur.send(200, "application/json", jsonEtat()); return; }   // mise à jour en cours
  if (depuisCamera() && c == "angle" && i >= 2) {
    if (partyEnCours() || moteursPris()) {        // 🎉 pas pendant la party, ni un preset, une démo ou un réglage
      if (arg("a") == 0) brasARendre[i - 2] = true;
      serveur.send(200, "application/json", "{}"); return;
    }
    brasARendre[i - 2] = false;
    if (arg("a") != 0) brasCamera[i - 2] = (int)arg("a");
  } else if (partyOccupe()) { serveur.send(200, "application/json", "{}"); return; }
  if (jeuEnCours()) for (const char* m : {"angle", "jouer", "demo", "montage", "activer", "suivi", "config", "brut", "pousser", "butee", "droit", "essai", "defaut"})
    if (c == m) { journaliser("un enfant joue : les moteurs ne bougent pas"); serveur.send(200, "application/json", jsonEtat()); return; }
  if (partyEnCours() && (c == "angle" || c == "jouer" || c == "demo" || c == "montage" || c == "activer" || c == "relacher" || c == "suivi" || c == "config" || c == "brut" || c == "pousser" || c == "butee" || c == "droit" || c == "essai"))
    partyDanse(c == "suivi" ? arg("on") > 0 : false);                                // matt prend la main sur les moteurs
  if (c == "angle" || c == "jouer" || c == "demo" || c == "montage" || c == "relacher" || c == "config") reglageFin();
  if (c == "pousser" && i >= 0) pousser(i, arg("d"));
  else if (c == "butee" && i >= 0) buteeIci(i, arg("cote") < 0 ? -1 : 1);
  else if (c == "droit" && i >= 0) droitIci(i);
  else if (c == "essai" && i >= 0) essai(i);
  else if (c == "angle" && i >= 0) {
    demoPas = -1; presetJoue = -1;
    if (i <= 1 && radarSuivi) { radarSuivi = false; journaliser(String(NOM[i]) + " bougé à la main : suivi coupé"); }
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
        if (m < 4) q.a[j][m] = (v.length() && v != "x") ? (int16_t)constrain(v.toInt(), -180, 180) : RIEN;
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
    if (i <= 1) { radarSuivi = false; jeuSansSuivi(); }                // cou, tête ou tout
    demoPas = -1;
    if (i >= 0) { relacherServo(i); journaliser(String(NOM[i]) + " relâché"); }
    else { presetJoue = -1; baseStop(); relacherTout(); journaliser("TOUT relâché"); }
  }
  else if (c == "montage") montage();
  else if (c == "demo") demo();
  else if (c == "vitesse") { cfg.vitesse = constrain(arg("v", 40), 5, 240); if (arg("garde") > 0) sauverConfig(); journaliser("vitesse " + String(cfg.vitesse, 0) + " °/s"); }
  else if (c == "repos") { reposAuto = arg("on", 1) > 0; prefs.putBool("repos", reposAuto);
    journaliser(reposAuto ? "repos automatique : cou et bras relâchés après 30 s" : "repos automatique coupé"); }
  else if (c == "scan") scanI2C();
  else if (c == "config" && i >= 0) {
    if (i <= 1) radarSuivi = false;    // matt règle le cou ou la tête : le suivi ne s'en mêle pas
    int v = (int)arg("voie", cfg.voie[i]);
    if (v != cfg.voie[i]) { relacherServo(i); cfg.voie[i] = constrain(v, -1, NB_VOIES - 1); }
    const float avant = cfg.reglage[i]; const int sensAvant = cfg.sens[i];
    cfg.sens[i] = arg("sens", cfg.sens[i]) < 0 ? -1 : 1;
    cfg.reglage[i] = constrain(arg("reglage", cfg.reglage[i]), -90, 90);
    pos[i] = MILIEU[i] + cfg.sens[i] * (sensAvant * (pos[i] - MILIEU[i]) + avant - cfg.reglage[i]);   // sens inversé compris : le servo ne saute pas : il glisse jusqu'à sa cible
    float mn = constrain(arg("mini", cfg.mini[i]), -180, 180), mx = constrain(arg("maxi", cfg.maxi[i]), -180, 180);
    if (mn > mx) { float t = mn; mn = mx; mx = t; }
    cfg.mini[i] = mn; cfg.maxi[i] = mx;
    cible[i] = limite(i, cible[i]);
    if (enRepos[i]) activerServo(i); else bougeMs[i] = millis();   // on le règle : il doit tenir
    ecrire(i);
    journaliser(String(NOM[i]) + " : voie " + cfg.voie[i] + ", sens " + cfg.sens[i] + ", réglage " + String(cfg.reglage[i], 1) +
        ", butées " + String(cfg.mini[i], 0) + ".." + String(cfg.maxi[i], 0) + " (pas encore enregistré)");
  }
  else if (c == "sauver") sauverConfig();
  else if (c == "defaut") { radarSuivi = false; relacherTout(); cfg = DEFAUT; for (int k = 0; k < 4; k++) cible[k] = 0; sauverConfig(); journaliser("réglages d'usine remis"); }
  else if (c == "brut") {
    int v = (int)arg("voie", -1), us = (int)arg("us", 1500);
    if (voieOk(v)) {
      us = constrain(us, 500, 2500); brutUs[v] = us;
      for (int k = 0; k < 4; k++) if (cfg.voie[k] == v) { actif[k] = false; if (k <= 1) radarSuivi = false; }   // la voie libre prend la main
      sortie(v, us);
    }
  }
  else if (c == "brutoff") { int v = (int)arg("voie", -1); if (voieOk(v)) { sortie(v, 0); brutUs[v] = 0; journaliser("voie " + String(v) + " relâchée"); } }
  else if (c == "suivi") { radarSuivi = arg("on") > 0; bool inv = arg("inv", radarSuiviInv) > 0; if (inv != radarSuiviInv) { radarSuiviInv = inv; prefs.putBool("suiviInv", inv); } zoneMorte = constrain(arg("z", zoneMorte), 2, 30); horsZoneMs = 0;
    suiviBase = arg("b", suiviBase) > 0; suiviBaseInv = arg("binv", suiviBaseInv) > 0; if (!radarSuivi || !suiviBase) baseStop();
    presetJoue = -1;
    if (radarSuivi) { demoPas = -1; reglageFin(); reglageMs = 0; activerServo(0); if (voieOk(cfg.voie[1])) activerServo(1); }   // réglage fini : il suit tout de suite
    else teteDroite();
    journaliser(radarSuivi ? "Claudy suit la personne (zone morte " + String(zoneMorte, 0) + "°)" : "suivi coupé (jusqu'au prochain démarrage)"); }
  else if (c == "tete") {                          // la tête participe au suivi ou non, et de quel côté est le haut
    teteSuit = arg("on", teteSuit) > 0; suiviTete.sens = arg("sens", suiviTete.sens) < 0 ? -1 : 1;
    prefs.putBool("teteSuit", teteSuit); prefs.putChar("teteSens", suiviTete.sens);
    if (!teteSuit) teteDroite();
    journaliser(teteSuit ? "la tête participe au suivi" : "la tête reste droite pendant le suivi"); }
  else if (c == "portee") { piste.portee = constrain(arg("mm", 2500), 500, 6000); prefs.putFloat("portee", piste.portee);
    journaliser("radar : regarde jusqu'à " + String(piste.portee / 1000, 1) + " m"); }
  else if (c == "camera") {                        // sens de l'image et écart radar/tête (degrés)
    camSens = arg("sens", camSens) < 0 ? -1 : 1; piste.decalage = constrain((float)arg("dec", piste.decalage), -25.0f, 25.0f);
    prefs.putChar("camSens2", camSens); prefs.putFloat("camDec2", piste.decalage);
    journaliser(String("caméra : image ") + (camSens > 0 ? "normale" : "en miroir") + ", écart du radar " + String(piste.decalage, 1) + "°"); }
  else if (c == "vif") { gesteCou.vmax = constrain(arg("v", 130), 30, 250); prefs.putFloat("vif", gesteCou.vmax);
    journaliser("cou : jusqu'à " + String(gesteCou.vmax, 0) + " °/s pendant le suivi"); }
  else if (c == "vivant") { visageVivant = arg("on") > 0; visageInv = arg("inv") > 0;
    prefs.putBool("vivant", visageVivant); prefs.putBool("vinv", visageInv);
    if (!visageVivant && espnowOk) claudyRegardLibre(CIBLE_YEUX);
    journaliser(visageVivant ? "les yeux suivent la personne" : "regard libre"); }
  else if (c == "sansbox") {           // essai : fait comme si la box n'existait pas (s secondes, puis il y retourne)
    essaiSansBox = millis() + (uint32_t)constrain(arg("s", 60), 0, 300) * 1000 + 1;
    journaliser("essai sans la box");
  }
  else if (c == "oublierwifi") { serveur.send(200, "application/json", jsonEtat()); oublierWifi(); }
  else if (c == "wifi") {
    prefs.putString("ssid", serveur.arg("ssid")); prefs.putString("mdp", serveur.arg("mdp"));
    claudyMajBox(serveur.arg("ssid"), serveur.arg("mdp"));
    journaliser("Wi-Fi maison enregistré : le cerveau redémarre dessus");
    serveur.send(200, "application/json", jsonEtat());
    delay(800); ESP.restart();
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
#include "bruitages.h"  // bruitages (cris, bêtises, rires) avec les animations des yeux
#include "party.h"      // 🎉 tout ce qu'il sait faire, dans le désordre
#include "jeux_tactiles.h"  // 🎮 jeux tactiles : sons, moteurs bloqués, route /jeu
void quitterRobot(const char* raison = "« Claudy robot » de la base perdu : le cerveau reprend la main");
bool auCalme(uint32_t silence = 60000);   // personne ne se sert de Claudy, ni de l'appli depuis « silence » ms
#include "panne.h"      // /panne : pourquoi il a redémarré
#include "tel5g.h"      // Internet par le partage de connexion de l'iPhone
#include "mode_maj.h"   // mise à jour en cours : plus rien ne bouge
#include "aleatoire.h"  // 🎲 animations ou visages au hasard, sans bruit

// Wi-Fi de secours : le cerveau y a la même adresse que partout ailleurs (192.168.100.164)
void demarrerSecours(int canal) {
  const IPAddress premier(192, 168, 100, 2);     // téléphones : .2 à .12
  WiFi.softAPConfig(ROBOT_IP, ROBOT_IP, ROBOT_MASQUE, premier);
  WiFi.softAP(AP_NOM, AP_MDP, canal, 0, 8);      // 8 places (4 d'origine : corps + caméra + iPhone, presque plein)
  if (WiFi.softAPIP() != ROBOT_IP) WiFi.softAPConfig(ROBOT_IP, ROBOT_IP, ROBOT_MASQUE, premier);
}

bool telInternet() { return tel::etat == tel::RELIE && tel::internet; }
uint32_t telHeure() { return tel::heure(); }
String jsonTel() { return tel::json(); }

void routesVisage();
void initWifi() {
  String ssid = prefs.getString("ssid", ""), mdp = prefs.getString("mdp", "");
  WiFi.setHostname("claudy");
  int canal = AP_CANAL;
  claudyMajBox(ssid, mdp);            // la box voyage dans le réveil des yeux, de la bouche, de la télécommande
  // 24 déc. (demande de matt) : on démarre toujours sur « Claudy robot », celui de la base si elle est là, sinon le nôtre.
  // Une box connue et bien captée est rejointe après 1 min, si personne ne se sert de l'appli (chercherRobot).
  // Y aller tout de suite quand elle est très bien captée est prévu mais coupé (CLAUDY_BOX_DIRECTE).
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  // 1) le Wi-Fi « Claudy robot » de la base (adresse fixe 192.168.100.164)
  if (!ipMaison.length() && claudyForceWifi(ROBOT_NOM, CLAUDY_ROBOT_CANAL) >= CLAUDY_ROBOT_FORTE) {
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
      WiFi.config(SANS_IP, SANS_IP, SANS_IP);
      journaliser(String("pas de Wi-Fi « ") + ROBOT_NOM + " » (base éteinte ?)");
    }
  }
  // 2) sinon la box, si elle est très bien captée
  if (CLAUDY_BOX_DIRECTE < 0 && !ipMaison.length() && ssid.length() && claudyForceWifi(ssid) >= CLAUDY_BOX_DIRECTE) {
    WiFi.begin(ssid.c_str(), mdp.c_str());
    uint32_t t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < 10000) delay(200);
    if (WiFi.status() == WL_CONNECTED) {
      surBox = true; ipMaison = WiFi.localIP().toString(); canal = WiFi.channel();
      WiFi.setAutoReconnect(true);
      journaliser("Wi-Fi maison OK dès l'allumage : http://" + ipMaison + "  ou  http://claudy.local");
    } else WiFi.disconnect(false, false);
  }
  // 3) sinon son propre Wi-Fi de secours « Claudy robot » (appli sur http://192.168.100.164)
  if (!ipMaison.length()) {
    WiFi.setAutoReconnect(false);      // sinon la recherche de la box fait changer de canal
    WiFi.mode(WIFI_AP_STA);            // STA gardé pour chercher « Claudy robot »
    demarrerSecours(canal);
    journaliser(String("Wi-Fi de secours « ") + AP_NOM + " » (mot de passe " + AP_MDP + ") -> http://192.168.100.164");
  }
  if (MDNS.begin("claudy")) MDNS.addService("http", "tcp", 80);
  majmode::routes();                 // en premier : il arrête ce qui ferait bouger Claudy pendant une mise à jour
  serveur.on("/", [] { serveur.page(APPLI_GZ, sizeof APPLI_GZ, APPLI_VERSION); });     // appli iPhone
  // icône du raccourci iPhone (Safari -> Sur l'écran d'accueil) et onglet du navigateur
  for (const char* u : {"/icone.png", "/apple-touch-icon.png", "/apple-touch-icon-precomposed.png", "/favicon.ico"})
    serveur.on(u, [] { serveur.sendHeader("Cache-Control", "max-age=86400"); serveur.send_P(200, "image/png", (const char*)ICONE_PNG, sizeof(ICONE_PNG)); });
  serveur.on("/manifest.json", [] { serveur.send(200, "application/manifest+json",
    "{\"name\":\"Claudy\",\"short_name\":\"Claudy\",\"start_url\":\"/\",\"display\":\"standalone\",\"background_color\":\"#232527\",\"theme_color\":\"#232527\","
    "\"icons\":[{\"src\":\"/icone.png\",\"sizes\":\"180x180\",\"type\":\"image/png\"}]}"); });
  serveur.on("/etat", [] { noterManette(); serveur.sendHeader("Access-Control-Allow-Origin", "*"); serveur.send(200, "application/json", jsonEtat()); });
  serveur.on("/qui", [] { serveur.sendHeader("Access-Control-Allow-Origin", "*"); serveur.send(200, "application/json", jsonQui()); });
  { static const char* entetes[] = {"User-Agent", "If-None-Match"}; serveur.collectHeaders(entetes, 2); }
  serveur.on("/cmd", pageCommande);
  tel::charger();
  tel::guetterTelephones();
  serveur.on("/tel", tel::route);
  serveur.on("/panne", [] { serveur.sendHeader("Access-Control-Allow-Origin", "*"); serveur.send(200, "application/json", panne::json()); });
  serveur.on("/panne/image", [] { panne::image(serveur); });
  routesVisage();
  piecesRoutes();
  bruit::routes();
  party::routes();
  jeux::routes();
  alea::routes();
  ecole::demarrer();
  claudyMajRoutes(serveur);          // mise à jour par Wi-Fi depuis l'appli (onglet 🔄)
  serveur.begin();
  // ESP-NOW (même canal que le Wi-Fi : celui de la box, sinon 11) pour faire pivoter la base
  espnowOk = esp_now_init() == ESP_OK;
  if (espnowOk) esp_now_register_recv_cb(recuEspnow);
  if (espnowOk) { esp_now_peer_info_t pair = {}; memcpy(pair.peer_addr, DIFFUSION, 6); pair.channel = 0; pair.ifidx = ipMaison.length() ? WIFI_IF_STA : WIFI_IF_AP; esp_now_add_peer(&pair); }
  // Sans cette balise, les yeux et la bouche restent sur le canal 11 et n'entendent rien dès que la box en choisit un
  // autre (22 déc. : la base l'envoyait à notre place, jusqu'à ce qu'elle soit éteinte). false : le cerveau ne cherche pas, il mène.
  if (espnowOk) claudyCanalDemarrer(BALISE_CERVEAU, false);
  journaliser(espnowOk ? "ESP-NOW prêt (base roulante)" : "ESP-NOW indisponible");
}

// ---------------- visage sans la base : mêmes routes que l'appli servie par la base ----------------
void visageOk() { serveur.sendHeader("Access-Control-Allow-Origin", "*"); serveur.send(200, "text/plain", "ok"); }
void routesVisage() {
  serveur.on("/humeur", [] { claudyEnvoyerHumeur((ClaudyExpression)(int)arg("n", 0)); visageOk(); });
  serveur.on("/anim", [] { claudyEnvoyerAnimation((uint8_t)arg("n", 0)); visageOk(); });
  serveur.on("/style", [] { claudyEnvoyerStyle((uint8_t)arg("n", CLAUDY_STYLE_SUIVANT)); visageOk(); });
  serveur.on("/cligne", [] { claudyEnvoyerAction(ACTION_CLIGNER); visageOk(); });
  serveur.on("/demo", [] { partySpectacle(arg("on", 1) > 0); visageOk(); });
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
  else if (c == 'w') { if (l.indexOf('-') > 0) oublierWifi(); journaliser("Wi-Fi maison : " + (ipMaison.length() ? "http://" + ipMaison : String("non connecté")) + " ; Claudy robot : http://192.168.100.164"); }
  else if (c == 'v') { cfg.vitesse = constrain(l.substring(1).toFloat(), 5, 240); journaliser("vitesse " + String(cfg.vitesse, 0) + " °/s"); }
  else if (c >= '0' && c <= '3') { int i = c - '0'; aller(i, l.substring(1).toFloat()); journaliser(String(NOM[i]) + " -> " + String(cible[i], 0) + "°"); }
  else Serial.println("? commandes : m, d, x, i, v 40, 0 45");
}

void boutonBoot() {
  if (digitalRead(PIN_BOOT) == LOW) {               // BOOT court = STOP, BOOT 5 s = oublier le Wi-Fi maison
    delay(30);
    if (digitalRead(PIN_BOOT) == LOW) {
      jeuSansSuivi(); partyStop(false); demoPas = -1; presetJoue = -1; radarSuivi = false; baseStop(); relacherTout(); journaliser("bouton BOOT : TOUT relâché");
      uint32_t t = millis();
      while (digitalRead(PIN_BOOT) == LOW) { delay(10); if (millis() - t > 5000) oublierWifi(); }
    }
  }
}

void setup() {
  panne::demarrer();
  Serial.begin(115200);
  pinMode(PIN_BOOT, INPUT_PULLUP);
  delay(800);
  journaliser("Claudy - page web de test PCA9685");
  chargerConfig();
  chargerPresets();
  initPCA();
  piecesDemarrer();
  bruit::demarrer();
  party::demarrer();
  journaliser("Bras relâchés avant un clic, cou jusqu'à ce que quelqu'un soit là ; la tête, lourde, se tient droite dès que le Wi-Fi est prêt. Tête sur GPIO 6, cou et bras sur l'ESP du corps.");
  initWifi();
  radarOuvrir(0);
  if (voieOk(cfg.voie[1])) { aller(1, 0); journaliser("tête tenue droite (lourde : relâchée, elle tombe)"); }
  radarSuivi = true; journaliser("suivi allumé : il regarde les gens");          // demande de matt (24 déc.) ; STOP ou l'appli le coupent
}

// La base a la priorité : si le cerveau a démarré avant elle (Wi-Fi de secours ou box), il regarde
// toutes les 10 s si le Wi-Fi « Claudy robot » de la base est apparu, et la rejoint sans redémarrer
// (les servos restent tenus par la PCA). Son propre Wi-Fi de secours porte le même nom : on l'ignore par son adresse.
void pairEspnow(wifi_interface_t ifx);
uint32_t pauseRobot = 0;               // connexion à la base ratée : on attend avant de réessayer
void passerSurRobot() {
  journaliser(String("« ") + ROBOT_NOM + " » de la base trouvé : le cerveau la rejoint");
  WiFi.softAPdisconnect(true);
  WiFi.disconnect(false, false);
  WiFi.mode(WIFI_STA);
  WiFi.config(ROBOT_IP, ROBOT_PASSERELLE, ROBOT_MASQUE);
  WiFi.begin(ROBOT_NOM, ROBOT_MDP);
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 10000) { serveur.handleClient(); delay(50); }
  if (WiFi.status() != WL_CONNECTED) { pauseRobot = millis() + 60000; quitterRobot("connexion à la base ratée : le cerveau garde son Wi-Fi"); return; }
  surRobot = true; surBox = false; ipMaison = WiFi.localIP().toString();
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
void quitterRobot(const char* raison) {
  journaliser(raison);
  surRobot = false; surBox = false; ipMaison = "";
  if (espnowOk) esp_now_deinit();
  WiFi.setAutoReconnect(false);
  WiFi.disconnect(false, false);       // false : le Wi-Fi reste démarré (sinon le cœur 2.0.17 le désinitialise)
  WiFi.config(SANS_IP, SANS_IP, SANS_IP);
  String ssid = prefs.getString("ssid", ""), mdp = prefs.getString("mdp", "");
  int canal = AP_CANAL;
  WiFi.mode(WIFI_STA);
  if (ssid.length() && !essaiSansBox && !tel::occupe() && claudyBoxForte(ssid, &boxForce)) {   // 5G demandée : pas la box
    WiFi.begin(ssid.c_str(), mdp.c_str());
    uint32_t t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) { serveur.handleClient(); delay(50); }
    if (WiFi.status() == WL_CONNECTED) {
      ipMaison = WiFi.localIP().toString(); canal = WiFi.channel(); surBox = true;
      WiFi.setAutoReconnect(true);
      journaliser("Wi-Fi maison OK : http://" + ipMaison + "  ou  http://claudy.local");
      tel::boxRefus = 0;
    } else { WiFi.disconnect(false, false); tel::boxRefus = millis() | 1; }
  }
  if (!surBox) {                       // sur la box : pas de Wi-Fi de secours (même réseau 192.168.100.x, les deux se gêneraient)
    WiFi.mode(WIFI_AP_STA);            // comme au démarrage (STA pour guetter la base)
    demarrerSecours(canal);
    journaliser(String("Wi-Fi de secours « ") + AP_NOM + " » -> http://192.168.100.164");
  }
  espnowOk = esp_now_init() == ESP_OK;
  if (espnowOk) esp_now_register_recv_cb(recuEspnow);
  pairEspnow(ipMaison.length() ? WIFI_IF_STA : WIFI_IF_AP);
  journaliser(espnowOk ? "ESP-NOW prêt" : "ESP-NOW indisponible");
}
void surveillerRobot() {               // sur la base : 10 s sans connexion = elle n'est plus là
  static uint32_t perdu = 0;
  if (!surRobot || WiFi.status() == WL_CONNECTED) { perdu = 0; return; }
  if (!perdu) perdu = millis();
  if (millis() - perdu > 10000) { perdu = 0; quitterRobot(); }
}
// Sur la box : pas de recherche (elle ferait sauter le canal). Box coupée ou trop faible 30 s : sans redémarrer
// (la tête et les bras restent tenus), le cerveau crée « Claudy robot », et rejoint celui de la base s'il existe.
void surveillerBox() {
  if (essaiSansBox) {
    if ((int32_t)(millis() - essaiSansBox) >= 0) { essaiSansBox = 0; if (tel::occupe()) tel::finir("fin de l'essai sans la box"); else if (!surBox) quitterRobot("fin de l'essai sans la box"); }
    else if (surBox) quitterRobot("essai sans la box : le cerveau prend le relais");
    return;
  }
  if (claudyBoxPerdue(surBox)) quitterRobot("box coupée ou trop faible : le cerveau prend le relais");
}

// La base est toujours sur le canal 11, celui de notre Wi-Fi de secours : on n'écoute que celui-là. (Chercher sur
// tous les canaux coupait les ordres aux servos et l'appli un instant, toutes les 30 s.)
// La box, elle, peut être partout : on la cherche rarement, et seulement quand personne ne se sert de Claudy.
// (Quelqu'un devant lui ne suffit pas à le retenir : matt veut qu'il y aille au bout d'une minute.)
bool auCalme(uint32_t silence) {
  if (partyEnCours() || jeuEnCours() || son::joue || demoPas >= 0 || presetJoue >= 0 || millis() - derniereDemande < silence) return false;
  // le cou et la tête qui suivent quelqu'un ne comptent pas : ils repoussaient le retour sur la box de 2 min en 2 min (24 déc., 304 s).
  // Pendant la coupure, l'ESP du corps garde leur position.
  for (int i = 0; i < 4; i++) {
    if ((i == 0 && suiviLibre()) || (i == 1 && teteLente)) continue;
    if (actif[i] && fabsf(pos[i] - cible[i]) > 0.5f) return false;
  }
  return true;
}
void chercherRobot() {
  static uint32_t t = 0, tBox = 0, attenteBox = 60000;     // 1re recherche après 1 min, puis toutes les 2 min
  static bool pourBox = false;
  static int canalBox = 0;
  static String box = prefs.getString("ssid", "");   // changer de box redémarre la carte
  if (surRobot && !tel::occupe()) {  // avec la base : c'est elle qui mène à la box, mais l'iPhone, c'est nous
    tBox = millis();
    if (tel::scan == tel::RIEN && WiFi.scanComplete() >= 0) WiFi.scanDelete();
    tel::veille();
    return;
  }
  if (surBox || tel::occupe()) { tBox = millis(); return; }   // iPhone : la recherche couperait son Wi-Fi
  if (!pourBox && tel::veille()) { t = max<uint32_t>(t, millis() - 9000); return; }   // l'iPhone est-il là ? Puis la base, 1 s après
  int n = WiFi.scanComplete();
  if (n == WIFI_SCAN_RUNNING) return;
  if (pourBox) {                     // la box est-elle là ? Un canal à la fois : en une seule fois, avec notre Wi-Fi allumé,
    if (millis() - t < 350) return;  // la recherche dépassait 2,4 s, était abandonnée, et coupait servos et appli (24 déc.)
    bool vue = false;
    for (int k = 0; k < n; k++) if (WiFi.SSID(k) == box && WiFi.RSSI(k) >= CLAUDY_BOX_FORTE) vue = true;
    if (n >= 0) WiFi.scanDelete();
    t = tBox = millis();
    if (!vue && canalBox < 13 && auCalme()) { WiFi.scanNetworks(true, false, false, 120, ++canalBox, box.c_str()); return; }
    pourBox = false;
    attenteBox = max<uint32_t>(attenteBox, 120000);
    if (vue && auCalme()) {
      quitterRobot("box connue et bien captée : j'y vais");
      attenteBox = surBox ? 120000 : min<uint32_t>(attenteBox * 2, 3600000);   // elle refuse : on insiste de moins en moins
    }
    return;
  }
  if (n >= 0) {
    bool vu = false;
    String moi = WiFi.softAPmacAddress();
    for (int k = 0; k < n; k++) if (WiFi.SSID(k) == ROBOT_NOM && !WiFi.BSSIDstr(k).equalsIgnoreCase(moi) && WiFi.RSSI(k) >= CLAUDY_ROBOT_FORTE) vu = true;
    WiFi.scanDelete();
    t = millis();
    if (vu && (int32_t)(millis() - pauseRobot) >= 0) passerSurRobot();
    return;
  }
  if (box.length() && !essaiSansBox && millis() - tBox > attenteBox && auCalme()) {
    t = tBox = millis(); pourBox = true; canalBox = 1;
    WiFi.scanNetworks(true, false, false, 120, canalBox, box.c_str());
    return;
  }
  if (millis() - t < 10000) return;    // deux « Claudy robot » en même temps : 10 s au plus, puis le cerveau s'efface
  t = millis();
  WiFi.scanNetworks(true, false, false, 120, AP_CANAL, ROBOT_NOM);
}

void loop() {
  serveur.handleClient();
  if (majmode::boucle()) {           // une carte se met à jour : on garde la liaison et les moteurs en place, rien de plus
    surveillerRobot();
    surveillerBox();
    corpsSurveiller();
    corpsEnvoi();
    boutonBoot();
    delay(2);
    return;
  }
  chercherRobot();
  surveillerRobot();
  surveillerBox();
  tel::boucle();
  demoAvance();
  presetAvance();
  reglageBoucle();
  rendreBras();
  rampe();
  reposer();
  corpsSurveiller();
  corpsEnvoi();
  jeux::boucle();
  radar();
  visage();
  piecesBoucle();
  bruit::boucle();
  mimique::boucle();
  party::boucle();
  alea::boucle();
  ecole::boucle();
  serie();
  boutonBoot();
}
