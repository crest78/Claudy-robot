// =====================================================================
//  Claudy — firmware d'un ŒIL (Waveshare ESP32-S3-Touch-AMOLED-1.43)
//
//  - L'œil cligne tout seul, regarde autour de lui et change d'humeur
//    (neutre, content, triste, fâché, surpris, endormi, curieux).
//  - 25 animations (animations.h) : clin d'œil, pompette, hoquet, larmes,
//    colère qui fume, dodo, cœurs, étoiles, neige, Noël, feu d'artifice...
//    De temps en temps il en joue une tout seul, parfois une surprise rare.
//  - Il obéit au cerveau de Claudy par ESP-NOW (commun/claudy_messages.h) :
//    humeur, clignement, regard imposé, luminosité, démo, animation.
//  - L'œil gauche mène : il envoie regard, clignements et animations à l'œil
//    droit, pour que les deux yeux fassent la même chose en même temps.
//  - Jeux tactiles (jeux_regles.h, jeux_dessin.h) : un doigt posé sans bouger sur CHAQUE œil
//    pendant 1,2 s ouvre le menu (2 s pour quitter) ; l'appli aussi. L'œil gauche arbitre.
//  - Tapoter l'écran : une réaction au hasard. 3 tapotements rapides : le
//    tournis. 6 : il se fâche.
//
//  Moniteur série (115200) :
//    n c t f s e q  -> neutre, content, triste, fâché, surpris, endormi, curieux
//    a<numéro>  jouer une animation (ex. a4 = pompette)   r une au hasard
//    x arrêter l'animation   b cligner   d démo on/off
//    g/h/i/k regarder gauche/droite/haut/bas   l regard libre
//    + / - luminosité   ? état et liste des animations
//    C l'œil est dans sa position normale (ex. monté dans la tête) : c'est le zéro
//    m mesures accéléro/gyro   X Y Z S inverser/échanger les axes de l'accéléro
//    w / W style de visage suivant / précédent   v<numéro> choisir un style (? = liste)
//    O tourner l'image d'un quart de tour (mémorisé)   U V inverser le tactile   T2026-12-24 18:30 mettre l'horloge à l'heure
// =====================================================================
#include <Arduino.h>
#include <Wire.h>
#include <Arduino_GFX_Library.h>
#include "config_oeil.h"
#include "claudy_envoi.h"
#include "claudy_canal.h"       // suit le canal du cerveau tout seul
#include "claudy_fluide.h"      // images par seconde
#define CLAUDY_MAJ_CARTE (OEIL_DROIT ? MAJ_OEIL_DROIT : MAJ_OEIL_GAUCHE)
#include "claudy_maj.h"         // mise à jour par Wi-Fi (réveillé par l'appli, via le cerveau ou la base)
#include "ecran_maj.h"
#include "dessin_oeil.h"
#include "animations.h"
#include "capteurs.h"
#include "jeux_regles.h"
#include "jeux_dessin.h"
#include <Preferences.h>

// Sens des capteurs : réglables au clavier sans recompiler, gardés en mémoire
Preferences memoire;
bool invImuX = IMU_INVERSER_X, invImuY = IMU_INVERSER_Y, invImuZ = IMU_INVERSER_Z, echImu = IMU_ECHANGER_XY;
bool invTactX = TACTILE_INVERSER_X, invTactY = TACTILE_INVERSER_Y;
uint8_t rotationOeil = ROTATION_OEIL & 3;
uint8_t styleCourant = 0;                   // style du visage (commun/styles_visage.h)

// Gravité vue par l'écran : x vers la droite, y vers le bas, z vers celui qui regarde.
// Œil monté verticalement dans la tête : la gravité de repos est (0, 1, 0) ; posé à plat
// écran en l'air : (0, 0, -1). Le "zéro" est la gravité de repos ; on ne mesure que
// l'écart à ce zéro, quelle que soit la façon dont l'œil est monté.
float zeroG[3] = { 0, 1, 0 };               // zéro enregistré (commande C), sinon 1re mesure
bool zeroEnregistre = false;
float refG[3] = { 0, 1, 0 };                // repos qui suit lentement le zéro réel
bool refInit = false;
float derniereG[3] = { 0, 1, 0 };

void chargerReglages() {
  memoire.begin("claudy", false);
  invImuX = memoire.getBool("imuX", invImuX);  invImuY = memoire.getBool("imuY", invImuY);
  invImuZ = memoire.getBool("imuZ", invImuZ);  echImu = memoire.getBool("imuXY", echImu);
  invTactX = memoire.getBool("tactX", invTactX); invTactY = memoire.getBool("tactY", invTactY);
  rotationOeil = memoire.getUChar("rotation", rotationOeil) & 3;
  styleCourant = memoire.getUChar("style", 0);
  if (styleCourant >= NB_STYLES_CHOIX || styleLibre(styleCourant)) styleCourant = 0;
  if (memoire.getBytesLength("zero") == sizeof(zeroG)) {
    memoire.getBytes("zero", zeroG, sizeof(zeroG));
    zeroEnregistre = true;
  }
}

// Commande C : la position actuelle devient la position "pupille au centre"
void calibrerZero() {
  memcpy(zeroG, derniereG, sizeof(zeroG));
  memcpy(refG, derniereG, sizeof(refG));
  zeroEnregistre = refInit = true;
  memoire.putBytes("zero", zeroG, sizeof(zeroG));
  Serial.printf("Zero enregistre : gravite x %+.2f y %+.2f z %+.2f (%s)\n", zeroG[0], zeroG[1], zeroG[2],
                fabsf(zeroG[1]) > 0.7f ? "oeil vertical" : (fabsf(zeroG[2]) > 0.7f ? "oeil a plat" : "oeil penche"));
}

void sauverReglages() {
  memoire.putBool("imuX", invImuX);  memoire.putBool("imuY", invImuY);
  memoire.putBool("imuZ", invImuZ);  memoire.putBool("imuXY", echImu);
  memoire.putBool("tactX", invTactX); memoire.putBool("tactY", invTactY);
  memoire.putUChar("rotation", rotationOeil);
  Serial.printf("Rotation de l'image : %d quart(s) de tour\n", rotationOeil);
  Serial.printf("Reglages gardes : accel inverser X %d Y %d Z %d echanger %d, tactile inverser X %d Y %d\n",
                invImuX, invImuY, invImuZ, echImu, invTactX, invTactY);
}

// ---------------------------------------------------------------------
//  Écran
// ---------------------------------------------------------------------
Arduino_DataBus* bus = new Arduino_ESP32QSPI(PIN_LCD_CS, PIN_LCD_SCLK, PIN_LCD_D0, PIN_LCD_D1,
                                             PIN_LCD_D2, PIN_LCD_D3);
Arduino_CO5300* ecran = new Arduino_CO5300(bus, PIN_LCD_RST, 0 /* rotation */, false /* ips */,
                                           ECRAN_TAILLE, ECRAN_TAILLE,
                                           ECRAN_DECALAGE_X, 0, ECRAN_DECALAGE_X, 0);

static const int LIGNES_BANDE = 16;           // pair : le contrôleur veut des fenêtres paires
static const int NB_BANDES = (ECRAN_TAILLE + LIGNES_BANDE - 1) / LIGNES_BANDE;
volatile bool toutRedessiner = true;         // style ou rotation changés : renvoyer toutes les bandes
DessinOeil dessin;
Animateur animateur;

// ---------------------------------------------------------------------
//  État de l'œil
// ---------------------------------------------------------------------
const int COTE = OEIL_DROIT ? 1 : 0;
const bool MENEUR = (SYNCHRO_ENTRE_YEUX && !OEIL_DROIT);

uint8_t humeur = EXPR_NEUTRE;               // humeur demandée
FormeOeil forme;                            // forme affichée (glisse vers la cible)

float regardX = 0, regardY = 0;             // en pixels
float regardCibleX = 0, regardCibleY = 0;
bool regardImpose = false;
uint32_t prochainRegard = 0;
// Regard imposé (ex. : le radar suit une personne) : de temps en temps un petit
// coup d'œil ailleurs, puis il revient sur elle, comme quelqu'un de vivant
float coupOeilX = 0, coupOeilY = 0;
uint32_t finCoupOeil = 0, prochainCoupOeil = 4000;

uint32_t debutClignement = 0;
bool clignementEnCours = false;
bool doubleClignement = false;
uint32_t prochainClignement = 2000;
uint8_t compteurClignements = 0;

bool demo = DEMO_AU_DEMARRAGE;
bool spectacle = false;                      // démo lancée exprès (appli, télécommande, touche d) : change aussi de style
uint32_t prochaineEtapeDemo = 3000;
int etapeDemo = 0;
const uint8_t CYCLE_DEMO[] = { EXPR_NEUTRE, EXPR_CONTENT, EXPR_CURIEUX, EXPR_SURPRIS,
                               EXPR_NEUTRE, EXPR_TRISTE, EXPR_FACHE, EXPR_ENDORMI };
int humeurDemo = 0, animDemo = 1;

uint32_t prochaineAnimSpontanee = 20000;
uint8_t animSeq = 0;                        // compteur des animations lancées (meneur)
uint16_t animDureeDs = 0;
uint8_t animDemandee = ANIM_AUCUNE;         // dernière animation demandée (envoyée à l'œil droit)

uint8_t luminosite = LUMINOSITE_DEPART;

// Synchro reçue de l'œil meneur (œil droit seulement)
uint32_t derniereSynchro = 0;
const uint32_t SYNCHRO_VALIDE_MS = 1500;
uint8_t dernierCompteurMeneur = 0;
uint8_t dernierAnimSeqMeneur = 0;
bool premiereSynchro = true;

uint8_t compteurTapotements = 0;
uint32_t tapotements[8];                    // instants des derniers tapotements
int nbTapotements = 0;

// Capteurs de la carte
Imu imu;
Horloge horloge;
Tactile tactile;
Heure maintenant = {0, 0, 0, 0, 0, 0, false};

// Inclinaison : la pupille roule comme une bille (ressort un peu mou)
float inclCibleX = 0, inclCibleY = 0;       // décalage voulu (pixels)
float inclX = 0, inclY = 0, inclVX = 0, inclVY = 0;
float energieSecousse = 0;
uint32_t finPauseSecousse = 0;
uint32_t debutFaceCachee = 0;
bool faceCachee = false;
bool afficherImu = false;

// Doigt sur l'écran
bool doigtLocal = false;                    // un doigt est posé sur CET œil
float doigtPX = 0, doigtPY = 0;             // où il est (décalage du regard en pixels)
bool doigtDistant = false;                  // l'œil droit nous signale un doigt
float doigtDistantX = 0, doigtDistantY = 0;
uint32_t doigtDistantVu = 0;
uint8_t gesteSeq = 0, dernierGeste = GESTE_AUCUN;

bool nuit = false;

