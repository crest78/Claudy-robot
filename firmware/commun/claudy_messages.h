// =====================================================================
//  claudy_messages.h — messages ESP-NOW échangés entre les ESP32 de Claudy
//
//  La bouche (cerveau) envoie ce message ; les yeux et le panneau LED
//  l'appliquent. Fichier partagé : à inclure tel quel dans chaque firmware
//  pour que tout le monde parle la même langue.
// =====================================================================
#pragma once
#include <stdint.h>

#define CLAUDY_MSG_MAGIC    0xC1   // octet de reconnaissance
#define CLAUDY_MSG_VERSION  1

// Qui doit appliquer le message
enum ClaudyCible : uint8_t {
  CIBLE_TOUS    = 0,
  CIBLE_YEUX    = 1,
  CIBLE_PANNEAU = 2,
};

// Expressions communes à tous les visages de Claudy
enum ClaudyExpression : uint8_t {
  EXPR_NEUTRE = 0,
  EXPR_CONTENT,
  EXPR_TRISTE,
  EXPR_FACHE,
  EXPR_SURPRIS,
  EXPR_ENDORMI,
  EXPR_CURIEUX,
  EXPR_NB,
  EXPR_INCHANGEE = 0xFF,   // ne pas changer l'expression
};

// Actions ponctuelles
enum ClaudyAction : uint8_t {
  ACTION_AUCUNE   = 0,
  ACTION_CLIGNER  = 1,
  ACTION_DEMO_ON  = 2,   // le visage vit sa vie tout seul
  ACTION_DEMO_OFF = 3,
  ACTION_REPLIQUE = 4,   // panneau : Claudy et Pixel échangent une réplique
};

struct __attribute__((packed)) ClaudyMessage {
  uint8_t magic;        // CLAUDY_MSG_MAGIC
  uint8_t version;      // CLAUDY_MSG_VERSION
  uint8_t cible;        // ClaudyCible
  uint8_t expression;   // ClaudyExpression
  uint8_t action;       // ClaudyAction
  uint8_t luminosite;   // 0 = inchangée, sinon 1..255
  int8_t  regardX;      // -100..100 : où regarder (0 = centre)
  int8_t  regardY;      // -100..100
  uint8_t regardImpose; // 1 = utiliser regardX/Y, 0 = regard libre
};

// Canal Wi-Fi utilisé par ESP-NOW. Tous les ESP32 doivent être sur le même.
// Si la bouche se connecte plus tard à une box Wi-Fi, mettre ici le canal de la box.
#ifndef CLAUDY_CANAL_ESPNOW
#define CLAUDY_CANAL_ESPNOW 1
#endif
