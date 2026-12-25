// =====================================================================
//  Claudy : BRUITAGES (cris, bêtises, rires...) joués par le cerveau
//
//  Les sons sont fabriqués par sons/fabriquer_sons.py (cris dans la voix de
//  Claudy + bruits synthétisés, 100 % originaux) et rangés dans UN paquet
//  (sons/claudy_sons.pak). Depuis le 22 déc. : PCM 16 bits sans compression,
//  écrit dans la flash de 10 à 16 Mo (zone « bruits », 6 Mo). L'ancien paquet
//  compressé (partition « spiffs », 1,4 Mo) sert de secours si la zone est vide.
//  On l'envoie par Wi-Fi :  POST /bruit/paquet  (fichier .pak).
//  Le programme et le paquet sont indépendants : une mise à jour du firmware
//  garde les sons, et inversement.
//
//  Avec les animations : l'œil gauche (meneur) diffuse ClaudyYeuxSync. Le
//  cerveau l'écoute ; à chaque nouvelle animation il joue le son qui va avec,
//  calé sur son timing (atchoum quand les yeux se ferment, gloups quand la
//  bouche avale la balle...). Un tapotement sur un œil = il glousse.
//
//  Adresses (toutes avec Access-Control-Allow-Origin, pour l'appli) :
//    /bruit                        état + liste des sons (JSON)
//    /bruit?n=prout                joue un son (variantes prout, prout2... tirées au hasard)
//    /bruit/replique?n=... |?hasard=1   joue un extrait de film ; /bruit/repliques : la liste (repliques.h)
//    /bruit?anim=24                joue le son de l'animation 24 (atchoum)
//    /bruit?auto=0|1|2             avec les animations : 0 muet, 1 de temps en temps, 2 toujours
//    /bruit?mode=0|1               0 = 😇 normal, 1 = 😈 trash (jamais enregistré : toujours 😇 au démarrage)
//    /bruit?c=stop
//    /party?on=0|1                 🎉 mode party (party.h)
//    POST /bruit/paquet            nouveau paquet de sons (multipart, champ « paquet »)
// =====================================================================
#pragma once
#include <esp_partition.h>
#include <esp_flash.h>
#include "mimiques.h"
#include "repliques.h"    // extraits de film, en MP3 dans l'ancienne partition « spiffs »

void baratineur();                           // party.h : la tête des extraits de film
namespace bruit {
// Paquet « CPK1 » : en-tête 8 octets (CPK1, nb u16, réserve u16), puis nb entrées de 28 octets
// (nom 20 caractères, début u32, taille u32 ; début compté depuis le début du paquet), puis les fichiers CLA2.
struct __attribute__((packed)) Entree { char nom[20]; uint32_t debut, taille; };
const int MAX_SONS = 160;
const esp_partition_t* part = nullptr;
Entree sons[MAX_SONS];
int nb = 0;
uint32_t taillePaquet = 0;
uint8_t bavard = 2;                         // 0 muet, 1 de temps en temps, 2 toujours
String dernier = "";

size_t lire(int fic, uint32_t pos, uint8_t* dst, size_t n) {
  if (!part || fic < 0 || fic >= nb || pos >= sons[fic].taille) return 0;
  n = min<uint32_t>(n, sons[fic].taille - pos);
  return esp_partition_read(part, sons[fic].debut + pos, dst, n) == ESP_OK ? n : 0;
}
uint32_t taille(int fic) { return fic >= 0 && fic < nb ? sons[fic].taille : 0; }
uint32_t dureeMs(int fic) {                // d'après l'en-tête CLA2
  uint8_t t[12];
  if (lire(fic, 0, t, 12) != 12) return 0;
  uint32_t taux, n; memcpy(&taux, t + 4, 4); memcpy(&n, t + 8, 4);
  return taux ? (uint64_t)n * 1000 / taux : 0;
}

// La table des partitions s'arrête à 4 Mo ; la carte (N16R8) en a 16. Le reste est déclaré au démarrage,
// sans toucher à la table : 4 à 10 Mo = phrases (CVX1), 10 à 16 Mo = bruitages sans compression (CPK1).
const uint32_t VOIX_DEBUT = 0x400000, BRUITS_DEBUT = 0xA00000, FLASH_FIN = 0x1000000;
const esp_partition_t* partVoix = nullptr;
const esp_partition_t* partBruits = nullptr;
uint32_t flashReelle = 0;
void ouvrirFlash() {
  if (partVoix) return;
  if (esp_flash_get_physical_size(esp_flash_default_chip, &flashReelle) != ESP_OK || flashReelle < FLASH_FIN) { journaliser("sons : flash de " + String(flashReelle >> 20) + " Mo, pas de place"); return; }
  if (esp_flash_default_chip->size < FLASH_FIN) esp_flash_default_chip->size = FLASH_FIN;   // l'en-tête annonce 4 Mo
  if (esp_partition_register_external(esp_flash_default_chip, VOIX_DEBUT, BRUITS_DEBUT - VOIX_DEBUT, "voix", ESP_PARTITION_TYPE_DATA, (esp_partition_subtype_t)0x40, &partVoix) != ESP_OK) partVoix = nullptr;
  if (esp_partition_register_external(esp_flash_default_chip, BRUITS_DEBUT, FLASH_FIN - BRUITS_DEBUT, "bruits", ESP_PARTITION_TYPE_DATA, (esp_partition_subtype_t)0x41, &partBruits) != ESP_OK) partBruits = nullptr;
  if (!partVoix || !partBruits) journaliser("sons : zone de flash refusée");
}

bool paquetLa(const esp_partition_t* p) { uint8_t t[4]; return p && esp_partition_read(p, 0, t, 4) == ESP_OK && !memcmp(t, "CPK1", 4); }

void charger() {
  nb = 0; taillePaquet = 0;
  ouvrirFlash();
  part = paquetLa(partBruits) ? partBruits : esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_SPIFFS, nullptr);
  if (!part) { journaliser("bruitages : pas de partition pour les sons"); return; }
  uint8_t t[8];
  if (esp_partition_read(part, 0, t, 8) != ESP_OK || memcmp(t, "CPK1", 4)) {
    journaliser("bruitages : pas encore de sons (envoie claudy_sons.pak par /bruit/paquet)"); return;
  }
  int n = t[4] | (t[5] << 8);
  if (n <= 0 || n > MAX_SONS || esp_partition_read(part, 8, sons, n * sizeof(Entree)) != ESP_OK) return;
  for (int i = 0; i < n; i++) {
    sons[i].nom[19] = 0;
    if (sons[i].debut + sons[i].taille > part->size) { journaliser("bruitages : paquet abîmé"); return; }
    taillePaquet = max(taillePaquet, sons[i].debut + sons[i].taille);
  }
  nb = n;
  journaliser("bruitages : " + String(nb) + " sons (" + String(taillePaquet / 1024) + " Ko sur " + String(part->size / 1024) + (part == partBruits ? ", sans compression)" : ", ancien paquet compressé)"));
}