// Jeux tactiles
JeuArbitre arbitre;                         // les règles (l'œil gauche seulement)
JeuEcran jeu;                               // ce que cet œil affiche
bool jeuAffiche = false;                    // le jeu prend tout l'écran à la place de l'œil
uint8_t jeuTouches = 0, jeuTouchesEvt = 0;  // doigts posés, et l'événement affiché à ce moment-là
uint8_t tenuDs = 0;                         // doigt immobile depuis (dixièmes de seconde)
uint8_t tenuDroitDs = 0; uint32_t tenuDroitVu = 0;
int jeuOrdreVu = -1;                        // dernier ordre de l'appli (chacun arrive plusieurs fois)

// ---------------------------------------------------------------------
//  Petits outils
// ---------------------------------------------------------------------
float hasard(float a, float b) { return a + (b - a) * (esp_random() / 4294967295.0f); }
int hasardEntier(int n) { return (int)(esp_random() % (uint32_t)n); }

float approche(float v, float cible, float k) { return v + (cible - v) * k; }

void approcheForme(FormeOeil& a, const FormeOeil& c, float k) {
  float* pa = &a.haut; const float* pc = &c.haut;
  for (int i = 0; i < (int)(sizeof(FormeOeil) / sizeof(float)); i++) pa[i] = approche(pa[i], pc[i], k);
}

// Regard du protocole (-100..100) <-> pixels
const float REGARD_MAX_X = 75, REGARD_MAX_Y = 60;
float versPixelsX(int v) { return constrain(v, -100, 100) * REGARD_MAX_X / 100.0f; }
float versPixelsY(int v) { return constrain(v, -100, 100) * REGARD_MAX_Y / 100.0f; }
int8_t versProtocoleX(float p) { return (int8_t)constrain((int)lroundf(p * 100 / REGARD_MAX_X), -100, 100); }
int8_t versProtocoleY(float p) { return (int8_t)constrain((int)lroundf(p * 100 / REGARD_MAX_Y), -100, 100); }

bool suitLeMeneur() {
  return SYNCHRO_ENTRE_YEUX && OEIL_DROIT && (millis() - derniereSynchro < SYNCHRO_VALIDE_MS);
}

// Cet œil décide-t-il tout seul (meneur, ou œil droit sans meneur) ?
bool decide() { return !suitLeMeneur(); }

void cligner() {
  if (clignementEnCours) return;
  clignementEnCours = true;
  debutClignement = millis();
  compteurClignements++;
}

void changerHumeur(uint8_t e) {
  if (e >= EXPR_NB) return;
  humeur = e;
  Serial.printf("Humeur : %s\n", NOMS_HUMEURS[e]);
}

void envoyerSynchro();

// Style du visage : n (0..NB_STYLES-1), gardé en mémoire ; le meneur le transmet
// memoriser = false : le mode démo essaie les styles sans changer celui gardé en mémoire
void changerStyle(int n, bool memoriser = true) {
  if (n < 0 || n > STYLE_BARATINEUR) n = (n + NB_STYLES_CHOIX) % NB_STYLES_CHOIX;
  if (styleLibre(n)) n = 0;                              // visage retiré : Claudy
  if (n == STYLE_BARATINEUR) memoriser = false;          // de passage : jamais son visage de départ
  if (n == styleCourant) return;
  styleCourant = n;
  if (memoriser) memoire.putUChar("style", styleCourant);
  toutRedessiner = true;
  Serial.printf("Style %d : %s\n", styleCourant, STYLES_VISAGE[styleCourant].nom);
  if (MENEUR) envoyerSynchro();
}
// Suivant ou précédent, parmi ceux qu'on choisit
void styleVoisin(int sens, bool memoriser = true) { changerStyle(styleApres(styleCourant, sens), memoriser); }
// Un ordre de style (télécommande, cerveau) : numéro, ou suivant / précédent
void ordreStyle(uint8_t v) {
  if (v == CLAUDY_STYLE_SUIVANT) styleVoisin(1);
  else if (v == CLAUDY_STYLE_PRECEDENT) styleVoisin(-1);
  else if (v < NB_STYLES) changerStyle(v);
}

// Fin du grand spectacle (démo) : on remet le style gardé en mémoire
void arreterDemo() {
  if (!demo) return;
  demo = false;
  if (spectacle && !suitLeMeneur()) changerStyle(memoire.getUChar("style", 0) % NB_STYLES_CHOIX, false);
  spectacle = false;
}

// Lance une animation. dureeDs : 0 = normale, 0xFFFF = en boucle.
// seq : numéro de l'animation chez le meneur (sert de graine aux variations, la même partout)
void jouerAnimation(uint8_t a, uint16_t dureeDs = 0, int seq = -1) {
  if (a >= ANIM_NB || claudyAnimLibre(a) || jeuAffiche) return;         // un enfant joue : on ne le dérange pas
  uint32_t dureeMs = dureeDs == CLAUDY_ANIM_EN_BOUCLE ? 0xFFFFFFFFu : (uint32_t)dureeDs * 100;
  uint8_t graine = seq >= 0 ? (uint8_t)seq : (uint8_t)(animSeq + 1);
  animateur.lancer(a, millis(), dureeMs, graine);
  Serial.printf("Animation : %s\n", ANIMS[a].nom);
  if (MENEUR) {                       // l'œil droit fait pareil
    animDemandee = a;
    animSeq++;
    animDureeDs = dureeDs;
    envoyerSynchro();
  }
}

// ---------------------------------------------------------------------
//  Choix des animations : spontanées, surprises rares, tapotements
// ---------------------------------------------------------------------
const uint8_t ANIMS_COURANTES[] = { ANIM_CLIN_OEIL, ANIM_ROULE_YEUX, ANIM_REGARD_SUIT, ANIM_LOUCHE,
                                    ANIM_RIRE, ANIM_HOQUET, ANIM_REGARD_SUIT, ANIM_CLIN_OEIL,
                                    ANIM_QUESTION, ANIM_MUSIQUE, ANIM_BALLE, ANIM_LUCIOLE,
                                    ANIM_CHARGEMENT, ANIM_HYPNOSE, ANIM_RADAR, ANIM_LAVE, ANIM_KALEIDO,
                                    ANIM_GALAXIE, ANIM_CIBLE, ANIM_DAMIER, ANIM_FUGUE, ANIM_REBOND,
                                    ANIM_JACKPOT, ANIM_DECOMPTE, ANIM_FILANTES, ANIM_MORSE, ANIM_ZOOM,
                                    ANIM_ECLIPSE, ANIM_TROU_NOIR, ANIM_YIN_YANG, ANIM_AQUARIUM, ANIM_PLUIE,
                                    ANIM_FANTOME, ANIM_PAPILLON, ANIM_TRAIN, ANIM_FUSEE, ANIM_SOUCOUPE, ANIM_POISSONS,
                                    ANIM_SERPENT, ANIM_ABEILLE, ANIM_CANARDS, ANIM_PIZZA, ANIM_ARAIGNEE, ANIM_BATTERIE,
                                    ANIM_FLAMMES, ANIM_HYPERESPACE, ANIM_VIEILLE_TELE, ANIM_FLEUR,
                                    ANIM_DENTIER, ANIM_CHEWING, ANIM_ESSUIE, ANIM_POUSSIN, ANIM_PINGPONG, ANIM_DES };
const uint8_t ANIMS_RARES[] = { ANIM_POMPETTE, ANIM_POMPETTE, ANIM_TOURNIS, ANIM_GLITCH,
                                ANIM_ARC_EN_CIEL, ANIM_ETERNUE, ANIM_EBLOUI, ANIM_AMOUREUX,
                                ANIM_FEU_ARTIFICE, ANIM_BOUDE, ANIM_COMETE, ANIM_BISOU_VOLANT,
                                ANIM_HEURE, ANIM_EXCLAMATION };
const uint8_t ANIMS_HIVER[] = { ANIM_NEIGE, ANIM_BOULE_NEIGE };
const uint8_t ANIMS_TAPOTEMENT[] = { ANIM_SURSAUT, ANIM_SURSAUT, ANIM_RIRE, ANIM_AMOUREUX,
                                     ANIM_CLIN_OEIL, ANIM_EBLOUI, ANIM_HOQUET, ANIM_RIRE,
                                     ANIM_EXCLAMATION, ANIM_QUESTION };
#define CHOISIR(tab) tab[hasardEntier(sizeof(tab))]

int saisonDuJour();
bool anniversaire();

// Jamais deux fois la même de suite : on évite les 12 dernières (et chaque
// lancement tire ses couleurs, sa vitesse et son sens au hasard)
uint8_t recentes[12]; uint8_t nbRecentes = 0;
bool recente(uint8_t a) { for (int i = 0; i < nbRecentes; i++) if (recentes[i] == a) return true; return false; }
void retenir(uint8_t a) {
  if (nbRecentes < 12) recentes[nbRecentes++] = a;
  else { memmove(recentes, recentes + 1, 11); recentes[11] = a; }
}
uint8_t animAuHasardBrut();
uint8_t animAuHasard() {
  uint8_t a = animAuHasardBrut();
  for (int essai = 0; essai < 8 && recente(a); essai++) a = animAuHasardBrut();
  retenir(a);
  return a;
}

uint8_t animAuHasardBrut() {
  if (humeur == EXPR_ENDORMI || (nuit && hasardEntier(3) > 0)) return hasardEntier(2) ? ANIM_BAILLE : ANIM_DODO;
  if (anniversaire() && hasardEntier(2) == 0) {
    static const uint8_t FETE[] = { ANIM_FEU_ARTIFICE, ANIM_ARC_EN_CIEL, ANIM_AMOUREUX, ANIM_EBLOUI };
    return FETE[hasardEntier(4)];
  }
  if (humeur == EXPR_TRISTE && hasardEntier(3) == 0) return ANIM_LARMES;
  if (humeur == EXPR_FACHE && hasardEntier(3) == 0) return ANIM_COLERE;
  int saison = saisonDuJour();
  if (saison == 1 && hasardEntier(5) == 0) return CHOISIR(ANIMS_HIVER);
  if (saison == 3 && hasardEntier(6) == 0) return ANIM_NEIGE;
  if (saison == 2 && hasardEntier(5) == 0) return hasardEntier(3) ? ANIM_HALLOWEEN : (hasardEntier(2) ? ANIM_FANTOME : ANIM_ARAIGNEE);
  if (hasardEntier(100) < CHANCE_SURPRISE_RARE) return CHOISIR(ANIMS_RARES);
  return CHOISIR(ANIMS_COURANTES);
}

// Un tapotement (sur cet œil, ou sur l'autre s'il nous prévient)
void tapotement() {
  uint32_t t = millis();
  if (nbTapotements == 8) { memmove(tapotements, tapotements + 1, 7 * sizeof(uint32_t)); nbTapotements = 7; }
  tapotements[nbTapotements++] = t;
  int recents = 0;
  for (int i = 0; i < nbTapotements; i++) if (t - tapotements[i] < 3000) recents++;
  if (!decide()) return;              // l'œil gauche choisira et nous le dira
  if (recents >= 6)      { jouerAnimation(ANIM_COLERE); nbTapotements = 0; }
  else if (recents == 3) jouerAnimation(ANIM_TOURNIS);
  else if (recents == 1) jouerAnimation(CHOISIR(ANIMS_TAPOTEMENT));
  else if (recents == 2) jouerAnimation(ANIM_RIRE);
  prochaineAnimSpontanee = t + 15000;
}

