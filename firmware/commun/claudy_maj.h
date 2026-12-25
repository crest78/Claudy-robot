// =====================================================================
//  claudy_maj.h — mise à jour PAR WI-FI (OTA) de toutes les cartes de Claudy
//
//  Plus besoin du câble USB : on choisit le fichier .bin dans l'appli iPhone
//  (onglet 🔄 Mise à jour) et elle l'envoie à la carte par le Wi-Fi
//  « Claudy robot ». Les réglages (NVS) ne sont jamais touchés.
//
//  Le fichier à envoyer est celui qui finit par « _0x10000.bin » (le programme
//  seul). Un fichier « COMPLET_0x0 » est refusé, comme le fichier d'une autre
//  carte : chaque programme porte son nom (CLAUDY_MAJ_CARTE) et la carte
//  vérifie que c'est bien le sien avant de redémarrer dessus. En cas de souci
//  (coupure, mauvais fichier), l'ancien programme reste en place.
//
//  Deux façons de s'en servir :
//
//  1) Carte qui a déjà un serveur web (cerveau, base, caméra) :
//       #define CLAUDY_MAJ_CARTE MAJ_CERVEAU     // avant l'include
//       #include "claudy_maj.h"
//       claudyMajRoutes(serveur);                // dans setup(), avant serveur.begin()
//     -> GET  /maj         : {"carte":"cerveau","compile":"...","libre":...}
//        POST /maj         : envoi du fichier (formulaire, champ « bin »)
//        GET  /maj/reveil?carte=oeil_gauche : réveille une carte ESP-NOW (ci-dessous)
//
//  2) Carte ESP-NOW sans Wi-Fi (yeux, bouche, télécommande) : elle dort côté
//     Wi-Fi. L'appli demande au cerveau (ou à la base) d'envoyer par ESP-NOW
//     un ClaudyMajMsg à son nom ; la carte rejoint alors la BOX (si le cerveau
//     ou la base la connaît : nom et mot de passe dans le message, version 2,
//     adresse http://claudy-<carte>.local) ou sinon « Claudy robot » à son
//     adresse fixe (192.168.100.211 à .214), ouvre /maj, et reçoit le
//     fichier. Sans fichier dans les 3 minutes, elle redémarre normalement.
//       - au début du callback ESP-NOW :   if (claudyMajRecu(d, n)) return;
//       - au début de loop() :             if (claudyMajBoucle()) return;
//       - pour dessiner : claudyMajEcran = [](uint8_t etat, int pct) { ... };
//       - avant de rejoindre le Wi-Fi : claudyMajAvant = [] { ... };   (la recherche de canal ESP-NOW s'arrête)
//
//  Pendant l'envoi, la carte annonce son avancement chaque seconde : tout Claudy se met en pause (claudy_pause.h).
//  Envoi coupé : une tâche à part (claudyMajGarde_) redémarre la carte après 30 s sans rien recevoir.
//     Moniteur série : la commande de chaque carte peut appeler claudyMajDemander().
// =====================================================================
#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Update.h>
#include <esp_ota_ops.h>
#include <esp_now.h>
#include "claudy_messages.h"
#include "claudy_pause.h"

// Le nom de chaque carte : il est gravé dans son programme et vérifié à la réception.
// (des #define et pas un enum : le préprocesseur doit pouvoir les comparer)
#define MAJ_CERVEAU      0
#define MAJ_BASE         1
#define MAJ_CAMERA       2
#define MAJ_OEIL_GAUCHE  3
#define MAJ_OEIL_DROIT   4
#define MAJ_BOUCHE       5
#define MAJ_TELECOMMANDE 6
#define MAJ_CORPS        7   // ESP32 du socle (servos du corps + radar) : box, sinon « Claudy robot »
#define MAJ_NB_CARTES    8
#ifndef CLAUDY_MAJ_CARTE
#error "définir CLAUDY_MAJ_CARTE (ex. MAJ_BOUCHE) avant #include \"claudy_maj.h\""
#endif

inline const char* claudyNomCarteMaj(uint8_t c) {
  static const char* const N[] = { "cerveau", "base", "camera", "oeil_gauche", "oeil_droit", "bouche", "telecommande", "corps" };
  return c < MAJ_NB_CARTES ? N[c] : "?";
}
inline int claudyCarteMajParNom(const String& s) {
  for (int c = 0; c < MAJ_NB_CARTES; c++) if (s == claudyNomCarteMaj(c)) return c;
  return -1;
}