// ---------------- phrases sans compression, dans la flash de 4 à 10 Mo ----------------
// Paquet « CVX1 » : nb u32, puis nb entrées {nom 20, début, taux, nb échantillons} (32 octets),
// puis le PCM 16 bits mono. La marque CVX1 est écrite en dernier : un envoi coupé ne laisse pas de paquet à moitié bon.
struct __attribute__((packed)) Phrase { char nom[20]; uint32_t debut, taux, nb; };
const int MAX_PHRASES = 96;
Phrase phrases[MAX_PHRASES];
int nbPhrases = 0;
uint32_t joueeA[MAX_PHRASES] = {};             // numéro d'ordre de la dernière fois (0 = jamais)
uint32_t diteMs[MAX_PHRASES] = {};             // et l'heure
bool lireVoix(int v, uint32_t pos, void* dst, size_t n) { return partVoix && v < nbPhrases && esp_partition_read(partVoix, phrases[v].debut + pos, dst, n) == ESP_OK; }
bool infoVoix(int v, uint32_t& taux, uint32_t& n) { if (v < 0 || v >= nbPhrases) return false; taux = phrases[v].taux; n = phrases[v].nb; return true; }
void chargerVoix() {
  nbPhrases = 0;
  ouvrirFlash();
  if (!partVoix) return;
  uint8_t t[8]; uint32_t n;
  if (esp_partition_read(partVoix, 0, t, 8) != ESP_OK || memcmp(t, "CVX1", 4)) { journaliser("phrases sans compression : aucune"); return; }
  memcpy(&n, t + 4, 4);
  if (!n || n > MAX_PHRASES || esp_partition_read(partVoix, 8, phrases, n * sizeof(Phrase)) != ESP_OK) return;
  for (uint32_t i = 0; i < n; i++) {
    phrases[i].nom[19] = 0;
    if (phrases[i].taux < 8000 || phrases[i].taux > 48000 || phrases[i].nb > partVoix->size / 2 || phrases[i].debut > partVoix->size - phrases[i].nb * 2) { journaliser("phrases : paquet abîmé"); return; }
  }
  memset(joueeA, 0, sizeof joueeA);
  nbPhrases = n; journaliser("phrases sans compression : " + String(nbPhrases));
}

// nom exact, ou une de ses variantes (rire, rire2, rire3...) au hasard
int chercher(const String& base) {
  int choix[12], k = 0;
  for (int i = 0; i < nb && k < 12; i++) {
    const char* n = sons[i].nom; size_t L = base.length();
    if (strncmp(n, base.c_str(), L)) continue;
    if (n[L] == 0 || (isdigit((unsigned char)n[L]) && n[L + 1] == 0)) choix[k++] = i;
  }
  return k ? choix[esp_random() % k] : -1;
}

// Mode 😈 : chaque phrase « v_xxx » (Fenrir) est remplacée par sa réplique trash « t_xxx », rangée dans le
// même paquet .pcmpak. Gardé en mémoire vive seulement : un redémarrage remet toujours 😇.
// En 😇, une réplique « t_xxx » n'est jamais jouée, même demandée par son nom : on dit la phrase normale,
// ou rien s'il n'y en a pas (répliques « Au boulot » : t_cafe, t_lundi...).
bool trash = false;
bool phraseExiste(const String& n) { for (int v = 0; v < nbPhrases; v++) if (n == phrases[v].nom) return true; return false; }
String selonMode(const String& n) {
  if (!n.startsWith("v_") && !n.startsWith("t_")) return n;
  String t = "t_" + n.substring(2);
  return trash && phraseExiste(t) ? t : "v_" + n.substring(2);
}

