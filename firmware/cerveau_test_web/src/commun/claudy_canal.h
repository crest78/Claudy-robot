// =====================================================================
//  claudy_canal.h — canal ESP-NOW automatique : toutes les cartes de
//  Claudy se retrouvent sur le canal Wi-Fi du cerveau, quel qu'il soit.
//
//  Le problème : ESP-NOW et le Wi-Fi partagent la même radio. Une carte
//  connectée à un Wi-Fi (le cerveau, ou la bouche reliée à la box) parle
//  forcément sur le canal de ce Wi-Fi. Les autres doivent la suivre.
//
//  La solution :
//   - une carte connectée à un Wi-Fi est une ANCRE : elle envoie une balise
//     (ClaudyBaliseMsg) 20 fois par seconde avec son canal ;
//   - les autres écoutent leur canal. Sans balise d'ancre depuis 1,5 s, elles
//     reviennent sur CLAUDY_CANAL_ESPNOW (11), puis vont écouter les canaux
//     1 à 13 l'un après l'autre (0,12 s chacun, 1,6 s en tout) jusqu'à
//     entendre une ancre, et restent sur son canal ;
//   - sans ancre nulle part, elles restent sur le canal 11 et recommencent
//     la recherche de plus en plus rarement (1 s, 10 s, 30 s puis toutes
//     les 60 s) ;
//   - la télécommande envoie une petite balise toutes les 0,5 s : tant
//     qu'on l'entend, on ne part pas chercher ailleurs (on lui obéit ici).
//
//  Utilisation (après claudyEnvoiDemarrer()) :
//    claudyCanalDemarrer(BALISE_YEUX);              // suit le cerveau
//    claudyCanalDemarrer(BALISE_CERVEAU, false);    // ne cherche jamais (il mène)
//  et, tout au début du callback de réception ESP-NOW :
//    if (claudyCanalRecu(donnees, taille)) return;  // c'était une balise
//  Côté télécommande, à chaque appui : claudyCanalActivite();
//  Moniteur série : claudyCanalEtat() affiche où on en est.
//
//  Tout tourne dans une petite tâche à part : rien à appeler dans loop(),
//  et la balise part même quand le programme est occupé (connexion TLS...).
// =====================================================================
#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include "claudy_messages.h"
#include "claudy_envoi.h"

#define CLAUDY_CANAL_MIN 1
#define CLAUDY_CANAL_MAX 13                 // Europe : canaux 1 à 13
#define CLAUDY_BALISE_ANCRE_MS   50         // une ancre envoie sa balise 20 fois par seconde
#define CLAUDY_BALISE_TELECO_MS  500        // la télécommande, 2 fois par seconde
#define CLAUDY_CANAL_PERTE_MS    1500       // sans balise d'ancre depuis ce temps : perdue
#define CLAUDY_CANAL_PALIER_MS   120        // temps d'écoute de chaque canal pendant la recherche
#define CLAUDY_CANAL_GARDE_MS    30000      // télécommande entendue (ou utilisée) : on reste

struct ClaudyCanalEtat {
  uint8_t role = BALISE_AUTRE;
  bool chercheur = true;                    // false : ne change jamais de canal tout seul
  volatile bool muet = false;               // mise à jour par Wi-Fi : ni balise ni changement de canal
  bool mene = true;                         // false : connectée, mais pas une ancre (la base chez le cerveau : c'est lui qu'on suit)
  bool bavard = true;                       // messages au moniteur série
  volatile uint32_t dernierAncre = 0;       // millis() de la dernière balise d'ancre entendue
  volatile uint32_t dernierTeleco = 0;      // ... de la télécommande
  volatile uint32_t derniereActivite = 0;   // claudyCanalActivite() (télécommande : appui)
  volatile uint8_t canalAncre = 0, roleAncre = 0;
  volatile bool ancreVue = false;           // au moins une balise d'ancre depuis le démarrage
  uint8_t canal = CLAUDY_CANAL_ESPNOW;      // canal actuel
  bool impose = false;                      // canal fixé par une connexion Wi-Fi ou un point d'accès
  bool perdu = false;
  bool balayage = false;
  uint8_t canalBalaye = 0, nbBalayes = 0;
  uint32_t finPalier = 0, prochainBalayage = 0;
  uint8_t echecs = 0;
  uint16_t numero = 0;
  uint32_t dernierEnvoi = 0;
  SemaphoreHandle_t verrou = nullptr;
  TaskHandle_t tache = nullptr;
};

inline ClaudyCanalEtat& claudyCanal() { static ClaudyCanalEtat e; return e; }

inline const char* claudyNomRole(uint8_t r) {
  switch (r) {
    case BALISE_CERVEAU: return "cerveau";
    case BALISE_BOUCHE: return "bouche";
    case BALISE_TELECOMMANDE: return "telecommande";
    case BALISE_YEUX: return "yeux";
    case BALISE_PANNEAU: return "panneau";
    case BALISE_BASE: return "base roulante";
    default: return "autre";
  }
}

