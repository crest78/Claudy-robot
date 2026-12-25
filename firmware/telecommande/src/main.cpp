// =====================================================================
//  Claudy — TÉLÉCOMMANDE DE POCHE (M5StickC Plus2)
//
//  Pilote les yeux de Claudy par ESP-NOW, avec exactement les messages
//  de commun/claudy_messages.h (ceux qu'enverra aussi le futur cerveau).
//
//  Boutons :
//    B (sur le côté)        -> mode suivant
//    A (gros bouton M5)     -> action du mode (appui court / appui long)
//    PWR (côté gauche)      -> appui court : son coupé / remis
//                              6 s : éteindre (coupure matérielle)
//
//  Modes :
//    HUMEURS   A : humeur suivante (envoyée tout de suite)   A long : démo
//    ANIMS     A : animation suivante, jouée tout de suite   A long : stop
//    PANNEAU   A : scène suivante du panneau LED (auto, visage, horloge,
//              aquarium, Pong, message, fête)   A long : voir l'écran
//              En Pong : pencher la télécommande = raquette de Claudy
//    REGARD    incliner la télécommande = les yeux suivent
//              A : recentrer   A long : inverser le sens
//    PARLER    garder A enfoncé et parler : Claudy écoute, puis réfléchit
//              (le son part vers le cerveau quand il existera)
//    TELE      A : allumer/éteindre la télé (infrarouge)   A long : marque
//    VISAGES   A : style de visage suivant (yeux + bouche)   A long : précédent
//  Partout : secouer = Claudy a le tournis !
//  L'heure (horloge RTC du Stick) part toutes les minutes vers le panneau
//  et les yeux. Mise à l'heure : moniteur série, T2026-12-24 18:30
// =====================================================================
#include <M5Unified.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <Preferences.h>
#include "claudy_envoi.h"
#include "claudy_canal.h"       // suit le canal du cerveau tout seul
#define CLAUDY_MAJ_CARTE MAJ_TELECOMMANDE
#include "claudy_maj.h"         // mise à jour par Wi-Fi (réveillée par l'appli, via le cerveau ou la base)
#include "styles_visage.h"
#include "visage.h"
#include "sons.h"
#include "tele_ir.h"

#define VERSION_TELECO "1.3"

// Mettre à 1 quand le cerveau saura recevoir la voix (ClaudyAudioPaquet)
#ifndef ENVOYER_AUDIO
#define ENVOYER_AUDIO 0
#endif

// ---------------------------------------------------------------------
//  Réglages
// ---------------------------------------------------------------------
static const uint32_t ECRAN_VEILLE_MS   = 45000;     // écran tamisé après 45 s sans rien
static const uint32_t EXTINCTION_MS     = 5 * 60000; // éteinte après 5 min (batterie 200 mAh)
static const uint8_t  LUMINOSITE        = 140;
static const float    SEUIL_SECOUSSE_G  = 2.1f;      // |accélération| au-dessus = coup
static const uint32_t PAUSE_TOURNIS_MS  = 4000;
static const float    INCLINAISON_MAX_G = 0.5f;      // ~30° = regard au bord
static const uint32_t DUREE_MAX_PAROLE_S = 8;

// ---------------------------------------------------------------------
//  Modes et listes
// ---------------------------------------------------------------------
enum Mode : uint8_t { MODE_HUMEURS, MODE_ANIMS, MODE_PANNEAU, MODE_REGARD, MODE_PARLER, MODE_TELE, MODE_VISAGES, MODE_NB };
static const char* NOMS_MODES[MODE_NB] = { "HUMEURS", "ANIMATIONS", "PANNEAU", "REGARD", "PARLER", "TELE", "VISAGES" };
static const uint16_t COUL_MODES[MODE_NB] = { 0xFD20, 0xA81F, 0xFFE0, 0x07FF, 0x07E0, 0xF81F, 0x5DFF };

// ---- Mode PANNEAU : scènes du panneau LED ----
struct InfoScene { const char* nom; uint8_t scene; const char* aideLong; };
static const InfoScene SCENES[] = {
  { "Auto",     SCENE_AUTO,     "A long : luminosite" },   // il vit sa vie (veille, nuit, fêtes)
  { "Visage",   SCENE_VISAGE,   "A long : luminosite" },
  { "Horloge",  SCENE_HORLOGE,  "A long : envoyer l'heure" },
  { "Aquarium", SCENE_AQUARIUM, "A long : luminosite" },
  { "Pong",     SCENE_PONG,     "A long : nouvelle partie" },
  { "Message",  SCENE_MESSAGE,  "A long : message suivant" },
  { "Fete",     SCENE_FETE,     "A long : fete suivante" },
};
static const uint8_t NB_SCENES = sizeof(SCENES) / sizeof(SCENES[0]);
// Messages perso : ajoute les tiens (64 caractères max, les accents passent sur le panneau)
static const char* MESSAGES[] = {
  "Bonjour tout le monde !",
  "Bienvenue a la maison !",
  "Bon appetit !",
  "A table !",
  "Bonne nuit, a demain !",
  "Joyeux anniversaire !",
  "Je t'aime !",
  "Une fois !",
  "Vive Claudy le robot !",
};
static const uint8_t NB_MESSAGES = sizeof(MESSAGES) / sizeof(MESSAGES[0]);
static const char* NOMS_FETES_T[FETE_NB] = { "du calendrier", "-", "Saint-Nicolas", "Nouvel An", "Saint-Valentin", "Halloween", "Anniversaire" };
static const uint8_t LUMINOSITES[] = { 15, 40, 80, 140 };

static const char* NOMS_HUMEURS[EXPR_NB] = { "Neutre", "Content", "Triste", "Fache", "Surpris", "Endormi", "Curieux" };