// ---------------- ne pas se répéter (23 déc.) ----------------
// Une phrase peut avoir des variantes numérotées (t_coucou, t_coucou2...). Et quand la CAMÉRA voit passer
// quelqu'un (coucou, te revoilà, je t'ai vu, ou le sursaut quand on s'approche vite), elle pioche dans tout ce qui
// va avec un passage, « Au boulot » compris : il anime la pièce (matt passe 20 à 30 fois en 5 minutes).
// On tire au hasard dans le tiers joué il y a le plus longtemps : sur 18 phrases, 12 autres passent avant de réentendre la même.
// 25 déc. (matt : « il répète souvent ») : les phrases précises de la caméra (sursaut, sourire, hein, au revoir...) n'ont
// qu'une à trois variantes. Si elles viennent toutes d'être dites, il dit autre chose. Et des extraits de film s'y glissent.
uint32_t compteurJoue = 0;
bool memeFamille(const char* n, const String& base) {
  size_t L = base.length();
  return !strncmp(n, base.c_str(), L) && (n[L] == 0 || (isdigit((unsigned char)n[L]) && n[L + 1] == 0));
}
int tirer(const uint8_t* choix, int k) {
  if (!k) return -1;
  uint8_t t[MAX_PHRASES]; memcpy(t, choix, k);
  for (int i = k - 1; i > 0; i--) { int j = esp_random() % (i + 1); uint8_t x = t[i]; t[i] = t[j]; t[j] = x; }   // sinon il commence toujours par les mêmes après un redémarrage
  for (int i = 1; i < k; i++) for (int j = i; j > 0 && joueeA[t[j]] < joueeA[t[j - 1]]; j--) { uint8_t x = t[j]; t[j] = t[j - 1]; t[j - 1] = x; }
  return t[esp_random() % ((k + 2) / 3)];
}
static const char* const ARRIVEE[] = {"coucou", "revoila", "vu", "peur"};
// à glisser aussi quand quelqu'un passe ; un nom qui n'existe pas dans le mode en cours (v_cafe...) est sauté
static const char* const AMBIANCE[] = {"ennui", "waouh", "super", "bravo", "hein", "cafe", "lundi", "reunion", "chef", "retard", "pause", "midi", "bug",
                                       "urgent", "bosse", "collegue", "weekend"};
bool estPassage(const String& base) {
  if (base.length() > 2) for (const char* a : ARRIVEE) if (base.substring(2) == a) return true;
  return false;
}
// en 😇 (enfants), seulement ces extraits-là, choisis d'après leur transcription ; en 😈, tous sauf ceux que le paquet interdit au hasard
static const char* const FILM_SAGE[] = {"bonjour_sabine", "messieurs_dame_bonjour", "he_ket", "je_suis_claudy", "classe_verte", "king_de_la_route",
                                        "dur_comme_boulot", "mignon_cochon", "original", "rolland_garros", "rime_rame_tartine", "noir_et_blanc",
                                        "il_est_tout_a_fait_fou", "plait_pas_tout_le_monde", "materiellement_pas_le_temps", "excessivement_enervant",
                                        "arrete_un_bus", "quest_ce_qui_a"};
bool filmSage(const char* nom) { for (const char* a : FILM_SAGE) if (!strcmp(nom, a)) return true; return false; }
const uint32_t OUBLI_MS = 600000;                             // 10 minutes
// la caméra redemande une phrase précise, et toutes ses variantes viennent d'être dites (la douce « triste » reste toujours elle-même)
bool rabache(const String& base) {
  if (base.length() < 3 || base.substring(2) == "triste") return false;
  int k = 0;
  for (int v = 0; v < nbPhrases; v++) if (memeFamille(phrases[v].nom, base)) { k++; if (!joueeA[v] || millis() - diteMs[v] > OUBLI_MS) return false; }
  return k > 0;
}
enum { PRECIS, AMBIANT, PASSAGE };           // cette phrase et ses variantes ; autre chose à la place ; quelqu'un passe
int choisirPhrase(const String& base, int quoi) {
  uint8_t choix[MAX_PHRASES]; int k = 0;
  for (int v = 0; v < nbPhrases; v++) {
    bool bon = quoi != AMBIANT && memeFamille(phrases[v].nom, base);
    if (quoi != PRECIS && !base.endsWith("aurevoir")) for (const char* a : ARRIVEE) bon = bon || memeFamille(phrases[v].nom, base.substring(0, 2) + a);
    if (quoi != PRECIS) {
      for (const char* a : AMBIANCE) bon = bon || memeFamille(phrases[v].nom, base.substring(0, 2) + a);
    }
    if (bon) choix[k++] = v;
  }
  return tirer(choix, k);
}
void direPhrase(int v, bool visage) {
  if (!trash && !strncmp(phrases[v].nom, "t_", 2)) return;       // dernier verrou : en 😇 (enfants), jamais une réplique 😈
  joueeA[v] = ++compteurJoue; diteMs[v] = millis();
  son::fichier(son::FIC_VOIX + v); dernier = phrases[v].nom; son::dernier = dernier;
  if (visage) mimique::lancer(dernier, (uint64_t)phrases[v].nb * 1000 / phrases[v].taux);
}
// Extrait de film. Même verrou qu'au-dessus : en 😇, jamais un extrait grossier, même demandé par son nom.
bool direReplique(int r) {
  if (r < 0 || r >= rep::nb || (rep::liste[r].grossier && !trash)) return false;
  static const char* const TETES[] = {"r_content", "r_curieux", "r_surpris", "r_fache"};
  son::stop(); son::fichier(son::FIC_REPLIQUE + r);
  dernier = String(rep::liste[r].grossier ? "t_" : "v_") + rep::liste[r].nom; son::dernier = dernier;   // « t_ » : coupé si on repasse en 😇
  mimique::lancer(TETES[esp_random() % (trash ? 4 : 3)], rep::liste[r].dureeMs);
  baratineur();                                  // ses lunettes, le temps de l'extrait
  return true;
}
bool jouerAuHasard() {                          // party : n'importe quelle réplique du mode en cours (sauf la douce)
  if (son::joue && dernier == "pcm") return false;
  if (rep::nb && esp_random() % 3 == 0) {       // une fois sur trois, un extrait de film (court : la party attend 8 s au plus)
    int r = rep::auHasard(trash, 5000);
    if (r >= 0) { direReplique(r); return true; }
  }
  uint8_t choix[MAX_PHRASES]; int k = 0;
  for (int v = 0; v < nbPhrases; v++) if (!strncmp(phrases[v].nom, trash ? "t_" : "v_", 2) && strcmp(phrases[v].nom + 2, "triste")) choix[k++] = v;
  int v = tirer(choix, k);
  if (v < 0) return false;
  son::stop(); direPhrase(v, true);
  return true;
}

