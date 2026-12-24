// =====================================================================
//  claudy_jeu.h — messages des jeux tactiles (ESP-NOW), à part de claudy_messages.h
//
//  L'œil gauche est l'arbitre : il tient les règles (jeux_regles.h) et diffuse l'état du jeu
//  20 fois par seconde et à chaque changement. L'œil droit et la bouche dessinent leur part
//  (jeux_dessin.h) et renvoient les appuis. Le cerveau écoute : il fait les sons et bloque le
//  cou, la tête et les bras tant qu'un jeu est ouvert (cerveau_test_web/jeux_tactiles.h).
//
//  Un message perdu ne casse rien : chaque message contient tout l'état, et des compteurs.
//  Les cartes qui ne connaissent pas ce magic l'ignorent. Aucun Internet, aucune base.
// =====================================================================
#pragma once
#include <stdint.h>

#define CLAUDY_JEU_MAGIC    0xDA
#define CLAUDY_JEU_VERSION  1

enum JeuType : uint8_t { JEU_MSG_ETAT = 0, JEU_MSG_TOUCHE = 1, JEU_MSG_ORDRE = 2 };

// Les écrans, numérotés comme ClaudyYeuxSync::source
enum JeuEcranId : uint8_t { ECR_OEIL_GAUCHE = 0, ECR_OEIL_DROIT = 1, ECR_BOUCHE = 2, ECR_NB = 3, ECR_AUCUN = 0xFF };

enum JeuId : uint8_t {
  JEU_AUCUN = 0,
  JEU_ATTRAPE,        // un lutin sort d'un des trois écrans : vite, on le touche
  JEU_COULEURS,       // chaque écran est une couleur et une note : refaire la même suite
  JEU_BULLES,         // des boules de Noël montent, on les éclate du doigt (pas de perdant)
  JEU_NB,
  JEU_MENU = 0xFF,    // ordre : ouvrir le menu
};

enum JeuPhase : uint8_t { PH_MENU = 0, PH_COMPTE, PH_JOUE, PH_FIN };

// Ce qui se passe en ce moment (chaque nouvel événement augmente evtSeq)
enum JeuEvt : uint8_t {
  EV_RIEN = 0,
  EV_LUTIN, EV_CADEAU, EV_ATTRAPE, EV_RATE,          // JEU_ATTRAPE
  EV_MONTRE, EV_ECOUTE, EV_JUSTE, EV_FAUX, EV_BRAVO, // JEU_COULEURS
  EV_PALIER,                                         // JEU_BULLES : 10 boules de plus
};

enum JeuSon : uint8_t {
  SJ_AUCUN = 0, SJ_MENU, SJ_BIP, SJ_PARTEZ, SJ_APPARAIT, SJ_ATTRAPE, SJ_CADEAU, SJ_RATE,
  SJ_NOTE0, SJ_NOTE1, SJ_NOTE2, SJ_FAUX, SJ_BRAVO, SJ_BULLE, SJ_PALIER, SJ_FIN, SJ_RECORD, SJ_AU_REVOIR,
};

struct __attribute__((packed)) ClaudyJeuEtat {        // œil gauche -> tous
  uint8_t magic, version, type;
  uint8_t ouvert;       // 0 = le jeu vient de fermer (envoyé plusieurs fois), 1 = en cours
  uint8_t partie;       // +1 à chaque nouvelle partie
  uint8_t jeu, phase;
  uint8_t evt, evtSeq, cible;
  uint16_t evtMs;       // depuis combien de temps
  uint16_t evtDuree;    // combien de temps il dure (ms)
  uint16_t score, record;
  uint8_t coeurs;       // essais restants (JEU_COULEURS)
  uint8_t pas, longueur; // suite : note en cours, nombre de notes (JEU_COULEURS)
  uint16_t resteDs;     // temps restant (dixièmes de seconde), 0 = sans limite
  uint8_t son, sonSeq;  // bruit à jouer par le cerveau quand sonSeq change
};

struct __attribute__((packed)) ClaudyJeuTouche {      // œil droit, bouche -> œil gauche
  uint8_t magic, version, type;
  uint8_t source;       // JeuEcranId
  uint8_t partie;       // la partie affichée
  uint8_t evtSeq;       // l'événement affiché au moment de l'appui
  uint8_t touches;      // +1 à chaque doigt qui se pose
  uint8_t tenuDs;       // depuis combien de temps le doigt est posé SANS bouger (dixièmes de seconde), 0 = pas de doigt
  uint16_t points;      // JEU_BULLES : total éclaté sur cet écran depuis le début de la partie
};

struct __attribute__((packed)) ClaudyJeuOrdre {       // cerveau (appli) -> œil gauche
  uint8_t magic, version, type;
  uint8_t numero;       // le même ordre est envoyé plusieurs fois
  uint8_t jeu;          // JEU_AUCUN = arrêter, JEU_MENU, ou le jeu à lancer
};
