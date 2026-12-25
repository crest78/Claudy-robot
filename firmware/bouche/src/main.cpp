// =====================================================================
//  Claudy — firmware de la BOUCHE (Waveshare ESP32-S3-Touch-LCD-1.9)
//
//  - Une bouche lumineuse dans le style des yeux (même couleur que l'iris,
//    même reflet), avec des clins d'œil aux dessins animés des années 50-60 :
//    sourire en D avec dents et langue, fossettes en parenthèses, bouche
//    en « o », grimace aux dents serrées, bouche de citrouille...
//  - Elle suit l'œil gauche (ESP-NOW) : même humeur, mêmes animations, au
//    même moment, et elle glisse un peu du côté où Claudy regarde.
//  - Elle parle : le cerveau lui envoie le volume de la voix (ClaudyParoleMsg)
//    et les lèvres bougent avec. En démo, Claudy marmonne de temps en temps.
//  - Toucher la bouche : on la chatouille, tout le visage réagit.
//    Appui long : un bisou (yeux en cœur).
//    Glisser le doigt d'un bout à l'autre de la bouche : style de visage
//    suivant / précédent (commun/styles_visage.h), pour tout le visage.
//  - Les messages envoyés au panneau LED (appli : « Message qui défile »)
//    défilent aussi dans la bouche (texte_bouche.h).
//  - Les objets des voyages (balle, luciole, comète, bisou : voyages.h)
//    passent des yeux à la bouche, qui les avale.
//  - Sans les yeux, elle vit sa vie toute seule.
//
//  Moniteur série (115200) :
//    n c t f s e q  -> neutre, content, triste, fâché, surpris, endormi, curieux
//    a<numéro>  jouer une animation (ex. a4 = pompette)   x arrêter
//    p parler 4 secondes (pour de faux)   d démo on/off
//    + / - luminosité   r tourner l'image de 180°   ? état
//    w / W style suivant / précédent   v<numéro> choisir un style
//    #wifi Box|motdepasse   #wled 192.168.x.y   dalles LED WLED (pont_wled.h)
//    #texte Bonjour !   faire défiler un message (comme le message de l'appli)
// =====================================================================
#include <Arduino.h>
#include <Wire.h>
#include <Preferences.h>
#include <Arduino_GFX_Library.h>
#include "config_bouche.h"
#include "claudy_envoi.h"
#include "claudy_canal.h"       // suit le canal du cerveau (ou mène, si reliée à la box)
#include "claudy_fluide.h"      // images par seconde
#define CLAUDY_MAJ_CARTE MAJ_BOUCHE
#define CLAUDY_MAJ_TRACE        // elle perd parfois le Wi-Fi pendant l'envoi (25 déc.) : garder de quoi comprendre
#include "claudy_maj.h"         // mise à jour par Wi-Fi (réveillée par l'appli, via le cerveau ou la base)
#include "ecran_maj.h"
#include "animations_bouche.h"
#include "parole.h"
#include "imu_bouche.h"
#include "pont_wled.h"
#include "texte_bouche.h"     // messages qui défilent dans la bouche
#include "jeux_dessin.h"      // jeux tactiles (l'œil gauche arbitre)

Arduino_DataBus* bus = new Arduino_ESP32SPI(PIN_LCD_DC, PIN_LCD_CS, PIN_LCD_SCK, PIN_LCD_MOSI, GFX_NOT_DEFINED);
Arduino_ST7789* ecran = new Arduino_ST7789(bus, PIN_LCD_RST, ROTATION_ECRAN, true /* ips */,
                                           170, 320, 35, 0, 35, 0);

uint16_t* image = nullptr;          // 320 x 170, toute l'image
DessinBouche dessin, dessinHaut;      // un par cœur (voir dessinerA2)
SET_LOOP_TASK_STACK_SIZE(16 * 1024);  // le dessin prépare ses tables sur la pile
AnimateurBouche animateur;
Parole parole;
Preferences prefs;
ImuBouche imu;
PontWled wled;            // prévient les dalles LED (WLED) de ce que fait le visage
TexteBouche texte;        // message de l'appli qui défile dans la bouche
// L'heure (envoyée par la télécommande ou le cerveau), pour l'animation « heure »
bool heureConnue = false; uint8_t heureH = 0, heureM = 0; uint32_t heureRecueMs = 0;
char texteFixe[8] = "";              // texte immobile affiché en ce moment (l'heure, un jeu)

// ---- État ----
uint8_t humeur = EXPR_NEUTRE;
FormeBouche forme;
uint8_t luminosite = LUMINOSITE_DEPART;
uint8_t rotation = ROTATION_ECRAN;
uint8_t styleCourant = 0;           // style du visage (le même que les yeux)
bool demo = true;
uint32_t prochaineHumeurDemo = 0, prochaineAnimDemo = 0, prochainBlabla = 0;
float regardX = 0, regardY = 0, regardCibleX = 0, regardCibleY = 0;   // pixels
float inclX = 0, inclCibleX = 0;
uint32_t derniereSynchro = 0;
bool synchroVue = false;
uint8_t dernierAnimSeq = 0;
uint32_t derniereAnimLancee = 0; uint8_t derniereAnimId = 0;
uint32_t dernierImage = 0;
bool toutEnvoyer = true;             // l'écran a été effacé ou tourné : on renvoie tout
float fondu = 0;                    // allumage en douceur