// visage : la phrase est lancée sans humeur ni animation à côté (appli) -> le cerveau s'en charge
// camera : Claudy réagit à quelqu'un -> il évite de se répéter ; sinon (bouton de l'appli) on joue ce qui est demandé
bool jouer(const String& demande, bool couper = true, bool visage = false, bool camera = false) {
  // 😈 et le PC de matt est en train de parler (POST /bruit/pcm) : on ne lui coupe pas la parole avec une réplique
  if (trash && (demande.startsWith("v_") || demande.startsWith("t_")) && son::joue && dernier == "pcm") return true;
  const String base = selonMode(demande);
  const bool phrase = base.startsWith("v_") || base.startsWith("t_");
  const int quoi = !camera || !phrase ? PRECIS : !visage && estPassage(base) ? PASSAGE : rabache(base) ? AMBIANT : PRECIS;
  if (quoi != PRECIS && rep::nb && esp_random() % (trash ? 2 : 3) == 0) {      // un extrait de film court, une fois sur deux en 😈, sur trois en 😇
    if (direReplique(rep::auHasard(trash, 5000, trash ? nullptr : filmSage))) return true;
  }
  int v = phrase ? choisirPhrase(base, quoi) : -1;                             // sans compression d'abord
  if (v < 0 && quoi == AMBIANT) v = choisirPhrase(base, PRECIS);
  if (v >= 0) {
    if (couper) son::stop();
    direPhrase(v, visage);
    if (quoi == PASSAGE) tetePassage(base.endsWith("peur"));   // et une autre tête à chaque fois
    return true;
  }
  int f = chercher(base);
  if (f < 0) return false;
  if (couper) son::stop();
  son::fichier(f); dernier = sons[f].nom; son::dernier = dernier;
  return true;
}

// Le son de chaque animation (même ordre que ClaudyAnimation, claudy_messages.h)
static const char* const PAR_ANIM[ANIM_NB] = {
  nullptr, "clin", "louche", "pfff", "pompette", "tournis", "amoureux", "ebloui", "larmes", "colere",
  "dodo", "regard", "sursaut", "neige", nullptr, "hoquet", "arcenciel", "feu", "reflechit", "ecoute",
  "halloween", "boude", "baille", "rire", "eternue", "glitch",
  "balle", "luciole", "comete", "bisou",
  "question", "exclamation", "heure", "musique",
  "chargement", "hypnose", "radar", "lave", "kaleido", "galaxie", "cible", "damier", "fugue", "rebond",
  "jackpot", "decompte", "filantes", "pluie", nullptr /* morse : bips calculés */, "zoom", "eclipse", "trounoir", "yinyang", "aquarium",
  // révision 10 : des bruitages déjà dans le paquet, en attendant les leurs
  "halloween", "filantes", "sifflet", "feu", "radar", "aquarium", "miam", "louche", "pouet", nullptr, "miam", "cri",
  "chargement", "colere", "comete", "glitch", "amoureux",
  // révision 11 (chewing-gum, ping-pong, flèche : voir jouerAnim)
  "hihi", nullptr, "zip", "sifflet", "neige", nullptr, "tambour", nullptr, "hypnose",
};

// Même tirage que les yeux (yeux/src/animations.h) pour la graine = animSeq du meneur
static float premierHasard(uint8_t a, uint8_t graine) {
  uint32_t alea = (uint32_t)(graine + 1) * 2654435761u ^ ((uint32_t)a * 0x9E3779B9u);
  if (!alea) alea = 0x12345678;
  alea ^= alea << 13; alea ^= alea >> 17; alea ^= alea << 5;
  return (alea & 0xFFFFFF) / 16777216.0f;
}
static bool jackpotGagne(uint32_t graine) {
  uint32_t h = graine * 2654435761u; h ^= h >> 15; h *= 0x2c1b3c6d; h ^= h >> 12;
  return (h & 3) == 0;
}

