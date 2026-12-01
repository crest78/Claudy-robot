// =====================================================================
//  Claudy — VISAGE animé sur 3 dalles (192x64)
//
//  - Deux grands yeux arrondis qui clignent tout seuls et regardent autour
//  - Expressions : neutre, content, triste, fâché, surpris, endormi, curieux
//  - Transitions douces entre expressions
//  - Mode démo : change d'expression toutes les ~6 s
//  - Pixel, le chat acolyte, sur la dalle de droite (acolyte.h)
//  - Répliques en texte défilant entre Claudy et Pixel (repliques.h)
//  - Décor animé selon l'humeur : pluie, flammes, étoiles... (decor.h)
//
//  Moniteur série (115200), une lettre suffit :
//    n neutre  c content  t triste  f fache  s surpris  e endormi  q curieux
//    b cligner  d mode demo on/off  + / - luminosite
//    r une replique   1 acolyte on/off   2 repliques on/off   3 decor on/off
//
//  Pilotage par la bouche (cerveau) de Claudy : messages ESP-NOW
//  définis dans firmware/commun/claudy_messages.h. Dès qu'un message
//  arrive, le mode démo s'arrête et le panneau obéit au cerveau.
//  L'adresse MAC du panneau s'affiche au démarrage dans le moniteur série.
// =====================================================================
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include "config_panneau.h"
#include "claudy_messages.h"

// ---------- Réglages du visage ----------
#define COULEUR_R 0          // couleur des yeux (cyan par défaut)
#define COULEUR_V 190
#define COULEUR_B 255
#define AVEC_BOUCHE 1        // 0 = seulement les yeux
// Extras, chacun activable / désactivable (aussi en direct par le port série)
#define AVEC_ACOLYTE   1     // Pixel le chat sur la dalle de droite
#define AVEC_REPLIQUES 1     // dialogues en texte défilant
#define AVEC_DECOR     1     // pluie, flammes, étoiles... selon l'humeur
#define CHANCE_REPLIQUE 50   // % de chances de lancer un dialogue à chaque changement d'humeur
#define IMAGES_PAR_SECONDE 50

// Sans acolyte, le visage occupe les 3 dalles (centre x=96, yeux à ±36).
// Avec l'acolyte, il se resserre sur les 2 dalles de gauche (centre x=64, yeux à ±30).
const int OEIL_Y   = 28;     // centre vertical des yeux
const int BOUCHE_Y = 56;
float centreVisage = ECRAN_LARGEUR / 2, ecartYeux = 36;   // animés en douceur

bool acolyteActif = AVEC_ACOLYTE, repliquesActives = AVEC_REPLIQUES, decorActif = AVEC_DECOR;

MatrixPanel_I2S_DMA* ecran = nullptr;
// On dessine d'abord dans une image en mémoire, puis on n'envoie
// aux dalles que les pixels qui ont changé : pas de scintillement.
GFXcanvas16 image(ECRAN_LARGEUR, ECRAN_HAUTEUR);
uint16_t* imagePrecedente = nullptr;

inline uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

uint8_t luminosite = LUMINOSITE_DEFAUT;
uint16_t couleurOeil, noir;

// ---------- Expressions ----------
// Mêmes numéros que ClaudyExpression (claudy_messages.h), pour toutes les cartes
enum Expression : uint8_t {
  NEUTRE = EXPR_NEUTRE, CONTENT = EXPR_CONTENT, TRISTE = EXPR_TRISTE, FACHE = EXPR_FACHE,
  SURPRIS = EXPR_SURPRIS, ENDORMI = EXPR_ENDORMI, CURIEUX = EXPR_CURIEUX, NB_EXPRESSIONS = EXPR_NB
};
const char* NOMS[NB_EXPRESSIONS] = { "neutre", "content", "triste", "fache", "surpris", "endormi", "curieux" };

// Paramètres d'un œil (tous animés en douceur)
struct Oeil {
  float largeur, hauteur;   // taille en pixels
  float paupiereInt;        // descente de la paupière côté nez (fâché)
  float paupiereExt;        // descente de la paupière côté extérieur (triste)
  float joue;               // découpe par le bas (content : yeux en arc ^^)
};
struct Visage {
  Oeil g, d;
  float bouche;             // >0 sourire, <0 moue
  float boucheO;            // >0 bouche ronde (surpris)
};

Visage actuel, cible;
Expression expression = NEUTRE;

#include "decor.h"
#include "acolyte.h"
#include "repliques.h"

int largeurZoneClaudy() { return acolyteActif ? ECRAN_LARGEUR - DALLE_LARGEUR : ECRAN_LARGEUR; }