// Wi-Fi rejoint par les cartes ESP-NOW pendant une mise à jour (créé par la base, ou par le cerveau seul)
#define CLAUDY_MAJ_WIFI      "Claudy robot"
#define CLAUDY_MAJ_MDP       "claudy1234"
#define CLAUDY_MAJ_DUREE_MS  180000UL      // 3 min sans fichier (10 avant le 25 déc.) : on redémarre normalement
#ifndef CLAUDY_MAJ_COUPE_MS
#define CLAUDY_MAJ_COUPE_MS  30000UL       // envoi commencé, plus rien depuis 30 s : raté, on redémarre
#endif
// Adresses fixes : cerveau .200, caméra .201, base .1, corps .215 ; yeux, bouche, télécommande :
inline IPAddress claudyIpCarteMaj(uint8_t c) {
  switch (c) {
    case MAJ_CERVEAU: return IPAddress(192, 168, 100, 164);
    case MAJ_CAMERA: return IPAddress(192, 168, 100, 201);
    case MAJ_OEIL_GAUCHE: return IPAddress(192, 168, 100, 211);
    case MAJ_OEIL_DROIT: return IPAddress(192, 168, 100, 212);
    case MAJ_BOUCHE: return IPAddress(192, 168, 100, 213);
    case MAJ_TELECOMMANDE: return IPAddress(192, 168, 100, 214);
    case MAJ_CORPS: return IPAddress(192, 168, 100, 215);
    default: return IPAddress(192, 168, 100, 1);
  }
}

// ---------------------------------------------------------------------
//  La box (20 déc.) : à la maison, toutes les cartes vont sur la box (Internet),
//  ailleurs elles retombent sur « Claudy robot ». Le cerveau et la base appellent
//  claudyMajBox(nom, mdp) au démarrage : ils glissent la box dans le réveil des
//  yeux, de la bouche et de la télécommande (seulement à ce moment-là).
// ---------------------------------------------------------------------
#define CLAUDY_MAJ_VERSION_BOX 2
#define CLAUDY_BOX_PERDUE_MS 60000UL       // box partie depuis 1 min : la carte redémarre (et retombe sur « Claudy robot »)
struct __attribute__((packed)) ClaudyMajBoxMsg {
  uint8_t magic;        // CLAUDY_MAJ_MAGIC
  uint8_t version;      // CLAUDY_MAJ_VERSION_BOX
  uint8_t carte;
  uint8_t reserve;
  char ssid[33];
  char mdp[65];
};
struct ClaudyMajBoxInfo { String ssid, mdp; };
inline ClaudyMajBoxInfo& claudyMajBoxRef() { static ClaudyMajBoxInfo b; return b; }
inline void claudyMajBox(const String& ssid, const String& mdp) { claudyMajBoxRef().ssid = ssid; claudyMajBoxRef().mdp = mdp; }

// Marqueur gravé dans le programme : la carte ne garde un fichier que s'il contient
// le SIEN (seul le marqueur de cette carte est compilé dans son programme).
#define CLAUDY_MAJ_TXT_(x) #x
#define CLAUDY_MAJ_TXT(x) CLAUDY_MAJ_TXT_(x)
#if CLAUDY_MAJ_CARTE == MAJ_CERVEAU
#define CLAUDY_MAJ_NOM "cerveau"
#elif CLAUDY_MAJ_CARTE == MAJ_BASE
#define CLAUDY_MAJ_NOM "base"
#elif CLAUDY_MAJ_CARTE == MAJ_CAMERA
#define CLAUDY_MAJ_NOM "camera"
#elif CLAUDY_MAJ_CARTE == MAJ_OEIL_GAUCHE
#define CLAUDY_MAJ_NOM "oeil_gauche"
#elif CLAUDY_MAJ_CARTE == MAJ_OEIL_DROIT
#define CLAUDY_MAJ_NOM "oeil_droit"
#elif CLAUDY_MAJ_CARTE == MAJ_BOUCHE
#define CLAUDY_MAJ_NOM "bouche"
#elif CLAUDY_MAJ_CARTE == MAJ_TELECOMMANDE
#define CLAUDY_MAJ_NOM "telecommande"
#elif CLAUDY_MAJ_CARTE == MAJ_CORPS
#define CLAUDY_MAJ_NOM "corps"
#else
#error "CLAUDY_MAJ_CARTE inconnue"
#endif
inline const char* claudyMajMarqueur() { return "@CLAUDY_CARTE=" CLAUDY_MAJ_NOM "@"; }
// Nom sur le réseau : claudy-oeil-gauche.local, claudy-corps.local…
inline String claudyMajNomHote() { String n = "claudy-" CLAUDY_MAJ_NOM; n.replace('_', '-'); return n; }

