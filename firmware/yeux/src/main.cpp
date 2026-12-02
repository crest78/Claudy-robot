// =====================================================================
//  Claudy — firmware d'un ŒIL (Waveshare ESP32-S3-Touch-AMOLED-1.43)
//
//  - L'œil cligne tout seul, regarde autour de lui et change d'humeur
//    (neutre, content, triste, fâché, surpris, endormi, curieux).
//  - Il obéit au cerveau de Claudy par ESP-NOW (commun/claudy_messages.h) :
//    humeur, clignement, regard imposé, luminosité, démo.
//  - L'œil gauche envoie son regard à l'œil droit : les deux bougent ensemble.
//  - Tapoter l'écran : Claudy est surpris puis content.
//
//  Moniteur série (115200), une lettre :
//    n c t f s e q  -> neutre, content, triste, fâché, surpris, endormi, curieux
//    b cligner   d démo on/off   g/h/i/k regarder gauche/droite/haut/bas
//    l regard libre   + / - luminosité   ? état
// =====================================================================
#include <Arduino.h>
#include <Wire.h>
#include <Arduino_GFX_Library.h>
#include "config_oeil.h"
#include "claudy_envoi.h"
#include "dessin_oeil.h"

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

// ---------------------------------------------------------------------
//  État de l'œil
// ---------------------------------------------------------------------
const int COTE = OEIL_DROIT ? 1 : 0;
const bool MENEUR = (SYNCHRO_ENTRE_YEUX && !OEIL_DROIT);

uint8_t humeur = EXPR_NEUTRE;               // humeur demandée
uint8_t humeurReaction = EXPR_INCHANGEE;    // humeur passagère (après un tapotement)
uint32_t finReaction = 0;
FormeOeil forme;                            // forme affichée (glisse vers la cible)

float regardX = 0, regardY = 0;             // en pixels
float regardCibleX = 0, regardCibleY = 0;
bool regardImpose = false;
uint32_t prochainRegard = 0;

// Clignement : 0 = rien, sinon instant de début
uint32_t debutClignement = 0;
bool clignementEnCours = false;
bool doubleClignement = false;
uint32_t prochainClignement = 2000;
uint8_t compteurClignements = 0;

bool demo = DEMO_AU_DEMARRAGE;
uint32_t prochaineHumeurDemo = DUREE_HUMEUR_DEMO;
int etapeDemo = 0;
const uint8_t CYCLE_DEMO[] = { EXPR_NEUTRE, EXPR_CONTENT, EXPR_CURIEUX, EXPR_SURPRIS,
                               EXPR_NEUTRE, EXPR_TRISTE, EXPR_FACHE, EXPR_ENDORMI };

uint8_t luminosite = LUMINOSITE_DEPART;

// Synchro reçue de l'œil meneur (œil droit seulement)
volatile uint32_t derniereSynchro = 0;
const uint32_t SYNCHRO_VALIDE_MS = 1500;
uint8_t dernierCompteurMeneur = 0;
bool premiereSynchro = true;

// ---------------------------------------------------------------------
//  Petits outils
// ---------------------------------------------------------------------
float hasard(float a, float b) { return a + (b - a) * (esp_random() / 4294967295.0f); }

float approche(float v, float cible, float k) { return v + (cible - v) * k; }

