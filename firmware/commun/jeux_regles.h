// =====================================================================
//  jeux_regles.h — l'arbitre des jeux tactiles (tourne sur l'œil gauche)
//
//  Aucune dépendance Arduino : le même code est essayé sur PC (firmware/jeux_test/).
//  Pour les petits : pas de texte à lire, pas de « perdu », des cibles = un écran entier, et la
//  vitesse s'adapte à l'enfant (elle ralentit dès qu'il rate).
// =====================================================================
#pragma once
#include <stdint.h>
#include <string.h>
#include "claudy_jeu.h"

struct JeuArbitre {
  ClaudyJeuEtat e;
  uint16_t records[JEU_NB] = {};
  bool recordChange = false;       // à enregistrer dans la carte
  bool envoyer = false;            // quelque chose a changé : diffuser tout de suite
  uint32_t alea = 0x5EED1234;

  JeuArbitre() {
    memset(&e, 0, sizeof e);
    e.magic = CLAUDY_JEU_MAGIC; e.version = CLAUDY_JEU_VERSION; e.type = JEU_MSG_ETAT; e.cible = ECR_AUCUN;
  }

  bool ouvert() const { return e.ouvert; }

  // ---- ordres (appli) et les deux doigts posés sur les yeux ----
  void ouvrirMenu(uint32_t t) {
    e.ouvert = 1; e.jeu = JEU_AUCUN; phase(PH_MENU, t); toucheMs = t;
    son(SJ_MENU);
  }
  void fermer(uint32_t) {
    if (!e.ouvert) return;
    e.ouvert = 0; e.jeu = JEU_AUCUN; e.phase = PH_MENU; son(SJ_AU_REVOIR);
  }
  void lancer(uint8_t jeu, uint32_t t) {
    if (jeu == JEU_AUCUN || jeu >= JEU_NB) return;
    e.ouvert = 1; e.jeu = jeu; e.partie++;
    e.score = 0; e.record = records[jeu]; e.coeurs = 3; e.pas = e.longueur = 0; e.resteDs = 0;
    memset(points, 0, sizeof points);
    toucheMs = t; relances = 0; fenetre = FEN_DEPART; derniere = ECR_AUCUN; deSuite = 0;
    if (jeu == JEU_BULLES) { phase(PH_JOUE, t); son(SJ_PARTEZ); }     // les tout-petits n'attendent pas
    else { phase(PH_COMPTE, t); compte = 3; son(SJ_BIP); }
  }

  // Écran entendu récemment : on ne met pas de souris sur un écran éteint
  void present(uint8_t ecran, uint32_t t) { if (ecran < ECR_NB) { vu[ecran] = t; dejaVu[ecran] = true; } }

  // Un doigt se pose. vuEvt : l'événement que cet écran affichait.
  void toucher(uint8_t ecran, uint8_t vuEvt, uint32_t t) {
    if (!e.ouvert || ecran >= ECR_NB) return;
    if (t - toucheEcranMs[ecran] < 90) return;                        // rebond du tactile
    toucheEcranMs[ecran] = t; toucheMs = t;
    switch (e.phase) {
      case PH_MENU:
        if (t - phaseMs < 600) return;
        lancer(ecran == ECR_OEIL_DROIT ? JEU_ATTRAPE : ecran == ECR_OEIL_GAUCHE ? JEU_COULEURS : JEU_BULLES, t);
        return;
      case PH_FIN:
        if (t - phaseMs > 1800) ouvrirMenu(t);
        return;
      case PH_JOUE:
        if (e.jeu == JEU_ATTRAPE) toucherAttrape(ecran, vuEvt, t);
        else if (e.jeu == JEU_COULEURS) toucherCouleurs(ecran, t);
        return;
      default: return;
    }
  }

  // JEU_BULLES : total éclaté sur un écran
  void totalBulles(uint8_t ecran, uint8_t partie, uint16_t n, uint32_t t) {
    if (!e.ouvert || e.jeu != JEU_BULLES || e.phase != PH_JOUE || partie != e.partie || ecran >= ECR_NB || n <= points[ecran]) return;
    points[ecran] = n; toucheMs = t;
    uint16_t avant = e.score;
    e.score = points[0] + points[1] + points[2];
    if (e.score / 10 != avant / 10) { evt(EV_PALIER, ECR_AUCUN, 1600, t); son(SJ_PALIER); }
    else son(SJ_BULLE);
  }