struct InfoAnim { const char* nom; uint8_t expression; uint8_t pupille; };
static const InfoAnim INFOS_ANIMS[ANIM_NB] = {
  { "Stop",        EXPR_NEUTRE,  PUP_NORMALE },
  { "Clin d'oeil", EXPR_CONTENT, PUP_NORMALE },
  { "Louche",      EXPR_NEUTRE,  PUP_NORMALE },
  { "Roule yeux",  EXPR_NEUTRE,  PUP_NORMALE },
  { "Pompette",    EXPR_CONTENT, PUP_SPIRALE },
  { "Tournis",     EXPR_SURPRIS, PUP_SPIRALE },
  { "Amoureux",    EXPR_CONTENT, PUP_COEUR },
  { "Ebloui",      EXPR_SURPRIS, PUP_ETOILE },
  { "Larmes",      EXPR_TRISTE,  PUP_LARME },
  { "Colere",      EXPR_FACHE,   PUP_NORMALE },
  { "Dodo",        EXPR_ENDORMI, PUP_NORMALE },
  { "Suit du yeux",EXPR_CURIEUX, PUP_NORMALE },
  { "Sursaut",     EXPR_SURPRIS, PUP_NORMALE },
  { "Neige",       EXPR_NEUTRE,  PUP_FLOCON },
  { "-",           EXPR_NEUTRE,  PUP_NORMALE },
  { "Hoquet",      EXPR_SURPRIS, PUP_NORMALE },
  { "Arc-en-ciel", EXPR_CONTENT, PUP_ETOILE },
  { "Feu d'artif.",EXPR_SURPRIS, PUP_ETOILE },
  { "Reflechit",   EXPR_CURIEUX, PUP_NORMALE },
  { "Ecoute",      EXPR_CURIEUX, PUP_NORMALE },
  { "Halloween",   EXPR_FACHE,   PUP_NORMALE },
  { "Boude",       EXPR_TRISTE,  PUP_NORMALE },
  { "Baille",      EXPR_ENDORMI, PUP_NORMALE },
  { "Rire",        EXPR_CONTENT, PUP_NORMALE },
  { "Eternue",     EXPR_SURPRIS, PUP_NORMALE },
  { "Glitch",      EXPR_SURPRIS, PUP_SPIRALE },
  { "Balle",       EXPR_SURPRIS, PUP_NORMALE },
  { "Luciole",     EXPR_CURIEUX, PUP_NORMALE },
  { "Comete",      EXPR_SURPRIS, PUP_ETOILE },
  { "Bisou volant",EXPR_CONTENT, PUP_COEUR },
  { "Question ?",  EXPR_CURIEUX, PUP_NORMALE },
  { "Exclamation", EXPR_SURPRIS, PUP_NORMALE },
  { "Heure",       EXPR_NEUTRE,  PUP_NORMALE },
  { "Musique",     EXPR_CONTENT, PUP_NORMALE },
  { "Chargement",  EXPR_NEUTRE,  PUP_NORMALE },
  { "Hypnose",     EXPR_SURPRIS, PUP_SPIRALE },
  { "Radar",       EXPR_CURIEUX, PUP_NORMALE },
  { "Lave",        EXPR_CONTENT, PUP_SPIRALE },
  { "Kaleido",     EXPR_SURPRIS, PUP_ETOILE },
  { "Galaxie",     EXPR_SURPRIS, PUP_ETOILE },
  { "Cible",       EXPR_FACHE,   PUP_NORMALE },
  { "Damier",      EXPR_SURPRIS, PUP_SPIRALE },
  { "Fugue",       EXPR_SURPRIS, PUP_NORMALE },
  { "Rebond",      EXPR_CONTENT, PUP_NORMALE },
  { "Jackpot",     EXPR_SURPRIS, PUP_ETOILE },
  { "3 2 1",       EXPR_SURPRIS, PUP_NORMALE },
  { "Filantes",    EXPR_CURIEUX, PUP_ETOILE },
  { "Pluie",       EXPR_TRISTE,  PUP_LARME },
  { "Morse",       EXPR_NEUTRE,  PUP_NORMALE },
  { "Zoom",        EXPR_CURIEUX, PUP_NORMALE },
  { "Eclipse",     EXPR_SURPRIS, PUP_ETOILE },
  { "Trou noir",   EXPR_SURPRIS, PUP_SPIRALE },
  { "Yin yang",    EXPR_CONTENT, PUP_SPIRALE },
  { "Aquarium",    EXPR_CONTENT, PUP_NORMALE },
  { "Fantome",     EXPR_SURPRIS, PUP_NORMALE },
  { "Papillon",    EXPR_CONTENT, PUP_NORMALE },
  { "Train",       EXPR_CONTENT, PUP_NORMALE },
  { "Fusee",       EXPR_SURPRIS, PUP_ETOILE },
  { "Soucoupe",    EXPR_SURPRIS, PUP_NORMALE },
  { "Poissons",    EXPR_CONTENT, PUP_NORMALE },
  { "Serpent",     EXPR_CURIEUX, PUP_NORMALE },
  { "Abeille",     EXPR_SURPRIS, PUP_NORMALE },
  { "Canards",     EXPR_CONTENT, PUP_NORMALE },
  { "-",           EXPR_NEUTRE,  PUP_NORMALE },
  { "Pizza",       EXPR_CONTENT, PUP_NORMALE },
  { "Araignee",    EXPR_SURPRIS, PUP_NORMALE },
  { "Batterie",    EXPR_ENDORMI, PUP_NORMALE },
  { "Flammes",     EXPR_FACHE, PUP_NORMALE },
  { "Hyperespace", EXPR_SURPRIS, PUP_ETOILE },
  { "Vieille tele", EXPR_NEUTRE, PUP_SPIRALE },
  { "Fleur",       EXPR_CONTENT, PUP_ETOILE },
  { "Dentier",     EXPR_SURPRIS, PUP_NORMALE },
  { "Chewing-gum", EXPR_CURIEUX, PUP_NORMALE },
  { "Essuie-glace", EXPR_CURIEUX, PUP_NORMALE },
  { "Poussin",     EXPR_CONTENT, PUP_NORMALE },
  { "Boule neige", EXPR_CONTENT, PUP_FLOCON },
  { "Ping-pong",   EXPR_CURIEUX, PUP_NORMALE },
  { "Des",         EXPR_SURPRIS, PUP_NORMALE },
  { "Qui ?",       EXPR_CURIEUX, PUP_NORMALE },
  { "Oracle",      EXPR_CURIEUX, PUP_SPIRALE },
};