Visage visagePour(Expression e) {
  Oeil base = { 40, 40, 0, 0, 0 };
  Visage v = { base, base, 0, 0 };
  switch (e) {
    case NEUTRE:  v.bouche = 1.5; break;
    case CONTENT: v.g.joue = v.d.joue = 18; v.bouche = 5; break;
    case TRISTE:  v.g.paupiereExt = v.d.paupiereExt = 16; v.g.hauteur = v.d.hauteur = 34; v.bouche = -4; break;
    case FACHE:   v.g.paupiereInt = v.d.paupiereInt = 18; v.bouche = -2.5; break;
    case SURPRIS: v.g.largeur = v.d.largeur = 46; v.g.hauteur = v.d.hauteur = 48; v.boucheO = 5; break;
    case ENDORMI: v.g.hauteur = v.d.hauteur = 6; v.g.largeur = v.d.largeur = 42; v.bouche = 0; break;
    case CURIEUX: v.g.hauteur = 30; v.d.largeur = 44; v.d.hauteur = 46; v.bouche = 0.5; break;
    default: break;
  }
  return v;
}

void changerExpression(Expression e) {
  expression = e;
  cible = visagePour(e);
  Serial.printf("Expression : %s\n", NOMS[e]);
  decorChangerHumeur(e, largeurZoneClaudy());
  acolyteChangerHumeur(e, millis());
  if (repliquesActives && !dialogueEnCours() && random(100) < CHANCE_REPLIQUE) lancerDialogue(e);
}

// ---------- Regard et clignement ----------
float regardX = 0, regardY = 0, regardCibleX = 0, regardCibleY = 0;
uint32_t prochainRegard = 0, prochainClin = 0, debutClin = 0;
bool clignement = false;
const uint32_t DUREE_CLIN = 160;   // ms

bool modeDemo = true;
uint32_t prochaineDemo = 0;
bool regardImpose = false;

// ---------- Réception ESP-NOW ----------
// Le message arrive dans une tâche Wi-Fi : on le range, loop() l'applique.
volatile bool messageRecu = false;
ClaudyMessage dernierMessage;
portMUX_TYPE verrouMessage = portMUX_INITIALIZER_UNLOCKED;

void surReception(const uint8_t* mac, const uint8_t* donnees, int taille) {
  if (taille != sizeof(ClaudyMessage)) return;
  const ClaudyMessage* m = (const ClaudyMessage*)donnees;
  if (m->magic != CLAUDY_MSG_MAGIC || m->version != CLAUDY_MSG_VERSION) return;
  if (m->cible != CIBLE_TOUS && m->cible != CIBLE_PANNEAU) return;
  portENTER_CRITICAL(&verrouMessage);
  dernierMessage = *m;
  messageRecu = true;
  portEXIT_CRITICAL(&verrouMessage);
}

void demarrerEspNow() {
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  esp_wifi_set_channel(CLAUDY_CANAL_ESPNOW, WIFI_SECOND_CHAN_NONE);
  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW : echec d'initialisation (commandes serie seulement)");
    return;
  }
  esp_now_register_recv_cb(surReception);
  Serial.printf("ESP-NOW pret, canal %d. MAC du panneau : %s\n",
                CLAUDY_CANAL_ESPNOW, WiFi.macAddress().c_str());
}

float approche(float a, float b, float k) { return a + (b - a) * k; }
void approcheOeil(Oeil& a, const Oeil& b, float k) {
  a.largeur = approche(a.largeur, b.largeur, k);
  a.hauteur = approche(a.hauteur, b.hauteur, k);
  a.paupiereInt = approche(a.paupiereInt, b.paupiereInt, k);
  a.paupiereExt = approche(a.paupiereExt, b.paupiereExt, k);
  a.joue = approche(a.joue, b.joue, k);
}

// Facteur d'ouverture 1 -> 0 -> 1 pendant un clignement
float ouvertureClin(uint32_t t) {
  if (!clignement) return 1.0f;
  uint32_t dt = t - debutClin;
  if (dt >= DUREE_CLIN) { clignement = false; return 1.0f; }
  float p = (float)dt / DUREE_CLIN;               // 0..1
  float f = p < 0.5f ? 1 - p * 2 : (p - 0.5f) * 2; // 1 -> 0 -> 1
  return max(f, 0.08f);
}

