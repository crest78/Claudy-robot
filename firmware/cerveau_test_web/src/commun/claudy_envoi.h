// =====================================================================
//  claudy_envoi.h — côté ROBOT (bouche / cerveau) : envoyer l'humeur
//  de Claudy au panneau LED et aux yeux par ESP-NOW.
//
//  Utilisation (Arduino) :
//    #include "claudy_envoi.h"
//    void setup() { claudyEnvoiDemarrer(); }
//    ...
//    claudyEnvoyerHumeur(EXPR_CONTENT);              // tout le monde est content
//    claudyEnvoyerAction(ACTION_REPLIQUE, CIBLE_PANNEAU);  // Claudy et Pixel papotent
//    claudyEnvoyerRegard(-60, 0);                    // regarder vers la gauche
//
//  Les messages partent en diffusion (FF:FF:FF:FF:FF:FF) : pas besoin de
//  connaître l'adresse MAC du panneau. Toutes les cartes doivent être sur
//  le même canal Wi-Fi : au démarrage CLAUDY_CANAL_ESPNOW (claudy_messages.h),
//  puis claudy_canal.h les fait suivre la carte connectée à un Wi-Fi (le
//  cerveau, ou la bouche reliée à la box), quel que soit son canal.
// =====================================================================
#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include "claudy_messages.h"

static const uint8_t CLAUDY_DIFFUSION[6] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };

// À appeler une fois dans setup(). Ne coupe pas une connexion Wi-Fi existante.
inline bool claudyEnvoiDemarrer() {
  if (WiFi.getMode() == WIFI_OFF) WiFi.mode(WIFI_STA);
  if (WiFi.status() != WL_CONNECTED)
    esp_wifi_set_channel(CLAUDY_CANAL_ESPNOW, WIFI_SECOND_CHAN_NONE);
  if (esp_now_init() != ESP_OK) return false;
  esp_now_peer_info_t pair = {};
  memcpy(pair.peer_addr, CLAUDY_DIFFUSION, 6);
  pair.channel = 0;        // 0 = canal actuel de la carte
  pair.encrypt = false;
  if (!esp_now_is_peer_exist(CLAUDY_DIFFUSION)) esp_now_add_peer(&pair);
  return true;
}

inline bool claudyEnvoyer(const ClaudyMessage& m) {
  return esp_now_send(CLAUDY_DIFFUSION, (const uint8_t*)&m, sizeof(m)) == ESP_OK;
}

inline ClaudyMessage claudyMessageVide(uint8_t cible = CIBLE_TOUS) {
  ClaudyMessage m = {};
  m.magic = CLAUDY_MSG_MAGIC;
  m.version = CLAUDY_MSG_VERSION;
  m.cible = cible;
  m.expression = EXPR_INCHANGEE;
  m.action = ACTION_AUCUNE;
  return m;
}

inline bool claudyEnvoyerHumeur(ClaudyExpression e, uint8_t cible = CIBLE_TOUS) {
  ClaudyMessage m = claudyMessageVide(cible);
  m.expression = e;
  return claudyEnvoyer(m);
}

inline bool claudyEnvoyerAction(ClaudyAction a, uint8_t cible = CIBLE_TOUS) {
  ClaudyMessage m = claudyMessageVide(cible);
  m.action = a;
  return claudyEnvoyer(m);
}

// x, y entre -100 et 100. Appelle claudyRegardLibre() pour lui rendre sa liberté.
inline bool claudyEnvoyerRegard(int8_t x, int8_t y, uint8_t cible = CIBLE_TOUS) {
  ClaudyMessage m = claudyMessageVide(cible);
  m.regardX = x; m.regardY = y; m.regardImpose = 1;
  return claudyEnvoyer(m);
}

inline bool claudyRegardLibre(uint8_t cible = CIBLE_TOUS) {
  return claudyEnvoyer(claudyMessageVide(cible));
}

inline bool claudyEnvoyerLuminosite(uint8_t lum, uint8_t cible = CIBLE_PANNEAU) {
  ClaudyMessage m = claudyMessageVide(cible);
  m.luminosite = lum;
  return claudyEnvoyer(m);
}