// ---------------------------------------------------------------------
//  État
// ---------------------------------------------------------------------
static M5Canvas ecran(&M5.Display);
static Preferences reglages;

static Mode mode = MODE_HUMEURS;
static uint8_t humeur = EXPR_NEUTRE;
static uint8_t animation = ANIM_AUCUNE;      // dernière animation choisie
static uint32_t finAnimAffichee = 0;         // le petit visage imite l'animation jusque-là
static uint8_t marqueTele = 0;
static uint8_t sensRegard = 0;               // bit0 = X inversé, bit1 = Y inversé
static bool demo = false;
static uint8_t styleChoisi = 0;              // mode VISAGES : style du visage de Claudy
static uint8_t choixScene = 0, choixMessage = 0, choixFete = 0, choixLum = 1;
static int8_t manetteEnvoyee = 0;
static uint32_t dernierEnvoiManette = 0, dernierEnvoiHeure = 0;

static EtatVisage visage;
static float zeroX = 0, zeroY = 0;           // accélération de repos (mode regard)
static int8_t regardEnvoyeX = 0, regardEnvoyeY = 0;
static uint32_t dernierEnvoiRegard = 0;
static float lisseX = 0, lisseY = 0, lisseZ = 1;

static uint32_t derniereActivite = 0;
static uint32_t dernierTournis = 0;
static uint32_t prochainClignement = 0, debutClignement = 0;
static uint16_t numeroTeleco = 0;
static uint32_t messagesEnvoyes = 0;
static bool espnowOk = false;
static char bandeau[40] = "";                // message temporaire en bas
static uint32_t finBandeau = 0;

// Parole
static int16_t* voix = nullptr;
static size_t voixMax = 0, voixLong = 0;
static bool enEcoute = false;
static uint32_t debutEcoute = 0;
static float niveauMicro = 0;
static uint8_t numeroPhrase = 0;

// ---------------------------------------------------------------------
//  Envois ESP-NOW (mêmes formats que le cerveau)
// ---------------------------------------------------------------------
static uint8_t batterie() {
  int b = M5.Power.getBatteryLevel();
  return b < 0 ? 0 : (b > 100 ? 100 : b);
}

static void envoyerTeleco(uint8_t evenement, uint8_t valeur = 0) {
  if (!espnowOk) return;
  ClaudyTelecoMsg m = { CLAUDY_TELECO_MAGIC, CLAUDY_TELECO_VERSION, evenement, valeur, batterie(), ++numeroTeleco };
  esp_now_send(CLAUDY_DIFFUSION, (const uint8_t*)&m, sizeof(m));
  messagesEnvoyes++;
}

static void envoyerHumeur(uint8_t e) {
  if (espnowOk) { claudyEnvoyerHumeur((ClaudyExpression)e); messagesEnvoyes++; }
}

static void envoyerAnimation(uint8_t a, uint16_t dureeDs = 0) {
  if (espnowOk) { claudyEnvoyerAnimation(a, dureeDs); messagesEnvoyes++; }
}

static void afficherBandeau(const char* txt, uint32_t ms = 1500) {
  strncpy(bandeau, txt, sizeof(bandeau) - 1);
  finBandeau = millis() + ms;
}

static void imiterAnimation(uint8_t a, uint32_t ms) {
  animation = a;
  finAnimAffichee = millis() + ms;
}

// ---------------------------------------------------------------------
//  Heure : horloge RTC du Stick (BM8563, elle tourne même Stick éteint)
// ---------------------------------------------------------------------
static bool heureStick(m5::rtc_datetime_t& dt) {
  if (!M5.Rtc.isEnabled() || !M5.Rtc.getDateTime(&dt)) return false;
  return dt.date.year >= 2025 && dt.date.month >= 1 && dt.date.month <= 12;
}

static void reglerHeureStick(int annee, int mois, int jour, int h, int mi, int s) {
  m5::rtc_datetime_t dt;
  dt.date.year = annee; dt.date.month = mois; dt.date.date = jour; dt.date.weekDay = 0;
  dt.time.hours = h; dt.time.minutes = mi; dt.time.seconds = s;
  M5.Rtc.setDateTime(dt);
}

// Au premier flash (ou si la pile du RTC a lâché), l'heure de la compilation
// fait une très bonne heure de départ.
static void heureDepuisCompilation() {
  static const char* M = "JanFebMarAprMayJunJulAugSepOctNovDec";
  char mois[4] = { __DATE__[0], __DATE__[1], __DATE__[2], 0 };
  int m = (strstr(M, mois) - M) / 3 + 1, j = atoi(__DATE__ + 4), a = atoi(__DATE__ + 7);
  int h = atoi(__TIME__), mi = atoi(__TIME__ + 3), s = atoi(__TIME__ + 6);
  m5::rtc_datetime_t dt;
  bool ok = heureStick(dt);
  long rtc = ok ? ((((long)dt.date.year * 12 + dt.date.month) * 31 + dt.date.date) * 24 + dt.time.hours) * 60 + dt.time.minutes : 0;
  long compil = ((((long)a * 12 + m) * 31 + j) * 24 + h) * 60 + mi;
  if (!ok || rtc < compil) {
    reglerHeureStick(a, m, j, h, mi, s);
    Serial.printf("Heure reglee sur la compilation : %02d/%02d/%04d %02d:%02d\n", j, m, a, h, mi);
  }
}