// jeux tactiles
JeuEcran jeu;
bool jeuAffiche = false;             // le jeu prend tout l'écran à la place de la bouche
uint8_t jeuTouches = 0, jeuTouchesEvt = 0;

// tactile
bool tactileOk = false;
uint8_t tapotements = 0, gesteSeq = 0, geste = GESTE_AUCUN;
uint32_t dernierEnvoiTactile = 0;

uint32_t alea = 0xC1A0D1;
float hasard(float a, float b) {
  alea ^= alea << 13; alea ^= alea >> 17; alea ^= alea << 5;
  return a + (b - a) * ((alea & 0xFFFFFF) / 16777216.0f);
}

bool yeuxPresents() { return synchroVue && millis() - derniereSynchro < SANS_YEUX_MS; }

// ---------------------------------------------------------------------
//  Rétroéclairage
// ---------------------------------------------------------------------
void appliquerLuminosite(uint8_t l) {
  uint8_t v = RETRO_ACTIF_BAS ? 255 - l : l;
  ledcWrite(0, v);
}

// ---------------------------------------------------------------------
//  Humeurs et animations
// ---------------------------------------------------------------------
void changerHumeur(uint8_t h) {
  if (h >= EXPR_NB) return;
  humeur = h;
  wled.humeur(h);
}

void changerStyle(int n, bool memoriser = true) {
  if (n < 0 || n > STYLE_BARATINEUR) n = (n + NB_STYLES_CHOIX) % NB_STYLES_CHOIX;
  if (styleLibre(n)) n = 0;                              // visage retiré : Claudy
  if (n == STYLE_BARATINEUR) memoriser = false;          // de passage : jamais son visage de départ
  if (n == styleCourant) return;
  styleCourant = n;
  if (memoriser) prefs.putUChar("style", styleCourant);
  Serial.printf("Style %d : %s\n", styleCourant, STYLES_VISAGE[styleCourant].nom);
}

// Suivant ou précédent, parmi ceux qu'on choisit
void styleVoisin(int sens) { changerStyle(styleApres(styleCourant, sens)); }

void jouerAnimation(uint8_t a, uint32_t dureeMs = 0, uint32_t graine = 0) {
  if (a >= ANIM_NB || claudyAnimLibre(a) || jeuAffiche) return;
  derniereAnimId = a; derniereAnimLancee = millis();
  animateur.lancer(a, millis(), dureeMs, graine);
  wled.animation(a);
  if (a != ANIM_AUCUNE) Serial.printf("Animation : %s\n", NOMS_ANIMS[a]);
}

// ---------------------------------------------------------------------
//  ESP-NOW : réception (dans une file, traitée dans loop)
// ---------------------------------------------------------------------
struct Recu {
  uint8_t type;
  union { ClaudyMessage msg; ClaudyYeuxSync sync; ClaudyAnimationMsg anim; ClaudyParoleMsg parole; ClaudyStyleMsg style; ClaudyPanneauMsg panneau; ClaudyHeureMsg heure; ClaudyJeuEtat jeu; ClaudyPauseMsg pause; };
  uint8_t taille;
};
QueueHandle_t fileRecus;
ClaudyPauseEcran pauseMaj;           // une carte de Claudy se met à jour : tout le monde s'arrête (claudy_pause.h)

void surReception(const uint8_t* mac, const uint8_t* d, int n) {
  if (claudyCanalRecu(d, n)) return;   // balise du canal ESP-NOW
  if (claudyMajRecu(d, n)) return;     // ordre « mise à jour par Wi-Fi »
  Recu r;
  if (claudyPauseValide(d, n)) { r.type = 9; memcpy(&r.pause, d, n); }
  else if (n == sizeof(ClaudyMessage) && d[0] == CLAUDY_MSG_MAGIC) { r.type = 1; memcpy(&r.msg, d, n); }
  else if (n == sizeof(ClaudyYeuxSync) && d[0] == CLAUDY_SYNC_MAGIC) { r.type = 2; memcpy(&r.sync, d, n); }
  else if (n == sizeof(ClaudyAnimationMsg) && d[0] == CLAUDY_ANIM_MAGIC) { r.type = 3; memcpy(&r.anim, d, n); }
  else if (n == sizeof(ClaudyParoleMsg) && d[0] == CLAUDY_PAROLE_MAGIC) { r.type = 4; memcpy(&r.parole, d, n); }
  else if (n == sizeof(ClaudyStyleMsg) && d[0] == CLAUDY_STYLE_MAGIC) { r.type = 5; memcpy(&r.style, d, n); }
  else if (n == sizeof(ClaudyHeureMsg) && d[0] == CLAUDY_HEURE_MAGIC) { r.type = 7; memcpy(&r.heure, d, n); }
  else if (n == sizeof(ClaudyJeuEtat) && d[0] == CLAUDY_JEU_MAGIC && d[1] == CLAUDY_JEU_VERSION && d[2] == JEU_MSG_ETAT) { r.type = 8; memcpy(&r.jeu, d, n); }
  else if (d[0] == CLAUDY_PANNEAU_MAGIC && n >= (int)offsetof(ClaudyPanneauMsg, texte) && n <= (int)sizeof(ClaudyPanneauMsg)) {
    r.type = 6; memset(&r.panneau, 0, sizeof(r.panneau)); memcpy(&r.panneau, d, n);   // pour les dalles WLED
  }
  else return;
  r.taille = n;
  xQueueSend(fileRecus, &r, 0);
}