// Un geste sur l'écran (sur cet œil, ou sur l'œil droit qui nous prévient)
void geste(uint8_t g) {
  static const char* const NOMS[] = { "", "glisse vers le haut", "glisse vers le bas", "glisse a gauche",
                                      "glisse a droite", "appui long", "cercle", "style suivant", "style precedent" };
  if (g == GESTE_AUCUN || g > GESTE_STYLE_PRECEDENT) return;
  Serial.printf("Geste : %s\n", NOMS[g]);
  if (!decide()) return;
  switch (g) {
    case GESTE_GLISSE_HAUT:
      if (animateur.courante() == ANIM_DODO || animateur.courante() == ANIM_BAILLE) jouerAnimation(ANIM_SURSAUT);
      else jouerAnimation(ANIM_ROULE_YEUX);
      break;
    case GESTE_GLISSE_BAS:    jouerAnimation(ANIM_DODO); break;
    case GESTE_GLISSE_GAUCHE:
    case GESTE_GLISSE_DROITE: jouerAnimation(hasardEntier(2) ? ANIM_REGARD_SUIT : ANIM_LOUCHE); break;
    case GESTE_APPUI_LONG:    jouerAnimation(hasardEntier(2) ? ANIM_AMOUREUX : ANIM_BISOU_VOLANT); break;
    case GESTE_CERCLE:        jouerAnimation(ANIM_TOURNIS); break;
    case GESTE_STYLE_SUIVANT:   styleVoisin(1); jouerAnimation(ANIM_SURSAUT); break;
    case GESTE_STYLE_PRECEDENT: styleVoisin(-1); jouerAnimation(ANIM_SURSAUT); break;
  }
  prochaineAnimSpontanee = millis() + 15000;
}

// ---------------------------------------------------------------------
//  ESP-NOW : réception (tâche Wi-Fi -> file -> boucle principale)
// ---------------------------------------------------------------------
struct Recu { uint8_t type; union { ClaudyMessage msg; ClaudyYeuxSync sync; ClaudyAnimationMsg anim; ClaudyHeureMsg heure; ClaudyStyleMsg style;
                                     ClaudyJeuEtat jeu; ClaudyJeuTouche touche; ClaudyJeuOrdre ordre; ClaudyPauseMsg pause; }; };
QueueHandle_t fileRecus;

void surReception(const uint8_t* mac, const uint8_t* donnees, int taille) {
  if (claudyCanalRecu(donnees, taille)) return;   // balise du canal ESP-NOW
  if (claudyMajRecu(donnees, taille)) return;     // ordre « mise à jour par Wi-Fi »
  Recu r;
  if (claudyPauseValide(donnees, taille)) {
    r.type = 9; memcpy(&r.pause, donnees, sizeof(ClaudyPauseMsg));
  } else if (taille == sizeof(ClaudyMessage) && donnees[0] == CLAUDY_MSG_MAGIC) {
    r.type = 1; memcpy(&r.msg, donnees, sizeof(ClaudyMessage));
  } else if (taille == sizeof(ClaudyYeuxSync) && donnees[0] == CLAUDY_SYNC_MAGIC) {
    r.type = 2; memcpy(&r.sync, donnees, sizeof(ClaudyYeuxSync));
  } else if (taille == sizeof(ClaudyAnimationMsg) && donnees[0] == CLAUDY_ANIM_MAGIC) {
    r.type = 3; memcpy(&r.anim, donnees, sizeof(ClaudyAnimationMsg));
  } else if (taille == sizeof(ClaudyHeureMsg) && donnees[0] == CLAUDY_HEURE_MAGIC) {
    r.type = 4; memcpy(&r.heure, donnees, sizeof(ClaudyHeureMsg));
  } else if (taille == sizeof(ClaudyStyleMsg) && donnees[0] == CLAUDY_STYLE_MAGIC) {
    r.type = 5; memcpy(&r.style, donnees, sizeof(ClaudyStyleMsg));
  } else if (taille >= 3 && donnees[0] == CLAUDY_JEU_MAGIC && donnees[1] == CLAUDY_JEU_VERSION) {
    if (donnees[2] == JEU_MSG_ETAT && taille == sizeof(ClaudyJeuEtat) && OEIL_DROIT) { r.type = 6; memcpy(&r.jeu, donnees, taille); }
    else if (donnees[2] == JEU_MSG_TOUCHE && taille == sizeof(ClaudyJeuTouche) && MENEUR) { r.type = 7; memcpy(&r.touche, donnees, taille); }
    else if (donnees[2] == JEU_MSG_ORDRE && taille == sizeof(ClaudyJeuOrdre) && MENEUR) { r.type = 8; memcpy(&r.ordre, donnees, taille); }
    else return;
  } else return;
  xQueueSend(fileRecus, &r, 0);
}

void appliquerMessage(const ClaudyMessage& m) {
  if (m.version != CLAUDY_MSG_VERSION) return;
  if (m.cible != CIBLE_TOUS && m.cible != CIBLE_YEUX) return;
  if (m.expression != EXPR_INCHANGEE && m.expression < EXPR_NB) {
    arreterDemo();                       // le cerveau a pris la main
    changerHumeur(m.expression);
  }
  switch (m.action) {
    case ACTION_CLIGNER:  cligner(); break;
    case ACTION_DEMO_ON:  demo = true; spectacle = true; prochaineEtapeDemo = millis(); break;
    case ACTION_DEMO_OFF: arreterDemo(); break;
    default: break;
  }
  if (m.luminosite) { luminosite = m.luminosite; ecran->setBrightness(luminosite); }
  regardImpose = m.regardImpose;
  if (regardImpose) {
    regardCibleX = versPixelsX(m.regardX);
    regardCibleY = versPixelsY(m.regardY);
  }
}

void appliquerAnimationRecue(const ClaudyAnimationMsg& m) {
  if (m.version != CLAUDY_ANIM_VERSION) return;
  if (m.cible != CIBLE_TOUS && m.cible != CIBLE_YEUX) return;
  arreterDemo();
  if (suitLeMeneur()) return;           // l'œil gauche nous la transmettra, en même temps que lui
  if (m.animation == ANIM_AUCUNE) {
    animateur.arreter(millis());
    if (MENEUR) { animDemandee = ANIM_AUCUNE; animSeq++; animDureeDs = 0; envoyerSynchro(); }
  } else jouerAnimation(m.animation, m.dureeDs);
}

void appliquerSynchro(const ClaudyYeuxSync& s) {
  if (!SYNCHRO_ENTRE_YEUX || s.version != CLAUDY_SYNC_VERSION) return;
  if (!OEIL_DROIT) {
    // Œil gauche : il écoute seulement les tapotements de l'œil droit
    static uint8_t dernierTapDroit = 0, dernierGesteDroit = 0;
    static bool premier = true;
    if (s.source == 1) {
      if (!premier && s.tapotements != dernierTapDroit) tapotement();
      if (!premier && s.gesteSeq != dernierGesteDroit) geste(s.geste);
      dernierTapDroit = s.tapotements;
      dernierGesteDroit = s.gesteSeq;
      premier = false;
      doigtDistant = s.doigt;
      doigtDistantX = versPixelsX(s.doigtX);
      doigtDistantY = versPixelsY(s.doigtY);
      doigtDistantVu = millis();
    } else if (s.source == 2) {
      // La bouche : on la chatouille, tout le visage réagit
      static uint8_t dernierTapBouche = 0, dernierGesteBouche = 0;
      static bool premierBouche = true;
      if (!premierBouche && s.tapotements != dernierTapBouche) tapotement();
      if (!premierBouche && s.gesteSeq != dernierGesteBouche) geste(s.geste);
      dernierTapBouche = s.tapotements;
      dernierGesteBouche = s.gesteSeq;
      premierBouche = false;
    }
    return;
  }
  if (s.source != 0) return;
  derniereSynchro = millis();
  inclCibleX = s.inclX;
  inclCibleY = s.inclY;
  if (s.style < NB_STYLES && s.style != styleCourant) changerStyle(s.style, false);
  if (s.expression < EXPR_NB && s.expression != humeur) changerHumeur(s.expression);
  // (même avec un regard imposé : l'œil gauche a reçu le même et y ajoute ses coups d'œil)
  regardCibleX = versPixelsX(s.regardX);
  regardCibleY = versPixelsY(s.regardY);
  coupOeilX = coupOeilY = 0;
  if (!premiereSynchro) {
    if (s.animSeq != dernierAnimSeqMeneur) {
      if (s.animation == ANIM_AUCUNE) animateur.arreter(millis());
      else jouerAnimation(s.animation, s.animDureeDs, s.animSeq);
    }
    if (s.clignements != dernierCompteurMeneur) cligner();
  }
  dernierAnimSeqMeneur = s.animSeq;
  dernierCompteurMeneur = s.clignements;
  premiereSynchro = false;
}

void envoyerSynchro() {
  ClaudyYeuxSync s;
  s.magic = CLAUDY_SYNC_MAGIC;
  s.version = CLAUDY_SYNC_VERSION;
  s.expression = humeur;
  s.regardX = versProtocoleX(regardCibleX + coupOeilX);
  s.regardY = versProtocoleY(regardCibleY + coupOeilY);
  s.clignements = compteurClignements;
  s.source = OEIL_DROIT ? 1 : 0;
  s.tapotements = compteurTapotements;
  s.animation = animDemandee;
  s.animSeq = animSeq;
  s.animDureeDs = animDureeDs;
  s.inclX = (int8_t)constrain((int)lroundf(inclCibleX), -127, 127);
  s.inclY = (int8_t)constrain((int)lroundf(inclCibleY), -127, 127);
  s.doigt = doigtLocal;
  s.doigtX = versProtocoleX(doigtPX);
  s.doigtY = versProtocoleY(doigtPY);
  s.gesteSeq = gesteSeq;
  s.geste = dernierGeste;
  s.style = styleCourant;
  esp_now_send(CLAUDY_DIFFUSION, (const uint8_t*)&s, sizeof(s));
}

// ---------------------------------------------------------------------
//  Capteurs : démarrage
// ---------------------------------------------------------------------
void capteursDemarrer() {
  Wire.begin(PIN_TP_SDA, PIN_TP_SCL, 400000);
#if TACTILE_ACTIF
  Serial.println(tactile.demarrer() ? "Tactile OK" : "Tactile absent (on continue sans)");
#endif
#if IMU_ACTIF
  Serial.println(imu.demarrer() ? "Accelerometre/gyroscope QMI8658 OK" : "QMI8658 absent (on continue sans)");
#endif
  horloge.demarrer();
  maintenant = horloge.lire();
  if (maintenant.valide) Serial.printf("Horloge : %02d/%02d/%04d %02d:%02d\n", maintenant.jour, maintenant.mois,
                                       maintenant.annee, maintenant.heure, maintenant.minute);
  else Serial.println("Horloge pas a l'heure (tape T2026-12-24 18:30 pour la regler)");
}