static bool envoyerHeure() {
  dernierEnvoiHeure = millis();
  m5::rtc_datetime_t dt;
  if (!espnowOk || !heureStick(dt)) return false;
  claudyEnvoyerHeure(dt.date.year, dt.date.month, dt.date.date, dt.time.hours, dt.time.minutes, dt.time.seconds);
  messagesEnvoyes++;
  return true;
}

// Réception ESP-NOW : seulement les balises du canal (la télécommande ne fait qu'envoyer)
static void surReception(const uint8_t*, const uint8_t* d, int n) { if (claudyCanalRecu(d, n)) return; claudyMajRecu(d, n); }

static void lireSerie() {
  if (!Serial.available()) return;
  String l = Serial.readStringUntil('\n');
  if (l.startsWith("c")) { claudyCanalEtat(); return; }
  int a, mo, j, h, mi;
  if (l.length() > 1 && l[0] == 'T' && sscanf(l.c_str() + 1, "%d-%d-%d %d:%d", &a, &mo, &j, &h, &mi) == 5) {
    reglerHeureStick(a, mo, j, h, mi, 0);
    envoyerHeure();
    Serial.println("Heure reglee et envoyee");
    afficherBandeau("Heure reglee");
  } else {
    Serial.println("Pour regler l'heure : T2026-12-24 18:30 ; canal ESP-NOW : c");
  }
}

// ---------------------------------------------------------------------
//  Mode PANNEAU : scènes, messages, fêtes, Pong
// ---------------------------------------------------------------------
static void envoyerSceneChoisie() {
  if (!espnowOk) return;
  const InfoScene& s = SCENES[choixScene];
  if (s.scene == SCENE_MESSAGE) claudyEnvoyerTexte(MESSAGES[choixMessage]);
  else if (s.scene == SCENE_FETE) claudyEnvoyerScene(SCENE_FETE, choixFete);
  else claudyEnvoyerScene(s.scene);
  messagesEnvoyes++;
}

static void manetteBoucle() {
  if (SCENES[choixScene].scene != SCENE_PONG) return;
  float dy = (lisseY - zeroY) / INCLINAISON_MAX_G;
  if (sensRegard & 2) dy = -dy;
  int8_t y = (int8_t)(constrain(dy, -1.0f, 1.0f) * 100);
  uint32_t t = millis();
  if ((abs(y - manetteEnvoyee) > 3 && t - dernierEnvoiManette > 50) || t - dernierEnvoiManette > 1000) {
    if (espnowOk) { claudyEnvoyerManette(y); messagesEnvoyes++; }
    if (abs(y - manetteEnvoyee) > 3) derniereActivite = t;
    manetteEnvoyee = y;
    dernierEnvoiManette = t;
  }
  visage.regardX = 0; visage.regardY = dy;
}

// ---------------------------------------------------------------------
//  Mode REGARD : l'inclinaison devient le regard
// ---------------------------------------------------------------------
static void recentrer() { zeroX = lisseX; zeroY = lisseY; }

static void regardBoucle() {
  float dx = (lisseX - zeroX) / INCLINAISON_MAX_G;
  float dy = (lisseY - zeroY) / INCLINAISON_MAX_G;
  // Télécommande tenue écran vers soi, haut vers Claudy : pencher à droite =
  // regarder à droite. Si c'est à l'envers chez toi : A long en mode REGARD.
  float rx = -dx, ry = dy;
  if (sensRegard & 1) rx = -rx;
  if (sensRegard & 2) ry = -ry;
  rx = constrain(rx, -1.0f, 1.0f);
  ry = constrain(ry, -1.0f, 1.0f);
  visage.regardX = rx;
  visage.regardY = ry;

  int8_t x = (int8_t)(rx * 100), y = (int8_t)(ry * 100);
  uint32_t t = millis();
  bool change = abs(x - regardEnvoyeX) > 4 || abs(y - regardEnvoyeY) > 4;
  if ((change && t - dernierEnvoiRegard > 70) || t - dernierEnvoiRegard > 1000) {
    if (espnowOk) { claudyEnvoyerRegard(x, y); messagesEnvoyes++; }
    regardEnvoyeX = x; regardEnvoyeY = y;
    dernierEnvoiRegard = t;
    if (change) derniereActivite = t;
  }
}

// ---------------------------------------------------------------------
//  Mode PARLER : micro PDM (G34/G0). Le micro et le buzzer ne peuvent
//  pas marcher en même temps : on coupe l'un pour allumer l'autre.
// ---------------------------------------------------------------------
static void microAllumer() {
  sonsArreter();
  M5.Speaker.end();
  M5.Mic.begin();
}

static void microEteindre() {
  M5.Mic.end();
  M5.Speaker.begin();
  M5.Speaker.setVolume(sonMuet ? 0 : 160);
}

static void envoyerVoix() {
#if ENVOYER_AUDIO
  if (!espnowOk || !voixLong) return;
  numeroPhrase++;
  ClaudyAudioPaquet p;
  p.magic = CLAUDY_AUDIO_MAGIC; p.version = CLAUDY_AUDIO_VERSION; p.phrase = numeroPhrase;
  uint16_t n = 0;
  for (size_t i = 0; i < voixLong; i += CLAUDY_AUDIO_ECH_PAR_PAQUET, n++) {
    size_t k = min((size_t)CLAUDY_AUDIO_ECH_PAR_PAQUET, voixLong - i);
    memset(p.ech, 0, sizeof(p.ech));
    memcpy(p.ech, voix + i, k * 2);
    p.numero = n;
    p.dernier = (i + k >= voixLong);
    esp_now_send(CLAUDY_DIFFUSION, (const uint8_t*)&p, sizeof(p));
    delay(4);   // ~250 paquets/s : laisse respirer la radio
  }
#endif
}