// ---------------------------------------------------------------------
//  Réception du fichier (commune à toutes les cartes)
// ---------------------------------------------------------------------
struct ClaudyMajEtat {
  volatile bool enCours = false;
  bool marqueurVu = false;
  String erreur;
  size_t recu = 0, attendu = 0;
  uint8_t idx = 0;               // lettres du marqueur déjà reconnues
  uint8_t prec = 0;              // octet précédent
  uint8_t debut[16];             // 16 premiers octets (en-tête du programme)
  int dernierPct = -1;
  volatile uint32_t dernierEnvoi = 0;     // millis() du dernier morceau reçu (ou du début)
  uint32_t annonceMs = 0;        // dernière annonce ESP-NOW
  uint32_t finiMs = 0;           // raté : la carte réveillée redémarre peu après
};
inline ClaudyMajEtat& claudyMaj() { static ClaudyMajEtat e; return e; }

// Écran de la carte pendant la mise à jour (facultatif). etat : voir ci-dessous.
enum { MAJ_ECRAN_CONNEXION = 0, MAJ_ECRAN_PRETE, MAJ_ECRAN_RECOIT, MAJ_ECRAN_OK, MAJ_ECRAN_ERREUR };
typedef void (*ClaudyMajDessin)(uint8_t etat, int pct);   // pct = -1 : taille inconnue
inline ClaudyMajDessin& claudyMajEcranRef() { static ClaudyMajDessin f = nullptr; return f; }
#define claudyMajEcran claudyMajEcranRef()
// « Je reçois, 43 % » : les autres cartes se mettent en pause (claudy_pause.h)
inline void claudyMajAnnoncer(uint8_t phase, int pct) {
  static const uint8_t TOUS[6] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
  ClaudyPauseMsg m = { CLAUDY_PAUSE_MAGIC, CLAUDY_PAUSE_VERSION, CLAUDY_MAJ_CARTE, phase, CLAUDY_MAJ_CARTE, (int8_t)pct, {0, 0} };
  esp_now_send(TOUS, (const uint8_t*)&m, sizeof m);      // ESP-NOW éteint : refusé, sans conséquence
}
inline void claudyMajDessiner(uint8_t etat, int pct) {
  if (etat >= MAJ_ECRAN_OK) for (int i = 0; i < 3; i++) claudyMajAnnoncer(etat == MAJ_ECRAN_OK ? PAUSE_OK : PAUSE_RATE, pct);
  if (claudyMajEcran) claudyMajEcran(etat, pct);
}

// Mémoire interne libre et plus gros morceau : les tampons du Wi-Fi viennent de là
inline uint32_t claudyMajLibre_() { return heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT); }
inline uint32_t claudyMajBloc_() { return heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT); }