// Appelé depuis le callback de réception ESP-NOW (tâche Wi-Fi) : court et sans attente.
inline bool claudyCanalRecu(const uint8_t* d, int n) {
  if (n != (int)sizeof(ClaudyBaliseMsg) || d[0] != CLAUDY_BALISE_MAGIC) return false;
  const ClaudyBaliseMsg* b = (const ClaudyBaliseMsg*)d;
  if (b->version != CLAUDY_BALISE_VERSION) return true;
  ClaudyCanalEtat& e = claudyCanal();
  if (b->ancre) {
    e.canalAncre = b->canal;
    e.roleAncre = b->role;
    e.dernierAncre = millis();
    e.ancreVue = true;
  } else if (b->role == BALISE_TELECOMMANDE) {
    e.dernierTeleco = millis();
  }
  return true;
}

inline void claudyCanalChanger_(uint8_t c) {
  ClaudyCanalEtat& e = claudyCanal();
  if (c < CLAUDY_CANAL_MIN || c > CLAUDY_CANAL_MAX) return;
  if (esp_wifi_set_channel(c, WIFI_SECOND_CHAN_NONE) == ESP_OK) e.canal = c;
}

inline uint32_t claudyCanalAttente_(uint8_t echecs) {
  static const uint32_t attentes[] = { 1000, 10000, 30000, 60000 };
  return attentes[echecs < 3 ? echecs : 3];
}

inline void claudyCanalTic_() {
  ClaudyCanalEtat& e = claudyCanal();
  if (e.muet) return;
  uint32_t t = millis();
  bool connecte = WiFi.status() == WL_CONNECTED;
  e.impose = connecte || (WiFi.getMode() & WIFI_AP);
  if (e.impose) {
    uint8_t c = WiFi.channel();
    if (c >= CLAUDY_CANAL_MIN && c <= CLAUDY_CANAL_MAX) e.canal = c;
    e.balayage = false;
    e.perdu = false;
  }

  // 1. Notre balise : ancre si connecté au Wi-Fi, sinon seulement la télécommande.
  // Le cerveau sur son propre Wi-Fi « Claudy robot » (ni box ni base) est une ancre aussi, toujours sur le canal 11 :
  // sinon les yeux et la bouche partent le chercher ailleurs toutes les minutes et ratent des messages.
  bool ancreAP = !connecte && e.role == BALISE_CERVEAU && (WiFi.getMode() & WIFI_AP);
  bool ancre = (connecte && e.mene) || ancreAP;
  uint32_t periode = ancre ? CLAUDY_BALISE_ANCRE_MS
                   : (e.role == BALISE_TELECOMMANDE ? CLAUDY_BALISE_TELECO_MS : 0);
  if (periode && t - e.dernierEnvoi >= periode) {
    ClaudyBaliseMsg b = { CLAUDY_BALISE_MAGIC, CLAUDY_BALISE_VERSION, e.role, ancreAP ? (uint8_t)CLAUDY_CANAL_ESPNOW : e.canal,
                          (uint8_t)(ancre ? 1 : 0), e.numero++ };
    esp_now_send(CLAUDY_DIFFUSION, (const uint8_t*)&b, sizeof(b));
    e.dernierEnvoi = t;
  }
  if (e.impose || !e.chercheur) return;

  // 2. On suit une ancre
  bool ancreOk = e.ancreVue && (t - e.dernierAncre < CLAUDY_CANAL_PERTE_MS);
  if (ancreOk) {
    uint8_t c = e.canalAncre;
    if (c != e.canal && c >= CLAUDY_CANAL_MIN && c <= CLAUDY_CANAL_MAX) claudyCanalChanger_(c);  // balise venue d'un canal voisin
    if (e.balayage || e.perdu) {
      if (e.bavard) Serial.printf("[canal] %s trouve : canal %d\n", claudyNomRole(e.roleAncre), e.canal);
      e.balayage = false; e.perdu = false; e.echecs = 0;
    }
    return;
  }

  // 3. Télécommande entendue ou utilisée récemment : on reste où elle est
  bool garde = (e.dernierTeleco && t - e.dernierTeleco < CLAUDY_CANAL_GARDE_MS) ||
               (e.derniereActivite && t - e.derniereActivite < CLAUDY_CANAL_GARDE_MS);
  if (e.balayage) {
    if (e.dernierTeleco && t - e.dernierTeleco < CLAUDY_CANAL_PALIER_MS) {   // la télécommande est ici
      if (e.bavard) Serial.printf("[canal] telecommande trouvee : canal %d\n", e.canal);
      e.balayage = false;
      return;
    }
    if ((int32_t)(t - e.finPalier) < 0) return;
    if (++e.nbBalayes >= CLAUDY_CANAL_MAX - CLAUDY_CANAL_MIN + 1) {        // tour complet : personne
      e.balayage = false;
      claudyCanalChanger_(CLAUDY_CANAL_ESPNOW);
      if (e.echecs < 255) e.echecs++;
      e.prochainBalayage = t + claudyCanalAttente_(e.echecs);
      if (e.bavard && e.echecs <= 3)
        Serial.printf("[canal] personne trouve, retour au canal %d (prochain essai dans %lu s)\n",
                      CLAUDY_CANAL_ESPNOW, (unsigned long)(claudyCanalAttente_(e.echecs) / 1000));
      return;
    }
    e.canalBalaye = e.canalBalaye >= CLAUDY_CANAL_MAX ? CLAUDY_CANAL_MIN : e.canalBalaye + 1;
    claudyCanalChanger_(e.canalBalaye);
    e.finPalier = t + CLAUDY_CANAL_PALIER_MS;
    return;
  }

  // 4. Ancre perdue : retour au canal de repli, puis recherche
  if (e.ancreVue && !e.perdu) {
    e.perdu = true;
    if (e.bavard) Serial.printf("[canal] %s perdu, retour au canal %d\n", claudyNomRole(e.roleAncre), CLAUDY_CANAL_ESPNOW);
    claudyCanalChanger_(CLAUDY_CANAL_ESPNOW);
    e.echecs = 0;
    e.prochainBalayage = t + claudyCanalAttente_(0);
  }
  if (garde) return;
  if ((int32_t)(t - e.prochainBalayage) >= 0) {
    e.balayage = true;
    e.nbBalayes = 0;
    e.canalBalaye = e.canal;                // on commence par le canal suivant
    e.canalBalaye = e.canalBalaye >= CLAUDY_CANAL_MAX ? CLAUDY_CANAL_MIN : e.canalBalaye + 1;
    claudyCanalChanger_(e.canalBalaye);
    e.finPalier = t + CLAUDY_CANAL_PALIER_MS;
  }
}