// ---------- Dessin ----------
// cote = -1 pour l'œil gauche, +1 pour l'œil droit (le nez est au milieu)
void dessinerOeil(int cx, int cy, const Oeil& o, float ouverture, int cote) {
  int w = (int)o.largeur;
  int h = max(2, (int)(o.hauteur * ouverture));
  int x0 = cx - w / 2;
  int y0 = cy - h / 2;
  int r = min(w, h) / 4;
  image.fillRoundRect(x0, y0, w, h, r, couleurOeil);

  // Paupières en biais (fâché / triste) : un quadrilatère noir par-dessus
  float pi = o.paupiereInt * ouverture, pe = o.paupiereExt * ouverture;
  if (pi > 0.5f || pe > 0.5f) {
    int xInt = (cote < 0) ? x0 + w : x0 - 1;  // côté nez
    int xExt = (cote < 0) ? x0 - 1 : x0 + w;  // côté extérieur
    int haut = y0 - 2;
    image.fillTriangle(xInt, haut, xExt, haut, xExt, y0 + (int)pe, noir);
    image.fillTriangle(xInt, haut, xExt, y0 + (int)pe, xInt, y0 + (int)pi, noir);
  }
  // Joues (content) : on « mange » le bas de l'œil avec une forme arrondie
  if (o.joue > 0.5f) {
    int j = (int)(o.joue * ouverture);
    image.fillRoundRect(x0 - 2, y0 + h - j, w + 4, h, r + 4, noir);
  }
}

void dessinerBouche(const Visage& v, uint32_t t) {
#if AVEC_BOUCHE
  const int BOUCHE_X = (int)centreVisage;
  if (orateur == ORATEUR_CLAUDY) {            // il parle : la bouche s'ouvre et se ferme
    int h = 2 + (int)(fabsf(sinf(t / 90.0f)) * 5);
    image.fillRoundRect(BOUCHE_X - 7, BOUCHE_Y - h / 2, 14, h, 2, couleurOeil);
    return;
  }
  if (v.boucheO > 0.5f) {
    int r = (int)v.boucheO;
    image.fillCircle(BOUCHE_X, BOUCHE_Y, r, couleurOeil);
    image.fillCircle(BOUCHE_X, BOUCHE_Y, max(0, r - 2), noir);
    return;
  }
  const int demi = 12;
  for (int dx = -demi; dx <= demi; dx++) {
    float u = (float)dx / demi;
    int y = BOUCHE_Y + (int)roundf(v.bouche * (1 - u * u)) - (int)(v.bouche / 2);
    image.drawPixel(BOUCHE_X + dx, y, couleurOeil);
    image.drawPixel(BOUCHE_X + dx, y + 1, couleurOeil);
  }
#endif
}

void envoyerImage() {
  uint16_t* px = image.getBuffer();
  const int n = ECRAN_LARGEUR * ECRAN_HAUTEUR;
  for (int i = 0; i < n; i++) {
    if (px[i] != imagePrecedente[i]) {
      imagePrecedente[i] = px[i];
      int x = i % ECRAN_LARGEUR, y = i / ECRAN_LARGEUR;
#if ECRAN_RETOURNE
      x = ECRAN_LARGEUR - 1 - x; y = ECRAN_HAUTEUR - 1 - y;
#endif
      ecran->drawPixel(x, y, px[i]);
    }
  }
}

// ---------- Programme ----------
void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n=== Claudy : visage ===");
  ecran = creerAfficheur();
  couleurOeil = ecran->color565(COULEUR_R, COULEUR_V, COULEUR_B);
  noir = 0;
  imagePrecedente = (uint16_t*)calloc(ECRAN_LARGEUR * ECRAN_HAUTEUR, sizeof(uint16_t));

  actuel = cible = visagePour(NEUTRE);
  actuel.g.hauteur = actuel.d.hauteur = 2;  // les yeux « s'ouvrent » au démarrage
  randomSeed(esp_random());
  prochainClin = millis() + 1500;
  prochainRegard = millis() + 1000;
  prochaineDemo = millis() + 6000;
  demarrerEspNow();
}

void appliquerMessage() {
  if (!messageRecu) return;
  ClaudyMessage m;
  portENTER_CRITICAL(&verrouMessage);
  m = dernierMessage;
  messageRecu = false;
  portEXIT_CRITICAL(&verrouMessage);

  if (m.expression < EXPR_NB) { modeDemo = false; changerExpression((Expression)m.expression); }
  switch (m.action) {
    case ACTION_CLIGNER:  clignement = true; debutClin = millis(); break;
    case ACTION_DEMO_ON:  modeDemo = true;  break;
    case ACTION_DEMO_OFF: modeDemo = false; break;
    case ACTION_REPLIQUE: if (!dialogueEnCours()) lancerDialogue(expression); break;
    default: break;
  }
  if (m.luminosite > 0) { luminosite = m.luminosite; ecran->setBrightness8(luminosite); }
  regardImpose = m.regardImpose;
  if (regardImpose) {
    regardCibleX = constrain((int)m.regardX, -100, 100) * 14 / 100;
    regardCibleY = constrain((int)m.regardY, -100, 100) * 5 / 100;
  }
}