  // Doigt immobile sur chaque œil (dixièmes de seconde) : ouvre ou ferme les jeux
  void doigtsTenus(uint8_t gauche, uint8_t droit, uint32_t t) {
    uint8_t m = gauche < droit ? gauche : droit;
    if (!m) { tenuFait = false; return; }
    if (tenuFait || m < (e.ouvert ? 20 : 12)) return;                 // plus long pour quitter que pour entrer
    tenuFait = true;
    if (!e.ouvert) ouvrirMenu(t); else fermer(t);
  }

  void tic(uint32_t t) {
    if (!e.ouvert) return;
    uint32_t dp = t - phaseMs, inactif = t - toucheMs;
    e.evtMs = (uint16_t)min32(t - evtMs, 65535);
    switch (e.phase) {
      case PH_MENU: if (inactif > 25000) fermer(t); break;
      case PH_FIN:  if (dp > 9000) ouvrirMenu(t); break;
      case PH_COMPTE: {
        int c = 3 - (int)(dp / 750);
        if (c < compte && c > 0) { compte = c; son(SJ_BIP); }
        if (c <= 0) { phase(PH_JOUE, t); son(SJ_PARTEZ); if (e.jeu == JEU_COULEURS) debutCouleurs(t); }
        break;
      }
      case PH_JOUE:
        if (e.jeu == JEU_ATTRAPE) ticAttrape(t);
        else if (e.jeu == JEU_COULEURS) ticCouleurs(t);
        else if (inactif > 25000) { if (e.score) finir(t); else fermer(t); }
        break;
    }
  }

private:
  static const uint16_t FEN_DEPART = 2600, FEN_MIN = 900, FEN_MAX = 3400;
  static const uint32_t DUREE_ATTRAPE = 45000;
  static const int SUITE_MAX = 30;
  uint32_t phaseMs = 0, evtMs = 0, toucheMs = 0, vu[ECR_NB] = {}, toucheEcranMs[ECR_NB] = {};
  bool dejaVu[ECR_NB] = {}, tenuFait = false;
  uint16_t points[ECR_NB] = {}, fenetre = FEN_DEPART;
  uint8_t derniere = ECR_AUCUN, deSuite = 0, relances = 0, suite[SUITE_MAX] = {};
  int compte = 0;

  static uint32_t min32(uint32_t a, uint32_t b) { return a < b ? a : b; }
  uint32_t hasard(uint32_t n) { alea ^= alea << 13; alea ^= alea >> 17; alea ^= alea << 5; return (alea >> 4) % n; }
  void son(uint8_t s) { e.son = s; e.sonSeq++; envoyer = true; }
  void evt(uint8_t ev, uint8_t cible, uint16_t duree, uint32_t t) {
    e.evt = ev; e.cible = cible; e.evtDuree = duree; e.evtSeq++; evtMs = t; e.evtMs = 0; envoyer = true;
  }
  void phase(uint8_t p, uint32_t t) { e.phase = p; phaseMs = t; evt(EV_RIEN, ECR_AUCUN, 600, t); }
  bool present_(uint8_t s, uint32_t t) const { return s == ECR_OEIL_GAUCHE || (dejaVu[s] && t - vu[s] < 2500); }

  uint8_t choisirEcran(uint32_t t, uint8_t maxDeSuite) {
    uint8_t c[ECR_NB]; int n = 0;
    for (uint8_t s = 0; s < ECR_NB; s++) if (present_(s, t) && !(s == derniere && deSuite >= maxDeSuite)) c[n++] = s;
    uint8_t s = n ? c[hasard(n)] : (uint8_t)ECR_OEIL_GAUCHE;
    deSuite = s == derniere ? deSuite + 1 : 1; derniere = s;
    return s;
  }

  void finir(uint32_t t) {
    bool bat = e.score > e.record;
    if (bat) { records[e.jeu] = e.score; recordChange = true; }
    phase(PH_FIN, t);                      // e.record garde l'ancien : score > record = couronne à l'écran
    e.resteDs = 0;
    son(bat ? SJ_RECORD : SJ_FIN);
  }