// ---------------------------------------------------------------------
//  Tactile : tapotement, doigt suivi du regard, glissés, appui long, cercle
// ---------------------------------------------------------------------
void signalerGeste(uint8_t g) {
  gesteSeq++;
  dernierGeste = g;
  if (SYNCHRO_ENTRE_YEUX && OEIL_DROIT) { envoyerSynchro(); envoyerSynchro(); }
  geste(g);
}

// Écran -> image : l'image est tournée de rotationOeil quarts de tour (sens horaire)
void ecranVersImage(float& x, float& y) {
  const float M = ECRAN_TAILLE - 1;
  float a = x, b = y;
  switch (rotationOeil) {
    case 1: x = b;     y = M - a; break;
    case 2: x = M - a; y = M - b; break;
    case 3: x = M - b; y = a;     break;
    default: break;
  }
}
void vecteurVersImage(float& x, float& y) {
  float a = x, b = y;
  switch (rotationOeil) {
    case 1: x = b;  y = -a; break;
    case 2: x = -a; y = -b; break;
    case 3: x = -b; y = a;  break;
    default: break;
  }
}

// ---------------------------------------------------------------------
//  Jeux tactiles
// ---------------------------------------------------------------------
void jeuEnvoyer() { esp_now_send(CLAUDY_DIFFUSION, (const uint8_t*)&arbitre.e, sizeof arbitre.e); }
void jeuEnvoyerTouche() {                     // œil droit -> œil gauche
  ClaudyJeuTouche m = { CLAUDY_JEU_MAGIC, CLAUDY_JEU_VERSION, JEU_MSG_TOUCHE, ECR_OEIL_DROIT, jeu.e.partie, jeuTouchesEvt, jeuTouches, tenuDs, jeu.points };
  esp_now_send(CLAUDY_DIFFUSION, (const uint8_t*)&m, sizeof m);
}

void jeuToucheRecue(const ClaudyJeuTouche& m, uint32_t t) {
  if (m.source != ECR_OEIL_DROIT && m.source != ECR_BOUCHE) return;
  static uint8_t dernier[ECR_NB]; static uint32_t vu[ECR_NB];
  bool suivi = vu[m.source] && t - vu[m.source] < 3000;       // une carte qui vient d'arriver : son compteur n'est pas un appui
  vu[m.source] = t | 1;
  arbitre.present(m.source, t);
  if (suivi && m.touches != dernier[m.source]) arbitre.toucher(m.source, m.evtSeq, t);
  dernier[m.source] = m.touches;
  arbitre.totalBulles(m.source, m.partie, m.points, t);
  if (m.source == ECR_OEIL_DROIT) { tenuDroitDs = m.tenuDs; tenuDroitVu = t; }
}

void jeuOrdreRecu(const ClaudyJeuOrdre& m, uint32_t t) {
  if (m.numero == jeuOrdreVu) return;
  jeuOrdreVu = m.numero;
  if (m.jeu == JEU_AUCUN) arbitre.fermer(t);
  else if (m.jeu == JEU_MENU) arbitre.ouvrirMenu(t);
  else arbitre.lancer(m.jeu, t);
}

// Doigt pendant un jeu : il compte dès qu'il se pose (pas quand il se lève), c'est plus vif
void jeuDoigt(bool pose, bool avant, float x, float y, uint32_t t) {
  if (pose && !avant) {
    jeu.poser(x, y, t);
    jeuTouches++; jeuTouchesEvt = jeu.e.evtSeq;
    if (MENEUR) arbitre.toucher(ECR_OEIL_GAUCHE, jeu.e.evtSeq, t);
    else { jeuEnvoyerTouche(); jeuEnvoyerTouche(); }
  } else if (pose) jeu.glisser(x, y);
  else if (avant) jeu.lever();
}

void jeuBoucle(uint32_t t) {
  static uint32_t envoi = 0; static uint8_t adieux = 0;
  if (MENEUR) {
    if (jeuAffiche) arbitre.totalBulles(ECR_OEIL_GAUCHE, jeu.e.partie, jeu.points, t);
    if (!doigtLocal && !tactile.pose) tenuDs = 0;
    arbitre.doigtsTenus(tenuDs, t - tenuDroitVu < 400 ? tenuDroitDs : 0, t);
    arbitre.tic(t);
    if (arbitre.ouvert()) adieux = 12;                         // en fermant : l'état « fermé » part 12 fois
    if (adieux && (arbitre.envoyer || t - envoi >= 50)) {
      arbitre.envoyer = false; envoi = t;
      if (!arbitre.ouvert()) adieux--;
      jeuEnvoyer();
    }
    jeu.recevoir(arbitre.e, t);
    if (arbitre.recordChange) {
      arbitre.recordChange = false;
      for (int k = 1; k < JEU_NB; k++) { char cle[8]; snprintf(cle, sizeof cle, "jeu%d", k); if (memoire.getUShort(cle, 0) != arbitre.records[k]) memoire.putUShort(cle, arbitre.records[k]); }
    }
  } else if (OEIL_DROIT && (jeuAffiche || tenuDs) && t - envoi >= 100) { envoi = t; jeuEnvoyerTouche(); }

  bool ouvert = jeu.ouvert(t);
  if (ouvert == jeuAffiche) return;
  if (ouvert) {
    arreterDemo();
    animateur.arreter(t);
    if (MENEUR) { animDemandee = ANIM_AUCUNE; animSeq++; animDureeDs = 0; envoyerSynchro(); }
    doigtLocal = false;
  }
  jeuAffiche = ouvert;
  toutRedessiner = true;
  prochaineAnimSpontanee = t + 8000; prochaineEtapeDemo = t + 3000;
  Serial.printf("Jeu %s\n", ouvert ? "ouvert" : "ferme");
}

void gererTactile(uint32_t t) {
  static bool avant = false;
  static uint32_t debut = 0;
  static float x0 = 0, y0 = 0, xp = 0, yp = 0, chemin = 0, tour = 0, anglePrec = 0;
  static bool appuiLongFait = false, cercleFait = false;
  static uint32_t dernierEnvoi = 0;
  if (!tactile.lire()) { tenuDs = 0; return; }
  float x = tactile.x, y = tactile.y;
  if (invTactX) x = ECRAN_TAILLE - 1 - x;
  if (invTactY) y = ECRAN_TAILLE - 1 - y;
  ecranVersImage(x, y);
  const float C = ECRAN_TAILLE / 2.0f;

  // Doigt immobile : posé sur les deux yeux à la fois, il ouvre les jeux
  static float tenuX = 0, tenuY = 0; static uint32_t tenuMs = 0;
  if (tactile.pose && (!avant || hypotf(x - tenuX, y - tenuY) > 45)) { tenuX = x; tenuY = y; tenuMs = t; }
  tenuDs = tactile.pose ? (uint8_t)min((t - tenuMs) / 100 + 1, (uint32_t)250) : 0;
  static bool pendantJeu = false;             // ce doigt s'est posé pendant un jeu : pas de geste ni de tapotement après
  if (jeuAffiche || pendantJeu) {
    if (jeuAffiche) jeuDoigt(tactile.pose, avant && pendantJeu, x, y, t);
    pendantJeu = tactile.pose;
    avant = tactile.pose;
    return;
  }

  if (tactile.pose && !avant) {               // le doigt arrive
    debut = t; x0 = xp = x; y0 = yp = y; chemin = 0; tour = 0;
    anglePrec = atan2f(y - C, x - C);
    appuiLongFait = cercleFait = false;
  }
  if (tactile.pose) {
    chemin += hypotf(x - xp, y - yp);
    float a = atan2f(y - C, x - C), da = a - anglePrec;
    if (da > PI) da -= 2 * PI;
    if (da < -PI) da += 2 * PI;
    if (hypotf(x - C, y - C) > 60) tour += da;
    anglePrec = a; xp = x; yp = y;
    float bouge = hypotf(x - x0, y - y0);
    // Le regard suit le doigt dès qu'il bouge ou reste posé un instant
    doigtLocal = (bouge > 25 || t - debut > 350);
    doigtPX = constrain((x - C) * 0.4f, -REGARD_MAX_X, REGARD_MAX_X);
    doigtPY = constrain((y - C) * 0.4f, -REGARD_MAX_Y, REGARD_MAX_Y);
    if (!appuiLongFait && t - debut > 1500 && chemin < 40) { appuiLongFait = true; signalerGeste(GESTE_APPUI_LONG); }
    if (!cercleFait && fabsf(tour) > 5.3f) { cercleFait = true; signalerGeste(GESTE_CERCLE); }
    if (SYNCHRO_ENTRE_YEUX && OEIL_DROIT && doigtLocal && t - dernierEnvoi > 50) { envoyerSynchro(); dernierEnvoi = t; }
  }
  if (!tactile.pose && avant) {               // le doigt s'en va
    uint32_t duree = t - debut;
    float dx = xp - x0, dy = yp - y0;
    if (duree < 350 && chemin < 30) {
      Serial.println("Tapotement !");
      compteurTapotements++;
      if (SYNCHRO_ENTRE_YEUX && OEIL_DROIT) { envoyerSynchro(); envoyerSynchro(); }
      tapotement();
    } else if (duree < 800 && hypotf(dx, dy) > 110 && !cercleFait) {
      if (fabsf(dy) > fabsf(dx)) signalerGeste(dy < 0 ? GESTE_GLISSE_HAUT : GESTE_GLISSE_BAS);
      else signalerGeste(dx < 0 ? GESTE_GLISSE_GAUCHE : GESTE_GLISSE_DROITE);
    }
    doigtLocal = false;
    if (SYNCHRO_ENTRE_YEUX && OEIL_DROIT) envoyerSynchro();
  }
  avant = tactile.pose;
}