void appliquerMessage(const ClaudyMessage& m) {
  if (m.version != CLAUDY_MSG_VERSION) return;
  if (m.cible != CIBLE_TOUS && m.cible != CIBLE_BOUCHE) return;
  if (m.expression != EXPR_INCHANGEE && m.expression < EXPR_NB) { demo = false; changerHumeur(m.expression); }
  if (m.action == ACTION_DEMO_ON) { demo = true; prochaineHumeurDemo = millis(); }
  if (m.action == ACTION_DEMO_OFF) demo = false;
  if (m.luminosite) { luminosite = m.luminosite; appliquerLuminosite(luminosite); }
  if (m.regardImpose && !yeuxPresents()) {
    regardCibleX = m.regardX * SUIT_REGARD_X / 100.0f;
    regardCibleY = m.regardY * SUIT_REGARD_Y / 100.0f;
  }
}

void appliquerSynchro(const ClaudyYeuxSync& s) {
  if (s.version != CLAUDY_SYNC_VERSION || s.source != 0) return;   // on suit l'œil gauche
  bool premier = !synchroVue;
  synchroVue = true;
  derniereSynchro = millis();
  if (s.expression < EXPR_NB) changerHumeur(s.expression);
  if (s.style < NB_STYLES) changerStyle(s.style, false);   // (le grand spectacle change souvent de style)
  regardCibleX = s.regardX * SUIT_REGARD_X / 100.0f;
  regardCibleY = s.regardY * SUIT_REGARD_Y / 100.0f;
  inclCibleX = s.inclX;
  if (!premier && s.animSeq != dernierAnimSeq) {
    if (s.animation == ANIM_AUCUNE) animateur.arreter(millis());
    else if (!(s.animation == derniereAnimId && millis() - derniereAnimLancee < 600)) {
      uint32_t d = s.animDureeDs == CLAUDY_ANIM_EN_BOUCLE ? 0xFFFFFFFFu : (uint32_t)s.animDureeDs * 100;
      jouerAnimation(s.animation, d, s.animSeq);   // même graine que les yeux
    }
  }
  dernierAnimSeq = s.animSeq;
}

void appliquerAnimationRecue(const ClaudyAnimationMsg& m) {
  if (m.version != CLAUDY_ANIM_VERSION) return;
  if (m.cible != CIBLE_TOUS && m.cible != CIBLE_YEUX && m.cible != CIBLE_BOUCHE) return;
  demo = false;
  if (yeuxPresents() && m.cible != CIBLE_BOUCHE) return;   // l'œil gauche nous la passera, en même temps que lui
  if (m.animation == ANIM_AUCUNE) { animateur.arreter(millis()); return; }
  uint32_t d = m.dureeDs == CLAUDY_ANIM_EN_BOUCLE ? 0xFFFFFFFFu : (uint32_t)m.dureeDs * 100;
  jouerAnimation(m.animation, d);
}

void traiterRecus() {
  Recu r;
  while (xQueueReceive(fileRecus, &r, 0) == pdTRUE) {
    if (r.type == 9) { pauseMaj.recevoir(r.pause, millis()); continue; }
    if (pauseMaj.actif) continue;                    // en pause : plus rien d'autre ne compte
    switch (r.type) {
      case 1: appliquerMessage(r.msg); break;
      case 2: appliquerSynchro(r.sync); break;
      case 3: appliquerAnimationRecue(r.anim); break;
      case 4: if (r.parole.version == CLAUDY_PAROLE_VERSION)
                parole.recevoir(r.parole.ouverture, r.parole.voyelle, r.parole.parle, millis());
              break;
      case 5: // sans les yeux, la bouche change de style toute seule (sinon l'œil gauche nous le passe)
              if (r.style.version == CLAUDY_STYLE_VERSION && !yeuxPresents()) {
                uint8_t v = r.style.style;
                if (v == CLAUDY_STYLE_SUIVANT) styleVoisin(1);
                else if (v == CLAUDY_STYLE_PRECEDENT) styleVoisin(-1);
                else if (v < NB_STYLES) changerStyle(v);
              }
              break;
      case 6:
        wled.panneau(r.panneau, r.taille);
        // un message pour le panneau : la bouche l'écrit aussi
        if (r.panneau.version == CLAUDY_PANNEAU_VERSION && r.panneau.scene == SCENE_MESSAGE && r.panneau.texte[0]) {
          r.panneau.texte[CLAUDY_PANNEAU_TEXTE - 1] = 0;
          texte.afficher(r.panneau.texte, millis());
          Serial.printf("Message : %s\n", r.panneau.texte);
        }
        break;
      case 8: jeu.recevoir(r.jeu, millis()); break;
      case 7:
        if (r.heure.version == CLAUDY_HEURE_VERSION) {
          heureConnue = true; heureH = r.heure.heure; heureM = r.heure.minute;
          heureRecueMs = millis() - r.heure.seconde * 1000UL;
        }
        break;
    }
  }
}

