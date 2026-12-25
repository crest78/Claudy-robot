// =====================================================================
//  claudy_pause.h — le MODE MISE À JOUR (demande de matt, 25 déc.)
//
//  Pendant qu'une carte reçoit son programme, Claudy ne fait plus rien : moteurs tenus en place, plus de sons,
//  plus d'animations, et ses écrans disent « MISE À JOUR ».
//
//   - Le CERVEAU mène (ClaudyPauseMeneur) : il entre dans le mode quand on réveille une carte (/maj/reveil), quand
//     une carte annonce qu'elle reçoit, quand il reçoit lui-même, ou sur demande (/maj/mode?on=1&s=300). Il le
//     répète chaque seconde aux écrans.
//   - La carte qui reçoit annonce son avancement chaque seconde (claudy_maj.h) : ça marche même avec un ancien cerveau.
//   - Les ÉCRANS (ClaudyPauseEcran) suivent. Sans nouvelles depuis 10 s, ils reprennent leur vie tout seuls.
//
//  Claudy ne reste jamais figé : chaque raison d'être en pause a une fin, rien n'attend un « c'est fini ».
//
//  Message : même octet de tête que le réveil (0xCD), version 3. Les anciens programmes l'ignorent (autre taille).
//  Aucune dépendance Arduino : essayé sur PC (cerveau_test_web/test/test_pause.cpp).
// =====================================================================
#pragma once
#include <stdint.h>

#define CLAUDY_PAUSE_MAGIC   0xCD             // = CLAUDY_MAJ_MAGIC
#define CLAUDY_PAUSE_VERSION 3
#define CLAUDY_PAUSE_MENEUR  0xFF             // source : le cerveau, qui parle pour tout Claudy
#define CLAUDY_PAUSE_PERSONNE 0xFF            // carte : aucune en particulier

enum ClaudyPausePhase : uint8_t { PAUSE_FIN = 0, PAUSE_ATTENTE, PAUSE_RECOIT, PAUSE_OK, PAUSE_RATE };

struct __attribute__((packed)) ClaudyPauseMsg {
  uint8_t magic, version;
  uint8_t source;                             // MAJ_xxx de la carte qui parle, ou CLAUDY_PAUSE_MENEUR
  uint8_t phase;                              // ClaudyPausePhase
  uint8_t carte;                              // carte en cours de mise à jour (MAJ_xxx)
  int8_t  pct;                                // 0..100, -1 = inconnu
  uint8_t reserve[2];
};

inline bool claudyPauseValide(const uint8_t* d, int n) {
  return n == (int)sizeof(ClaudyPauseMsg) && d[0] == CLAUDY_PAUSE_MAGIC && d[1] == CLAUDY_PAUSE_VERSION;
}

// ---------- les écrans ----------
struct ClaudyPauseEcran {
  static const uint32_t SILENCE_MS = 10000;   // plus de nouvelles : on reprend
  bool actif = false;
  uint32_t vuMs = 0;
  uint8_t phase = PAUSE_ATTENTE, carte = CLAUDY_PAUSE_PERSONNE;
  int8_t pct = -1;
  void recevoir(const ClaudyPauseMsg& m, uint32_t t) {
    if (m.phase == PAUSE_FIN) { if (m.source == CLAUDY_PAUSE_MENEUR) actif = false; return; }
    actif = true; vuMs = t;
    phase = m.phase; carte = m.carte; pct = m.pct;
  }
  bool tic(uint32_t t) { if (actif && t - vuMs > SILENCE_MS) actif = false; return actif; }
};

// ---------- le cerveau ----------
struct ClaudyPauseMeneur {
  static const uint32_t REVEIL_MS = 120000;   // carte réveillée : le fichier doit arriver dans les 2 min
  static const uint32_t AVANCE_MS = 40000;    // après le dernier signe d'avancement (la carte, elle, abandonne à 30 s)
  static const uint32_t APRES_MS  = 15000;    // finie ou ratée : le temps qu'elle redémarre
  static const uint32_t DEMANDE_MAX_MS = 600000;   // sur demande : 10 min au plus, à redemander
  static const uint32_t CARTE_MAX_MS = 900000;     // une même suite d'envois : 15 min au plus
  bool actif = false;
  uint8_t phase = PAUSE_ATTENTE, carte = CLAUDY_PAUSE_PERSONNE;
  int8_t pct = -1;

  void demander(uint32_t t, uint32_t dureeMs) {                 // /maj/mode?on=1&s=
    entrer(t);
    demande = true; finDemande = t + (dureeMs > DEMANDE_MAX_MS ? DEMANDE_MAX_MS : dureeMs);
    debutCarte = t;
  }
  void arreter() { actif = demande = parCarte = false; }        // /maj/mode?on=0
  void reveil(uint32_t t, uint8_t c) {
    entrer(t);
    phase = PAUSE_ATTENTE; carte = c; pct = -1; debutCarte = t;
    prolonger(t, REVEIL_MS);
  }
  void carteParle(uint32_t t, uint8_t p, uint8_t c, int8_t avance) {
    if (p == PAUSE_RECOIT) {
      entrer(t);
      if (phase != PAUSE_RECOIT || carte != c) debutCarte = t;
      prolonger(t, AVANCE_MS);
    } else if (p == PAUSE_OK || p == PAUSE_RATE) {
      if (!actif) return;
      prolonger(t, APRES_MS);
    } else return;
    phase = p; carte = c; pct = avance;
  }
  // à appeler souvent ; true tant que Claudy est en pause
  bool tic(uint32_t t) {
    if (!actif) return false;
    if (demande && (int32_t)(t - finDemande) >= 0) demande = false;
    if (parCarte && ((int32_t)(t - finCarte) >= 0 || t - debutCarte > CARTE_MAX_MS)) {
      parCarte = false; phase = PAUSE_ATTENTE; carte = CLAUDY_PAUSE_PERSONNE; pct = -1;    // on attend la suivante
    }
    if (!demande && !parCarte) actif = false;
    return actif;
  }
  uint32_t resteMs(uint32_t t) const {
    if (!actif) return 0;
    int32_t a = demande ? (int32_t)(finDemande - t) : 0, b = parCarte ? (int32_t)(finCarte - t) : 0;
    if (b > a) a = b;
    return a > 0 ? a : 0;
  }
 private:
  bool demande = false, parCarte = false;
  uint32_t finDemande = 0, finCarte = 0, debutCarte = 0;
  void entrer(uint32_t t) {
    if (actif) return;
    actif = true; demande = parCarte = false; debutCarte = t;
    phase = PAUSE_ATTENTE; carte = CLAUDY_PAUSE_PERSONNE; pct = -1;
  }
  void prolonger(uint32_t t, uint32_t ms) { parCarte = true; finCarte = t + ms; }
};