// ---------------------------------------------------------------------
//  Accéléromètre / gyroscope : bille, secousse, face cachée
// ---------------------------------------------------------------------
void gererImu(uint32_t t, float dt) {
  if (!imu.lire()) return;
  float sx = -imu.ax, sy = imu.ay, sz = imu.az;
  if (echImu) { float k = sx; sx = sy; sy = k; }
  if (invImuX) sx = -sx;
  if (invImuY) sy = -sy;
  if (invImuZ) sz = -sz;
  vecteurVersImage(sx, sy);
  if (afficherImu) {
    static uint32_t prochain = 0;
    if (t > prochain) {
      prochain = t + 250;
      Serial.printf("accel x %+.2f y %+.2f z %+.2f g   gyro %+5.0f %+5.0f %+5.0f deg/s   bille %+4.0f %+4.0f\n",
                    sx, sy, sz, imu.gx, imu.gy, imu.gz, inclCibleX, inclCibleY);
    }
  }
  // Vecteur gravité dans le repère de l'écran (z vers celui qui regarde)
  float G[3] = { sx, sy, -sz };
  float n = sqrtf(G[0] * G[0] + G[1] * G[1] + G[2] * G[2]);
  if (n < 0.3f) return;                       // en chute libre ou mesure folle
  for (int i = 0; i < 3; i++) G[i] /= n;
  memcpy(derniereG, G, sizeof(G));
  if (!refInit) {
    // Au démarrage : le zéro enregistré, sinon la position du moment
    memcpy(refG, zeroEnregistre ? zeroG : G, sizeof(refG));
    refInit = true;
  }
  if (suitLeMeneur()) return;                 // l'œil gauche décide pour les deux

  // Le repos suit lentement : en gardant la tête penchée, la pupille revient au centre
  float k = dt / IMU_RETOUR_S;
  float nr = 0;
  for (int i = 0; i < 3; i++) { refG[i] += (G[i] - refG[i]) * k; nr += refG[i] * refG[i]; }
  nr = sqrtf(nr);
  for (int i = 0; i < 3; i++) refG[i] /= nr;

  // Deux directions dans le plan perpendiculaire à la gravité de repos :
  //  ex = "vers la droite de l'écran", et = "vers le bas" (à plat) ou "vers l'avant" (vertical)
  float ex[3] = { 1 - refG[0] * refG[0], -refG[0] * refG[1], -refG[0] * refG[2] };
  float ne = sqrtf(ex[0] * ex[0] + ex[1] * ex[1] + ex[2] * ex[2]);
  if (ne < 0.2f) return;                      // écran posé sur la tranche : cas tordu, on ne bouge pas
  for (int i = 0; i < 3; i++) ex[i] /= ne;
  float et[3] = { ex[1] * refG[2] - ex[2] * refG[1], ex[2] * refG[0] - ex[0] * refG[2],
                  ex[0] * refG[1] - ex[1] * refG[0] };
  float d[3] = { G[0] - refG[0], G[1] - refG[1], G[2] - refG[2] };
  // Tête penchée sur le côté -> la pupille roule vers le côté bas ;
  // tête qui bascule vers l'avant -> la pupille descend
  float cx = (d[0] * ex[0] + d[1] * ex[1] + d[2] * ex[2]) * IMU_SENSIBILITE;
  float cy = (d[0] * et[0] + d[1] * et[1] + d[2] * et[2]) * IMU_SENSIBILITE;
  float dist = hypotf(cx, cy);
  if (dist > 85) { cx *= 85 / dist; cy *= 85 / dist; }
  inclCibleX = cx; inclCibleY = cy;

  // Secousse : grosse rotation pendant un moment -> tournis
  float rot = sqrtf(imu.gx * imu.gx + imu.gy * imu.gy + imu.gz * imu.gz);
  if (rot > IMU_SECOUSSE_DPS) energieSecousse += dt * 2.5f;
  energieSecousse -= dt * 1.2f;
  if (energieSecousse < 0) energieSecousse = 0;
  if (energieSecousse > 1 && t > finPauseSecousse) {
    energieSecousse = 0;
    finPauseSecousse = t + 6000;
    jouerAnimation(ANIM_TOURNIS);
  }

  // Écran contre la table pendant 1,5 s -> il dort ; on le retourne -> il se réveille en sursaut
  if (sz < -0.75f) {
    if (!debutFaceCachee) debutFaceCachee = t;
    if (!faceCachee && t - debutFaceCachee > 1500) {
      faceCachee = true;
      jouerAnimation(ANIM_DODO, CLAUDY_ANIM_EN_BOUCLE);
    }
  } else {
    debutFaceCachee = 0;
    if (faceCachee && sz > 0.3f) { faceCachee = false; jouerAnimation(ANIM_SURSAUT); }
  }
}

void bougerBille(float dt) {
  // Ressort amorti : la pupille dépasse un peu et oscille, comme une bille
  float ax = (inclCibleX - inclX) * 80 - inclVX * 9;
  float ay = (inclCibleY - inclY) * 80 - inclVY * 9;
  inclVX += ax * dt; inclVY += ay * dt;
  inclX += inclVX * dt; inclY += inclVY * dt;
}

// ---------------------------------------------------------------------
//  Horloge : saisons, nouvel an, anniversaire, nuit
// ---------------------------------------------------------------------
int saisonDuJour() {
  if (!maintenant.valide) return ANIMS_SAISON;
  int m = maintenant.mois, j = maintenant.jour;
  if (m == 12 || (m == 1 && j <= 15)) return 1;          // hiver
  if (m == 2) return 3;                                   // neige seulement
  if ((m == 10 && j >= 20) || (m == 11 && j == 1)) return 2;   // Halloween
  return 0;
}

bool anniversaire() {
  return maintenant.valide && maintenant.mois == ANNIVERSAIRE_MOIS && maintenant.jour == ANNIVERSAIRE_JOUR;
}

void gererHorloge(uint32_t t) {
  static uint32_t prochaine = 0;
  if (t < prochaine) return;
  prochaine = t + 1000;
  maintenant = horloge.lire();
  animateur.heure = maintenant.valide ? maintenant.heure : -1;
  animateur.minute = maintenant.valide ? maintenant.minute : -1;
  if (!maintenant.valide) return;
  // Nouvel an : feu d'artifice pendant une minute à minuit pile
  static bool nouvelAnFait = false;
  if (maintenant.mois == 1 && maintenant.jour == 1 && maintenant.heure == 0 && maintenant.minute < 2) {
    if (!nouvelAnFait && decide()) { nouvelAnFait = true; jouerAnimation(ANIM_FEU_ARTIFICE, 600); }
  } else nouvelAnFait = false;
  // Nuit : lumière douce et envie de dormir
  bool n = (maintenant.heure >= HEURE_COUCHER || maintenant.heure < HEURE_LEVER);
  if (n != nuit) {
    nuit = n;
    ecran->setBrightness(nuit ? luminosite * POURCENT_LUMIERE_NUIT / 100 : luminosite);
    Serial.println(nuit ? "Mode nuit" : "Mode jour");
  }
}

// ---------------------------------------------------------------------
//  Commandes au clavier (moniteur série) pour tester sans le cerveau
// ---------------------------------------------------------------------
void listerAnimations() {
  Serial.println("Animations (a<numero>) :");
  for (int i = 1; i < ANIM_NB; i++) Serial.printf("  a%-2d %s\n", i, ANIMS[i].nom);
}

void lireClavier() {
  while (Serial.available()) {
    char c = Serial.read();
    switch (c) {
      case 'n': arreterDemo(); changerHumeur(EXPR_NEUTRE);  break;
      case 'c': arreterDemo(); changerHumeur(EXPR_CONTENT); break;
      case 't': arreterDemo(); changerHumeur(EXPR_TRISTE);  break;
      case 'f': arreterDemo(); changerHumeur(EXPR_FACHE);   break;
      case 's': arreterDemo(); changerHumeur(EXPR_SURPRIS); break;
      case 'e': arreterDemo(); changerHumeur(EXPR_ENDORMI); break;
      case 'q': arreterDemo(); changerHumeur(EXPR_CURIEUX); break;
      case 'a': { arreterDemo(); int n = Serial.parseInt();
                  if (n > 0 && n < ANIM_NB) jouerAnimation((uint8_t)n); else listerAnimations(); break; }
      case 'r': arreterDemo(); jouerAnimation(animAuHasard()); break;
      case 'x': animateur.arreter(millis()); if (MENEUR) { animDemandee = ANIM_AUCUNE; animSeq++; animDureeDs = 0; envoyerSynchro(); } break;
      case 'b': cligner(); break;
      case 'm': afficherImu = !afficherImu; break;
      case 'C': calibrerZero(); break;
      case 'X': invImuX = !invImuX; refInit = false; sauverReglages(); break;
      case 'Y': invImuY = !invImuY; refInit = false; sauverReglages(); break;
      case 'Z': invImuZ = !invImuZ; sauverReglages(); break;
      case 'S': echImu = !echImu; refInit = false; sauverReglages(); break;
      case 'O': rotationOeil = (rotationOeil + 1) & 3; toutRedessiner = true;
                ecran->fillScreen(0x0000); sauverReglages(); break;
      case 'w': if (suitLeMeneur()) signalerGeste(GESTE_STYLE_SUIVANT); else styleVoisin(1); break;
      case 'W': if (suitLeMeneur()) signalerGeste(GESTE_STYLE_PRECEDENT); else styleVoisin(-1); break;
      case 'v': { int n = Serial.parseInt(); if (!suitLeMeneur()) changerStyle(n); break; }
      case 'U': invTactX = !invTactX; sauverReglages(); break;
      case 'V': invTactY = !invTactY; sauverReglages(); break;
      case 'T': {                                       // T2026-12-24 18:30
        String l = Serial.readStringUntil('\n');
        int a, mo, j, h, mi;
        if (sscanf(l.c_str(), "%d-%d-%d %d:%d", &a, &mo, &j, &h, &mi) == 5 && horloge.regler(a, mo, j, h, mi, 0)) {
          maintenant = horloge.lire();
          Serial.printf("Horloge reglee : %02d/%02d/%04d %02d:%02d\n", j, mo, a, h, mi);
        } else Serial.println("Format : T2026-12-24 18:30");
        break;
      }
      case 'd': if (demo) arreterDemo(); else { demo = true; spectacle = true; prochaineEtapeDemo = millis(); }
                Serial.println(demo ? "Demo ON" : "Demo OFF"); break;
      case 'g': regardImpose = true; regardCibleX = -REGARD_MAX_X; regardCibleY = 0; break;
      case 'h': regardImpose = true; regardCibleX =  REGARD_MAX_X; regardCibleY = 0; break;
      case 'i': regardImpose = true; regardCibleX = 0; regardCibleY = -REGARD_MAX_Y; break;
      case 'k': regardImpose = true; regardCibleX = 0; regardCibleY =  REGARD_MAX_Y; break;
      case 'l': regardImpose = false; break;
      case '+': luminosite = min(255, luminosite + 25); ecran->setBrightness(luminosite); break;
      case '-': luminosite = max(10, luminosite - 25); ecran->setBrightness(luminosite); break;
      case '?':
        Serial.printf("Oeil %s, humeur %s, animation %s, demo %d, regard %s, suit le meneur %d, tactile %d, lum %d\n",
                      OEIL_DROIT ? "DROIT" : "GAUCHE", NOMS_HUMEURS[humeur], ANIMS[animateur.courante()].nom,
                      demo, regardImpose ? "impose" : "libre", suitLeMeneur(), tactile.ok, luminosite);
        if (maintenant.valide) Serial.printf("Heure %02d/%02d/%04d %02d:%02d, saison %d, nuit %d\n", maintenant.jour,
                                             maintenant.mois, maintenant.annee, maintenant.heure, maintenant.minute,
                                             saisonDuJour(), nuit);
        else Serial.println("Horloge pas a l'heure");
        Serial.printf("Capteur QMI8658 %d, batterie %.2f V (si une batterie est branchee)\n", imu.ok,
                      analogReadMilliVolts(PIN_BATTERIE) * 3 / 1000.0f);
        claudyCanalEtat();
        listerAnimations();
        Serial.printf("Style %d : %s. Styles (v<numero>, w suivant, W precedent) :\n", styleCourant, STYLES_VISAGE[styleCourant].nom);
        for (int i = 0; i < NB_STYLES; i++) Serial.printf("  v%-2d %s\n", i, STYLES_VISAGE[i].nom);
        break;
      default: break;
    }
  }
}