// ---------------------------------------------------------------------
//  Tactile : on chatouille la bouche
// ---------------------------------------------------------------------
void envoyerTactile() {
  ClaudyYeuxSync s = {};
  s.magic = CLAUDY_SYNC_MAGIC; s.version = CLAUDY_SYNC_VERSION;
  s.expression = humeur; s.source = 2;
  s.tapotements = tapotements; s.gesteSeq = gesteSeq; s.geste = geste;
  s.style = styleCourant;
  esp_now_send(CLAUDY_DIFFUSION, (const uint8_t*)&s, sizeof(s));
  dernierEnvoiTactile = millis();
}

// Lit le CST816S : doigt posé ? et où (repère de la dalle : x 0..169, y 0..319)
bool lireDoigt(int& x, int& y) {
  Wire.beginTransmission(0x15);
  Wire.write(0x02);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((uint8_t)0x15, (uint8_t)5) != 5) return false;
  uint8_t b[5];
  for (int i = 0; i < 5; i++) b[i] = Wire.read();
  x = ((b[1] & 0x0F) << 8) | b[2];
  y = ((b[3] & 0x0F) << 8) | b[4];
  return (b[0] & 0x0F) > 0;
}

void reactionLocale(bool long_) {
  // Sans les yeux : la bouche réagit seule
  if (long_) jouerAnimation(ANIM_AMOUREUX);
  else {
    static const uint8_t R[] = { ANIM_RIRE, ANIM_HOQUET, ANIM_CLIN_OEIL, ANIM_LOUCHE, ANIM_SURSAUT };
    jouerAnimation(R[(int)hasard(0, 4.99f)]);
  }
}

// ---------------------------------------------------------------------
//  Jeux tactiles : la bouche dessine sa part et renvoie les appuis à l'œil gauche
// ---------------------------------------------------------------------
void jeuEnvoyerTouche() {
  ClaudyJeuTouche m = { CLAUDY_JEU_MAGIC, CLAUDY_JEU_VERSION, JEU_MSG_TOUCHE, ECR_BOUCHE, jeu.e.partie, jeuTouchesEvt, jeuTouches, 0, jeu.points };
  esp_now_send(CLAUDY_DIFFUSION, (const uint8_t*)&m, sizeof m);
}
void jeuDoigt(bool p, bool avant, int x, int y) {
  // dalle (debout, 170 x 320) -> image (couchée, 320 x 170)
  float X = rotation == 1 ? y : 319 - y, Y = rotation == 1 ? 169 - x : x;
  if (p && !avant) { jeu.poser(X, Y, millis()); jeuTouches++; jeuTouchesEvt = jeu.e.evtSeq; jeuEnvoyerTouche(); jeuEnvoyerTouche(); }
  else if (p) jeu.glisser(X, Y);
  else if (avant) jeu.lever();
}
void jeuBoucle() {
  static uint32_t envoi = 0;
  uint32_t m = millis();
  if (jeuAffiche && m - envoi >= 100) { envoi = m; jeuEnvoyerTouche(); }
  bool ouvert = jeu.ouvert(m);
  if (ouvert == jeuAffiche) return;
  if (ouvert) { animateur.arreter(m); texte.arreter(); }
  jeuAffiche = ouvert; toutEnvoyer = true;
  Serial.printf("Jeu %s\n", ouvert ? "ouvert" : "ferme");
}

void gererTactile() {
  if (!tactileOk) return;
  static uint32_t dernierLu = 0, debutAppui = 0;
  static bool pose = false, longFait = false;
  static int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
  if (millis() - dernierLu < 25) return;
  dernierLu = millis();
  int x, y;
  bool p = lireDoigt(x, y);
  static bool pendantJeu = false;          // ce doigt s'est posé pendant un jeu : pas de chatouille après
  if (jeuAffiche || pendantJeu) {
    if (jeuAffiche) jeuDoigt(p, pose && pendantJeu, x, y);
    pendantJeu = p; pose = p; longFait = true;
    return;
  }
  if (p && !pose) { debutAppui = millis(); longFait = false; x0 = x1 = x; y0 = y1 = y; }
  if (p) { x1 = x; y1 = y; }
  // Glissé le long de la bouche (le grand côté de l'écran) : style suivant / précédent
  int dl = y1 - y0;
  if (!p && pose && !longFait && abs(dl) > 110 && abs(dl) > 2 * abs(x1 - x0)) {
    bool suivant = (dl > 0) == (rotation == 1);
    geste = suivant ? GESTE_STYLE_SUIVANT : GESTE_STYLE_PRECEDENT; gesteSeq++;
    envoyerTactile();
    if (!yeuxPresents()) { styleVoisin(suivant ? 1 : -1); jouerAnimation(ANIM_SURSAUT); }
    pose = p;
    return;
  }
  if (p && !longFait && abs(dl) < 40 && millis() - debutAppui > APPUI_LONG_MS) {
    longFait = true;
    geste = GESTE_APPUI_LONG; gesteSeq++;
    envoyerTactile();
    if (!yeuxPresents()) reactionLocale(true);
  }
  if (!p && pose && !longFait && millis() - debutAppui > 30) {
    tapotements++;
    envoyerTactile();
    if (!yeuxPresents()) reactionLocale(false);
  }
  pose = p;
  // un petit signe de vie, pour que l'œil gauche connaisse nos compteurs
  if (millis() - dernierEnvoiTactile > 1000) envoyerTactile();
}

