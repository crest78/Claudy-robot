// =====================================================================
//  Claudy : MODE 🎉 PARTY (23 déc.)
//
//  « Un gros mash-up de tout ce qu'il sait faire » : toutes les animations et tous les styles de visage
//  dans le désordre, avec leurs bruitages, une réplique toutes les 3 animations, les bras, le cou et la
//  tête qui dansent, et les LED qui suivent. Une party passe tout une fois (environ 6 min) puis s'arrête,
//  et Claudy redevient comme avant : style, humeur et suivi de la personne.
//
//  UN SEUL INTERRUPTEUR 😇/😈 (matt, 23 déc.) : /bruit?mode=0|1 change tout ensemble, changerMode() plus bas.
//   😈 : tête de vampire, visages et animations insolents, répliques 😈, rots et prouts, et le spectacle en rajoute.
//   😇 : son visage à lui, uniquement des visages et animations gentils, aucune réplique 😈.
//  Toujours 😇 au démarrage.
//
//    /party?on=1      lance       /party?on=0      arrête (STOP, « Chut » et BOOT l'arrêtent aussi)
//    /party?on=1&boucle=1   « Grand spectacle » (onglet Visage, /demo aussi) : recommence jusqu'à l'arrêt, 5 tours au plus
//    /party?on=1&film=1     party du FILM (25 déc.) : tous les extraits que le mode en cours permet, une fois chacun, dans
//                     le désordre, avec la tête du Baratineur du début à la fin, une animation toutes les 3 répliques,
//                     les bras, le cou, la tête et les LED. Il faut le paquet de repliques.h.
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

void aleaArreter(); void aleaMode(); bool aleaEnCours();       // aleatoire.h