void approcheForme(FormeOeil& a, const FormeOeil& c, float k) {
  a.haut = approche(a.haut, c.haut, k);       a.pente = approche(a.pente, c.pente, k);
  a.courbe = approche(a.courbe, c.courbe, k); a.bas = approche(a.bas, c.bas, k);
  a.courbeBas = approche(a.courbeBas, c.courbeBas, k);
  a.rayonIris = approche(a.rayonIris, c.rayonIris, k);
  a.rayonPupille = approche(a.rayonPupille, c.rayonPupille, k);
  a.r = approche(a.r, c.r, k); a.v = approche(a.v, c.v, k); a.b = approche(a.b, c.b, k);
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

void cligner() {
  if (clignementEnCours) return;
  clignementEnCours = true;
  debutClignement = millis();
  compteurClignements++;
}

// Réaction à un tapotement : surprise, puis sourire (3,5 s en tout)
uint8_t compteurTapotements = 0;
void reagirTapotement() {
  humeurReaction = EXPR_SURPRIS;
  finReaction = millis() + 3500;
  cligner();
}

void changerHumeur(uint8_t e) {
  if (e >= EXPR_NB) return;
  humeur = e;
  Serial.printf("Humeur : %s\n", NOMS_HUMEURS[e]);
}

// ---------------------------------------------------------------------
//  ESP-NOW : réception (tâche Wi-Fi -> file -> boucle principale)
// ---------------------------------------------------------------------
struct Recu { uint8_t type; union { ClaudyMessage msg; ClaudyYeuxSync sync; }; };
QueueHandle_t fileRecus;

void surReception(const uint8_t* mac, const uint8_t* donnees, int taille) {
  Recu r;
  if (taille == sizeof(ClaudyMessage) && donnees[0] == CLAUDY_MSG_MAGIC) {
    r.type = 1; memcpy(&r.msg, donnees, sizeof(ClaudyMessage));
  } else if (taille == sizeof(ClaudyYeuxSync) && donnees[0] == CLAUDY_SYNC_MAGIC) {
    r.type = 2; memcpy(&r.sync, donnees, sizeof(ClaudyYeuxSync));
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
    case ACTION_DEMO_ON:  demo = true; prochaineHumeurDemo = millis(); break;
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

void appliquerSynchro(const ClaudyYeuxSync& s) {
  if (!SYNCHRO_ENTRE_YEUX || s.version != CLAUDY_SYNC_VERSION) return;
  if (!OEIL_DROIT) {
    // Œil gauche : il écoute seulement les tapotements de l'œil droit
    static uint8_t dernierTapDroit = 0;
    static bool premier = true;
    if (s.source == 1) {
      if (!premier && s.tapotements != dernierTapDroit) reagirTapotement();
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
  static uint8_t dernierTapMeneur = 0;
  if (!premiereSynchro) {
    if (s.tapotements != dernierTapMeneur) reagirTapotement();   // cligne aussi
    else if (s.clignements != dernierCompteurMeneur) cligner();
  }
  dernierTapMeneur = s.tapotements;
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
  esp_now_send(CLAUDY_DIFFUSION, (const uint8_t*)&s, sizeof(s));
}

// ---------------------------------------------------------------------
//  Tactile FT3168 : un tapotement = surprise puis sourire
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
      case 'b': cligner(); break;
      case 'd': demo = !demo; prochaineHumeurDemo = millis();
                Serial.println(demo ? "Demo ON" : "Demo OFF"); break;
      case 'g': regardImpose = true; regardCibleX = -REGARD_MAX_X; regardCibleY = 0; break;
      case 'h': regardImpose = true; regardCibleX =  REGARD_MAX_X; regardCibleY = 0; break;
      case 'i': regardImpose = true; regardCibleX = 0; regardCibleY = -REGARD_MAX_Y; break;
      case 'k': regardImpose = true; regardCibleX = 0; regardCibleY =  REGARD_MAX_Y; break;
      case 'l': regardImpose = false; break;
      case '+': luminosite = min(255, luminosite + 25); ecran->setBrightness(luminosite); break;
      case '-': luminosite = max(10, luminosite - 25); ecran->setBrightness(luminosite); break;
      case '?':
        Serial.printf("Oeil %s, humeur %s, demo %d, regard %s, suit le meneur %d, tactile %d, lum %d\n",
                      OEIL_DROIT ? "DROIT" : "GAUCHE", NOMS_HUMEURS[humeur], demo,
                      regardImpose ? "impose" : "libre", suitLeMeneur(), tactileOk, luminosite);
        break;
      default: break;
    }
  }
}

// ---------------------------------------------------------------------
//  Vie autonome : regards, clignements, démo
// ---------------------------------------------------------------------
void vieAutonome(uint32_t t) {
  bool suiveur = suitLeMeneur();

  // Démo : l'œil meneur (ou un œil seul) change d'humeur régulièrement
  if (demo && !suiveur && (int32_t)(t - prochaineHumeurDemo) >= 0) {
    changerHumeur(CYCLE_DEMO[etapeDemo]);
    etapeDemo = (etapeDemo + 1) % (int)sizeof(CYCLE_DEMO);
    prochaineHumeurDemo = t + DUREE_HUMEUR_DEMO;
    cligner();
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
    if (saut > 60 && hasard(0, 1) < 0.3f) cligner();   // on cligne souvent en tournant les yeux
    bool lent = (humeur == EXPR_ENDORMI);
    prochainRegard = t + (uint32_t)hasard(lent ? 2500 : 700, lent ? 6000 : 3500);
  }

  // Clignements spontanés
  if (!suiveur && (int32_t)(t - prochainClignement) >= 0) {
    cligner();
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
  forme.haut = forme.bas = 60;                     // démarre les yeux fermés, ils s.ouvrent doucement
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
    else appliquerSynchro(r.sync);
  }
  lireClavier();

  // Tapotement : surprise, puis sourire pendant 3 s
  static uint32_t prochaineLecture = 0;
  if (t >= prochaineLecture) {
    prochaineLecture = t + 50;
    bool touche = tactileTouche();
    if (touche && !doigtPose) {
      reagirTapotement();
      compteurTapotements++;
      // L'autre œil réagit aussi (l'œil droit prévient tout de suite le gauche)
      if (SYNCHRO_ENTRE_YEUX && OEIL_DROIT) { envoyerSynchro(); envoyerSynchro(); }
      Serial.println("Tapotement !");
    }
    doigtPose = touche;
  }
  uint8_t humeurAffichee = humeur;
  if (humeurReaction != EXPR_INCHANGEE) {
    if ((int32_t)(t - finReaction) >= 0) humeurReaction = EXPR_INCHANGEE;
    else humeurAffichee = (finReaction - t > 2700) ? EXPR_SURPRIS : EXPR_CONTENT;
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
  approcheForme(forme, formePour(humeurAffichee, COTE), 1 - expf(-dt * 9));
  float kRegard = 1 - expf(-dt * 22);               // saccades rapides
  regardX = approche(regardX, regardCibleX, kRegard);
  regardY = approche(regardY, regardCibleY, kRegard);

  ImageOeil im;
  im.forme = forme;
  im.regardX = regardX + sinf(t * 0.0031f) * 1.2f; // minuscules tremblements, comme un vrai œil
  im.regardY = regardY + sinf(t * 0.0023f + 1) * 1.0f;
  im.fermeture = fermetureClignement(t);
  im.respiration = sinf(t * 0.0016f) * 3.0f;
  im.cote = COTE;
  im.retourne = ECRAN_RETOURNE;
  afficher(im);

  comptageImages++;
  if (t - debutComptage >= 10000) {
    Serial.printf("%.1f images/s\n", comptageImages * 1000.0f / (t - debutComptage));
    comptageImages = 0; debutComptage = t;
  }
}