// ---------------------------------------------------------------------
//  Démo : sans les yeux, la bouche vit sa vie
// ---------------------------------------------------------------------
void gererDemo() {
  uint32_t m = millis();
  if (jeuAffiche) { prochainBlabla = m + 6000; return; }
  if (BLABLA_DEMO && demo && (int32_t)(m - prochainBlabla) >= 0) {
    prochainBlabla = m + (uint32_t)(hasard(BLABLA_MIN_S, BLABLA_MAX_S) * 1000);
    if (!animateur.active() && humeur != EXPR_ENDORMI) parole.blabla(m, (uint32_t)hasard(1500, 4000));
  }
  if (!demo || yeuxPresents()) return;
  if ((int32_t)(m - prochaineHumeurDemo) >= 0) {
    prochaineHumeurDemo = m + DUREE_HUMEUR_DEMO;
    static const uint8_t H[] = { EXPR_NEUTRE, EXPR_CONTENT, EXPR_NEUTRE, EXPR_CURIEUX, EXPR_CONTENT,
                                 EXPR_SURPRIS, EXPR_TRISTE, EXPR_NEUTRE, EXPR_FACHE, EXPR_ENDORMI };
    changerHumeur(H[(int)hasard(0, 9.99f)]);
    regardCibleX = hasard(-1, 1) * SUIT_REGARD_X;
  }
  if ((int32_t)(m - prochaineAnimDemo) >= 0) {
    prochaineAnimDemo = m + (uint32_t)hasard(15000, 40000);
    if (!animateur.active() && !parole.parle(m)) jouerAnimation((uint8_t)hasard(1, ANIM_NB - 0.01f));
  }
}

// ---------------------------------------------------------------------
//  Clavier
// ---------------------------------------------------------------------
void etat() {
  Serial.printf("Humeur %s, animation %s, yeux %s, demo %s, luminosite %d, rotation %d\n",
                NOMS_HUMEURS_BOUCHE[humeur], NOMS_ANIMS[animateur.courante()],
                yeuxPresents() ? "connectes" : "absents", demo ? "oui" : "non", luminosite, rotation);
  Serial.printf("Style %d : %s\n", styleCourant, STYLES_VISAGE[styleCourant].nom);
  for (int i = 0; i < NB_STYLES; i++) Serial.printf("  v%-2d %s\n", i, STYLES_VISAGE[i].nom);
  Serial.println("Animations :");
  for (int i = 1; i < ANIM_NB; i++) Serial.printf("  a%-2d %s\n", i, NOMS_ANIMS[i]);
  wled.etat();
  claudyCanalEtat();
}

void lireClavier() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '#') {
      String l = Serial.readStringUntil('\n');
      if (l.startsWith("texte ")) { texte.afficher(l.c_str() + 6, millis()); continue; }
      wled.commande(l); claudyCanal().chercheur = !wled.wifiRegle(); continue;
    }
    const char* H = "nctfseq";
    const char* p = strchr(H, c);
    if (p && c) { demo = false; changerHumeur(p - H); Serial.printf("Humeur : %s\n", NOMS_HUMEURS_BOUCHE[humeur]); continue; }
    switch (c) {
      case 'a': { int n = Serial.parseInt(); if (n > 0 && n < ANIM_NB) jouerAnimation(n); break; }
      case 'x': animateur.arreter(millis()); break;
      case 'p': parole.blabla(millis(), 4000); Serial.println("Bla bla bla..."); break;
      case 'd': demo = !demo; Serial.printf("Demo : %s\n", demo ? "oui" : "non"); break;
      case '+': luminosite = min(255, luminosite + 25); appliquerLuminosite(luminosite); break;
      case '-': luminosite = max(10, luminosite - 25); appliquerLuminosite(luminosite); break;
      case 'w': if (yeuxPresents()) { geste = GESTE_STYLE_SUIVANT; gesteSeq++; envoyerTactile(); }
                else styleVoisin(1); break;
      case 'W': if (yeuxPresents()) { geste = GESTE_STYLE_PRECEDENT; gesteSeq++; envoyerTactile(); }
                else styleVoisin(-1); break;
      case 'v': { int n = Serial.parseInt(); if (!yeuxPresents()) changerStyle(n); break; }
      case 'r':
        rotation = rotation == 1 ? 3 : 1;
        ecran->setRotation(rotation);
        toutEnvoyer = true;
        prefs.putUChar("rotation", rotation);
        Serial.printf("Rotation : %d (memorisee)\n", rotation);
        break;
      case '?': etat(); break;
      default: break;
    }
  }
}

// ---------------------------------------------------------------------
//  Image
// ---------------------------------------------------------------------
ClaudyFluide fluide;                 // images par seconde, dites au cerveau (route /qui)

