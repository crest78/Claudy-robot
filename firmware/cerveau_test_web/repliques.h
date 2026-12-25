// =====================================================================
//  Claudy : RÉPLIQUES DE FILM (extraits), en MP3 dans la flash du cerveau
//
//  Rangées dans la partition « spiffs » (1,4 Mo), qui ne servait plus que de secours aux bruitages
//  (sans compression depuis le 22 déc., à partir de 10 Mo). Les phrases et les bruitages ne bougent pas.
//
//  Paquet « CRP1 » (sons/assembler_film.py) : CRP1, nb u32, titre 32 octets, puis nb entrées de 96 octets,
//  puis les MP3 mono. La marque est écrite en dernier : un envoi coupé ne laisse pas de paquet à moitié bon.
//  Les extraits appartiennent au film : le paquet n'est PAS dans ce dépôt, il est chez matt, pour son robot.
//
//    GET  /bruit/repliques           liste : [nom, texte, durée ms, grossier] ; grossier : 0 sage, 1 😈, 2 😈 et jamais au hasard
//    POST /bruit/repliques           envoie un paquet (fichier .crp), remplace l'ancien
//    GET  /bruit/repliques/somme?n=  somme FNV-1a de la flash, pour contrôler l'envoi
//    GET  /bruit/replique?n=nom      joue (bruitages.h : un grossier est refusé en 😇)
// =====================================================================
#pragma once
#define MINIMP3_IMPLEMENTATION
#define MINIMP3_ONLY_MP3
#define MINIMP3_NO_SIMD
#include "src/minimp3.h"

namespace rep {
struct __attribute__((packed)) Entree { char nom[32]; char texte[48]; uint32_t debut, taille, dureeMs, grossier; };
static_assert(sizeof(Entree) == 96, "le même format que sons/assembler_film.py");
const uint32_t TETE = 40, MAX_REP = 160, MP3_MAX = 65536;
const esp_partition_t* zone = nullptr;
Entree* liste = nullptr;                     // en PSRAM
int nb = 0;
char titre[32] = "";
static uint8_t* mp3 = nullptr;               // l'extrait entier, en PSRAM : plus aucune lecture de flash pendant qu'il joue
static mp3dec_t* dec = nullptr;
static int16_t* sortie = nullptr;

bool preparer() {
  if (!zone) zone = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_SPIFFS, nullptr);
  if (!liste) liste = (Entree*)ps_malloc(MAX_REP * sizeof(Entree));
  if (!mp3) mp3 = (uint8_t*)ps_malloc(MP3_MAX);
  if (!dec) dec = (mp3dec_t*)ps_malloc(sizeof(mp3dec_t));
  if (!sortie) sortie = (int16_t*)ps_malloc(MINIMP3_MAX_SAMPLES_PER_FRAME * sizeof(int16_t));
  if (!mp3dTravail) mp3dTravail = (mp3dec_scratch_t*)ps_malloc(sizeof(mp3dec_scratch_t));
  return zone && liste && mp3 && dec && sortie && mp3dTravail;
}

void charger() {
  nb = 0;
  if (!preparer()) { journaliser("répliques : pas de place"); return; }
  uint8_t t[TETE]; uint32_t n;
  if (esp_partition_read(zone, 0, t, TETE) != ESP_OK || memcmp(t, "CRP1", 4)) return;      // pas (encore) de répliques
  memcpy(&n, t + 4, 4); memcpy(titre, t + 8, 32); titre[31] = 0;
  if (!n || n > MAX_REP || esp_partition_read(zone, TETE, liste, n * sizeof(Entree)) != ESP_OK) return;
  for (uint32_t i = 0; i < n; i++) {
    Entree& e = liste[i];
    e.nom[31] = 0; e.texte[47] = 0;
    if (!e.taille || e.taille > MP3_MAX || e.debut > zone->size - e.taille) { journaliser("répliques : paquet abîmé"); return; }
  }
  nb = n; journaliser("répliques de film : " + String(nb));
}

int chercher(const String& n) { for (int i = 0; i < nb; i++) if (n == liste[i].nom) return i; return -1; }

// Au hasard, sans redire la même tant que toutes n'y sont pas passées. maxMs : 0 = toutes les longueurs ;
// bonne : seulement celles qui lui plaisent (bruitages.h, quand quelqu'un passe)
static uint8_t dite[MAX_REP] = {};
int auHasard(bool trash, uint32_t maxMs = 0, bool (*bonne)(const char* nom) = nullptr) {
  for (int tour = 0; tour < 2; tour++) {
    int k = 0, choix = -1;
    for (int i = 0; i < nb; i++) {
      if (liste[i].grossier > (trash ? 1u : 0u) || (maxMs && liste[i].dureeMs > maxMs) || (bonne && !bonne(liste[i].nom))) continue;
      if (tour) dite[i] = 0;                 // toutes dites : on oublie celles-là seulement
      if (!dite[i] && esp_random() % ++k == 0) choix = i;
    }
    if (choix >= 0) { dite[choix] = 1; return choix; }
  }
  return -1;
}

void oublier() { memset(dite, 0, sizeof dite); }
// Party du film (party.h) : combien le mode en cours en permet, et combien n'ont pas encore été dites
int combien(bool trash, bool pasDites) {
  int k = 0;
  for (int i = 0; i < nb; i++) k += liste[i].grossier <= (trash ? 1u : 0u) && !(pasDites && dite[i]);
  return k;
}