// ---------------------------------------------------------------------
//  Trace (#define CLAUDY_MAJ_TRACE avant l'include) : mémoire, signal et coupures du Wi-Fi pendant l'envoi.
//  Pendant un envoi bloqué, la carte ne peut pas répondre : la trace est gardée dans la mémoire RTC, qui survit au
//  redémarrage (pas à une coupure de courant), et se lit au réveil suivant dans GET /maj, champ « dernier ».
//  Seulement la bouche pour l'instant : la caméra n'a pas la place.
// ---------------------------------------------------------------------
#ifdef CLAUDY_MAJ_TRACE
#define CLAUDY_MAJ_TRACE_OK 0xC1A0D7A1
struct ClaudyMajTrace {
  uint32_t ok;                   // CLAUDY_MAJ_TRACE_OK, sinon la mémoire RTC ne contient rien de bon
  uint32_t recu, dureeMs;        // octets reçus, temps depuis le début de l'envoi
  uint32_t libreMin, blocMin;    // mémoire interne : le plus bas vu
  int32_t  rssiMin;              // signal le plus faible (dBm)
  uint32_t coupures, raison;     // nombre de coupures, dernière raison (wifi_err_reason_t : 200 = la box ne s'entend plus)
  uint32_t coupeMs, retourMs;    // dernière coupure et dernier retour, depuis le début de l'envoi
};
RTC_NOINIT_ATTR static ClaudyMajTrace claudyMajTrace_;
static uint32_t claudyMajTraceDebut_ = 0;
static ClaudyMajTrace claudyMajAvantDernier_ = {};     // l'envoi d'avant, tel que trouvé au réveil
inline void claudyMajTraceMesurer() {                  // toutes les secondes pendant l'envoi
  ClaudyMajTrace& t = claudyMajTrace_;
  if (!claudyMajTraceDebut_) return;
  t.libreMin = min(t.libreMin, claudyMajLibre_()); t.blocMin = min(t.blocMin, claudyMajBloc_());
  if (WiFi.status() == WL_CONNECTED) t.rssiMin = min<int32_t>(t.rssiMin, WiFi.RSSI());
  t.recu = claudyMaj().recu; t.dureeMs = millis() - claudyMajTraceDebut_;
  Serial.printf("[MAJ] %u octets en %u ms, memoire %u (bloc %u), signal %d dBm, %u coupure(s)\n", (unsigned)t.recu, (unsigned)t.dureeMs,
                (unsigned)claudyMajLibre_(), (unsigned)claudyMajBloc_(), (int)WiFi.RSSI(), (unsigned)t.coupures);
}
inline void claudyMajTraceEnvoi() {                    // un envoi commence
  claudyMajTrace_ = { CLAUDY_MAJ_TRACE_OK, 0, 0, 0xFFFFFFFFu, 0xFFFFFFFFu, 0, 0, 0, 0, 0 };
  claudyMajTraceDebut_ = max<uint32_t>(1, millis());
  claudyMajTraceMesurer();
}
inline void claudyMajTracePreparer() {                 // la carte passe en mise à jour
  if (claudyMajTrace_.ok == CLAUDY_MAJ_TRACE_OK) claudyMajAvantDernier_ = claudyMajTrace_;
  WiFi.onEvent([](WiFiEvent_t, WiFiEventInfo_t i) {
    if (!claudyMajTraceDebut_) return;                 // avant l'envoi : ce n'est que la connexion
    uint32_t t = millis() - claudyMajTraceDebut_;
    claudyMajTrace_.coupures++; claudyMajTrace_.raison = i.wifi_sta_disconnected.reason; claudyMajTrace_.coupeMs = t;
  }, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  WiFi.onEvent([](WiFiEvent_t, WiFiEventInfo_t) {
    if (claudyMajTraceDebut_) claudyMajTrace_.retourMs = millis() - claudyMajTraceDebut_;
  }, ARDUINO_EVENT_WIFI_STA_GOT_IP);
}
inline String claudyMajTraceJson() {
  char b[320];
  int n = snprintf(b, sizeof b, ",\"rssi\":%d", (int)WiFi.RSSI());
  const ClaudyMajTrace& t = claudyMajAvantDernier_;
  if (t.ok == CLAUDY_MAJ_TRACE_OK)
    snprintf(b + n, sizeof b - n, ",\"dernier\":{\"recu\":%u,\"ms\":%u,\"memoire_min\":%u,\"bloc_min\":%u,\"rssi_min\":%d,\"coupures\":%u,\"raison\":%u,\"coupe_ms\":%u,\"retour_ms\":%u}",
             (unsigned)t.recu, (unsigned)t.dureeMs, (unsigned)t.libreMin, (unsigned)t.blocMin, (int)t.rssiMin, (unsigned)t.coupures, (unsigned)t.raison,
             (unsigned)t.coupeMs, (unsigned)t.retourMs);
  return b;
}
#endif

// Garde : le serveur web du cœur 2.0.17 attend l'octet suivant SANS LIMITE DE TEMPS (Parsing.cpp, _uploadReadByte).
// Si le PC ou le Wi-Fi disparaît sans fermer la connexion, loop() reste bloqué là pour toujours : le 25 déc., la bouche
// est restée figée sur « RECEPTION » jusqu'à ce que matt coupe le courant. Cette tâche, elle, continue de tourner.
// L'ancien programme est intact : la carte repart dessus.
inline void claudyMajGarde_(void*) {
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(1000));
    ClaudyMajEtat& e = claudyMaj();
#ifdef CLAUDY_MAJ_TRACE
    if (e.enCours) claudyMajTraceMesurer();
#endif
    uint32_t dernier = e.dernierEnvoi;       // lu avant millis() : jamais « dans le futur »
    if (!e.enCours || millis() - dernier < CLAUDY_MAJ_COUPE_MS) continue;
    claudyMajDessiner(MAJ_ECRAN_ERREUR, 0);
    vTaskDelay(pdMS_TO_TICKS(3000));
    esp_restart();
  }
}
inline void claudyMajGarder() {
  static bool lancee = false;
  if (!lancee) lancee = xTaskCreate(claudyMajGarde_, "garde_maj", 4096, nullptr, 3, nullptr) == pdPASS;
}