// Envoie seulement ce qui a changé depuis l'image d'avant : une image entière prend
// ~22 ms à passer, la bouche au repos n'en change qu'un petit morceau. Il n'y a pas
// la place de garder l'image d'avant : on garde une empreinte de chaque carré de 16 x 10.
void envoyerImage() {
  const int CL = 16, CH = 10, NX = BOUCHE_L / CL, NY = BOUCHE_H / CH;
  static uint32_t avant[NY][NX];
  int px0 = 0, px1 = -1, py0 = 0, py1 = 0;     // rectangle en attente, en carrés (px1 < px0 : aucun)
  auto envoyer = [&]() {
    if (px1 < px0) return;
    int X = px0 * CL, Y = py0 * CH, W = (px1 - px0 + 1) * CL, Hh = (py1 - py0 + 1) * CH;
    if (W == BOUCHE_L) { ecran->draw16bitRGBBitmap(0, Y, image + Y * BOUCHE_L, BOUCHE_L, Hh); return; }
    ecran->startWrite();
    ecran->writeAddrWindow(X, Y, W, Hh);
    for (int l = 0; l < Hh; l++) ecran->writePixels(image + (Y + l) * BOUCHE_L + X, W);
    ecran->endWrite();
  };
  for (int j = 0; j < NY; j++) {
    int a = NX, b = -1;                        // ce qui a changé dans cette rangée de carrés
    for (int i = 0; i < NX; i++) {
      uint32_t h = 2166136261u;
      for (int l = 0; l < CH; l++) {
        const uint32_t* p = (const uint32_t*)(image + (j * CH + l) * BOUCHE_L + i * CL);
        for (int k = 0; k < CL / 2; k++) { h = (h ^ p[k]) * 16777619u; h ^= h >> 15; }
      }
      if (h == avant[j][i] && !toutEnvoyer) continue;
      avant[j][i] = h;
      if (i < a) a = i;
      b = i;
    }
    if (b < 0) { envoyer(); px0 = 0; px1 = -1; continue; }
    // Avec le rectangle du dessus si ça ne fait pas envoyer beaucoup de points pour rien
    int u0 = min(a, px0), u1 = max(b, px1), n = j - py0;
    if (px1 >= px0 && (u1 - u0 + 1) * (n + 1) <= (px1 - px0 + 1) * n + (b - a + 1) + 2) { px0 = u0; px1 = u1; py1 = j; }
    else { envoyer(); px0 = a; px1 = b; py0 = py1 = j; }
  }
  envoyer();
  toutEnvoyer = false;
}

// Les deux cœurs dessinent en même temps : l'un le haut de l'image, l'autre le bas.
// La limite se déplace un peu à chaque image pour qu'ils finissent ensemble.
const ImageBouche* imCommune = nullptr;     // nullptr = un jeu tactile
// Jeu tactile : chaque cœur prend la tranche suivante
int prochaineTranche = 0;
void jeuTranches() {
  const int H = 10;
  for (int y; (y = __atomic_fetch_add(&prochaineTranche, H, __ATOMIC_RELAXED)) < BOUCHE_H;) jeu.bande(image + y * BOUCHE_L, y, min(H, BOUCHE_H - y));
}
SemaphoreHandle_t semGo = nullptr, semFini = nullptr;
TaskHandle_t tacheHaut = nullptr;
int coupe = BOUCHE_H / 2;
uint32_t dureeHaut = 0;
void tacheDessin(void*) {
  for (;;) {
    xSemaphoreTake(semGo, portMAX_DELAY);
    uint32_t t = micros();
    if (imCommune) dessinHaut.dessiner(image, *imCommune, 0, coupe - 1);
    else jeuTranches();
    dureeHaut = micros() - t;
    xSemaphoreGive(semFini);
  }
}
void dessinerA2(const ImageBouche& im) {
  const uint8_t filtre = styleVisage(im.style).filtre;
  if (filtre == FIL_PIXEL || filtre == FIL_LED) coupe = 80;      // multiple de la taille des gros pixels
  imCommune = &im;
  xSemaphoreGive(semGo);
  uint32_t t = micros();
  dessin.dessiner(image, im, coupe, BOUCHE_H - 1);
  uint32_t bas = micros() - t;
  xSemaphoreTake(semFini, portMAX_DELAY);
  if (dureeHaut > bas + 300) coupe -= 2; else if (bas > dureeHaut + 300) coupe += 2;
  coupe = constrain(coupe, 30, BOUCHE_H - 30);
}