// ---------------------------------------------------------------------
//  Vie autonome : regards, clignements, démo, animations spontanées
// ---------------------------------------------------------------------
void vieAutonome(uint32_t t) {
  bool suiveur = suitLeMeneur();

  // Démo, le « grand spectacle » : une humeur, puis une animation, et ainsi de suite ;
  // toutes les animations y passent, et le visage change de style toutes les 2 animations
  if (demo && !suiveur && (int32_t)(t - prochaineEtapeDemo) >= 0) {
    if (spectacle && etapeDemo % 4 == 0 && etapeDemo > 0) styleVoisin(1, false);
    if (etapeDemo % 2 == 0) {
      changerHumeur(CYCLE_DEMO[humeurDemo]);
      humeurDemo = (humeurDemo + 1) % (int)sizeof(CYCLE_DEMO);
      cligner();
      prochaineEtapeDemo = t + DUREE_HUMEUR_DEMO;
    } else {
      jouerAnimation(animDemo);
      prochaineEtapeDemo = t + ANIMS[animDemo].dureeMs + 1200;
      do animDemo = animDemo + 1 >= ANIM_NB ? 1 : animDemo + 1; while (claudyAnimLibre(animDemo));
    }
    etapeDemo++;
  }

  // Animations spontanées (hors démo) : de temps en temps, parfois une surprise rare
  if (!demo && !suiveur && !animateur.active() && (int32_t)(t - prochaineAnimSpontanee) >= 0) {
    jouerAnimation(animAuHasard());
    prochaineAnimSpontanee = t + (uint32_t)hasard(ANIM_SPONTANEE_MIN_S * 1000.0f, ANIM_SPONTANEE_MAX_S * 1000.0f);
  }

  // Regard libre : petits coups d'œil à des endroits au hasard
  if (!regardImpose && !suiveur && (int32_t)(t - prochainRegard) >= 0) {
    float ancienX = regardCibleX, ancienY = regardCibleY;
    if (hasard(0, 1) < 0.4f) {                 // revenir vers le centre
      regardCibleX = hasard(-12, 12);
      regardCibleY = hasard(-8, 8);
    } else {
      float a = hasard(0, 6.2832f), d = hasard(0.35f, 1.0f);
      regardCibleX = cosf(a) * d * REGARD_MAX_X;
      regardCibleY = sinf(a) * d * REGARD_MAX_Y * 0.8f;
    }
    float saut = hypotf(regardCibleX - ancienX, regardCibleY - ancienY);
    if (saut > 60 && hasard(0, 1) < 0.3f && !animateur.bloqueClignements()) cligner();
    bool lent = (humeur == EXPR_ENDORMI);
    prochainRegard = t + (uint32_t)hasard(lent ? 2500 : 700, lent ? 6000 : 3500);
  }

  // Regard imposé : petits coups d'œil ailleurs de temps en temps
  if (regardImpose && !suiveur) {
    if (finCoupOeil && (int32_t)(t - finCoupOeil) >= 0) { coupOeilX = coupOeilY = 0; finCoupOeil = 0; }
    if (!finCoupOeil && (int32_t)(t - prochainCoupOeil) >= 0) {
      float a = hasard(0, 6.2832f);
      coupOeilX = cosf(a) * hasard(25, 55); coupOeilY = sinf(a) * hasard(15, 35);
      finCoupOeil = t + (uint32_t)hasard(300, 900);
      prochainCoupOeil = t + (uint32_t)hasard(3000, 8000);
      if (hasard(0, 1) < 0.35f && !animateur.bloqueClignements()) cligner();
    }
  } else if (!suiveur) { coupOeilX = coupOeilY = 0; finCoupOeil = 0; }

  // Clignements spontanés
  if (!suiveur && (int32_t)(t - prochainClignement) >= 0) {
    if (!animateur.bloqueClignements()) cligner();
    doubleClignement = hasard(0, 1) < 0.18f;
    bool lent = (humeur == EXPR_ENDORMI);
    prochainClignement = t + (uint32_t)hasard(lent ? 1500 : 2200, lent ? 3500 : 6500);
  }
}

// Fermeture des paupières selon le temps écoulé depuis le début du clignement
float fermetureClignement(uint32_t t) {
  if (!clignementEnCours) return 0;
  bool lent = (humeur == EXPR_ENDORMI);
  float ferme = lent ? 160 : 75, tenu = lent ? 120 : 40, ouvre = lent ? 260 : 120;
  float dt = t - debutClignement;
  if (dt < ferme) return dt / ferme;
  if (dt < ferme + tenu) return 1;
  if (dt < ferme + tenu + ouvre) return 1 - (dt - ferme - tenu) / ouvre;
  clignementEnCours = false;
  if (doubleClignement) { doubleClignement = false; cligner(); }
  return 0;
}

// ---------------------------------------------------------------------
//  Affichage d'une image
// ---------------------------------------------------------------------
// Sans trame (20 déc. soir) : l'écran n'a pas de signal de synchro, donc s'il
// se rafraîchit pendant qu'on lui envoie l'image, on voit une « trame » qui
// glisse. On réduit au maximum ce moment :
//  1) les 2 cœurs dessinent TOUTE l'image d'abord
//     dans une image complète en PSRAM, sans rien envoyer ;
//  2) puis on l'envoie d'un coup, ligne d'écran par ligne d'écran (dans le
//     sens où l'écran se rafraîchit), seulement le rectangle allumé (+ celui
//     de l'image d'avant pour l'effacer). Le cœur 0 prépare la bande d'écran
//     suivante pendant que le cœur 1 envoie celle-ci.
// Les lignes de l'image font 480 points au lieu de 466, et l'image commence au bon endroit pour que
// chaque colonne d'une bande (16 points) tombe pile dans une ligne de cache de la PSRAM (32 octets) :
// moitié moins d'allers-retours avec cette mémoire, qui est lente.
static const int PAS_IMAGE = 480;
static const size_t TAILLE_IMAGE = (size_t)PAS_IMAGE * (ECRAN_TAILLE + 1) * 2;
uint16_t* memoireImage = nullptr;
uint16_t* image = nullptr;                   // image complète, déjà tournée comme l'écran (octets de l'écran)
uint16_t* tamponDessin[2] = {nullptr, nullptr};
SET_LOOP_TASK_STACK_SIZE(12 * 1024);
struct Fenetre { int16_t x, y, w, h; };
Fenetre fenetres[2];
SemaphoreHandle_t semGo, semFini, semPret, semLibre;
volatile uint8_t phase = 0;                  // 0 = dessiner, 1 = préparer l'envoi
uint8_t rotationDessin = 0;
// Rectangle allumé (repère du dessin) de chaque moitié, et de l'image d'avant
struct Boite { int16_t x0, y0, x1, y1; };
Boite boiteCoeur[2];
Boite ancienneBoite = {0, 0, -1, -1};
Boite envoiEcran;                            // rectangle à envoyer, repère de l'écran
int nbBandesEnvoi = 0;
int16_t bandeX0[NB_BANDES], bandeX1[NB_BANDES];   // partie allumée de chaque bande dans l'image (X1 < X0 : noire)
int prochaineBande = 0;                      // les 2 cœurs se servent à tour de rôle

static inline uint16_t versEcran(uint16_t k) { return (uint16_t)((k << 8) | (k >> 8)); }
static inline uint32_t versEcran2(uint32_t k) { return ((k & 0x00FF00FF) << 8) | ((k >> 8) & 0x00FF00FF); }     // 2 points d'un coup
static inline void agrandir(Boite& b, const Boite& o) {
  if (o.x1 < 0) return;
  if (b.x1 < 0) { b = o; return; }
  if (o.x0 < b.x0) b.x0 = o.x0; if (o.y0 < b.y0) b.y0 = o.y0;
  if (o.x1 > b.x1) b.x1 = o.x1; if (o.y1 > b.y1) b.y1 = o.y1;
}

// Range les colonnes a..b d'une bande dans l'image complète
static void ranger(const uint16_t* t, int y0, int h, int a, int b) {
  const int N = ECRAN_TAILLE, P = PAS_IMAGE;
  // Déjà tournée comme l'écran : chaque colonne de la bande donne h pixels contigus
  if (rotationDessin == 1) {          // dessin (ligne y, colonne x) -> écran (X = N-1-y, Y = x)
    int X0 = N - y0 - h;
    for (int x = a; x <= b; x++) {
      uint16_t* d = image + (size_t)x * P + X0;
      const uint16_t* s = t + (h - 1) * N + x;
      if (h & 1) for (int l = 0; l < h; l++, s -= N) d[l] = versEcran(*s);
      else for (uint32_t *e = (uint32_t*)d, *f = (uint32_t*)(d + h); e < f; s -= 2 * N) *e++ = versEcran2(s[0] | ((uint32_t)s[-N] << 16));
    }
  } else if (rotationDessin == 3) {   // dessin (y, x) -> écran (X = y, Y = N-1-x)
    for (int x = a; x <= b; x++) {
      uint16_t* d = image + (size_t)(N - 1 - x) * P + y0;
      const uint16_t* s = t + x;
      if (h & 1) for (int l = 0; l < h; l++, s += N) d[l] = versEcran(*s);
      else for (uint32_t *e = (uint32_t*)d, *f = (uint32_t*)(d + h); e < f; s += 2 * N) *e++ = versEcran2(s[0] | ((uint32_t)s[N] << 16));
    }
  } else {
    const int a2 = a & ~1, n = (b - a2 + 2) >> 1;
    for (int l = 0; l < h; l++) {
      const uint32_t* s = (const uint32_t*)(t + l * N + a2); uint32_t* d = (uint32_t*)(image + (size_t)(y0 + l) * P + a2);
      for (int k = 0; k < n; k++) d[k] = versEcran2(s[k]);
    }
  }
}

// Jeux tactiles : l'écran est tout allumé, mais peu de choses bougent d'une image à l'autre. On compare
// donc par carreaux de 16 x 16, et on ne range et n'envoie que ceux qui ont changé.
static_assert(LIGNES_BANDE == 16 && NB_BANDES <= 32, "un bit par carreau");
uint32_t empreinte[NB_BANDES][NB_BANDES], change[NB_BANDES];     // [bande][colonne], repère du dessin
static bool carreauVisible(int i, int k) {                       // les coins sont hors de l'écran rond
  const int C = ECRAN_TAILLE / 2;
  auto ecart = [&](int a) { int d = a * 16 > C ? a * 16 - C : C - (a * 16 + 15); return d < 0 ? 0 : d; };
  return ecart(i) * ecart(i) + ecart(k) * ecart(k) <= (C + 2) * (C + 2);
}
static void bandeJeu(uint16_t* t, int i, int y0, int h) {
  jeu.bande(t, y0, h);
  uint32_t m = 0;
  for (int k = 0; k < NB_BANDES; k++) {
    if (!toutRedessiner && !carreauVisible(i, k)) continue;
    const int mots = min(16, ECRAN_TAILLE - k * 16) / 2;
    uint32_t e = 2166136261u;
    for (int l = 0; l < h; l++) {
      const uint32_t* s = (const uint32_t*)(t + l * ECRAN_TAILLE + k * 16);
      for (int q = 0; q < mots; q++) e = (((e << 5) | (e >> 27)) ^ s[q]) * 16777619u;
    }
    if (e != empreinte[i][k] || toutRedessiner) { empreinte[i][k] = e; m |= 1u << k; }
  }
  change[i] = m;
  bandeX0[i] = 0; bandeX1[i] = ECRAN_TAILLE - 1;                 // à effacer au retour du visage
  for (int k = 0; k < NB_BANDES; k++) if (m >> k & 1) {
    int f = k; while (f + 1 < NB_BANDES && (m >> (f + 1) & 1)) f++;
    ranger(t, y0, h, k * 16, min(f * 16 + 15, ECRAN_TAILLE - 1));
    k = f;
  }
}