  // ---------------- Attrape la souris ----------------
  void ticAttrape(uint32_t t) {
    uint32_t dp = t - phaseMs, de = t - evtMs;
    e.resteDs = dp >= DUREE_ATTRAPE ? 0 : (uint16_t)((DUREE_ATTRAPE - dp + 99) / 100);
    if (de < e.evtDuree) return;
    if (e.evt == EV_SOURIS || e.evt == EV_CADEAU) {                    // trop tard : il ralentit
      if (e.evt == EV_SOURIS) { uint32_t f = fenetre * 115u / 100; fenetre = f > FEN_MAX ? FEN_MAX : f; son(SJ_RATE); }
      evt(EV_RATE, e.cible, 450, t);
      return;
    }
    if (dp >= DUREE_ATTRAPE) { finir(t); return; }
    if (e.evt != EV_RIEN) { evt(EV_RIEN, ECR_AUCUN, 200 + hasard(500), t); return; }
    uint8_t s = choisirEcran(t, 2);
    evt(hasard(7) == 0 ? EV_CADEAU : EV_SOURIS, s, fenetre, t);
    son(SJ_APPARAIT);
  }
  void toucherAttrape(uint8_t ecran, uint8_t vuEvt, uint32_t t) {
    if ((e.evt != EV_SOURIS && e.evt != EV_CADEAU) || ecran != e.cible || vuEvt != e.evtSeq) return;
    bool cadeau = e.evt == EV_CADEAU;
    e.score += cadeau ? 3 : 1;
    uint32_t f = fenetre * 94u / 100; fenetre = f < FEN_MIN ? FEN_MIN : f;
    e.pas = cadeau ? 3 : 1;                                           // points gagnés, affichés sur l'écran
    evt(EV_ATTRAPE, ecran, 650, t);
    son(cadeau ? SJ_CADEAU : SJ_ATTRAPE);
  }

  // ---------------- Les couleurs qui chantent ----------------
  uint16_t noteMs() const { int d = 620 - 22 * e.longueur; return d < 320 ? 320 : d; }
  void debutCouleurs(uint32_t t) {
    e.longueur = 0; ajouterNote(t); ajouterNote(t); e.score = 0;
    montrer(t);
  }
  void ajouterNote(uint32_t t) { if (e.longueur < SUITE_MAX) suite[e.longueur++] = choisirEcran(t, 2); }
  void montrer(uint32_t t) { e.pas = 0; montre = true; evt(EV_RIEN, ECR_AUCUN, 900, t); }
  bool montre = false;
  void ticCouleurs(uint32_t t) {
    uint32_t de = t - evtMs;
    if (montre) {                                                     // il joue la suite
      if (de < e.evtDuree) return;
      if (e.evt == EV_MONTRE) { e.pas++; evt(EV_RIEN, ECR_AUCUN, 190, t); return; }
      if (e.pas < e.longueur) { evt(EV_MONTRE, suite[e.pas], noteMs(), t); son(SJ_NOTE0 + suite[e.pas]); return; }
      montre = false; e.pas = 0; toucheMs = t; evt(EV_ECOUTE, ECR_AUCUN, 0, t);
      return;
    }
    if (e.evt == EV_JUSTE && de >= e.evtDuree) {
      if (e.pas >= e.longueur) {
        e.score = e.longueur; relances = 0;
        evt(EV_BRAVO, ECR_AUCUN, 1300, t); son(SJ_BRAVO);
      } else evt(EV_ECOUTE, ECR_AUCUN, 0, t);
      return;
    }
    if (e.evt == EV_BRAVO && de >= e.evtDuree) {
      if (e.longueur >= SUITE_MAX) finir(t); else { ajouterNote(t); montrer(t); }
      return;
    }
    if (e.evt == EV_FAUX && de >= e.evtDuree) { if (!e.coeurs) finir(t); else montrer(t); return; }
    if (e.evt == EV_ECOUTE && t - toucheMs > 8000) {                  // il hésite : on lui rejoue la suite
      if (++relances >= 3) { finir(t); return; }
      montrer(t);
    }
  }
  void toucherCouleurs(uint8_t ecran, uint32_t t) {
    if (montre || (e.evt != EV_ECOUTE && e.evt != EV_JUSTE) || e.pas >= e.longueur) return;
    if (ecran == suite[e.pas]) { e.pas++; evt(EV_JUSTE, ecran, 320, t); son(SJ_NOTE0 + ecran); }
    else { e.coeurs--; evt(EV_FAUX, suite[e.pas], 1500, t); son(SJ_FAUX); }   // on montre la bonne couleur
  }
};
