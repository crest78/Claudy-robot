// =====================================================================
//  Claudy : MODE 🎉 PARTY (23 déc.)
//
//  « Un gros mash-up de tout ce qu'il sait faire » : toutes les animations et tous les styles de visage
//  dans le désordre, avec leurs bruitages, une réplique toutes les 3 animations, les bras, le cou et la
//  tête qui dansent, et les LED qui suivent. Une party passe tout une fois (environ 6 min) puis s'arrête,
//  et Claudy redevient comme avant : style, humeur et suivi de la personne.
//
//  Elle suit le mode en cours : vulgaire en 😈, pour les enfants en 😇 (aucune réplique 😈 ne peut sortir).
//
//    /party?on=1      lance       /party?on=0      arrête (STOP, « Chut » et BOOT l'arrêtent aussi)
//    /party           état
//
//  Les ROUES NE BOUGENT PAS (il est souvent sur un bureau). Pendant la party, les réactions de la caméra
//  (sons et bras) attendent. Bouger un moteur à la main arrête la danse, pas la musique.
//
//  UNE TÊTE AU HASARD À CHAQUE PASSAGE : quand la caméra fait parler Claudy parce que quelqu'un passe, il prend
//  aussi un visage, une humeur et une animation tirés au sort, puis son visage habituel revient après 9 s.
// =====================================================================
#pragma once
#include "src/commun/styles_visage.h"