void dessinerImage() {
  uint32_t m = millis();
  float dt = (m - dernierImage) / 1000.0f;
  if (dt > 0.1f) dt = 0.1f;
  dernierImage = m;
  if (jeuAffiche) {
    uint32_t us0 = micros();
    jeu.preparer(m, dt);
    imCommune = nullptr; prochaineTranche = 0;
    xSemaphoreGive(semGo);
    jeuTranches();
    xSemaphoreTake(semFini, portMAX_DELAY);
    uint32_t us1 = micros();
    fluide.dessin(us1 - us0);
    envoyerImage();
    fluide.envoi(micros() - us1);
    return;
  }

  float k = 1 - expf(-dt / 0.09f);
  melangerForme(forme, formeBouche(humeur), k);
  regardX += (regardCibleX - regardX) * k * 0.8f;
  regardY += (regardCibleY - regardY) * k * 0.8f;
  inclX += (inclCibleX - inclX) * k * 0.5f;
  fondu += (1 - fondu) * (1 - expf(-dt / 0.4f));

  ImageBouche im;
  imageBoucheParDefaut(im);
  im.forme = forme;
  im.x = BOUCHE_L / 2.0f + regardX + inclX * 0.25f;
  im.y = BOUCHE_H / 2.0f + DECALAGE_Y + regardY + sinf(m * 0.0016f) * 1.5f;   // respire doucement
  im.angle = -inclX * 0.004f;
  // Sans les yeux, la bouche utilise son propre gyroscope (montée debout)
  if (IMU_ACTIF && imu.ok) {
    imu.majRoulis(dt, IMU_RETOUR_S);
    if (!yeuxPresents()) im.angle = imu.roulis * 0.6f * (IMU_INVERSER ? -1 : 1);
  }
  im.eclat = fondu;
  im.style = styleCourant;
  if (humeur == EXPR_FACHE) im.modeDents = DENTS_SEPAREES;
  if (!animateur.bloqueParole()) parole.appliquer(m, dt, im);
  animateur.appliquer(m, dt, im);
  agrandirBouche(im, ECHELLE_BOUCHE);
  uint32_t us0 = micros();
  dessinerA2(im);

  // Texte immobile à la place de la bouche : l'heure (si on la connaît), ou un jeu
  char voulu[8] = "";
  if (animateur.courante() == ANIM_HEURE && heureConnue) {
    uint32_t ecoule = (millis() - heureRecueMs) / 60000;
    int h = (heureH + (heureM + ecoule) / 60) % 24, mi = (heureM + ecoule) % 60;
    snprintf(voulu, sizeof voulu, "%02d:%02d", h, mi);
  } else if (!animateur.texte(m, voulu, sizeof voulu)) voulu[0] = 0;
  if (strcmp(voulu, texteFixe)) {
    if (voulu[0]) texte.afficherFixe(voulu, m); else texte.arreter();
    strcpy(texteFixe, voulu);
  }
  // Un message qui défile remplace la bouche le temps de passer
  if (texte.actif(m)) {
    float r = im.forme.r, v = im.forme.v, b = im.forme.b;
    couleurStyle(STYLES_VISAGE[styleCourant].palette, r, v, b);
    texte.dessiner(image, BOUCHE_L, BOUCHE_H, m, r, v, b);
  }
  uint32_t us1 = micros();
  fluide.dessin(us1 - us0);
  envoyerImage();
  fluide.envoi(micros() - us1);
}

// ---------------------------------------------------------------------
//  Mise à jour par Wi-Fi : texte + barre de progression
// ---------------------------------------------------------------------
// Le même écran sert quand c'est une AUTRE carte qui reçoit : tout Claudy est en pause (claudy_pause.h).
int ecritMaj = -1, carteMaj = -1, barreMaj = 0;
void ecranMaj(uint8_t etat, int pct, uint8_t carte) {
  const uint16_t BLEU = 0x2B7F, VERT = 0x27E8, ROUGE = 0xF8A2, GRIS = 0x4208, BLANC = 0xE73C;
  const int L = ecran->width(), H = ecran->height();
  const int genre = etat == MAJ_ECRAN_CONNEXION || etat == MAJ_ECRAN_PRETE ? 0 : etat == MAJ_ECRAN_RECOIT ? 1 : etat == MAJ_ECRAN_OK ? 2 : 3;
  if (genre != ecritMaj || carte != carteMaj || (genre == 1 && pct < barreMaj)) {
    ecritMaj = genre; carteMaj = carte; barreMaj = 0;
    appliquerLuminosite(200);
    ecran->fillScreen(0x0000);
    uint16_t encre = genre == 2 ? VERT : genre == 3 ? ROUGE : BLANC;
    auto rect = [&](int x, int y, int l, int h) { ecran->fillRect(x, y, l, h, encre); };
    ecranmaj::texte(rect, L / 2, 40, 4, genre == 2 ? "OK !" : genre == 3 ? "RATE" : "MISE ` JOUR");
    if (genre < 2) encre = BLEU;
    ecranmaj::texte(rect, L / 2, 134, 2, ecranmaj::nomCarte(carte));
    ecran->drawRect(20, 90, L - 40, 24, genre == 0 ? BLEU : GRIS);
  }
  int l = genre == 2 ? L - 44 : genre == 1 ? (L - 44) * constrain(pct, 0, 100) / 100 : 0, d = (L - 44) * barreMaj / 100;
  if (l > d) { ecran->fillRect(22 + d, 92, l - d, 20, VERT); barreMaj = genre == 2 ? 100 : pct; }
}
void dessinMaj(uint8_t etat, int pct) { ecranMaj(etat, pct, CLAUDY_MAJ_CARTE); }

// Cette carte-ci va recevoir son programme : elle rend au Wi-Fi tout ce qui ne sert plus (image 109 Ko, tâches 22 Ko).
// Sans retour : une mise à jour, réussie ou non, finit toujours par un redémarrage. L'écran, lui, est dessiné sans image.
void avantMaj() {
  uint32_t avant = claudyMajLibre_();
  claudyCanal().muet = true;               // la recherche de canal gênerait la connexion
  wled.arreter();
  if (tacheHaut) { vTaskDelete(tacheHaut); tacheHaut = nullptr; }   // appelé depuis loop() : elle attend, elle ne dessine pas
  free(image); image = nullptr;
  delay(20);                               // la tâche de repos rend les piles
  Serial.printf("[MAJ] memoire libre : %u -> %u\n", (unsigned)avant, (unsigned)claudyMajLibre_());
}

// Une autre carte se met à jour : la bouche s'arrête, et repart toute seule (10 s sans nouvelles, ou le cerveau dit « fini »)
bool pauseBoucle() {
  static bool avant = false;
  bool on = pauseMaj.tic(millis());
  if (on) {
    avant = true;
    bool recoit = pauseMaj.phase != PAUSE_ATTENTE;
    ecranMaj(recoit ? MAJ_ECRAN_RECOIT : MAJ_ECRAN_PRETE, recoit ? max<int>(0, pauseMaj.pct) : 0, pauseMaj.carte);
    if (millis() - dernierEnvoiTactile > 2000) envoyerTactile();      // « je suis là », pour /qui
    delay(10);
  } else if (avant) {
    avant = false; ecritMaj = -1;
    ecran->fillScreen(0x0000);
    appliquerLuminosite(luminosite);
    toutEnvoyer = true;
    prochainBlabla = millis() + 6000;
    Serial.println("Mise a jour finie : je reprends");
  }
  return on;
}