void jouerAnim(uint8_t a, uint8_t graine) {
  if (a == 0 || a >= ANIM_NB) return;
  static const char* const GRAS[] = {"rot", "prout", "beurk", "rot", "prout"};
  if (trash && esp_random() % 4 == 0 && jouer(GRAS[esp_random() % 5])) return;     // 😈 : une animation sur quatre fait un bruit dégoûtant
  if (a == ANIM_MORSE) {                     // les bips suivent exactement les clignements des yeux
    static const char* const M[4] = { ".... ..", "--- -.-", "... --- ...", ".-.. --- .-.." };
    const char* m = M[(int)(premierHasard(a, graine) * 4) & 3];
    son::stop(); son::note(0, 500);
    for (const char* c = m; *c; c++) {
      if (*c == ' ') { son::note(0, 340); continue; }
      son::note(760, *c == '-' ? 510 : 170); son::note(0, 170);
    }
    dernier = "morse"; return;
  }
  if (a == ANIM_CHEWING) {                    // il souffle... POP ! en même temps que la bulle à l'écran
    son::stop(); son::note(0, 4550); jouer("pop", false); jouer("oups", false); return;
  }
  if (a == ANIM_PINGPONG) {                  // un « toc » à chaque coup de raquette, un bip quand un point est marqué
    son::stop();
    uint32_t dit = 0; bool frappe = false; int points = 0;
    for (uint32_t t = 0; t < (uint32_t)PP_FIN; t += 10) {
      EtatPingPong e = etatPingPong(graine, t);
      uint16_t f = e.g + e.d > points ? 1320 : (e.balle && e.frappe && !frappe ? 620 : 0);
      frappe = e.balle && e.frappe; points = e.g + e.d;
      if (!f || t < dit) continue;
      if (t > dit) son::note(0, t - dit);
      uint16_t d = f > 1000 ? 160 : 35; son::note(f, d); dit = t + d;
    }
    dernier = "ping-pong"; return;
  }
  if (a == ANIM_FLECHE) {                    // tic tic tic... de plus en plus lent, puis TOI !
    son::stop();
    uint32_t dit = 0; int cran = 0;
    for (uint32_t t = 0; t < (uint32_t)FLECHE_FIN; t += 10) {
      int c = (int)(angleFleche(graine, t) / 1.5707963f);
      if (c == cran || t < dit) continue;
      cran = c; if (t > dit) son::note(0, t - dit);
      son::note(1500, 18); dit = t + 18;
    }
    if (dit < (uint32_t)FLECHE_FIN) son::note(0, (uint32_t)FLECHE_FIN - dit);
    jouer("tadaa", false); return;
  }
  if (!jouer(PAR_ANIM[a])) return;
  if (a == ANIM_DES) { int g, d; tirageDes(graine, g, d); jouer(g == d ? "youpi" : "pop", false); }
  if (a == ANIM_ORACLE) { static const char* const REP[4] = {"youpi", "oups", "bof", "ohoh"}; jouer(REP[reponseOracle(graine).humeur & 3], false); }
  if (a == ANIM_JACKPOT) jouer(jackpotGagne(graine) ? "jackpot_gagne" : "jackpot_perdu", false);
}

// ---------------- à l'écoute des yeux ----------------
volatile bool syncNouveau = false;
ClaudyYeuxSync syncRecu;
bool syncVu = false;
uint8_t animSeqVu = 0, tapVu = 0, animEnCours = 0;
uint32_t dernierAuto = 0, dernierDodo = 0, dernierTap = 0;

void recu(const uint8_t* d, int n) {          // appelé par la réception ESP-NOW (tâche Wi-Fi) : juste copier
  if (n != (int)sizeof(ClaudyYeuxSync) || d[0] != CLAUDY_SYNC_MAGIC || d[1] != CLAUDY_SYNC_VERSION) return;
  const ClaudyYeuxSync* s = (const ClaudyYeuxSync*)d;
  if (s->source != 0) return;                 // seulement l'œil meneur
  memcpy(&syncRecu, d, sizeof syncRecu); syncNouveau = true;
}

// 🎉 pendant la party, les bruitages sortent même si matt les a coupés le reste du temps
bool oserParler() { if (aleaMuet()) return false; return partyEnCours() || bavard >= 2 || (bavard == 1 && esp_random() % 3 == 0); }

// L'appli demande le bruit d'une animation qu'elle vient de lancer : on attend de la voir commencer, pour avoir la même
// graine que les yeux (sinon les dés feraient « youpi » sans double). Yeux muets : on le joue quand même après 0,8 s.
uint8_t animDemandee = 0; uint32_t demandeMs = 0, animVueMs = 0;
void demanderAnim(uint8_t a) {
  if (syncVu && a == animEnCours && millis() - animVueMs < 1000) { jouerAnim(a, animSeqVu); return; }
  animDemandee = a; demandeMs = millis();
}