// Animation des yeux (ClaudyAnimation). dureeDs : 0 = durée normale,
// sinon en dixièmes de seconde, CLAUDY_ANIM_EN_BOUCLE = jusqu'à ANIM_AUCUNE.
//   claudyEnvoyerAnimation(ANIM_REFLECHIT, CLAUDY_ANIM_EN_BOUCLE);  // pendant que Claude répond
//   claudyEnvoyerAnimation(ANIM_AUCUNE);                              // fini
inline bool claudyEnvoyerAnimation(uint8_t anim, uint16_t dureeDs = 0) {
  ClaudyAnimationMsg m = { CLAUDY_ANIM_MAGIC, CLAUDY_ANIM_VERSION, CIBLE_YEUX, anim, dureeDs };
  return esp_now_send(CLAUDY_DIFFUSION, (const uint8_t*)&m, sizeof(m)) == ESP_OK;
}

// Met les yeux à l'heure (heure locale). À envoyer au démarrage du cerveau, une
// fois l'heure obtenue par Internet, puis par exemple une fois par jour.
// Style du visage : numéro (styles_visage.h), CLAUDY_STYLE_SUIVANT ou CLAUDY_STYLE_PRECEDENT
inline bool claudyEnvoyerStyle(uint8_t style) {
  ClaudyStyleMsg m = { CLAUDY_STYLE_MAGIC, CLAUDY_STYLE_VERSION, style };
  return esp_now_send(CLAUDY_DIFFUSION, (const uint8_t*)&m, sizeof(m)) == ESP_OK;
}

inline bool claudyEnvoyerHeure(uint16_t annee, uint8_t mois, uint8_t jour,
                               uint8_t heure, uint8_t minute, uint8_t seconde) {
  ClaudyHeureMsg m = { CLAUDY_HEURE_MAGIC, CLAUDY_HEURE_VERSION, annee, mois, jour, heure, minute, seconde };
  return esp_now_send(CLAUDY_DIFFUSION, (const uint8_t*)&m, sizeof(m)) == ESP_OK;
}

// ---------- Panneau LED : scènes, fêtes, mini-jeu, messages ----------
//   claudyEnvoyerScene(SCENE_HORLOGE);
//   claudyEnvoyerScene(SCENE_FETE, FETE_ANNIVERSAIRE);
//   claudyEnvoyerTexte("Bon anniversaire Lucie !");
//   claudyEnvoyerManette(-40);              // raquette de Claudy (Pong)
inline bool claudyEnvoyerPanneau(const ClaudyPanneauMsg& m) {
  return esp_now_send(CLAUDY_DIFFUSION, (const uint8_t*)&m, sizeof(m)) == ESP_OK;
}

inline ClaudyPanneauMsg claudyPanneauVide() {
  ClaudyPanneauMsg m = {};
  m.magic = CLAUDY_PANNEAU_MAGIC;
  m.version = CLAUDY_PANNEAU_VERSION;
  m.scene = SCENE_INCHANGEE;
  return m;
}

inline bool claudyEnvoyerScene(uint8_t scene, uint8_t param = 0) {
  ClaudyPanneauMsg m = claudyPanneauVide();
  m.scene = scene; m.param = param;
  return claudyEnvoyerPanneau(m);
}

inline bool claudyEnvoyerTexte(const char* texte) {
  ClaudyPanneauMsg m = claudyPanneauVide();
  m.scene = SCENE_MESSAGE;
  strncpy(m.texte, texte, CLAUDY_PANNEAU_TEXTE - 1);
  return claudyEnvoyerPanneau(m);
}

inline bool claudyEnvoyerManette(int8_t y) {
  ClaudyPanneauMsg m = claudyPanneauVide();
  m.manette = 1; m.manetteY = y;
  return claudyEnvoyerPanneau(m);
}

// La bouche qui parle : à appeler ~25 fois par seconde pendant que Claudy
// parle, avec le volume du son (0..255). Puis claudyEnvoyerParole(0, VOY_M, false).
inline bool claudyEnvoyerParole(uint8_t ouverture, uint8_t voyelle = VOY_AUTO, bool parle = true) {
  ClaudyParoleMsg m = { CLAUDY_PAROLE_MAGIC, CLAUDY_PAROLE_VERSION, ouverture, voyelle, (uint8_t)(parle ? 1 : 0) };
  return esp_now_send(CLAUDY_DIFFUSION, (const uint8_t*)&m, sizeof(m)) == ESP_OK;
}