namespace party {
const uint32_t PAUSE_MAX_MS = 4300;          // on passe à l'animation suivante au plus tard ici
const int PHRASE_TOUTES = 3;                 // une réplique toutes les 3 animations (2 en 😈)
const int TOURS_MAX = 5;                     // Grand spectacle oublié : il s'arrête quand même
const uint8_t STYLE_TRASH = 32;              // Vampire : sa tête en 😈
// 😈 seulement (jamais en 😇) : visages (numéros de styles_visage.h) et animations
const uint8_t STYLES_TRASH[] = {32, 33, 35, 13, 19, 12, 41, 39, 14, 6, 42, 44, 46, 51};   // vampire, dragon, zombie, viseur, alarme, chat, KO, chèvre, éclipse, ambre, pirate, frimeur, diva, papy ronchon
const uint8_t STYLES_PAS_GENTILS[] = {32, 35, 13, 19, 41};
const uint8_t ANIMS_PAS_GENTILLES[] = {ANIM_POMPETTE, ANIM_COLERE, ANIM_FLAMMES, ANIM_HALLOWEEN};
const uint8_t INSOLENTES[] = {ANIM_ROULE_YEUX, ANIM_POMPETTE, ANIM_COLERE, ANIM_BOUDE, ANIM_HALLOWEEN, ANIM_FLAMMES,
                              ANIM_GLITCH, ANIM_LOUCHE, ANIM_TOURNIS, ANIM_HOQUET, ANIM_VIEILLE_TELE, ANIM_TROU_NOIR,
                              ANIM_DENTIER, ANIM_CHEWING};
// party du film : entre deux répliques, rien qui s'éternise ; animPermise() retire les méchantes en 😇
const uint8_t ANIMS_FILM[] = {ANIM_RIRE, ANIM_MUSIQUE, ANIM_FEU_ARTIFICE, ANIM_FILANTES, ANIM_ROULE_YEUX, ANIM_CLIN_OEIL, ANIM_SURSAUT,
                              ANIM_DENTIER, ANIM_CHEWING, ANIM_JACKPOT, ANIM_VIEILLE_TELE, ANIM_POMPETTE, ANIM_COLERE, ANIM_FLAMMES};
const int FILM_ANIM_TOUTES = 3;
const uint32_t FILM_SOUFFLE_MS = 700;        // le temps de rire avant la suivante
template <int N> bool parmi(const uint8_t (&t)[N], uint8_t x) { for (uint8_t y : t) if (x == y) return true; return false; }
bool animPermise(uint8_t a) { return a && a != ANIM_DODO && !claudyAnimLibre(a) && (bruit::trash || !parmi(ANIMS_PAS_GENTILLES, a)); }
bool stylePermis(uint8_t s) { if (s >= NB_STYLES_CHOIX || styleLibre(s)) return false; return bruit::trash || !parmi(STYLES_PAS_GENTILS, s); }

// Les jeux, le poussin, le chewing-gum... ont une chute : on les laisse finir
uint32_t dureeAnim(uint8_t a) { uint32_t d = lumieres::DUREES[a] + 150; return a >= ANIM_DENTIER ? d : min(d, PAUSE_MAX_MS); }

bool on = false, danse = false, film = false;
uint8_t sacFilm[sizeof ANIMS_FILM];
int resteFilm = 0;
uint32_t phraseMaxMs = 8000, styleFilmMs = 0;
uint8_t anims[ANIM_NB], styles[NB_STYLES];
bool enBoucle = false, insolence = false;
int nAnims = 0, nStyles = 0, tour = 0, iAnim = 0, iStyle = 0, depuisPhrase = 0, pas = 0;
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
uint8_t sacAnims[ANIM_NB + sizeof INSOLENTES], sacStyles[NB_STYLES];
int resteAnims = 0, resteStyles = 0, tete = -1;
uint32_t passageMs = 0, attendreMs = 0, finTeteMs = 0;
uint32_t baratMs = 0, baratEnvoi = 0;        // il joue un extrait de film avec la tête du Baratineur

void rendreStyle(int s) { styleARendre = styleLibre(s) ? 0 : s; rendreMs = 0; rendreDepuis = millis(); }

void programme() {                           // tout ce que le mode en cours permet, dans le désordre
  nAnims = nStyles = iAnim = iStyle = 0;
  for (int a = 1; a < ANIM_NB; a++) if (animPermise(a)) anims[nAnims++] = a;
  for (int s = 0; s < NB_STYLES; s++) if (stylePermis(s)) styles[nStyles++] = s;
  melanger(anims, nAnims); melanger(styles, nStyles);
}

void arreter(bool ranger);
void lancer(bool sansFin = false, bool duFilm = false) {
  if (!espnowOk || jeuEnCours() || (duFilm && !rep::combien(bruit::trash, false))) return;
  aleaArreter();
  if (on && film == duFilm) { enBoucle = sansFin; return; }
  const bool enchaine = on; const uint8_t humeurAvant = exprAvant;      // d'une party à l'autre : on garde ce qu'il y avait avant la première
  if (on) { arreter(false); radarSuivi = suiviAvant; son::stop(); }
  film = duFilm; resteFilm = 0; styleFilmMs = 0;
  if (film) rep::oublier();
  programme();
  enBoucle = sansFin; insolence = false; tour = pas = 0; depuisPhrase = PHRASE_TOUTES;                      // il commence par une réplique
  attendPhrase = false; etapeMs = millis(); attenteMs = 0; danseMs = 0;
  suiviAvant = radarSuivi;
  exprAvant = enchaine ? humeurAvant : visageLum.vuMs ? visageLum.expr : (uint8_t)EXPR_CONTENT;
  // le style d'avant est noté dans la carte : même après une coupure de courant en pleine party, il revient
  passageMs = finTeteMs = baratMs = 0;
  if (styleARendre < 0 && !prefs.isKey("partySty") && bruit::syncVu && bruit::syncRecu.style < NB_STYLES_CHOIX) prefs.putUChar("partySty", bruit::syncRecu.style);
  styleARendre = -1;
  radarSuivi = false; demoPas = -1; presetJoue = -1; reglageFin(); baseStop();
  on = danse = true;
  if (film) journaliser("🎉 party du film ! " + String(rep::combien(bruit::trash, false)) + " répliques");
  else journaliser("🎉 party ! " + String(nAnims) + " animations, " + String(nStyles) + " visages");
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
  if (tour && (iAnim / 8) % 3) return;        // Grand spectacle : après le 1er tour il danse un tiers du temps, pour ne pas chauffer les servos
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
  if (iStyle >= nStyles) { melanger(styles, nStyles); iStyle = 0; }
  claudyEnvoyerStyle(styles[iStyle++]);
}

ClaudyExpression humeur(uint32_t n) {
  static const uint8_t DOUX[] = {EXPR_CONTENT, EXPR_SURPRIS, EXPR_CURIEUX, EXPR_CONTENT, EXPR_CONTENT};
  static const uint8_t TRASH[] = {EXPR_FACHE, EXPR_CURIEUX, EXPR_FACHE, EXPR_SURPRIS, EXPR_CONTENT};
  return (ClaudyExpression)(bruit::trash ? TRASH : DOUX)[n % 5];
}

void nouvelleTete() {
  if (!resteAnims) {
    for (int a = 1; a < ANIM_NB; a++) if (animPermise(a)) sacAnims[resteAnims++] = a;
    if (bruit::trash) for (uint8_t a : INSOLENTES) sacAnims[resteAnims++] = a;     // 😈 : les insolentes sortent deux fois plus
    melanger(sacAnims, resteAnims);
  }
  if (!resteStyles) {
    if (bruit::trash) for (uint8_t s : STYLES_TRASH) sacStyles[resteStyles++] = s;
    else for (int s = 0; s < NB_STYLES; s++) if (stylePermis(s)) sacStyles[resteStyles++] = s;
    melanger(sacStyles, resteStyles);
  }
  // le visage de matt est noté une seule fois, même si des gens passent à la chaîne
  if (bruit::syncVu && (bruit::syncRecu.style < NB_STYLES_CHOIX || prefs.isKey("partySty"))) {
    if (!prefs.isKey("partySty")) prefs.putUChar("partySty", bruit::syncRecu.style);
    styleARendre = -1;
    tete = sacStyles[--resteStyles];
    claudyEnvoyerStyle(tete);
  }
  claudyEnvoyerHumeur(humeur(esp_random()));
  claudyEnvoyerAnimation(sacAnims[--resteAnims]);
}
void finTete() {
  if (!prefs.isKey("partySty")) return;
  int avant = prefs.getUChar("partySty", 0), ici = bruit::syncRecu.style;
  if (ici != tete && ici != avant) prefs.remove("partySty");       // matt a choisi un autre visage entre-temps : on le garde
  else rendreStyle(avant);
}

// Un extrait de film commence : le Baratineur et ses grosses lunettes, puis le visage d'avant revient.
void baratineur() {
  if (!espnowOk || jeuEnCours() || !bruit::syncVu) return;
  if (on) { claudyEnvoyerStyle(STYLE_BARATINEUR); return; }        // en pleine party, elle change de visage toute seule après
  if (!prefs.isKey("partySty")) {
    if (bruit::syncRecu.style >= NB_STYLES_CHOIX) return;
    prefs.putUChar("partySty", bruit::syncRecu.style);
  }
  styleARendre = -1; finTeteMs = 0; tete = STYLE_BARATINEUR;
  baratMs = baratEnvoi = millis() | 1;
  claudyEnvoyerStyle(STYLE_BARATINEUR);
}
void finBaratineur(uint32_t t) {
  if (t - baratMs < 1200 && t - baratEnvoi > 300 && bruit::syncRecu.style != STYLE_BARATINEUR) { baratEnvoi = t; claudyEnvoyerStyle(STYLE_BARATINEUR); }   // message perdu
  if (t - baratMs > 800 && !son::joue && !mimique::enPhrase()) { baratMs = 0; finTete(); }
}

// Une étape de la party du film : une réplique, un souffle, la suivante...
void etapeFilm(uint32_t t) {
  if (t - styleFilmMs > 500) {               // ses lunettes tout du long, même si un message se perd
    styleFilmMs = t;
    if (bruit::syncRecu.style != STYLE_BARATINEUR) claudyEnvoyerStyle(STYLE_BARATINEUR);
  }
  if (attendPhrase) {
    if (t - etapeMs < 500 || ((son::joue || mimique::enPhrase()) && t - etapeMs < phraseMaxMs)) return;
    attendPhrase = false; etapeMs = t; attenteMs = FILM_SOUFFLE_MS;
  }
  if (t - etapeMs < attenteMs || (son::joue && bruit::dernier == "pcm")) return;      // le PC de matt parle : on attend
  if (!rep::combien(bruit::trash, true)) { arreter(true); bruit::jouer("tadaa"); return; }
  etapeMs = t;
  if (depuisPhrase >= FILM_ANIM_TOUTES) {
    depuisPhrase = 0;
    if (!resteFilm) { for (uint8_t a : ANIMS_FILM) if (animPermise(a)) sacFilm[resteFilm++] = a; melanger(sacFilm, resteFilm); }
    uint8_t a = sacFilm[--resteFilm];
    claudyEnvoyerHumeur(humeur(esp_random())); claudyEnvoyerAnimation(a);
    attenteMs = dureeAnim(a);
    return;
  }
  int r = rep::auHasard(bruit::trash);
  depuisPhrase++;
  if (!bruit::direReplique(r)) return;
  attendPhrase = true; phraseMaxMs = rep::liste[r].dureeMs + 2500;
}

void boucle() {
  uint32_t t = millis();
  if (!on) {
    if (baratMs) finBaratineur(t);
    if (!baratMs && passageMs && t - passageMs >= attendreMs) { passageMs = 0; finTeteMs = t ? t : 1; nouvelleTete(); }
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
  if (film) { etapeFilm(t); return; }
  if (attendPhrase) {                          // il finit sa réplique
    if (t - etapeMs < 500 || ((son::joue || mimique::enPhrase()) && t - etapeMs < 8000)) return;
    attendPhrase = false;
  } else if (t - etapeMs < attenteMs) return;
  if (iAnim >= nAnims) {
    if (!enBoucle || ++tour >= TOURS_MAX) { arreter(true); bruit::jouer("tadaa"); return; }
    programme();
  }
  etapeMs = t;
  if (insolence) {                             // 😈 : après chaque réplique, une tête et une animation bien insolentes
    insolence = false;
    claudyEnvoyerStyle(STYLES_TRASH[esp_random() % sizeof STYLES_TRASH]);
    claudyEnvoyerHumeur(EXPR_FACHE);
    uint8_t a = INSOLENTES[esp_random() % sizeof INSOLENTES];
    claudyEnvoyerAnimation(a);
    attenteMs = dureeAnim(a);
    return;
  }
  styleSuivant();
  if (++depuisPhrase > (bruit::trash ? 2 : PHRASE_TOUTES)) {
    depuisPhrase = 0; insolence = bruit::trash;
    if (bruit::jouerAuHasard()) { attendPhrase = true; return; }
  }
  claudyEnvoyerHumeur(humeur(iAnim));
  uint8_t a = anims[iAnim++];
  claudyEnvoyerAnimation(a);                   // l'œil la joue, la bouche, les LED et le bruitage suivent
  attenteMs = dureeAnim(a);
}

// L'interrupteur 😇/😈. En 😈, le visage de matt est noté (gentilSty) et revient tel quel en 😇, même après une coupure.
void changerMode(bool m) {
  if (m == bruit::trash) return;
  bruit::trash = m;
  if (!m && bruit::dernier.startsWith("t_")) son::stop();
  resteAnims = resteStyles = resteFilm = 0; insolence = false;
  aleaMode();                                  // les sacs au hasard suivent aussi 😇/😈
  journaliser(m ? "mode trash" : "mode normal");
  if (on) programme();
  int nouveau = -1;
  if (m && bruit::syncVu && (bruit::syncRecu.style < NB_STYLES_CHOIX || prefs.isKey("partySty"))) {
    prefs.putUChar("gentilSty", prefs.isKey("partySty") ? prefs.getUChar("partySty", 0) : bruit::syncRecu.style);
    nouveau = STYLE_TRASH;
  } else if (!m && prefs.isKey("gentilSty")) { nouveau = prefs.getUChar("gentilSty", 0); prefs.remove("gentilSty"); }
  if (nouveau < 0) return;
  prefs.putUChar("partySty", nouveau);                             // sa tête de repos dans ce mode
  if (!on) { finTeteMs = baratMs = 0; rendreStyle(nouveau); }                // pendant le spectacle : à la fin
}

String json() {
  return String("{\"on\":") + (on ? "true" : "false") + ",\"boucle\":" + (enBoucle ? "true" : "false") + ",\"film\":" + (film ? "true" : "false") +
         ",\"fait\":" + String(film ? rep::combien(bruit::trash, false) - rep::combien(bruit::trash, true) : iAnim) +
         ",\"total\":" + String(film ? rep::combien(bruit::trash, false) : nAnims) + "}";
}
void routes() {
  serveur.on("/party", [] {
    if (serveur.hasArg("on")) { if (arg("on", 0) > 0) lancer(arg("boucle", 0) > 0, arg("film", 0) > 0); else { bool avant = on; arreter(true); if (avant) son::stop(); } }
    serveur.sendHeader("Access-Control-Allow-Origin", "*"); serveur.send(200, "application/json", json());
  });
}
void demarrer() {
  if (prefs.isKey("gentilSty")) { prefs.putUChar("partySty", prefs.getUChar("gentilSty", 0)); prefs.remove("gentilSty"); }   // éteint en 😈 : il redémarre en 😇
  if (prefs.isKey("partySty")) rendreStyle(prefs.getUChar("partySty", 0));
}
}  // namespace party

// Appelés par le reste du programme, écrit plus haut
String partyJson() { return party::json(); }
bool partyEnCours() { return party::on; }
void partySpectacle(bool on) { if (on) party::lancer(true); else { bool avant = party::on; party::arreter(true); if (avant) son::stop(); } }
void changerMode(bool trash) { party::changerMode(trash); }
void baratineur() { party::baratineur(); }
bool partyOccupe() { return (party::on || jeuEnCours()) && depuisCamera(); }   // la caméra attend la fin
void partyStop(bool ranger) { aleaArreter(); party::arreter(ranger); }
// la caméra envoie sa propre animation juste après la phrase (tout de suite pour un sursaut, 1,2 s sinon) : la nôtre passe après
void tetePassage(bool vite) { if (!party::on && !aleaEnCours() && !jeuEnCours() && espnowOk) { party::passageMs = millis() | 1; party::attendreMs = vite ? 700 : 1900; } }
void partyDanse(bool suivi) { party::danse = false; party::suiviAvant = suivi; }