static void ecouteDebut() {
  if (!voix) { afficherBandeau("Pas de memoire !"); return; }
  enEcoute = true;
  debutEcoute = millis();
  voixLong = 0;
  niveauMicro = 0;
  envoyerAnimation(ANIM_ECOUTE, CLAUDY_ANIM_EN_BOUCLE);
  envoyerTeleco(TELECO_PARLE_DEBUT);
  imiterAnimation(ANIM_ECOUTE, 60000);
  microAllumer();
}

static void ecouteFin() {
  if (!enEcoute) return;
  enEcoute = false;
  while (M5.Mic.isRecording()) delay(1);
  microEteindre();
  uint32_t duree = millis() - debutEcoute;
  envoyerTeleco(TELECO_PARLE_FIN, (uint8_t)min<uint32_t>(duree / 100, 255));
  envoyerVoix();
  // Pas encore de cerveau pour répondre : Claudy fait semblant de réfléchir
  envoyerAnimation(ANIM_REFLECHIT, 30);
  imiterAnimation(ANIM_REFLECHIT, 3000);
  sonFinEcoute();
  char t[40];
  snprintf(t, sizeof(t), "%.1f s entendues", voixLong / (float)CLAUDY_AUDIO_FREQ);
  afficherBandeau(t, 2500);
}

static void ecouteBoucle() {
  if (!enEcoute) return;
  static const size_t BLOC = 512;               // 32 ms
  if (voixLong + BLOC > voixMax || millis() - debutEcoute > DUREE_MAX_PAROLE_S * 1000) {
    ecouteFin();
    return;
  }
  // Niveau du bloc précédent (déjà rempli)
  if (voixLong >= BLOC * 3) {                    // bloc déjà rempli par le micro
    const int16_t* b = voix + voixLong - BLOC * 3;
    int32_t m = 0;
    for (size_t i = 0; i < BLOC; i += 4) m = max<int32_t>(m, abs(b[i]));
    float n = min(1.0f, m / 12000.0f);
    niveauMicro = max(n, niveauMicro * 0.85f);
  }
  if (M5.Mic.record(voix + voixLong, BLOC, CLAUDY_AUDIO_FREQ)) voixLong += BLOC;
  derniereActivite = millis();
}

// ---------------------------------------------------------------------
//  Secousse : tournis !
// ---------------------------------------------------------------------
static void secousseBoucle(float ax, float ay, float az) {
  static uint8_t coups = 0;
  static uint32_t premierCoup = 0;
  if (enEcoute) return;
  float g = sqrtf(ax * ax + ay * ay + az * az);
  uint32_t t = millis();
  if (g > SEUIL_SECOUSSE_G) {
    if (t - premierCoup > 700) { coups = 0; premierCoup = t; }
    coups++;
  }
  if (coups >= 3 && t - dernierTournis > PAUSE_TOURNIS_MS) {
    coups = 0;
    dernierTournis = t;
    derniereActivite = t;
    envoyerAnimation(ANIM_TOURNIS);
    envoyerTeleco(TELECO_SECOUE);
    imiterAnimation(ANIM_TOURNIS, 3000);
    sonTournis();
    afficherBandeau("Ouh la la...");
  }
}

// ---------------------------------------------------------------------
//  Boutons
// ---------------------------------------------------------------------
static void changerMode(Mode m) {
  if (enEcoute) ecouteFin();
  if (mode == MODE_REGARD && m != MODE_REGARD && espnowOk) {
    claudyRegardLibre();                       // on lui rend sa liberté
    visage.regardX = visage.regardY = 0;
  }
  mode = m;
  if (mode == MODE_REGARD || mode == MODE_PANNEAU) { recentrer(); dernierEnvoiRegard = 0; }
  reglages.putUChar("mode", mode);
  sonMode();
}

static void boutonA_court() {
  switch (mode) {
    case MODE_HUMEURS:
      humeur = (humeur + 1) % EXPR_NB;
      demo = false;
      finAnimAffichee = 0;
      envoyerHumeur(humeur);
      sonHumeur(humeur);
      break;
    case MODE_ANIMS:
      do animation = animation + 1 >= ANIM_NB ? 1 : animation + 1; while (claudyAnimLibre(animation));
      envoyerAnimation(animation);
      imiterAnimation(animation, 4000);
      sonAnimation(animation);
      break;
    case MODE_PANNEAU:
      choixScene = (choixScene + 1) % NB_SCENES;
      if (SCENES[choixScene].scene == SCENE_PONG) recentrer();
      envoyerSceneChoisie();
      sonTic();
      break;
    case MODE_REGARD:
      recentrer();
      sonTic();
      afficherBandeau("Recentre");
      break;
    case MODE_VISAGES:
      styleChoisi = styleApres(styleChoisi, 1);
      if (espnowOk) { claudyEnvoyerStyle(styleChoisi); messagesEnvoyes++; }
      reglages.putUChar("style", styleChoisi);
      sonTic();
      break;
    case MODE_TELE:
      afficherBandeau("Bip bip la tele...", 800);
      irAllumerTele(marqueTele);
      sonEnvoiIR();
      break;
    default: break;
  }
}