inline void claudyMajCors(WebServer& s) {
  s.sendHeader("Access-Control-Allow-Origin", "*");
  s.sendHeader("Access-Control-Allow-Headers", "*");
  s.sendHeader("Cache-Control", "no-store");
}

inline String claudyMajInfo() {
  const esp_partition_t* p = esp_ota_get_running_partition();
  const esp_partition_t* q = esp_ota_get_next_update_partition(nullptr);
  String s = "{\"carte\":\"";
  s += CLAUDY_MAJ_NOM;
  s += "\",\"compile\":\"" __DATE__ " " __TIME__ "\",\"partition\":\"";
  s += p ? p->label : "?";
  s += "\",\"libre\":";
  s += q ? (uint32_t)q->size : 0;
  s += ",\"rev\":" CLAUDY_MAJ_TXT(CLAUDY_MESSAGES_REVISION);
  s += ",\"memoire\":"; s += claudyMajLibre_();
  s += ",\"bloc\":"; s += claudyMajBloc_();
#ifdef CLAUDY_MAJ_TRACE
  s += claudyMajTraceJson();
#endif
  s += "}";
  return s;
}

// Un morceau du fichier arrive (fonction de « upload » du WebServer).
inline void claudyMajMorceau(WebServer& s) {
  ClaudyMajEtat& e = claudyMaj();
  HTTPUpload& u = s.upload();
  if (u.status == UPLOAD_FILE_START) {
    e = ClaudyMajEtat();
    e.dernierEnvoi = millis();                // avant enCours : la garde lit les deux
    e.enCours = true;
#ifdef CLAUDY_MAJ_TRACE
    claudyMajTraceEnvoi();
#endif
    claudyMajGarder();
    e.attendu = s.hasArg("taille") ? (size_t)s.arg("taille").toInt() : 0;
    Serial.printf("[MAJ] fichier « %s » (%u octets annoncés)\n", u.filename.c_str(), (unsigned)e.attendu);
    if (!Update.begin(UPDATE_SIZE_UNKNOWN)) { e.erreur = "pas de place pour la mise à jour"; }
    claudyMajDessiner(MAJ_ECRAN_RECOIT, 0);
  } else if (u.status == UPLOAD_FILE_WRITE) {
    e.dernierEnvoi = millis();
    if (e.erreur.length() || !e.enCours) return;
    const uint8_t* d = u.buf;
    const char* m = claudyMajMarqueur();
    size_t lm = strlen(m);
    for (size_t i = 0; i < u.currentSize; i++) {
      size_t pos = e.recu + i;
      uint8_t b = d[i];
      if (pos < 16) e.debut[pos] = b;
      // un fichier COMPLET (0x0) a une table des partitions à 0x8000 : refusé
      if (pos == 0x8001 && e.prec == 0xAA && b == 0x50) e.erreur = "fichier COMPLET_0x0 : envoie le fichier _0x10000.bin";
      if (!e.marqueurVu) {
        if (b == (uint8_t)m[e.idx]) { if (++e.idx == lm) e.marqueurVu = true; }
        else e.idx = (b == (uint8_t)m[0]) ? 1 : 0;
      }
      e.prec = b;
    }
    if (e.recu == 0 && u.currentSize >= 14) {
      if (d[0] != 0xE9) e.erreur = "ce n'est pas un programme ESP32 (.bin)";
      else if ((d[12] | (d[13] << 8)) != CONFIG_IDF_FIRMWARE_CHIP_ID) e.erreur = "programme fait pour une autre puce (ESP32 / ESP32-S3)";
    }
    if (!e.erreur.length() && Update.write(u.buf, u.currentSize) != u.currentSize) e.erreur = String("écriture : ") + Update.errorString();
    e.recu += u.currentSize;
    e.dernierEnvoi = millis();
    if (e.erreur.length()) { Update.abort(); Serial.printf("[MAJ] refusé : %s\n", e.erreur.c_str()); claudyMajDessiner(MAJ_ECRAN_ERREUR, 0); return; }
    int pct = e.attendu ? (int)min<size_t>(99, e.recu * 100 / e.attendu) : -1;
    if (!e.annonceMs || (int32_t)(millis() - e.annonceMs) >= 1000) { e.annonceMs = millis() | 1; claudyMajAnnoncer(PAUSE_RECOIT, pct); }
    if (pct != e.dernierPct) { e.dernierPct = pct; claudyMajDessiner(MAJ_ECRAN_RECOIT, pct); }
  } else if (u.status == UPLOAD_FILE_END) {
    if (e.erreur.length()) return;
    if (!e.marqueurVu) {
      e.erreur = "ce fichier n'est pas celui de la carte « " CLAUDY_MAJ_NOM " »";
      Update.abort();
    } else if (!Update.end(true)) {
      e.erreur = String("fichier abîmé : ") + Update.errorString();
    }
    Serial.printf("[MAJ] %u octets reçus : %s\n", (unsigned)e.recu, e.erreur.length() ? e.erreur.c_str() : "OK");
    claudyMajDessiner(e.erreur.length() ? MAJ_ECRAN_ERREUR : MAJ_ECRAN_OK, 100);
  } else if (u.status == UPLOAD_FILE_ABORTED) {
    Update.abort();
    e.erreur = "envoi interrompu";
    e.enCours = false; e.finiMs = millis() | 1;
    claudyMajDessiner(MAJ_ECRAN_ERREUR, 0);
  }
}