// Chaque cœur prend la prochaine bande à dessiner, et la range dans l'image complète
void dessinerBandes(int c) {
  const int N = ECRAN_TAILLE;
  uint16_t* t = tamponDessin[c];
  Boite bo = {N, N, -1, -1};
  const bool partie = !jeuAffiche && dessin.partielle();       // peau, pelage : seulement ce qui a bougé
  const auto z = dessin.zone();
  for (;;) {
    const int i = __atomic_fetch_add(&prochaineBande, 1, __ATOMIC_RELAXED);
    if (i >= NB_BANDES) break;
    const int y0 = i * LIGNES_BANDE, h = min(LIGNES_BANDE, N - y0);
    if (jeuAffiche) { bandeJeu(t, i, y0, h); continue; }
    if (partie) {
      if (z.x1 < z.x0 || y0 > z.y1 || y0 + h <= z.y0) continue;
      dessin.bande(t, y0, h);
      ranger(t, y0, h, z.x0, z.x1);
      if (z.x0 < bandeX0[i]) bandeX0[i] = z.x0;                 // sinon la prochaine image entière n'effacerait pas ce morceau
      if (z.x1 > bandeX1[i]) bandeX1[i] = z.x1;
      agrandir(bo, {(int16_t)z.x0, (int16_t)y0, (int16_t)z.x1, (int16_t)(y0 + h - 1)});
      continue;
    }
    int xa = N, xb = -1;                     // partie allumée de la bande
    if (dessin.bande(t, y0, h)) for (int l = 0; l < h; l++) {
      const uint16_t* src = t + l * N;
      int a = 0; while (a < N && !src[a]) a++;
      if (a == N) continue;
      int z = N - 1; while (!src[z]) z--;
      if (a < xa) xa = a; if (z > xb) xb = z;
      if (y0 + l < bo.y0) bo.y0 = y0 + l;
      if (y0 + l > bo.y1) bo.y1 = y0 + l;
    }
    if (xa < bo.x0) bo.x0 = xa; if (xb > bo.x1) bo.x1 = xb;
    // On ne range que ce qui est allumé, ou l'était dans l'image d'avant
    const int a = min(xa, (int)bandeX0[i]), b = max(xb, (int)bandeX1[i]);
    bandeX0[i] = xa; bandeX1[i] = xb;
    if (a > b) continue;
    ranger(t, y0, h, a, b);
  }
  boiteCoeur[c] = bo;
}

// Jeux tactiles : les carreaux changés, en fenêtres d'écran, de haut en bas
Fenetre morceaux[NB_BANDES * 8];
void decouperJeu() {
  const int N = ECRAN_TAILLE;
  const bool tourne = rotationDessin == 1 || rotationDessin == 3;
  nbBandesEnvoi = 0;
  for (int r = 0; r < NB_BANDES; r++) {
    const int q = rotationDessin == 3 ? NB_BANDES - 1 - r : r;                    // rangée d'écran = colonne du dessin s'il est tourné
    uint32_t m = 0;
    if (tourne) { for (int i = 0; i < NB_BANDES; i++) if (change[i] >> q & 1) m |= 1u << i; } else m = change[q];
    const int e = min(16, N - q * 16), Y = rotationDessin == 3 ? N - q * 16 - e : q * 16;
    for (int k = 0; k < NB_BANDES; k++) if (m >> k & 1) {
      int f = k; for (int g = k + 1; g < NB_BANDES && g <= f + 4; g++) if (m >> g & 1) f = g;      // petit trou : une seule fenêtre
      const int a = k * 16, b = min(f * 16 + 15, N - 1), X = rotationDessin == 1 ? N - 1 - b : a;
      morceaux[nbBandesEnvoi++] = {(int16_t)X, (int16_t)Y, (int16_t)(b - a + 1), (int16_t)e};
      k = f;
    }
  }
}

// Prépare la bande d'écran n (LIGNES_BANDE lignes de l'écran) dans tamponDessin[b]
void preparerEnvoi(int n, int b) {
  if (jeuAffiche) {
    const Fenetre f = fenetres[b] = morceaux[n];
    for (int r = 0; r < f.h; r++) memcpy(tamponDessin[b] + r * f.w, image + (size_t)(f.y + r) * PAS_IMAGE + f.x, (size_t)f.w * 2);
    return;
  }
  const int N = ECRAN_TAILLE;
  const Boite& e = envoiEcran;
  int Y0 = e.y0 + n * LIGNES_BANDE, hs = min(LIGNES_BANDE, e.y1 + 1 - Y0), w = e.x1 - e.x0 + 1;
  uint16_t* d = tamponDessin[b];
  for (int r = 0; r < hs; r++) memcpy(d + r * w, image + (size_t)(Y0 + r) * PAS_IMAGE + e.x0, (size_t)w * 2);
  fenetres[b] = {(int16_t)e.x0, (int16_t)Y0, (int16_t)w, (int16_t)hs};
}

// Tâche du cœur 0
void tacheDessin(void*) {
  for (;;) {
    xSemaphoreTake(semGo, portMAX_DELAY);
    if (phase == 0) dessinerBandes(1);
    else for (int n = 0; n < nbBandesEnvoi; n++) {
      xSemaphoreTake(semLibre, portMAX_DELAY);
      preparerEnvoi(n, n & 1);
      xSemaphoreGive(semPret);
    }
    xSemaphoreGive(semFini);
  }
}

ClaudyFluide fluide;                         // images par seconde, dites au cerveau (route /qui)

// Rectangle à envoyer : ce qui est allumé, ou l'était dans l'image d'avant
void preparerRectangle() {
  const int N = ECRAN_TAILLE;
  nbBandesEnvoi = 0;
  Boite bo = boiteCoeur[0];
  agrandir(bo, boiteCoeur[1]);
  Boite tout = bo;
  if (dessin.partielle()) agrandir(bo, ancienneBoite); else agrandir(tout, ancienneBoite);
  if (toutRedessiner) { tout = {0, 0, (int16_t)(N - 1), (int16_t)(N - 1)}; toutRedessiner = false; }
  ancienneBoite = bo;
  if (tout.x1 < 0) return;                         // tout noir, et déjà noir
  // Rectangle dans le repère de l'écran
  Boite e;
  if (rotationDessin == 1)      e = {(int16_t)(N - 1 - tout.y1), tout.x0, (int16_t)(N - 1 - tout.y0), tout.x1};
  else if (rotationDessin == 3) e = {tout.y0, (int16_t)(N - 1 - tout.x1), tout.y1, (int16_t)(N - 1 - tout.x0)};
  else                          e = tout;
  e.x0 &= ~1; e.y0 &= ~1;                          // fenêtres paires pour le contrôleur
  e.x1 |= 1;  e.y1 |= 1;
  if (e.x1 > N - 1) e.x1 = N - 1;
  if (e.y1 > N - 1) e.y1 = N - 1;
  envoiEcran = e;
  nbBandesEnvoi = (e.y1 - e.y0 + LIGNES_BANDE) / LIGNES_BANDE;
}

void afficher(const ImageOeil& im) {
  const int N = ECRAN_TAILLE;
  bool imageNeuve = false;
  if (rotationDessin != rotationOeil || !image) {    // l'image change de sens : on repart d'une image noire
    rotationDessin = rotationOeil;
    image = memoireImage + (rotationDessin == 1 ? 14 : 0);
    memset(memoireImage, 0, TAILLE_IMAGE); toutRedessiner = true; imageNeuve = true;
    for (int i = 0; i < NB_BANDES; i++) { bandeX0[i] = N; bandeX1[i] = -1; }
  }
  if (jeuAffiche || imageNeuve) dessin.toutRefaire();            // l'image d'avant n'est pas un visage
  if (!jeuAffiche) dessin.preparer(im);
  uint32_t us0 = micros();
  // 1) Dessin de toute l'image sur les 2 cœurs
  phase = 0; prochaineBande = 0;
  xSemaphoreGive(semGo);
  dessinerBandes(0);
  xSemaphoreTake(semFini, portMAX_DELAY);
  uint32_t us1 = micros();
  fluide.dessin(us1 - us0);
  if (jeuAffiche) { decouperJeu(); toutRedessiner = false; ancienneBoite = {0, 0, (int16_t)(N - 1), (int16_t)(N - 1)}; }
  else preparerRectangle();
  if (!nbBandesEnvoi) return;                      // rien de neuf
  // 2) Envoi d'un coup, de haut en bas de l'écran
  phase = 1;
  xSemaphoreGive(semGo);
  for (int n = 0; n < nbBandesEnvoi; n++) {
    xSemaphoreTake(semPret, portMAX_DELAY);
    const Fenetre& f = fenetres[n & 1];
    ecran->draw16bitBeRGBBitmap(f.x, f.y, tamponDessin[n & 1], f.w, f.h);
    xSemaphoreGive(semLibre);
  }
  xSemaphoreTake(semFini, portMAX_DELAY);
  fluide.envoi(micros() - us1);
}

