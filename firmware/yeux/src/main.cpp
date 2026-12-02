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
//  - Tapoter l'écran : une réaction au hasard. 3 tapotements rapides : le
//    tournis. 6 : il se fâche.
//
//  Moniteur série (115200) :
//    n c t f s e q  -> neutre, content, triste, fâché, surpris, endormi, curieux
//    a<numéro>  jouer une animation (ex. a4 = pompette)   r une au hasard
//    x arrêter l'animation   b cligner   d démo on/off
//    g/h/i/k regarder gauche/droite/haut/bas   l regard libre
//    + / - luminosité   ? état et liste des animations
// =====================================================================
#include <Arduino.h>
#include <Wire.h>
#include <Arduino_GFX_Library.h>
#include "config_oeil.h"
#include "claudy_envoi.h"
#include "dessin_oeil.h"
#include "animations.h"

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
uint16_t* tampon = nullptr;
bool bandeAllumee[NB_BANDES];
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

uint32_t debutClignement = 0;
bool clignementEnCours = false;
bool doubleClignement = false;
uint32_t prochainClignement = 2000;
uint8_t compteurClignements = 0;

bool demo = DEMO_AU_DEMARRAGE;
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

// Lance une animation. dureeDs : 0 = normale, 0xFFFF = en boucle.
void jouerAnimation(uint8_t a, uint16_t dureeDs = 0) {
  if (a >= ANIM_NB) return;
  uint32_t dureeMs = dureeDs == CLAUDY_ANIM_EN_BOUCLE ? 0xFFFFFFFFu : (uint32_t)dureeDs * 100;
  animateur.lancer(a, millis(), dureeMs);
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
                                    ANIM_RIRE, ANIM_HOQUET, ANIM_REGARD_SUIT, ANIM_CLIN_OEIL };
const uint8_t ANIMS_RARES[] = { ANIM_POMPETTE, ANIM_POMPETTE, ANIM_TOURNIS, ANIM_GLITCH,
                                ANIM_ARC_EN_CIEL, ANIM_ETERNUE, ANIM_EBLOUI, ANIM_AMOUREUX,
                                ANIM_FEU_ARTIFICE, ANIM_BOUDE };
const uint8_t ANIMS_HIVER[] = { ANIM_NEIGE, ANIM_NOEL };
const uint8_t ANIMS_TAPOTEMENT[] = { ANIM_SURSAUT, ANIM_SURSAUT, ANIM_RIRE, ANIM_AMOUREUX,
                                     ANIM_CLIN_OEIL, ANIM_EBLOUI, ANIM_HOQUET, ANIM_RIRE };
#define CHOISIR(tab) tab[hasardEntier(sizeof(tab))]