void boucle() {
  if (animDemandee && millis() - demandeMs > 800) { uint8_t a = animDemandee; animDemandee = 0; jouerAnim(a, esp_random() & 0xFF); }
  if (!syncNouveau) return;
  syncNouveau = false;
  ClaudyYeuxSync s = syncRecu;
  if (!syncVu) { syncVu = true; animSeqVu = s.animSeq; tapVu = s.tapotements; animEnCours = s.animation; return; }
  if (s.animSeq != animSeqVu) {
    animSeqVu = s.animSeq; animEnCours = s.animation; animVueMs = millis();
    bool demandee = animDemandee && s.animation == animDemandee;
    if (demandee) animDemandee = 0;
    if (mimique::enPhrase()) mimique::rendreLaBouche();        // il parle : la phrase continue, l'animation reste muette et sur les yeux
    else if (s.animation == ANIM_AUCUNE) { if (son::joue && dernier != "") son::stop(); }
    else if (nb && (demandee || oserParler())) { jouerAnim(s.animation, s.animSeq); dernierAuto = millis(); }
    if (s.animation == ANIM_DODO) dernierDodo = millis();
  } else if (s.animation == ANIM_DODO && bavard && nb && !aleaMuet() && millis() - dernierDodo > 14000) {
    dernierDodo = millis(); if (!son::joue) jouer("dodo");      // il ronfle tant qu'il dort
  }
  if (s.tapotements != tapVu) {
    tapVu = s.tapotements;
    if (bavard && nb && millis() - dernierTap > 900 && !son::joue) {
      static const char* const CHATOUILLE[] = { "hihi", "chatouille", "rire", "ouille", "he", "hihi" };
      jouer(CHATOUILLE[esp_random() % 6]); dernierTap = millis();
    }
  }
}

// ---------------- réception d'un nouveau paquet ----------------
uint32_t ecrit = 0, effaceJusque = 0;
bool envoiOk = false;
String envoiMsg = "";

// Un paquet plus gros que sa zone est refusé AVANT le premier effacement (22 déc. : un envoi trop gros avait effacé
// les phrases). Content-Length compte aussi ~200 octets d'emballage du formulaire : on refuse donc un rien trop tôt.
bool tropGros(const esp_partition_t* p) { return serveur.clientContentLength() <= 0 || (uint32_t)serveur.clientContentLength() > p->size; }

uint8_t tete4[4];
void envoi() {
  HTTPUpload& u = serveur.upload();
  if (u.status == UPLOAD_FILE_START) {
    son::stop(); for (uint32_t t = millis(); son::joue && millis() - t < 400;) delay(5);
    ouvrirFlash();
    // le nouveau paquet va dans la zone de 6 Mo ; sans elle (flash de 4 Mo), dans l'ancienne partition
    part = partBruits ? partBruits : esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_SPIFFS, nullptr);
    nb = 0; ecrit = 0; effaceJusque = 0; envoiOk = part != nullptr; envoiMsg = part ? "" : "pas de partition";
    if (part && tropGros(part)) { envoiOk = false; envoiMsg = "paquet trop gros, rien n'a été effacé"; }
    journaliser("bruitages : réception de " + u.filename);
  } else if (u.status == UPLOAD_FILE_WRITE && envoiOk) {
    if (ecrit + u.currentSize > part->size) { envoiOk = false; envoiMsg = "paquet trop gros"; return; }
    if (ecrit == 0) {                                               // la marque CPK1 est écrite en dernier
      if (u.currentSize < 8 || memcmp(u.buf, "CPK1", 4)) { envoiOk = false; envoiMsg = "ce n'est pas un paquet de sons Claudy"; return; }
      memcpy(tete4, u.buf, 4); memset(u.buf, 0xFF, 4);
    }
    while (effaceJusque < ecrit + u.currentSize) {                  // on efface au fur et à mesure (64 Ko)
      if (esp_partition_erase_range(part, effaceJusque, 65536) != ESP_OK) { envoiOk = false; envoiMsg = "effacement raté"; return; }
      effaceJusque += 65536; delay(1);
    }
    if (esp_partition_write(part, ecrit, u.buf, u.currentSize) != ESP_OK) { envoiOk = false; envoiMsg = "écriture ratée"; return; }
    ecrit += u.currentSize;
  } else if (u.status == UPLOAD_FILE_END) {
    if (envoiOk && ecrit && esp_partition_write(part, 0, tete4, 4) != ESP_OK) { envoiOk = false; envoiMsg = "écriture ratée"; }
    charger();
    if (envoiOk && !nb) { envoiOk = false; envoiMsg = "ce n'est pas un paquet de sons Claudy"; }
  } else if (u.status == UPLOAD_FILE_ABORTED) { envoiOk = false; envoiMsg = "envoi interrompu"; charger(); }
}

// ---------------- son sans compression (WAV 16 bits mono), en PSRAM ----------------
uint8_t* wav = nullptr;
uint32_t wavN = 0;
const uint32_t WAV_MAX = 1500000;
String wavMsg = "";
void envoiPcm() {
  HTTPUpload& u = serveur.upload();
  if (u.status == UPLOAD_FILE_START) {
    son::stop(); for (uint32_t t = millis(); son::joue && millis() - t < 400;) delay(5);
    son::pcmN = 0; wavN = 0; wavMsg = "";
    if (son::joue) { wavMsg = "un son joue encore"; return; }
    if (!wav) wav = (uint8_t*)ps_malloc(WAV_MAX);
    if (!wav) wavMsg = "pas de PSRAM";
  } else if (u.status == UPLOAD_FILE_WRITE && !wavMsg.length()) {
    if (wavN + u.currentSize > WAV_MAX) { wavMsg = "trop gros"; return; }
    memcpy(wav + wavN, u.buf, u.currentSize); wavN += u.currentSize;
  } else if (u.status == UPLOAD_FILE_END && !wavMsg.length()) {
    if (wavN < 44 || memcmp(wav, "RIFF", 4) || memcmp(wav + 8, "WAVE", 4)) { wavMsg = "pas un WAV"; return; }
    uint32_t pos = 12, taux = 0; bool bon = false;
    while (pos + 8 <= wavN) {
      uint32_t n; memcpy(&n, wav + pos + 4, 4);
      if (n > wavN - pos - 8) n = wavN - pos - 8;
      const uint8_t* d = wav + pos + 8;
      if (!memcmp(wav + pos, "fmt ", 4) && n >= 16) { memcpy(&taux, d + 4, 4); bon = d[0] == 1 && d[2] == 1 && d[14] == 16 && taux >= 8000 && taux <= 48000; }
      else if (!memcmp(wav + pos, "data", 4)) {
        if (!bon) break;
        memmove(wav, d, n); son::pcm = (int16_t*)wav; son::pcmTaux = taux; son::pcmN = n / 2; return;
      }
      pos += 8 + n + (n & 1);
    }
    wavMsg = "WAV 16 bits mono attendu";
  } else if (u.status == UPLOAD_FILE_ABORTED) wavMsg = "envoi interrompu";
}