void lireSerie() {
  while (Serial.available()) {
    char c = Serial.read();
    switch (c) {
      case 'n': changerExpression(NEUTRE);  modeDemo = false; break;
      case 'c': changerExpression(CONTENT); modeDemo = false; break;
      case 't': changerExpression(TRISTE);  modeDemo = false; break;
      case 'f': changerExpression(FACHE);   modeDemo = false; break;
      case 's': changerExpression(SURPRIS); modeDemo = false; break;
      case 'e': changerExpression(ENDORMI); modeDemo = false; break;
      case 'q': changerExpression(CURIEUX); modeDemo = false; break;
      case 'b': clignement = true; debutClin = millis(); break;
      case 'r': if (!dialogueEnCours()) lancerDialogue(expression); break;
      case '1': acolyteActif = !acolyteActif; decorChangerHumeur(expression, largeurZoneClaudy());
                Serial.printf("Acolyte : %s\n", acolyteActif ? "oui" : "non"); break;
      case '2': repliquesActives = !repliquesActives; Serial.printf("Repliques : %s\n", repliquesActives ? "oui" : "non"); break;
      case '3': decorActif = !decorActif; Serial.printf("Decor : %s\n", decorActif ? "oui" : "non"); break;
      case 'd': modeDemo = !modeDemo; Serial.printf("Mode demo : %s\n", modeDemo ? "oui" : "non"); break;
      case '+': case '-': {
        int v = luminosite + (c == '+' ? 10 : -10);
        luminosite = constrain(v, 5, 255);
        ecran->setBrightness8(luminosite);
        Serial.printf("Luminosite : %d/255\n", luminosite);
        break;
      }
    }
  }
}

void loop() {
  static uint32_t derniereImage = 0;
  uint32_t t = millis();
  lireSerie();
  appliquerMessage();
  if (t - derniereImage < 1000 / IMAGES_PAR_SECONDE) return;
  derniereImage = t;

  // Mode démo : une expression au hasard de temps en temps
  if (modeDemo && t > prochaineDemo && !dialogueEnCours()) {
    Expression e = (expression == NEUTRE) ? (Expression)random(1, NB_EXPRESSIONS) : NEUTRE;
    changerExpression(e);
    prochaineDemo = t + (e == NEUTRE ? random(4000, 8000) : random(2500, 4000));
  }
  // Clignement automatique (pas quand il dort)
  if (expression != ENDORMI && !clignement && t > prochainClin) {
    clignement = true; debutClin = t;
    prochainClin = t + random(2000, 6000);
    if (random(5) == 0) prochainClin = t + 300;   // parfois un double clin
  }
  // Regard qui se promène
  if (orateur == ORATEUR_PIXEL) {              // Claudy écoute Pixel : il le regarde
    regardCibleX = 14; regardCibleY = 3;
  } else if (!regardImpose && t > prochainRegard) {
    bool centre = random(3) == 0 || expression == ENDORMI;
    regardCibleX = centre ? 0 : random(-14, 15);
    regardCibleY = centre ? 0 : random(-5, 6);
    prochainRegard = t + random(1200, 4000);
  }

  // Animation douce vers la cible
  approcheOeil(actuel.g, cible.g, 0.2f);
  approcheOeil(actuel.d, cible.d, 0.2f);
  actuel.bouche = approche(actuel.bouche, cible.bouche, 0.2f);
  actuel.boucheO = approche(actuel.boucheO, cible.boucheO, 0.2f);
  regardX = approche(regardX, regardCibleX, 0.25f);
  regardY = approche(regardY, regardCibleY, 0.25f);
  centreVisage = approche(centreVisage, largeurZoneClaudy() / 2.0f, 0.1f);
  ecartYeux = approche(ecartYeux, acolyteActif ? 30 : 36, 0.1f);

  // Respiration légère quand il dort
  float ouverture = ouvertureClin(t);
  int respir = (expression == ENDORMI) ? (int)(sinf(t / 600.0f) * 2) : 0;

  image.fillScreen(noir);
  if (decorActif) decorMettreAJourEtDessiner(t);          // le décor d'abord, derrière
  int dx = (int)regardX, dy = (int)regardY + respir;
  int cx = (int)centreVisage, e = (int)ecartYeux;
  dessinerOeil(cx - e + dx, OEIL_Y + dy, actuel.g, ouverture, -1);
  dessinerOeil(cx + e + dx, OEIL_Y + dy, actuel.d, ouverture, +1);
  dessinerBouche(actuel, t);
  if (acolyteActif) {
    acolyteParle = (orateur == ORATEUR_PIXEL);
    acolyteDessiner(t);
  }
  repliquesMettreAJourEtDessiner(t, acolyteActif);       // le texte par-dessus tout
  envoyerImage();
}