// ---------------------------------------------------------------------
//  Mise à jour par Wi-Fi : « MISE À JOUR » au milieu, et un anneau autour
//  (bleu = attend le fichier, vert qui se remplit = reçoit, rouge = raté).
//  Le même écran sert quand c'est une AUTRE carte qui reçoit : tout Claudy
//  est en pause (claudy_pause.h), et l'anneau montre l'avancement de l'autre.
// ---------------------------------------------------------------------
int8_t anneauMaj = -1;                               // % déjà dessiné, -1 = rien
int ecritMaj = -1;                                   // texte et couleurs déjà à l'écran
void anneau(int de, int a, uint16_t couleur) {       // en %, depuis le haut, dans le sens des aiguilles
  const int c = ECRAN_TAILLE / 2;
  const float haut = 270 + 90 * rotationOeil;        // vu l'œil monté dans la tête
  if (a > de) ecranmaj::anneau([&](int x, int y, int l, int h) { ecran->fillRect(x, y, l, h, couleur); }, ECRAN_TAILLE, c - 28, c - 8, haut, de, a);
}
void dessinMaj(uint8_t etat, int pct) {
  const uint16_t BLEU = 0x2B7F, VERT = 0x27E8, ROUGE = 0xF8A2, GRIS = 0x2104, BLANC = 0xE73C;
  const int N = ECRAN_TAILLE, c = N / 2;
  const int genre = etat == MAJ_ECRAN_CONNEXION || etat == MAJ_ECRAN_PRETE ? 0 : etat == MAJ_ECRAN_RECOIT ? 1 : etat == MAJ_ECRAN_OK ? 2 : 3;
  if (genre != ecritMaj || (genre == 1 && pct < anneauMaj)) {
    ecritMaj = genre; anneauMaj = 0;
    ecran->setBrightness(160);
    ecran->fillScreen(0x0000);
    const uint16_t encre = genre == 2 ? VERT : genre == 3 ? ROUGE : BLANC;
    auto rect = [&](int x, int y, int l, int h) {    // repère de l'image -> repère de l'écran (comme afficher())
      int X = x, Y = y;
      if (rotationOeil == 1) { X = N - y - h; Y = x; } else if (rotationOeil == 2) { X = N - x - l; Y = N - y - h; }
      else if (rotationOeil == 3) { X = y; Y = N - x - l; }
      if (rotationOeil & 1) std::swap(l, h);
      const int a = X & ~1, b = Y & ~1;              // fenêtres paires pour le contrôleur
      ecran->fillRect(a, b, ((X + l + 1) & ~1) - a, ((Y + h + 1) & ~1) - b, encre);
    };
    if (genre == 2) ecranmaj::texte(rect, c + 1, c - 41, 12, "OK !");
    else if (genre == 3) ecranmaj::texte(rect, c + 1, c - 35, 10, "RATE");
    else { ecranmaj::texte(rect, c + 1, c - 53, 8, "MISE `"); ecranmaj::texte(rect, c + 1, c + 25, 8, "JOUR"); }
    anneau(0, 100, genre == 0 ? BLEU : genre == 1 ? GRIS : encre);
  }
  if (genre == 1 && pct > anneauMaj) { anneau(anneauMaj, pct, VERT); anneauMaj = pct; }   // seulement le morceau neuf
}

// Une autre carte se met à jour : l'œil s'arrête, et repart tout seul (10 s sans nouvelles, ou le cerveau dit « fini »)
ClaudyPauseEcran pauseMaj;
bool pauseBoucle(uint32_t t) {
  static bool avant = false;
  bool on = pauseMaj.tic(t);
  if (on) {
    avant = true;
    bool recoit = pauseMaj.phase != PAUSE_ATTENTE;   // « OK » et « raté » sont pour la carte elle-même
    dessinMaj(recoit ? MAJ_ECRAN_RECOIT : MAJ_ECRAN_PRETE, recoit ? max<int>(0, pauseMaj.pct) : 0);
    static uint32_t signe = 0;
    if (t - signe >= 2000) { signe = t; envoyerSynchro(); }        // « je suis là », pour /qui
    delay(10);
  } else if (avant) {                                // il se réveille : on oublie ce qui est arrivé pendant ce temps
    avant = false; ecritMaj = -1;
    ecran->fillScreen(0x0000);
    ecran->setBrightness(luminosite);
    image = nullptr;                                 // afficher() repart d'une image noire
    prochaineAnimSpontanee = t + 5000;
    Serial.println("Mise a jour finie : je reprends");
  }
  return on;
}

// ---------------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  Serial.setTimeout(400);
  delay(300);
  Serial.printf("\nClaudy : oeil %s (messages rev %d)\n", OEIL_DROIT ? "DROIT" : "GAUCHE", CLAUDY_MESSAGES_REVISION);

  memoireImage = (uint16_t*)heap_caps_aligned_alloc(32, TAILLE_IMAGE, MALLOC_CAP_SPIRAM);
  for (int b = 0; b < 2; b++) tamponDessin[b] = (uint16_t*)heap_caps_aligned_alloc(16, ECRAN_TAILLE * LIGNES_BANDE * 2, MALLOC_CAP_DMA);
  dessin.texture((uint8_t*)heap_caps_malloc(DessinOeil::TAILLE_TEXTURE, MALLOC_CAP_SPIRAM));   // les stries de l'iris
  animSeq = (uint8_t)esp_random();                   // sinon les jeux donneraient les mêmes tirages à chaque allumage
  if (!memoireImage || !tamponDessin[0] || !tamponDessin[1]) Serial.println("Memoire : echec d'allocation des images");
  semGo = xSemaphoreCreateBinary();
  semFini = xSemaphoreCreateBinary();
  semPret = xSemaphoreCreateCounting(2, 0);  // envoi : bandes prêtes
  semLibre = xSemaphoreCreateCounting(2, 2);
  xTaskCreatePinnedToCore(tacheDessin, "dessin", 12 * 1024, nullptr, 2, nullptr, 0);
  if (!ecran->begin(VITESSE_QSPI)) Serial.println("Ecran : echec d'initialisation");
  ecran->fillScreen(0x0000);
  ecran->setBrightness(luminosite);

  chargerReglages();
  capteursDemarrer();
  jeu.demarrer(COTE, ECRAN_TAILLE, ECRAN_TAILLE, esp_random());
  arbitre.alea = esp_random() | 1; arbitre.e.partie = (uint8_t)esp_random(); arbitre.e.evtSeq = (uint8_t)esp_random();
  for (int k = 1; k < JEU_NB; k++) { char cle[8]; snprintf(cle, sizeof cle, "jeu%d", k); arbitre.records[k] = memoire.getUShort(cle, 0); }

  claudyMajEcran = dessinMaj;
  claudyMajAvant = [] { claudyCanal().muet = true; };     // la recherche de canal gênerait la connexion
  fileRecus = xQueueCreate(16, sizeof(Recu));
  if (claudyEnvoiDemarrer()) {
    esp_now_register_recv_cb(surReception);
    claudyCanalDemarrer(BALISE_YEUX);
    Serial.printf("ESP-NOW pret (canal %d au depart, puis celui du cerveau), adresse MAC %s\n", CLAUDY_CANAL_ESPNOW,
                  WiFi.macAddress().c_str());
  } else {
    Serial.println("ESP-NOW : echec (l'oeil marche quand meme tout seul)");
  }

  forme = formePour(humeur, COTE);
  forme.haut = forme.bas = 60;                     // démarre les yeux fermés, ils s'ouvrent doucement
  prochaineAnimSpontanee = millis() + (uint32_t)(ANIM_SPONTANEE_MIN_S * 1000);
  listerAnimations();
}

void loop() {
  if (claudyMajBoucle()) return;                    // mode « mise à jour par Wi-Fi »
  static uint32_t derniereImage = millis();
  static uint32_t derniereSynchroEnvoyee = 0;
  uint32_t t = millis();
  float dt = (t - derniereImage) / 1000.0f;
  derniereImage = t;
  if (dt > 0.1f) dt = 0.1f;

  // Messages reçus
  Recu r;
  while (xQueueReceive(fileRecus, &r, 0) == pdTRUE) {
    if (r.type == 9) pauseMaj.recevoir(r.pause, t);
    else if (pauseMaj.actif) continue;               // en pause : plus rien d'autre ne compte
    else if (r.type == 1) appliquerMessage(r.msg);
    else if (r.type == 2) appliquerSynchro(r.sync);
    else if (r.type == 3) appliquerAnimationRecue(r.anim);
    else if (r.type == 5) { if (r.style.version == CLAUDY_STYLE_VERSION && !suitLeMeneur()) ordreStyle(r.style.style); }
    else if (r.type == 6) jeu.recevoir(r.jeu, t);
    else if (r.type == 7) jeuToucheRecue(r.touche, t);
    else if (r.type == 8) jeuOrdreRecu(r.ordre, t);
    else if (r.type == 4 && r.heure.version == CLAUDY_HEURE_VERSION) {
      horloge.regler(r.heure.annee, r.heure.mois, r.heure.jour, r.heure.heure, r.heure.minute, r.heure.seconde);
      Serial.printf("Mis a l'heure par le cerveau : %02d/%02d/%04d %02d:%02d\n", r.heure.jour, r.heure.mois,
                    r.heure.annee, r.heure.heure, r.heure.minute);
    }
  }
  lireClavier();
  if (pauseBoucle(t)) return;                        // tout Claudy se met à jour

  // Capteurs : tactile et inclinaison toutes les 20 ms, horloge toutes les secondes
  static uint32_t prochaineLecture = 0;
  if (t >= prochaineLecture) {
    static uint32_t derniereLecture = t;
    float dtc = (t - derniereLecture) / 1000.0f;
    derniereLecture = t;
    prochaineLecture = t + 20;
    gererTactile(t);
    if (dtc > 0 && dtc < 0.2f && !jeuAffiche) gererImu(t, dtc);
  }
  jeuBoucle(t);
  gererHorloge(t);

  // Un doigt posé (sur cet œil, ou sur l'œil droit) : le regard le suit
  bool doigtDroitActif = doigtDistant && (t - doigtDistantVu < 300);
  if (decide() && (doigtLocal || doigtDroitActif)) {
    regardCibleX = doigtLocal ? doigtPX : doigtDistantX;
    regardCibleY = doigtLocal ? doigtPY : doigtDistantY;
    prochainRegard = t + 1500;
  }

  if (!jeuAffiche) vieAutonome(t);

  // L'œil meneur prévient l'autre (20 fois par seconde, et à chaque clignement)
  static uint8_t dernierCompteurEnvoye = 0;
  if (MENEUR && (t - derniereSynchroEnvoyee >= 50 || compteurClignements != dernierCompteurEnvoye)) {
    envoyerSynchro();
    derniereSynchroEnvoyee = t;
    dernierCompteurEnvoye = compteurClignements;
  }
  // L'œil droit, lui, suit : toutes les 2 s il dit juste « je suis là » (« Qui est connecté ? » dans l'appli).
  // Les autres cartes n'y voient ni tapotement ni geste : les compteurs n'ont pas bougé.
  if (SYNCHRO_ENTRE_YEUX && OEIL_DROIT && t - derniereSynchroEnvoyee >= 2000) {
    envoyerSynchro();
    derniereSynchroEnvoyee = t;
  }

  // Animation : la forme et le regard glissent vers leur cible
  approcheForme(forme, formePour(humeur, COTE), 1 - expf(-dt * 9));
  float kRegard = 1 - expf(-dt * 22);               // saccades rapides
  regardX = approche(regardX, regardCibleX + coupOeilX, kRegard);
  regardY = approche(regardY, regardCibleY + coupOeilY, kRegard);

  ImageOeil im;
  imageParDefaut(im);
  im.forme = forme;
  bougerBille(dt);
  im.regardX = regardX + inclX + sinf(t * 0.0031f) * 1.2f; // + inclinaison + minuscules tremblements
  im.regardY = regardY + inclY + sinf(t * 0.0023f + 1) * 1.0f;
  im.fermeture = fermetureClignement(t);
  im.respiration = sinf(t * 0.0016f) * 3.0f;
  im.cote = COTE;
  im.retourne = (rotationOeil == 2);
  im.style = styleCourant;
  animateur.appliquer(t, dt, im, COTE);
  if (jeuAffiche) jeu.preparer(t, dt);
  afficher(im);

  if (fluide.image(t, OEIL_DROIT ? 1 : 0)) Serial.printf("%.1f images/s\n", fluide.ips());
}