uint8_t animAuHasard() {
  if (humeur == EXPR_ENDORMI) return hasardEntier(2) ? ANIM_BAILLE : ANIM_DODO;
  if (humeur == EXPR_TRISTE && hasardEntier(3) == 0) return ANIM_LARMES;
  if (humeur == EXPR_FACHE && hasardEntier(3) == 0) return ANIM_COLERE;
#if ANIMS_SAISON == 1
  if (hasardEntier(5) == 0) return CHOISIR(ANIMS_HIVER);
#elif ANIMS_SAISON == 2
  if (hasardEntier(5) == 0) return ANIM_HALLOWEEN;
#endif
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

// ---------------------------------------------------------------------
//  ESP-NOW : réception (tâche Wi-Fi -> file -> boucle principale)
// ---------------------------------------------------------------------
struct Recu { uint8_t type; union { ClaudyMessage msg; ClaudyYeuxSync sync; ClaudyAnimationMsg anim; }; };
QueueHandle_t fileRecus;

void surReception(const uint8_t* mac, const uint8_t* donnees, int taille) {
  Recu r;
  if (taille == sizeof(ClaudyMessage) && donnees[0] == CLAUDY_MSG_MAGIC) {
    r.type = 1; memcpy(&r.msg, donnees, sizeof(ClaudyMessage));
  } else if (taille == sizeof(ClaudyYeuxSync) && donnees[0] == CLAUDY_SYNC_MAGIC) {
    r.type = 2; memcpy(&r.sync, donnees, sizeof(ClaudyYeuxSync));
  } else if (taille == sizeof(ClaudyAnimationMsg) && donnees[0] == CLAUDY_ANIM_MAGIC) {
    r.type = 3; memcpy(&r.anim, donnees, sizeof(ClaudyAnimationMsg));
  } else return;
  xQueueSend(fileRecus, &r, 0);
}

void appliquerMessage(const ClaudyMessage& m) {
  if (m.version != CLAUDY_MSG_VERSION) return;
  if (m.cible != CIBLE_TOUS && m.cible != CIBLE_YEUX) return;
  if (m.expression != EXPR_INCHANGEE && m.expression < EXPR_NB) {
    demo = false;                       // le cerveau a pris la main
    changerHumeur(m.expression);
  }
  switch (m.action) {
    case ACTION_CLIGNER:  cligner(); break;
    case ACTION_DEMO_ON:  demo = true; prochaineEtapeDemo = millis(); break;
    case ACTION_DEMO_OFF: demo = false; break;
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
  demo = false;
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
    static uint8_t dernierTapDroit = 0;
    static bool premier = true;
    if (s.source == 1) {
      if (!premier && s.tapotements != dernierTapDroit) tapotement();
      dernierTapDroit = s.tapotements;
      premier = false;
    }
    return;
  }
  if (s.source != 0) return;
  derniereSynchro = millis();
  if (s.expression < EXPR_NB && s.expression != humeur) changerHumeur(s.expression);
  if (!regardImpose) {
    regardCibleX = versPixelsX(s.regardX);
    regardCibleY = versPixelsY(s.regardY);
  }
  if (!premiereSynchro) {
    if (s.animSeq != dernierAnimSeqMeneur) {
      if (s.animation == ANIM_AUCUNE) animateur.arreter(millis());
      else jouerAnimation(s.animation, s.animDureeDs);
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
  s.regardX = versProtocoleX(regardCibleX);
  s.regardY = versProtocoleY(regardCibleY);
  s.clignements = compteurClignements;
  s.source = OEIL_DROIT ? 1 : 0;
  s.tapotements = compteurTapotements;
  s.animation = animDemandee;
  s.animSeq = animSeq;
  s.animDureeDs = animDureeDs;
  esp_now_send(CLAUDY_DIFFUSION, (const uint8_t*)&s, sizeof(s));
}

// ---------------------------------------------------------------------
//  Tactile FT3168
// ---------------------------------------------------------------------
bool tactileOk = false;
bool doigtPose = false;

void tactileDemarrer() {
#if TACTILE_ACTIF
  Wire.begin(PIN_TP_SDA, PIN_TP_SCL, 300000);
  Wire.beginTransmission(ADRESSE_FT3168);
  Wire.write(0x00); Wire.write(0x00);      // mode normal
  tactileOk = (Wire.endTransmission() == 0);
  Serial.println(tactileOk ? "Tactile OK" : "Tactile absent (on continue sans)");
#endif
}

bool tactileTouche() {
  if (!tactileOk) return false;
  Wire.beginTransmission(ADRESSE_FT3168);
  Wire.write(0x02);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(ADRESSE_FT3168, 1) != 1) return false;
  return (Wire.read() & 0x0F) > 0;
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
      case 'n': demo = false; changerHumeur(EXPR_NEUTRE);  break;
      case 'c': demo = false; changerHumeur(EXPR_CONTENT); break;
      case 't': demo = false; changerHumeur(EXPR_TRISTE);  break;
      case 'f': demo = false; changerHumeur(EXPR_FACHE);   break;
      case 's': demo = false; changerHumeur(EXPR_SURPRIS); break;
      case 'e': demo = false; changerHumeur(EXPR_ENDORMI); break;
      case 'q': demo = false; changerHumeur(EXPR_CURIEUX); break;
      case 'a': { demo = false; int n = Serial.parseInt();
                  if (n > 0 && n < ANIM_NB) jouerAnimation((uint8_t)n); else listerAnimations(); break; }
      case 'r': demo = false; jouerAnimation(animAuHasard()); break;
      case 'x': animateur.arreter(millis()); if (MENEUR) { animDemandee = ANIM_AUCUNE; animSeq++; animDureeDs = 0; envoyerSynchro(); } break;
      case 'b': cligner(); break;
      case 'd': demo = !demo; prochaineEtapeDemo = millis();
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
                      demo, regardImpose ? "impose" : "libre", suitLeMeneur(), tactileOk, luminosite);
        listerAnimations();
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

  // Démo : une humeur, puis une animation, et ainsi de suite (toutes y passent)
  if (demo && !suiveur && (int32_t)(t - prochaineEtapeDemo) >= 0) {
    if (etapeDemo % 2 == 0) {
      changerHumeur(CYCLE_DEMO[humeurDemo]);
      humeurDemo = (humeurDemo + 1) % (int)sizeof(CYCLE_DEMO);
      cligner();
      prochaineEtapeDemo = t + DUREE_HUMEUR_DEMO;
    } else {
      jouerAnimation(animDemo);
      prochaineEtapeDemo = t + ANIMS[animDemo].dureeMs + 1200;
      animDemo = animDemo + 1 >= ANIM_NB ? 1 : animDemo + 1;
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
void afficher(const ImageOeil& im) {
  dessin.preparer(im);
  for (int i = 0; i < NB_BANDES; i++) {
    int y0 = i * LIGNES_BANDE;
    int h = min(LIGNES_BANDE, ECRAN_TAILLE - y0);
    bool allume = dessin.bande(tampon, y0, h);
    if (!allume && !bandeAllumee[i]) continue;      // déjà noire à l'écran : rien à envoyer
    ecran->draw16bitRGBBitmap(0, y0, tampon, ECRAN_TAILLE, h);
    bandeAllumee[i] = allume;
  }
}

// ---------------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  Serial.setTimeout(400);
  delay(300);
  Serial.printf("\nClaudy : oeil %s\n", OEIL_DROIT ? "DROIT" : "GAUCHE");

  tampon = (uint16_t*)heap_caps_malloc(ECRAN_TAILLE * LIGNES_BANDE * 2, MALLOC_CAP_DMA);
  if (!ecran->begin(VITESSE_QSPI)) Serial.println("Ecran : echec d'initialisation");
  ecran->fillScreen(0x0000);
  ecran->setBrightness(luminosite);
  for (int i = 0; i < NB_BANDES; i++) bandeAllumee[i] = false;

  tactileDemarrer();

  fileRecus = xQueueCreate(16, sizeof(Recu));
  if (claudyEnvoiDemarrer()) {
    esp_now_register_recv_cb(surReception);
    Serial.printf("ESP-NOW pret (canal %d), adresse MAC %s\n", CLAUDY_CANAL_ESPNOW,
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
  static uint32_t derniereImage = millis();
  static uint32_t derniereSynchroEnvoyee = 0;
  static uint32_t comptageImages = 0, debutComptage = millis();
  uint32_t t = millis();
  float dt = (t - derniereImage) / 1000.0f;
  derniereImage = t;
  if (dt > 0.1f) dt = 0.1f;

  // Messages reçus
  Recu r;
  while (xQueueReceive(fileRecus, &r, 0) == pdTRUE) {
    if (r.type == 1) appliquerMessage(r.msg);
    else if (r.type == 2) appliquerSynchro(r.sync);
    else appliquerAnimationRecue(r.anim);
  }
  lireClavier();

  // Tapotement
  static uint32_t prochaineLecture = 0;
  if (t >= prochaineLecture) {
    prochaineLecture = t + 50;
    bool touche = tactileTouche();
    if (touche && !doigtPose) {
      Serial.println("Tapotement !");
      compteurTapotements++;
      // L'œil droit prévient tout de suite le gauche, qui choisit la réaction pour les deux
      if (SYNCHRO_ENTRE_YEUX && OEIL_DROIT) { envoyerSynchro(); envoyerSynchro(); }
      tapotement();
    }
    doigtPose = touche;
  }

  vieAutonome(t);

  // L'œil meneur prévient l'autre (10 fois par seconde, et à chaque clignement)
  static uint8_t dernierCompteurEnvoye = 0;
  if (MENEUR && (t - derniereSynchroEnvoyee >= 100 || compteurClignements != dernierCompteurEnvoye)) {
    envoyerSynchro();
    derniereSynchroEnvoyee = t;
    dernierCompteurEnvoye = compteurClignements;
  }

  // Animation : la forme et le regard glissent vers leur cible
  approcheForme(forme, formePour(humeur, COTE), 1 - expf(-dt * 9));
  float kRegard = 1 - expf(-dt * 22);               // saccades rapides
  regardX = approche(regardX, regardCibleX, kRegard);
  regardY = approche(regardY, regardCibleY, kRegard);

  ImageOeil im;
  imageParDefaut(im);
  im.forme = forme;
  im.regardX = regardX + sinf(t * 0.0031f) * 1.2f; // minuscules tremblements, comme un vrai œil
  im.regardY = regardY + sinf(t * 0.0023f + 1) * 1.0f;
  im.fermeture = fermetureClignement(t);
  im.respiration = sinf(t * 0.0016f) * 3.0f;
  im.cote = COTE;
  im.retourne = ECRAN_RETOURNE;
  animateur.appliquer(t, dt, im, COTE);
  afficher(im);

  comptageImages++;
  if (t - debutComptage >= 10000) {
    Serial.printf("%.1f images/s\n", comptageImages * 1000.0f / (t - debutComptage));
    comptageImages = 0; debutComptage = t;
  }
}