// Fin de l'envoi : réponse à l'appli, puis redémarrage sur le nouveau programme.
inline void claudyMajFin(WebServer& s) {
  ClaudyMajEtat& e = claudyMaj();
  claudyMajCors(s);
  if (!e.enCours) e.erreur = "aucun fichier reçu";
  bool ok = !e.erreur.length();
  String r = String("{\"ok\":") + (ok ? "true" : "false") + ",\"carte\":\"" CLAUDY_MAJ_NOM "\",\"octets\":" + String(e.recu) + ",\"erreur\":\"" + e.erreur + "\"}";
  s.send(ok ? 200 : 400, "application/json", r);
  e.enCours = false;
  if (ok) {
    Serial.println("[MAJ] redémarrage sur le nouveau programme");
    delay(600);
    ESP.restart();
  }
  e.finiMs = millis() | 1;
}

// Envoi par ESP-NOW de l'ordre « rejoins le Wi-Fi pour ta mise à jour » (plusieurs fois, pour être sûr).
// Box connue : d'abord la version 2 (avec la box), puis la version 1 (anciens programmes : « Claudy robot »).
inline bool claudyMajReveiller(uint8_t carte) {
  static const uint8_t TOUS[6] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
  bool ok = false;
  const ClaudyMajBoxInfo& b = claudyMajBoxRef();
  if (b.ssid.length()) {
    ClaudyMajBoxMsg x = {};
    x.magic = CLAUDY_MAJ_MAGIC; x.version = CLAUDY_MAJ_VERSION_BOX; x.carte = carte;
    strlcpy(x.ssid, b.ssid.c_str(), sizeof x.ssid); strlcpy(x.mdp, b.mdp.c_str(), sizeof x.mdp);
    for (int i = 0; i < 4; i++) { ok |= esp_now_send(TOUS, (const uint8_t*)&x, sizeof(x)) == ESP_OK; delay(40); }
  }
  ClaudyMajMsg m = {};
  m.magic = CLAUDY_MAJ_MAGIC; m.version = CLAUDY_MAJ_VERSION; m.carte = carte;
  for (int i = 0; i < 4; i++) { ok |= esp_now_send(TOUS, (const uint8_t*)&m, sizeof(m)) == ESP_OK; delay(40); }
  return ok;
}