namespace party {
const uint32_t PAUSE_MAX_MS = 4300;          // on passe à l'animation suivante au plus tard ici
const int PHRASE_TOUTES = 3;                 // une réplique toutes les 3 animations

bool on = false, danse = false;
uint8_t anims[ANIM_NB], styles[NB_STYLES];
int nAnims = 0, iAnim = 0, iStyle = 0, depuisPhrase = 0, pas = 0;
bool attendPhrase = false;
uint32_t etapeMs = 0, attenteMs = 0, danseMs = 0;
// ce qu'il faut remettre à la fin
bool suiviAvant = false;
uint8_t exprAvant = EXPR_NEUTRE;
int styleARendre = -1;                       // renvoyé jusqu'à ce que l'œil gauche l'affiche (un message peut se perdre)
uint32_t rendreMs = 0, rendreDepuis = 0;

template <typename T> void melanger(T* t, int n) {
  for (int i = n - 1; i > 0; i--) { int j = esp_random() % (i + 1); T x = t[i]; t[i] = t[j]; t[j] = x; }
}

// tête au hasard quand quelqu'un passe
uint8_t sacAnims[ANIM_NB], sacStyles[NB_STYLES];
int resteAnims = 0, resteStyles = 0, tete = -1;
uint32_t passageMs = 0, attendreMs = 0, finTeteMs = 0;

void rendreStyle(int s) { styleARendre = s; rendreMs = 0; rendreDepuis = millis(); }

void lancer() {
  if (on || !espnowOk) return;
  nAnims = 0;
  for (int a = 1; a < ANIM_NB; a++) if (a != ANIM_DODO) anims[nAnims++] = a;   // toutes, sauf dormir
  for (int s = 0; s < NB_STYLES; s++) styles[s] = s;
  melanger(anims, nAnims); melanger(styles, NB_STYLES);
  iAnim = iStyle = pas = 0; depuisPhrase = PHRASE_TOUTES;                      // il commence par une réplique
  attendPhrase = false; etapeMs = millis(); attenteMs = 0; danseMs = 0;
  suiviAvant = radarSuivi;
  exprAvant = visageLum.vuMs ? visageLum.expr : (uint8_t)EXPR_CONTENT;
  // le style d'avant est noté dans la carte : même après une coupure de courant en pleine party, il revient
  passageMs = finTeteMs = 0;
  if (styleARendre < 0 && !prefs.isKey("partySty") && bruit::syncVu && bruit::syncRecu.style < NB_STYLES) prefs.putUChar("partySty", bruit::syncRecu.style);
  styleARendre = -1;
  radarSuivi = false; demoPas = -1; presetJoue = -1; baseStop();
  on = danse = true;
  journaliser("🎉 party ! " + String(nAnims) + " animations, " + String(NB_STYLES) + " visages");
}

// ranger : les bras redescendent et le cou revient au centre (pas après un STOP : tout reste où c'est)
void arreter(bool ranger) {
  if (!on) return;
  on = false;
  mimique::enCours = nullptr; mimique::exprMise = EXPR_INCHANGEE;       // sinon il remettrait une humeur de la party
  claudyEnvoyerAnimation(ANIM_AUCUNE);
  claudyEnvoyerHumeur((ClaudyExpression)exprAvant);
  if (prefs.isKey("partySty")) rendreStyle(prefs.getUChar("partySty", 0));
  if (ranger && danse) for (int i = 0; i < 4; i++) if (actif[i]) aller(i, 0);
  if (ranger) radarSuivi = suiviAvant;
  danse = false;
  journaliser("party finie");
}

void danser(uint32_t t) {
  if (!danse || (danseMs && (!arrive() || t - danseMs < 1500))) return;
  danseMs = t ? t : 1;
  // bras D, bras G, cou, tête (aller() respecte les butées réglées par matt)
  static const int8_t FIGURES[][4] = {
    {-110, -110,   0,  0}, { -20, -110,  25,  0}, {-110,  -20, -25,  0}, { -60,  -60,   0,  6},
    {-110,  -60,  15,  0}, { -60, -110, -15,  0}, { -20,  -20,   0, -6}, {-110, -110,  30,  0},
    { -70,  -10, -30,  0}, { -10,  -70,   0,  0},
  };
  const int8_t* f = FIGURES[pas % (sizeof FIGURES / sizeof FIGURES[0])];
  pas++;
  aller(2, ample(2, f[0])); aller(3, ample(3, f[1]));
  if (pas % 2) { aller(0, ample(0, f[2])); aller(1, ample(1, f[3])); }             // le cou et la tête une fois sur deux : ils portent plus lourd
}

void styleSuivant() {
  if (iStyle >= NB_STYLES) { melanger(styles, NB_STYLES); iStyle = 0; }
  claudyEnvoyerStyle(styles[iStyle++]);
}

void nouvelleTete() {
  if (!resteAnims) { for (int a = 1; a < ANIM_NB; a++) if (a != ANIM_DODO) sacAnims[resteAnims++] = a; melanger(sacAnims, resteAnims); }
  if (!resteStyles) { for (int s = 0; s < NB_STYLES; s++) sacStyles[resteStyles++] = s; melanger(sacStyles, resteStyles); }
  // le visage de matt est noté une seule fois, même si des gens passent à la chaîne
  if (bruit::syncVu && bruit::syncRecu.style < NB_STYLES) {
    if (!prefs.isKey("partySty")) prefs.putUChar("partySty", bruit::syncRecu.style);
    styleARendre = -1;
    tete = sacStyles[--resteStyles];
    claudyEnvoyerStyle(tete);
  }
  static const uint8_t HUMEURS[] = {EXPR_CONTENT, EXPR_SURPRIS, EXPR_CURIEUX, EXPR_FACHE};
  claudyEnvoyerHumeur((ClaudyExpression)HUMEURS[esp_random() % 4]);
  claudyEnvoyerAnimation(sacAnims[--resteAnims]);
}
void finTete() {
  if (!prefs.isKey("partySty")) return;
  int avant = prefs.getUChar("partySty", 0), ici = bruit::syncRecu.style;
  if (ici != tete && ici != avant) prefs.remove("partySty");       // matt a choisi un autre visage entre-temps : on le garde
  else rendreStyle(avant);
}

void boucle() {
  uint32_t t = millis();
  if (!on) {
    if (passageMs && t - passageMs >= attendreMs) { passageMs = 0; finTeteMs = t ? t : 1; nouvelleTete(); }
    if (finTeteMs && t - finTeteMs > 9000 && !mimique::enPhrase()) { finTeteMs = 0; finTete(); }
    if (styleARendre < 0 || !espnowOk) return;
    if (t - rendreMs < 400) return;
    rendreMs = t;
    bool vu = visageLum.vuMs && t - visageLum.vuMs < 1000;
    if (vu && t - rendreDepuis > 400 && bruit::syncRecu.style == styleARendre) { styleARendre = -1; prefs.remove("partySty"); return; }
    if (vu) claudyEnvoyerStyle((uint8_t)styleARendre);
    return;
  }
  danser(t);
  if (attendPhrase) {                          // il finit sa réplique
    if (t - etapeMs < 500 || ((son::joue || mimique::enPhrase()) && t - etapeMs < 8000)) return;
    attendPhrase = false;
  } else if (t - etapeMs < attenteMs) return;
  if (iAnim >= nAnims) { arreter(true); bruit::jouer("tadaa"); return; }
  etapeMs = t;
  styleSuivant();
  if (++depuisPhrase > PHRASE_TOUTES) {
    depuisPhrase = 0;
    if (bruit::jouerAuHasard()) { attendPhrase = true; return; }
  }
  static const uint8_t HUMEURS[] = {EXPR_CONTENT, EXPR_SURPRIS, EXPR_CURIEUX, EXPR_CONTENT, EXPR_FACHE};
  claudyEnvoyerHumeur((ClaudyExpression)HUMEURS[iAnim % 5]);
  uint8_t a = anims[iAnim++];
  claudyEnvoyerAnimation(a);                   // l'œil la joue, la bouche, les LED et le bruitage suivent
  attenteMs = min<uint32_t>(lumieres::DUREES[a] + 150, PAUSE_MAX_MS);
}

String json() {
  return String("{\"on\":") + (on ? "true" : "false") + ",\"fait\":" + String(iAnim) + ",\"total\":" + String(nAnims) + "}";
}
void routes() {
  serveur.on("/party", [] {
    if (serveur.hasArg("on")) { if (arg("on", 0) > 0) lancer(); else { bool avant = on; arreter(true); if (avant) son::stop(); } }
    serveur.sendHeader("Access-Control-Allow-Origin", "*"); serveur.send(200, "application/json", json());
  });
}
void demarrer() { if (prefs.isKey("partySty")) rendreStyle(prefs.getUChar("partySty", 0)); }
}  // namespace party

// Appelés par le reste du programme, écrit plus haut
String partyJson() { return party::json(); }
bool partyEnCours() { return party::on; }
bool partyOccupe() { return party::on && serveur.header("User-Agent").startsWith("ESP32"); }   // la caméra attend la fin
void partyStop(bool ranger) { party::arreter(ranger); }
// la caméra envoie sa propre animation juste après la phrase (tout de suite pour un sursaut, 1,2 s sinon) : la nôtre passe après
void tetePassage(bool vite) { if (!party::on && espnowOk) { party::passageMs = millis() | 1; party::attendreMs = vite ? 700 : 1900; } }
void partyDanse(bool suivi) { party::danse = false; party::suiviAvant = suivi; }