// ---------------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  Serial.setTimeout(400);
  delay(300);
  Serial.printf("\nClaudy : BOUCHE (messages rev %d)\n", CLAUDY_MESSAGES_REVISION);

  // rétroéclairage éteint pendant le démarrage
  ledcSetup(0, 5000, 8);
  ledcAttachPin(PIN_LCD_BL, 0);
  appliquerLuminosite(0);

  prefs.begin("claudy", false);
  rotation = prefs.getUChar("rotation", ROTATION_ECRAN);
  if (rotation != 1 && rotation != 3) rotation = ROTATION_ECRAN;
  styleCourant = prefs.getUChar("style", 0);
  if (styleCourant >= NB_STYLES_CHOIX || styleLibre(styleCourant)) styleCourant = 0;

  image = (uint16_t*)heap_caps_malloc(BOUCHE_L * BOUCHE_H * 2, MALLOC_CAP_8BIT | MALLOC_CAP_INTERNAL);
  if (!image) image = (uint16_t*)malloc(BOUCHE_L * BOUCHE_H * 2);
  semGo = xSemaphoreCreateBinary(); semFini = xSemaphoreCreateBinary();
  xTaskCreatePinnedToCore(tacheDessin, "dessin", 16 * 1024, nullptr, 1, &tacheHaut, 0);
  if (!ecran->begin(VITESSE_SPI)) Serial.println("Ecran : echec d'initialisation");
  ecran->setRotation(rotation);
  ecran->fillScreen(0x0000);
  appliquerLuminosite(luminosite);

  if (TACTILE_ACTIF) {
    pinMode(PIN_TOUCH_RST, OUTPUT);
    digitalWrite(PIN_TOUCH_RST, LOW); delay(10);
    digitalWrite(PIN_TOUCH_RST, HIGH); delay(60);
    Wire.begin(PIN_TOUCH_SDA, PIN_TOUCH_SCL, 400000);
    Wire.beginTransmission(0x15);
    tactileOk = Wire.endTransmission() == 0;
    Serial.printf("Tactile : %s\n", tactileOk ? "OK" : "absent (il dort peut-etre : on reessaiera)");
    if (tactileOk) { Wire.beginTransmission(0x15); Wire.write(0xFE); Wire.write(0x01); Wire.endTransmission(); }   // qu'il ne s'endorme plus : un appui bref compte
    tactileOk = true;   // le CST816S dort souvent au démarrage : il répond quand on le touche
  }
  if (IMU_ACTIF) {
    if (!TACTILE_ACTIF) Wire.begin(PIN_TOUCH_SDA, PIN_TOUCH_SCL, 400000);
    Serial.printf("Gyroscope : %s\n", imu.demarrer() ? "OK" : "absent");
  }

  claudyMajEcran = dessinMaj;
  claudyMajAvant = avantMaj;
  jeu.demarrer(ECR_BOUCHE, BOUCHE_L, BOUCHE_H, esp_random());
  fileRecus = xQueueCreate(16, sizeof(Recu));
  wled.demarrer(prefs);                    // Wi-Fi de la box (si réglé) avant ESP-NOW
  if (claudyEnvoiDemarrer()) {
    esp_now_register_recv_cb(surReception);
    // Reliée à la box (WLED) : son canal est celui de la box, elle ne cherche pas
    // et, une fois connectée, envoie la balise pour que les yeux la suivent.
    claudyCanalDemarrer(BALISE_BOUCHE, !wled.wifiRegle());
    Serial.printf("ESP-NOW pret (canal %d), adresse MAC %s\n", claudyCanalActuel(), WiFi.macAddress().c_str());
  } else Serial.println("ESP-NOW : echec (la bouche marche quand meme toute seule)");

  forme = formeBouche(EXPR_NEUTRE);
  forme.largeur = 10;                      // la bouche s'étire en s'allumant
  prochainBlabla = millis() + 6000;
  prochaineAnimDemo = millis() + 15000;
  dernierImage = millis();
  etat();
}

void loop() {
  if (claudyMajBoucle()) { toutEnvoyer = true; return; }   // mode « mise à jour par Wi-Fi »
  traiterRecus();
  if (pauseBoucle()) return;               // tout Claudy se met à jour
  static bool animAvant = false;           // fin d'animation : les dalles reviennent à l'humeur
  bool animMaintenant = animateur.active();
  if (animAvant && !animMaintenant) wled.finAnimation();
  wled.tic();
  animAvant = animMaintenant;
  lireClavier();
  gererTactile();
  jeuBoucle();
  gererDemo();
  dessinerImage();
  if (fluide.image(millis(), 2)) Serial.printf("%.1f images/s\n", fluide.ips());
  // ~60 images/s au maximum
  static uint32_t dernier = 0;
  uint32_t d = millis() - dernier;
  if (d < 16) delay(16 - d); else delay(1);
  dernier = millis();
}