// Dans la tâche du son (pieces.h) : décode et joue, la bouche suit comme pour une phrase
void lire(int r) {
  if (r < 0 || r >= nb) return;
  uint32_t taille = liste[r].taille, pos = 0;
  if (esp_partition_read(zone, liste[r].debut, mp3, taille) != ESP_OK) return;
  int32_t gain = (int32_t)(65536.0f * (son::volume / 100.0f) * (son::volume / 100.0f));
  mp3dec_init(dec);
  mp3dec_frame_info_t info;
  uint32_t taux = 0;
  while (pos < taille && !son::couper) {
    int n = mp3dec_decode_frame(dec, mp3 + pos, taille - pos, sortie, &info);
    if (!info.frame_bytes) break;
    pos += info.frame_bytes;
    if (!n) continue;
    if (!taux) { taux = info.hz; i2s_set_sample_rates(I2S_NUM_0, taux); son::debutVoix(); }
    const int pas = info.channels;
    static int16_t mono[256];
    for (int k = 0; k < n && !son::couper;) {
      int a = min(256, n - k);
      for (int j = 0; j < a; j++) mono[j] = sortie[(k + j) * pas];
      son::mesurerVoix(mono, a);
      for (int j = 0; j < a; j++) son::pousser((int16_t)((mono[j] * (int64_t)gain) >> 16));
      k += a;
    }
  }
  if (!taux) return;
  son::finVoix();
  for (int k = 0; k < 6 * 256; k++) son::pousser(0);        // vide le DMA avant de remettre le taux des bruitages
  son::vider();
  i2s_set_sample_rates(I2S_NUM_0, son::TAUX);
}

// ---------------- réception d'un paquet ----------------
static uint32_t ecrit = 0, efface = 0;
static uint8_t marque[4];
static String msg = "";
void envoi() {
  HTTPUpload& u = serveur.upload();
  if (u.status == UPLOAD_FILE_START) {
    son::stop(); for (uint32_t t = millis(); son::joue && millis() - t < 400;) delay(5);
    msg = ""; ecrit = efface = 0;
    if (!preparer()) msg = "pas de place";
    // Content-Length compte aussi l'emballage du formulaire (~200 octets) : refusé avant le premier effacement
    else if (serveur.clientContentLength() <= 0 || (uint32_t)serveur.clientContentLength() > zone->size) msg = "trop gros (" + String(zone->size) + " octets au plus), rien n'a été effacé";
    else if (son::joue) msg = "un son joue encore, réessaie";
  } else if (u.status == UPLOAD_FILE_WRITE && !msg.length()) {
    if (ecrit == 0) {
      if (u.currentSize < 8 || memcmp(u.buf, "CRP1", 4)) { msg = "ce n'est pas un paquet de répliques"; return; }
      nb = 0; memcpy(marque, u.buf, 4); memset(u.buf, 0xFF, 4);
    }
    if (ecrit + u.currentSize > zone->size) { msg = "trop gros"; return; }
    while (efface < ecrit + u.currentSize) {
      uint32_t a = min<uint32_t>(65536, zone->size - efface);
      if (esp_partition_erase_range(zone, efface, a) != ESP_OK) { msg = "effacement raté"; return; }
      efface += a; delay(1);
    }
    if (esp_partition_write(zone, ecrit, u.buf, u.currentSize) != ESP_OK) { msg = "écriture ratée"; return; }
    ecrit += u.currentSize;
  } else if (u.status == UPLOAD_FILE_END && !msg.length()) {
    if (!ecrit) { msg = "vide"; return; }
    if (esp_partition_write(zone, 0, marque, 4) != ESP_OK) { msg = "écriture ratée"; return; }
    charger();
    if (!nb) msg = "paquet abîmé";
  } else if (u.status == UPLOAD_FILE_ABORTED) { msg = "envoi interrompu"; charger(); }
}

static String echappe(const char* c) { String s; for (; *c; c++) { if (*c == '"' || *c == '\\') s += '\\'; if ((uint8_t)*c >= 32) s += *c; } return s; }
void routes() {
  serveur.on("/bruit/repliques", HTTP_GET, [] {
    String s; s.reserve(9000);
    s = "{\"titre\":\"" + echappe(titre) + "\",\"liste\":[";
    for (int i = 0; i < nb; i++) {
      if (i) s += ",";
      s += "[\"" + echappe(liste[i].nom) + "\",\"" + echappe(liste[i].texte) + "\"," + String(liste[i].dureeMs) + "," + String(liste[i].grossier ? 1 : 0) + "]";
    }
    s += "]}";
    serveur.sendHeader("Access-Control-Allow-Origin", "*"); serveur.send(200, "application/json", s);
  });
  serveur.on("/bruit/repliques", HTTP_POST, [] {
    serveur.sendHeader("Access-Control-Allow-Origin", "*");
    if (msg.length() || !nb) serveur.send(400, "text/plain", msg.length() ? msg : "rien reçu");
    else serveur.send(200, "text/plain", "ok " + String(nb));
  }, envoi);
  serveur.on("/bruit/repliques/somme", HTTP_GET, [] {
    uint32_t n = min<uint32_t>(arg("n"), zone ? zone->size : 0), h = 2166136261u; static uint8_t t[4096];
    for (uint32_t p = 0; p < n; p += 4096) { uint32_t a = min<uint32_t>(4096, n - p); esp_partition_read(zone, p, t, a); for (uint32_t i = 0; i < a; i++) h = (h ^ t[i]) * 16777619u; if (!(p & 0x3FFFF)) delay(1); }
    serveur.send(200, "text/plain", String(h, HEX));
  });
}
void demarrer() { son::jouerReplique = lire; charger(); }
}  // namespace rep