// Envoi des phrases (POST /bruit/voix) : efface au fur et à mesure (64 Ko), refuse une zone qui contient autre chose
uint32_t vEcrit = 0, vEfface = 0;
uint8_t vTete[4];
String vMsg = "";
void envoiVoix() {
  HTTPUpload& u = serveur.upload();
  if (u.status == UPLOAD_FILE_START) {
    son::stop(); for (uint32_t t = millis(); son::joue && millis() - t < 400;) delay(5);
    vMsg = ""; vEcrit = vEfface = 0;
    if (!partVoix) { vMsg = "pas de place dans la flash"; return; }
    if (tropGros(partVoix)) { vMsg = "trop gros (" + String(partVoix->size) + " octets au plus), rien n'a été effacé"; return; }
    uint8_t t[256]; bool vide = true;
    esp_partition_read(partVoix, 0, t, 256);
    for (uint8_t b : t) if (b != 0xFF) vide = false;
    if (!vide && memcmp(t, "CVX1", 4) && !(t[0] == 0xFF && arg("force") > 0)) { vMsg = "la zone contient autre chose"; return; }
    nbPhrases = 0;
  } else if (u.status == UPLOAD_FILE_WRITE && !vMsg.length()) {
    if (vEcrit + u.currentSize > partVoix->size) { vMsg = "trop gros"; return; }
    if (vEcrit == 0) {
      if (u.currentSize < 8 || memcmp(u.buf, "CVX1", 4)) { vMsg = "pas un paquet de phrases"; return; }
      memcpy(vTete, u.buf, 4); memset(u.buf, 0xFF, 4);
    }
    while (vEfface < vEcrit + u.currentSize) {
      if (esp_partition_erase_range(partVoix, vEfface, 65536) != ESP_OK) { vMsg = "effacement raté"; return; }
      vEfface += 65536; delay(1);
    }
    if (esp_partition_write(partVoix, vEcrit, u.buf, u.currentSize) != ESP_OK) { vMsg = "écriture ratée"; return; }
    vEcrit += u.currentSize;
  } else if (u.status == UPLOAD_FILE_END && !vMsg.length()) {
    if (!vEcrit) { vMsg = "vide"; return; }
    if (esp_partition_write(partVoix, 0, vTete, 4) != ESP_OK) vMsg = "écriture ratée";
    chargerVoix();
    if (!nbPhrases && !vMsg.length()) vMsg = "paquet abîmé";
  } else if (u.status == UPLOAD_FILE_END) chargerVoix();       // refusé : on garde ce qui est encore en flash
  else if (u.status == UPLOAD_FILE_ABORTED) { vMsg = "envoi interrompu"; chargerVoix(); }
}
// contrôle : somme FNV-1a de ce qui est vraiment en flash
void sommeVoix() {
  uint32_t n = min<uint32_t>(arg("n"), partVoix ? partVoix->size : 0), h = 2166136261u; static uint8_t t[4096];
  for (uint32_t p = 0; p < n; p += 4096) { uint32_t a = min<uint32_t>(4096, n - p); esp_partition_read(partVoix, p, t, a); for (uint32_t i = 0; i < a; i++) h = (h ^ t[i]) * 16777619u; if (!(p & 0x3FFFF)) delay(1); }
  serveur.send(200, "text/plain", String(h, HEX));
}

void sommeBruits() {
  const esp_partition_t* p = partBruits;
  uint32_t n = min<uint32_t>(arg("n"), p ? p->size : 0), h = 2166136261u; static uint8_t t[4096];
  for (uint32_t q = 0; q < n; q += 4096) { uint32_t a = min<uint32_t>(4096, n - q); esp_partition_read(p, q, t, a); for (uint32_t i = 0; i < a; i++) h = (h ^ t[i]) * 16777619u; if (!(q & 0x3FFFF)) delay(1); }
  serveur.send(200, "text/plain", String(h, HEX));
}

int nbTrash() { int n = 0; for (int v = 0; v < nbPhrases; v++) n += !strncmp(phrases[v].nom, "t_", 2); return n; }

