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
  int8_t  regardX;      // -100..100 : où regarder (0 = centre, -100 = vers la gauche
                        //   de celui qui regarde Claudy, +100 = vers sa droite)
  int8_t  regardY;      // -100..100 (-100 = en haut, +100 = en bas)
  uint8_t regardImpose; // 1 = utiliser regardX/Y, 0 = regard libre
};

// ---------------------------------------------------------------------
// Synchro entre les deux yeux (format à part, magic différent : la bouche
// et le panneau l'ignorent). Quand le cerveau ne leur impose rien, l'œil
// gauche envoie ~10 fois par seconde où il regarde et quand il cligne ;
// l'œil droit suit, pour que les deux yeux bougent ensemble.
// Quand on tapote l'œil droit, il envoie aussi un message (source = 1)
// pour que l'œil gauche réagisse en même temps.
// ---------------------------------------------------------------------
#define CLAUDY_SYNC_MAGIC    0xC2
#define CLAUDY_SYNC_VERSION  2

struct __attribute__((packed)) ClaudyYeuxSync {
  uint8_t magic;        // CLAUDY_SYNC_MAGIC
  uint8_t version;      // CLAUDY_SYNC_VERSION
  uint8_t expression;   // ClaudyExpression affichée par l'œil meneur
  int8_t  regardX;      // -100..100, même repère que ClaudyMessage
  int8_t  regardY;      // -100..100
  uint8_t clignements;  // compteur : +1 à chaque clignement du meneur
  uint8_t source;       // 0 = envoyé par l'œil gauche (meneur), 1 = par l'œil droit
  uint8_t tapotements;  // compteur : +1 à chaque tapotement sur l'écran de l'œil source
};

// Canal Wi-Fi utilisé par ESP-NOW. Tous les ESP32 doivent être sur le même.
// Si la bouche se connecte plus tard à une box Wi-Fi, mettre ici le canal de la box.
#ifndef CLAUDY_CANAL_ESPNOW
#define CLAUDY_CANAL_ESPNOW 1
#endif