static void boutonA_long() {
  switch (mode) {
    case MODE_HUMEURS:
      demo = !demo;
      if (espnowOk) { claudyEnvoyerAction(demo ? ACTION_DEMO_ON : ACTION_DEMO_OFF); messagesEnvoyes++; }
      afficherBandeau(demo ? "Demo : il vit sa vie" : "Demo arretee", 2000);
      sonDemo();
      break;
    case MODE_ANIMS:
      envoyerAnimation(ANIM_AUCUNE);
      finAnimAffichee = 0;
      afficherBandeau("Animation stop");
      sonTic();
      break;
    case MODE_PANNEAU:
      switch (SCENES[choixScene].scene) {
        case SCENE_MESSAGE:
          choixMessage = (choixMessage + 1) % NB_MESSAGES;
          envoyerSceneChoisie();
          afficherBandeau(MESSAGES[choixMessage], 2500);
          break;
        case SCENE_FETE:
          choixFete = (choixFete + 1) % FETE_NB; if (choixFete == FETE_LIBRE_1) choixFete++;
          envoyerSceneChoisie();
          break;
        case SCENE_PONG:
          recentrer();
          if (espnowOk) { claudyEnvoyerScene(SCENE_PONG, 1); messagesEnvoyes++; }
          afficherBandeau("Nouvelle partie !");
          break;
        case SCENE_HORLOGE:
          afficherBandeau(envoyerHeure() ? "Heure envoyee" : "Pas d'heure (T...)");
          break;
        default: {
          choixLum = (choixLum + 1) % sizeof(LUMINOSITES);
          if (espnowOk) { claudyEnvoyerLuminosite(LUMINOSITES[choixLum]); messagesEnvoyes++; }
          char b[32]; snprintf(b, sizeof(b), "Luminosite %d/255", LUMINOSITES[choixLum]);
          afficherBandeau(b);
          break;
        }
      }
      sonTic();
      break;
    case MODE_REGARD: {
      sensRegard = (sensRegard + 1) & 3;
      reglages.putUChar("sens", sensRegard);
      static const char* S[4] = { "Sens normal", "Gauche/droite inverse", "Haut/bas inverse", "Tout inverse" };
      afficherBandeau(S[sensRegard], 2000);
      sonTic();
      break;
    }
    case MODE_VISAGES:
      styleChoisi = styleApres(styleChoisi, -1);
      if (espnowOk) { claudyEnvoyerStyle(styleChoisi); messagesEnvoyes++; }
      reglages.putUChar("style", styleChoisi);
      sonTic();
      break;
    case MODE_TELE:
      marqueTele = (marqueTele + 1) % NB_MARQUES;
      reglages.putUChar("marque", marqueTele);
      sonTic();
      break;
    default: break;
  }
}

static void boutonsBoucle() {
  static bool ignorer = false;                   // 1er appui après la veille = juste rallumer
  bool appui = M5.BtnA.isPressed() || M5.BtnB.isPressed() || M5.BtnPWR.isPressed();
  if (appui && millis() - derniereActivite > ECRAN_VEILLE_MS) {
    M5.Display.setBrightness(LUMINOSITE);
    ignorer = true;
  }
  if (appui) { derniereActivite = millis(); claudyCanalActivite(); }   // l'ordre doit partir sur le bon canal
  if (ignorer) { if (!appui) ignorer = false; return; }

  if (M5.BtnB.wasClicked()) changerMode((Mode)((mode + 1) % MODE_NB));
  if (M5.BtnB.wasHold())    changerMode((Mode)((mode + MODE_NB - 1) % MODE_NB));

  if (mode == MODE_PARLER) {
    if (M5.BtnA.wasPressed()) { sonEcoute(); delay(140); ecouteDebut(); }
    if (M5.BtnA.wasReleased()) ecouteFin();
  } else {
    if (M5.BtnA.wasClicked()) boutonA_court();
    if (M5.BtnA.wasHold())    boutonA_long();
  }

  if (M5.BtnPWR.wasClicked()) {
    sonMuet = !sonMuet;
    M5.Speaker.setVolume(sonMuet ? 0 : 160);
    reglages.putBool("muet", sonMuet);
    afficherBandeau(sonMuet ? "Son coupe" : "Son remis");
    if (!sonMuet) sonTic();
  }
}

// ---------------------------------------------------------------------
//  Affichage (135 x 240, portrait)
// ---------------------------------------------------------------------
static void dessinerBatterie(int x, int y) {
  uint8_t b = batterie();
  uint16_t c = b > 40 ? 0x07E0 : (b > 15 ? 0xFFE0 : 0xF800);
  ecran.drawRect(x, y, 22, 11, 0xFFFF);
  ecran.fillRect(x + 22, y + 3, 2, 5, 0xFFFF);
  ecran.fillRect(x + 2, y + 2, (18 * b) / 100, 7, c);
}