String json(bool liste) {
  String s = "{\"ok\":"; s += son::ok ? "true" : "false";
  s += ",\"nb\":" + String(nb) + ",\"ko\":" + String(taillePaquet / 1024) + ",\"place\":" + String(part ? part->size / 1024 : 0);
  s += ",\"pcm\":"; s += part && part == partBruits ? "true" : "false";
  s += ",\"phrases\":" + String(nbPhrases) + ",\"flash_mo\":" + String(flashReelle >> 20);
  s += ",\"repliques\":" + String(rep::nb);
  s += ",\"mode\":" + String(trash ? 1 : 0) + ",\"trash\":" + String(nbTrash());
  s += ",\"party\":" + partyJson();
  s += ",\"auto\":" + String(bavard) + ",\"vol\":" + String(son::volume);
  s += ",\"joue\":"; s += son::joue ? "true" : "false";
  s += ",\"dernier\":\"" + dernier + "\"";
  // contrôle du visage : messages envoyés à la bouche, et ce que l'œil gauche dit faire en ce moment
  s += ",\"visage\":{\"paroles\":" + String(mimique::nbParoles) + ",\"humeur\":" + String(visageLum.expr) + ",\"anim\":" + String(animEnCours) + ",\"seq\":" + String(animSeqVu) + ",\"vu\":" + String(visageLum.vuMs ? millis() - visageLum.vuMs : 999999) + "}";
  if (liste) {
    s += ",\"sons\":[";
    for (int i = 0; i < nb; i++) { if (i) s += ","; s += "[\"" + String(sons[i].nom) + "\"," + String(dureeMs(i)) + "]"; }
    // les phrases à part (la caméra y cherche « v_coucou » pour savoir si elle peut le faire parler)
    s += "],\"voix\":[";
    for (int v = 0; v < nbPhrases; v++) { if (v) s += ","; s += "\"" + String(phrases[v].nom) + "\""; }
    s += "]";
  }
  return s + "}";
}
void repondre(bool liste = false) { serveur.sendHeader("Access-Control-Allow-Origin", "*"); serveur.send(200, "application/json", json(liste)); }

void routes() {
  serveur.on("/bruit", HTTP_GET, [] {
    if (serveur.hasArg("auto")) { bavard = constrain((int)arg("auto", 2), 0, 2); prefs.putUChar("bavard", bavard); }
    if (serveur.hasArg("vol")) { son::volume = constrain((int)arg("vol", 35), 0, 100); prefs.putUChar("vol", son::volume); }
    if (serveur.hasArg("mode")) { changerMode(arg("mode", 0) == 1); }     // party.h : visage, animations, répliques, bruitages
    if (serveur.arg("c") == "stop") { partyStop(true); son::stop(); }
    if (partyOccupe()) { repondre(); return; }          // 🎉 la caméra attend la fin de la party
    if (serveur.hasArg("n")) jouer(serveur.arg("n"), true, !serveur.header("User-Agent").startsWith("ESP32"), depuisCamera());   // la caméra (ESP32HTTPClient) envoie déjà l'humeur et l'animation
    if (serveur.hasArg("anim")) demanderAnim((uint8_t)arg("anim", 0));
    repondre(serveur.hasArg("liste") || serveur.args() == 0);
  });
  rep::routes();
  // un extrait par son nom, ou au hasard ; un grossier en 😇, ou pendant que le PC parle : rien
  serveur.on("/bruit/replique", HTTP_GET, [] {
    if (!partyOccupe() && !(son::joue && dernier == "pcm")) {
      if (serveur.hasArg("hasard")) direReplique(rep::auHasard(trash));
      else direReplique(rep::chercher(serveur.arg("n")));
    }
    repondre();
  });
  serveur.on("/bruit/voix/somme", HTTP_GET, sommeVoix);
  serveur.on("/bruit/paquet/somme", HTTP_GET, sommeBruits);
  serveur.on("/bruit/voix", HTTP_POST, [] {
    serveur.sendHeader("Access-Control-Allow-Origin", "*");
    if (vMsg.length() || !nbPhrases) { serveur.send(400, "text/plain", vMsg.length() ? vMsg : "rien reçu"); return; }
    repondre();
  }, envoiVoix);
  serveur.on("/bruit/pcm", HTTP_GET, [] { son::stop(); son::jouerSonPcm(); repondre(); });        // rejoue le dernier
  serveur.on("/bruit/pcm", HTTP_POST, [] {
    serveur.sendHeader("Access-Control-Allow-Origin", "*");
    if (wavMsg.length() || !son::pcmN) { serveur.send(400, "text/plain", wavMsg.length() ? wavMsg : "rien reçu"); return; }
    son::jouerSonPcm(); dernier = "pcm"; repondre();
  }, envoiPcm);
  serveur.on("/bruit/paquet", HTTP_OPTIONS, [] {
    serveur.sendHeader("Access-Control-Allow-Origin", "*"); serveur.sendHeader("Access-Control-Allow-Methods", "POST");
    serveur.send(204);
  });
  serveur.on("/bruit/paquet", HTTP_POST, [] {
    serveur.sendHeader("Access-Control-Allow-Origin", "*");
    if (envoiOk) { serveur.send(200, "application/json", json(false)); if (bavard) jouer("tadaa"); }
    else serveur.send(400, "text/plain", "raté : " + envoiMsg);
  }, envoi);
}

void demarrer() {
  bavard = constrain((int)prefs.getUChar("bavard", 2), 0, 2);
  son::lireVoix = lireVoix; son::infoVoix = infoVoix; chargerVoix();
  son::lireFichier = lire; son::tailleFichier = taille;
  charger(); rep::demarrer();
  if (nb && bavard) jouer("coucou");        // bonjour au démarrage
}
}  // namespace bruit

void bruitagesRecu(const uint8_t* d, int n) { bruit::recu(d, n); }