// Le cerveau y met Claudy en pause (mode_maj.h) dès qu'on réveille une carte
inline void (*&claudyMajAuReveilRef())(uint8_t carte) { static void (*f)(uint8_t) = nullptr; return f; }
#define claudyMajAuReveil claudyMajAuReveilRef()

// Cartes avec serveur web (cerveau, base, caméra) : ajoute /maj et /maj/reveil.
inline void claudyMajRoutes(WebServer& s) {
  s.on("/maj", HTTP_GET, [&s] { claudyMajCors(s); s.send(200, "application/json", claudyMajInfo()); });
  s.on("/maj", HTTP_OPTIONS, [&s] { claudyMajCors(s); s.send(204); });
  s.on("/maj", HTTP_POST, [&s] { claudyMajFin(s); }, [&s] { claudyMajMorceau(s); });
  s.on("/maj/reveil", HTTP_GET, [&s] {
    claudyMajCors(s);
    int c = claudyCarteMajParNom(s.arg("carte"));
    if (c < MAJ_OEIL_GAUCHE || c == MAJ_CORPS) { s.send(400, "application/json", "{\"ok\":false,\"erreur\":\"carte inconnue\"}"); return; }
    if (claudyMajAuReveil) claudyMajAuReveil(c);
    bool ok = claudyMajReveiller(c);
    Serial.printf("[MAJ] réveil de « %s » par ESP-NOW : %s\n", claudyNomCarteMaj(c), ok ? "envoyé" : "ÉCHEC");
    s.send(ok ? 200 : 503, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false,\"erreur\":\"ESP-NOW indisponible\"}");
  });
}

// ---------------------------------------------------------------------
//  Cartes ESP-NOW (yeux, bouche, télécommande) : mode « mise à jour »
// ---------------------------------------------------------------------
struct ClaudyMajStation {
  volatile bool demande = false;
  bool active = false;
  uint32_t debut = 0;
  WebServer* srv = nullptr;
};
inline ClaudyMajStation& claudyMajSt() { static ClaudyMajStation s; return s; }

// À faire juste avant de rejoindre le Wi-Fi (facultatif)
inline void (*&claudyMajAvantRef())() { static void (*f)() = nullptr; return f; }
#define claudyMajAvant claudyMajAvantRef()

inline void claudyMajDemander() { claudyMajSt().demande = true; }

// Au tout début du callback ESP-NOW : true = c'était un ordre de mise à jour.
inline bool claudyMajRecu(const uint8_t* d, int n) {
  if (n < 1 || d[0] != CLAUDY_MAJ_MAGIC) return false;
  if (n == (int)sizeof(ClaudyMajBoxMsg)) {                    // version 2 : avec la box
    const ClaudyMajBoxMsg* x = (const ClaudyMajBoxMsg*)d;
    if (x->version == CLAUDY_MAJ_VERSION_BOX && x->carte == CLAUDY_MAJ_CARTE && !claudyMajSt().active) {
      char s[33], p[65];
      memcpy(s, x->ssid, 32); s[32] = 0; memcpy(p, x->mdp, 64); p[64] = 0;
      claudyMajBox(s, p);
      claudyMajSt().demande = true;
    }
    return true;
  }
  if (n != (int)sizeof(ClaudyMajMsg)) return false;
  const ClaudyMajMsg* m = (const ClaudyMajMsg*)d;
  if (m->version == CLAUDY_MAJ_VERSION && m->carte == CLAUDY_MAJ_CARTE) claudyMajSt().demande = true;
  return true;
}