static void dessiner() {
  uint32_t t = millis();
  ecran.fillSprite(0x0000);

  // Bandeau du haut : mode + batterie
  uint16_t cm = COUL_MODES[mode];
  ecran.fillRect(0, 0, 135, 18, cm);
  ecran.setTextColor(0x0000);
  ecran.setFont(&fonts::Font2);
  ecran.setTextDatum(middle_left);
  ecran.drawString(NOMS_MODES[mode], 4, 9);
  dessinerBatterie(108, 4);
  if (sonMuet) { ecran.setTextDatum(middle_right); ecran.drawString("x", 104, 9); }

  // Le petit Claudy
  bool imite = (int32_t)(finAnimAffichee - t) > 0;
  visage.expression = imite ? INFOS_ANIMS[animation].expression : humeur;
  visage.pupille = imite ? INFOS_ANIMS[animation].pupille : PUP_NORMALE;
  visage.tremble = (imite && (animation == ANIM_TOURNIS || animation == ANIM_GLITCH || animation == ANIM_RIRE)) ? 1 : 0;
  if (mode != MODE_REGARD) {
    if (imite && animation == ANIM_POMPETTE) { visage.regardX = 0.5f * sinf(t / 300.0f); visage.regardY = 0.3f * cosf(t / 420.0f); }
    else if (imite && animation == ANIM_ROULE_YEUX) { visage.regardX = 0; visage.regardY = -1; }
    else if (imite && animation == ANIM_BOUDE) { visage.regardX = 0.3f; visage.regardY = 1; }
    else if (imite && animation == ANIM_REFLECHIT) { visage.regardX = 0.7f; visage.regardY = -0.7f; }
    else if (enEcoute) { visage.regardX = 0; visage.regardY = 0; }
    else { visage.regardX *= 0.9f; visage.regardY *= 0.9f; }
  }
  // Clignements
  if (!prochainClignement) prochainClignement = t + 2500;
  if ((int32_t)(t - prochainClignement) >= 0) { debutClignement = t; prochainClignement = t + 2500 + random(3000); }
  uint32_t dc = t - debutClignement;
  visage.ouverture = dc < 160 ? fabsf(dc - 80) / 80.0f : 1;
  dessinerVisage(ecran, 2, 24, 131, 112, visage, t);

  // Partie basse : ce que fait le mode
  ecran.setTextColor(0xFFFF);
  ecran.setTextDatum(middle_center);
  ecran.setFont(&fonts::FreeSansBold12pt7b);
  const char* titre = "";
  const char* aide1 = "";
  const char* aide2 = "";
  char tmp[24];
  switch (mode) {
    case MODE_HUMEURS:
      titre = demo ? "Demo" : NOMS_HUMEURS[humeur];
      aide1 = "A : humeur suivante";
      aide2 = "A long : demo";
      break;
    case MODE_ANIMS:
      titre = animation ? INFOS_ANIMS[animation].nom : "Choisis !";
      snprintf(tmp, sizeof(tmp), "A : suivante (%d/%d)", animation, ANIM_NB - 1);
      aide1 = tmp;
      aide2 = "A long : stop";
      break;
    case MODE_PANNEAU: {
      const InfoScene& sc = SCENES[choixScene];
      titre = sc.nom;
      aide1 = "A : scene suivante";
      aide2 = sc.aideLong;
      if (sc.scene == SCENE_MESSAGE) { aide1 = MESSAGES[choixMessage]; }
      if (sc.scene == SCENE_FETE) { snprintf(tmp, sizeof(tmp), "Fete : %s", NOMS_FETES_T[choixFete]); aide1 = tmp; }
      if (sc.scene == SCENE_HORLOGE) {
        m5::rtc_datetime_t dt;
        if (heureStick(dt)) snprintf(tmp, sizeof(tmp), "%02d:%02d  %02d/%02d", dt.time.hours, dt.time.minutes, dt.date.date, dt.date.month);
        else snprintf(tmp, sizeof(tmp), "heure inconnue");
        aide1 = tmp;
      }
      if (sc.scene == SCENE_PONG) {
        aide1 = "Penche = raquette";
        ecran.drawRect(60, 166, 15, 22, 0x7BEF);
        ecran.fillRect(62, 175 + (int)(visage.regardY * 9) - 2, 11, 5, cm);
      }
      break;
    }
    case MODE_REGARD:
      titre = "Penche-moi";
      aide1 = "A : recentrer";
      aide2 = "A long : sens";
      ecran.drawCircle(67, 176, 13, 0x7BEF);
      ecran.fillCircle(67 + (int)(visage.regardX * 11), 176 + (int)(visage.regardY * 11), 4, cm);
      break;
    case MODE_PARLER:
      titre = enEcoute ? "J'ecoute..." : "Parle-moi";
      aide1 = "Garde A enfonce";
      aide2 = "et parle";
      if (enEcoute) {
        int w = (int)(niveauMicro * 115);
        ecran.fillRoundRect(10, 172, 115, 10, 4, 0x2104);
        ecran.fillRoundRect(10, 172, max(w, 4), 10, 4, w > 90 ? 0xF800 : 0x07E0);
        float s = (t - debutEcoute) / 1000.0f;
        snprintf(tmp, sizeof(tmp), "%.1f / %d s", s, DUREE_MAX_PAROLE_S);
        aide1 = tmp; aide2 = "";
      }
      break;
    case MODE_VISAGES:
      titre = STYLES_VISAGE[styleChoisi].nom;
      snprintf(tmp, sizeof(tmp), "A : suivant (%d/%d)", styleChoisi + 1, NB_STYLES_CHOIX);
      aide1 = tmp;
      aide2 = "A long : precedent";
      break;
    case MODE_TELE:
      titre = MARQUES[marqueTele].nom;
      aide1 = "A : marche/arret";
      aide2 = "A long : marque";
      break;
    default: break;
  }
  ecran.drawString(titre, 67, 152);
  ecran.setFont(&fonts::Font2);
  ecran.setTextColor(0xBDF7);
  if ((int32_t)(finBandeau - t) > 0) {
    ecran.fillRoundRect(2, 190, 131, 22, 6, cm);
    ecran.setTextColor(0x0000);
    ecran.drawString(bandeau, 67, 201);
  } else {
    if (ecran.textWidth(aide1) > 131) ecran.setFont(&fonts::Font0);   // texte long (messages perso)
    ecran.drawString(aide1, 67, 196);
    ecran.setFont(&fonts::Font2);
    ecran.drawString(aide2, 67, 212);
  }
  // Pied : état radio
  ecran.setTextColor(0x7BEF);
  ecran.setFont(&fonts::Font0);
  ecran.setTextDatum(bottom_center);
  char pied[32];
  if (espnowOk) snprintf(pied, sizeof(pied), "B: mode  canal %d  %lu", claudyCanalActuel(), (unsigned long)messagesEnvoyes);
  else snprintf(pied, sizeof(pied), "B : mode   RADIO KO");
  ecran.drawString(pied, 67, 239);

  ecran.pushSprite(0, 0);
}