inline void claudyCanalTache_(void*) {
  ClaudyCanalEtat& e = claudyCanal();
  for (;;) {
    if (xSemaphoreTake(e.verrou, portMAX_DELAY) == pdTRUE) {
      claudyCanalTic_();
      xSemaphoreGive(e.verrou);
    }
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

// role : ClaudyRoleBalise de cette carte. chercheur = false : la carte ne
// change jamais de canal toute seule (le cerveau, une carte qui se connecte
// à un Wi-Fi) mais envoie quand même la balise quand elle est connectée.
inline bool claudyCanalDemarrer(uint8_t role, bool chercheur = true) {
  ClaudyCanalEtat& e = claudyCanal();
  if (e.tache) return true;
  e.role = role;
  e.chercheur = chercheur;
  uint8_t c = 0; wifi_second_chan_t s;
  if (esp_wifi_get_channel(&c, &s) == ESP_OK && c >= CLAUDY_CANAL_MIN && c <= CLAUDY_CANAL_MAX) e.canal = c;
  e.prochainBalayage = millis() + 2000;     // laisse le temps d'entendre une ancre sur le canal 11
  e.verrou = xSemaphoreCreateMutex();
  return xTaskCreate(claudyCanalTache_, "claudy_canal", 3072, nullptr, 2, &e.tache) == pdPASS;
}

// La télécommande vient d'être utilisée : si une recherche est en cours, on
// revient tout de suite au canal de repli pour que l'ordre parte au bon endroit.
inline void claudyCanalActivite() {
  ClaudyCanalEtat& e = claudyCanal();
  e.derniereActivite = millis();
  if (!e.verrou || !e.balayage) return;
  if (xSemaphoreTake(e.verrou, pdMS_TO_TICKS(50)) == pdTRUE) {
    if (e.balayage) { e.balayage = false; claudyCanalChanger_(CLAUDY_CANAL_ESPNOW); }
    xSemaphoreGive(e.verrou);
  }
}

inline uint8_t claudyCanalActuel() { return claudyCanal().canal; }

inline void claudyCanalEtat() {
  ClaudyCanalEtat& e = claudyCanal();
  uint32_t t = millis();
  Serial.printf("[canal] ESP-NOW sur le canal %d : ", e.canal);
  if (e.impose) Serial.printf("impose par le Wi-Fi de cette carte%s\n",
                              WiFi.status() == WL_CONNECTED ? " (balise envoyee : les autres suivent)" : "");
  else if (e.ancreVue && t - e.dernierAncre < CLAUDY_CANAL_PERTE_MS)
    Serial.printf("suit le %s\n", claudyNomRole(e.roleAncre));
  else if (!e.chercheur) Serial.println("fixe");
  else if (e.balayage) Serial.println("recherche en cours");
  else if (e.dernierTeleco && t - e.dernierTeleco < CLAUDY_CANAL_GARDE_MS) Serial.println("avec la telecommande");
  else Serial.printf("personne en vue, prochaine recherche dans %ld s\n",
                     (long)((int32_t)(e.prochainBalayage - t) > 0 ? (e.prochainBalayage - t) / 1000 : 0));
}