// À appeler au début de loop() : true = mode mise à jour, le reste de loop() ne doit pas tourner.
inline bool claudyMajBoucle() {
  ClaudyMajStation& st = claudyMajSt();
  if (!st.active && !st.demande) return false;
  if (!st.active) {
    st.active = true;
    st.debut = millis();
    if (claudyMajAvant) claudyMajAvant();
#ifdef CLAUDY_MAJ_TRACE
    claudyMajTracePreparer();
#endif
    claudyMajDessiner(MAJ_ECRAN_CONNEXION, 0);
    uint8_t canal = WiFi.channel();
    WiFi.disconnect(false, false);
    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false);
    WiFi.setHostname(claudyMajNomHote().c_str());
    const ClaudyMajBoxInfo& b = claudyMajBoxRef();
    uint32_t t0 = millis();
    if (b.ssid.length()) {                          // 1) la box (adresse donnée par la box, nom claudy-<carte>.local)
      Serial.printf("[MAJ] mode mise à jour : je rejoins la box « %s »\n", b.ssid.c_str());
      WiFi.config(INADDR_NONE, INADDR_NONE, INADDR_NONE);
      WiFi.begin(b.ssid.c_str(), b.mdp.c_str());
      while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) delay(100);
      if (WiFi.status() != WL_CONNECTED) WiFi.disconnect(false, false);
    }
    if (WiFi.status() != WL_CONNECTED) {            // 2) « Claudy robot », adresse fixe
      Serial.printf("[MAJ] mode mise à jour : je rejoins « %s » en %s\n", CLAUDY_MAJ_WIFI,
                    claudyIpCarteMaj(CLAUDY_MAJ_CARTE).toString().c_str());
      WiFi.config(claudyIpCarteMaj(CLAUDY_MAJ_CARTE), IPAddress(192, 168, 100, 1), IPAddress(255, 255, 255, 0));
      WiFi.begin(CLAUDY_MAJ_WIFI, CLAUDY_MAJ_MDP, canal);
      t0 = millis();
      while (WiFi.status() != WL_CONNECTED && millis() - t0 < 12000) delay(100);
    }
    if (WiFi.status() != WL_CONNECTED) {            // sur un autre canal ? on cherche partout
      WiFi.disconnect(false, false);
      WiFi.begin(CLAUDY_MAJ_WIFI, CLAUDY_MAJ_MDP);
      t0 = millis();
      while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) delay(100);
    }
    if (WiFi.status() != WL_CONNECTED) {
      Serial.println("[MAJ] ni box ni « Claudy robot » : redémarrage normal");
      claudyMajDessiner(MAJ_ECRAN_ERREUR, 0);
      delay(3000);
      ESP.restart();
    }
    if (MDNS.begin(claudyMajNomHote().c_str())) MDNS.addService("http", "tcp", 80);
    st.srv = new WebServer(80);
    WebServer& s = *st.srv;
    s.on("/", HTTP_GET, [&s] { claudyMajCors(s); s.send(200, "application/json", claudyMajInfo()); });
    s.on("/maj", HTTP_GET, [&s] { claudyMajCors(s); s.send(200, "application/json", claudyMajInfo()); });
    s.on("/maj", HTTP_OPTIONS, [&s] { claudyMajCors(s); s.send(204); });
    s.on("/maj", HTTP_POST, [&s] { claudyMajFin(s); }, [&s] { claudyMajMorceau(s); });
    s.on("/maj/annuler", HTTP_GET, [&s] { claudyMajCors(s); s.send(200, "application/json", "{\"ok\":true}"); delay(300); ESP.restart(); });
    s.begin();
    Serial.printf("[MAJ] prête : http://%s/maj (canal %d)\n", WiFi.localIP().toString().c_str(), WiFi.channel());
    claudyMajDessiner(MAJ_ECRAN_PRETE, 0);
  }
  st.srv->handleClient();
  ClaudyMajEtat& e = claudyMaj();
  uint32_t fin = e.finiMs;
  if (fin && (int32_t)(millis() - fin) > 4000) {        // raté ou refusé : l'ancien programme reste, on ne traîne pas sur cet écran
    Serial.println("[MAJ] raté : l'ancien programme reste, redémarrage");
    ESP.restart();
  }
  if (!e.enCours && millis() - st.debut > CLAUDY_MAJ_DUREE_MS) {
    Serial.println("[MAJ] aucun fichier : redémarrage normal");
    ESP.restart();
  }
  delay(2);
  return true;
}