// ---------------------------------------------------------------------
//  Mise à jour par Wi-Fi : texte + barre de progression
// ---------------------------------------------------------------------
void dessinMaj(uint8_t etat, int pct) {
  auto& d = M5.Display;
  d.setBrightness(LUMINOSITE);
  static uint8_t etatAvant = 255;
  if (etat != etatAvant || etat != MAJ_ECRAN_RECOIT) {
    etatAvant = etat;
    d.fillScreen(TFT_BLACK);
    d.setTextDatum(middle_center);
    d.setTextSize(2);
    d.setTextColor(etat == MAJ_ECRAN_ERREUR ? TFT_RED : etat == MAJ_ECRAN_OK ? TFT_GREEN : TFT_CYAN);
    d.drawString("MISE", 67, 70);
    d.drawString("A JOUR", 67, 95);
    d.setTextSize(1);
    d.drawString(etat == MAJ_ECRAN_CONNEXION ? "connexion Wi-Fi..." : etat == MAJ_ECRAN_PRETE ? "192.168.100.214"
               : etat == MAJ_ECRAN_RECOIT ? "reception..." : etat == MAJ_ECRAN_OK ? "OK, redemarrage" : "rate", 67, 130);
    d.drawRect(10, 150, 115, 16, TFT_DARKGREY);
  }
  if (etat == MAJ_ECRAN_RECOIT && pct > 0) d.fillRect(12, 152, 111 * pct / 100, 12, TFT_GREEN);
  if (etat == MAJ_ECRAN_OK) d.fillRect(12, 152, 111, 12, TFT_GREEN);
}

// ---------------------------------------------------------------------
void setup() {
  // Garder l'alimentation (HOLD = G4 à l'état haut) : sinon la carte s'éteint
  pinMode(4, OUTPUT);
  digitalWrite(4, HIGH);

  auto cfg = M5.config();
  cfg.internal_mic = true;
  cfg.internal_spk = true;
  cfg.internal_imu = true;
  M5.begin(cfg);
  Serial.begin(115200);

  M5.Display.setRotation(0);
  M5.Display.setBrightness(LUMINOSITE);
  ecran.setColorDepth(16);
  ecran.createSprite(135, 240);

  reglages.begin("teleco", false);
  mode = (Mode)min<uint8_t>(reglages.getUChar("mode", MODE_HUMEURS), MODE_NB - 1);
  styleChoisi = reglages.getUChar("style", 0) % NB_STYLES_CHOIX;
  sonMuet = reglages.getBool("muet", false);
  sensRegard = reglages.getUChar("sens", 0) & 3;
  marqueTele = min<uint8_t>(reglages.getUChar("marque", 0), NB_MARQUES - 1);

  M5.Mic.end();                       // le micro ne s'allume qu'en mode PARLER
  M5.Speaker.begin();
  M5.Speaker.setVolume(sonMuet ? 0 : 160);

  // Mémoire pour la voix (PSRAM 2 Mo du PICO-V3-02)
  voixMax = CLAUDY_AUDIO_FREQ * DUREE_MAX_PAROLE_S + 1024;
  voix = (int16_t*)ps_malloc(voixMax * sizeof(int16_t));
  if (!voix) { voixMax = CLAUDY_AUDIO_FREQ * 2; voix = (int16_t*)malloc(voixMax * sizeof(int16_t)); }
  if (!voix) voixMax = 0;

  heureDepuisCompilation();
  claudyMajEcran = dessinMaj;
  espnowOk = claudyEnvoiDemarrer();
  if (espnowOk) {
    esp_now_register_recv_cb(surReception);
    claudyCanalDemarrer(BALISE_TELECOMMANDE);   // suit le cerveau, et les yeux restent avec elle
  }
  Serial.printf("Telecommande Claudy %s (messages rev %d), ESP-NOW %s, canal %d, MAC %s\n", VERSION_TELECO, CLAUDY_MESSAGES_REVISION,
                espnowOk ? "ok" : "ECHEC", claudyCanalActuel(), WiFi.macAddress().c_str());
  envoyerTeleco(TELECO_BONJOUR);
  envoyerHeure();

  irPreparer();
  digitalWrite(BROCHE_IR, LOW);

  derniereActivite = millis();
  afficherBandeau("Salut fieu !", 2000);
  sonDemarrage();
}

void loop() {
  if (claudyMajBoucle()) return;           // mode « mise à jour par Wi-Fi »
  M5.update();
  uint32_t t = millis();

  float ax = 0, ay = 0, az = 0;
  if (M5.Imu.isEnabled() && M5.Imu.getAccel(&ax, &ay, &az)) {
    lisseX += (ax - lisseX) * 0.2f;
    lisseY += (ay - lisseY) * 0.2f;
    lisseZ += (az - lisseZ) * 0.2f;
    secousseBoucle(ax, ay, az);
  }

  boutonsBoucle();
  if ((mode == MODE_REGARD || mode == MODE_PANNEAU) && millis() - derniereActivite < 2000) claudyCanalActivite();
  if (mode == MODE_REGARD) regardBoucle();
  if (mode == MODE_PANNEAU) manetteBoucle();
  lireSerie();
  if (millis() - dernierEnvoiHeure > 60000) envoyerHeure();   // l'heure part toutes les minutes
  ecouteBoucle();
  sonsBoucle();

  // Veille : écran tamisé, puis extinction pour ménager la petite batterie
  // millis() relu ici : derniereActivite a pu être mise à jour juste au-dessus,
  // après t (sinon la soustraction déborde et le Stick s'éteint aussitôt).
  int32_t calme = (int32_t)(millis() - derniereActivite);
  if (calme < 0) calme = 0;
  if (calme > (int32_t)ECRAN_VEILLE_MS) M5.Display.setBrightness(8);
  if (calme > (int32_t)EXTINCTION_MS && !enEcoute) {
    if (mode == MODE_REGARD && espnowOk) claudyRegardLibre();
    M5.Display.setBrightness(0);
    M5.Power.powerOff();               // se rallume avec le bouton PWR
  }

  static uint32_t derniereImage = 0;
  if (enEcoute || t - derniereImage >= 33) {   // ~30 images/s
    if (!enEcoute || t - derniereImage >= 66) { dessiner(); derniereImage = t; }
  }
  if (!enEcoute) delay(5);
}
