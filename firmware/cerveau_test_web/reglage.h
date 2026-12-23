// =====================================================================
//  Claudy : RÉGLER LES MOTEURS À LA MAIN DEPUIS L'APPLI (23 déc.)
//
//  On pousse le moteur avec deux flèches, au-delà des butées enregistrées s'il le faut, puis :
//    « Butée ici »  enregistre la butée de ce côté, avec 2° de marge pour qu'il ne force pas ;
//    « Droit ici »  la position actuelle devient 0° (les butées restent au même endroit en vrai).
//  Tout est gardé dans la carte aussitôt.
//
//    /cmd?c=pousser&i=0..3&d=±deg     /cmd?c=butee&i=&cote=-1|1
//    /cmd?c=droit&i=                  /cmd?c=essai&i=      (une butée, l'autre, puis 0)
//
//  SÉCURITÉ : le moteur ne prend jamais plus de 6° d'avance (on lâche la flèche, il s'arrête) ; 15 s sans appui et
//  il revient dans ses butées, pour ne pas chauffer en forçant. Pendant ce temps, la caméra ne bouge plus les bras.
// =====================================================================
#pragma once

const float MARGE_BUTEE = 2, MARGE_BOUT = 10, AVANCE_MAX = 6;
const uint32_t REGLAGE_FIN_MS = 15000, REGLAGE_CALME_MS = 30000;
int reglageI = -1;                   // moteur poussé à la main en ce moment (-1 = aucun)
uint32_t reglageMs = 0;              // dernier appui

void reglageFin() { reglageI = -1; }
bool reglageRecent() { return reglageMs && millis() - reglageMs < REGLAGE_CALME_MS; }

void reglageMain() {                 // matt prend la main : plus rien d'autre ne bouge les moteurs
  demoPas = -1; presetJoue = -1; radarSuivi = false; baseStop();
}

void pousser(int i, float d) {
  if (!voieOk(cfg.voie[i])) return;
  reglageMain();
  if (reglageI >= 0 && reglageI != i) cible[reglageI] = limite(reglageI, cible[reglageI]);   // l'autre rentre dans ses butées
  float lo, hi; course(i, lo, hi);
  activerServo(i);
  cible[i] = constrain(constrain(cible[i] + constrain(d, -AVANCE_MAX, AVANCE_MAX), pos[i] - AVANCE_MAX, pos[i] + AVANCE_MAX), lo, hi);
  reglageI = i; reglageMs = millis();
}

bool buteeIci(int i, int cote) {     // seulement après avoir poussé : sinon chaque appui rognerait 2°
  if (reglageI != i) return false;
  float lo, hi; course(i, lo, hi);
  float a = pos[i] - cote * MARGE_BUTEE;
  if (i == 1) { if (fabsf(pos[i]) > 19.5f) a = pos[i]; }                                     // tête : 20° est une limite du programme, pas du servo
  else a = constrain(a, lo + MARGE_BOUT, hi - MARGE_BOUT);                                   // tout au bout, le servo force contre lui-même (cou, 23 déc.)
  a = roundf(a);
  if (cote < 0) cfg.mini[i] = min(a, 0.0f); else cfg.maxi[i] = max(a, 0.0f);                 // 0 = droit, toujours permis
  reglageFin(); aller(i, pos[i]);    // il recule de la marge
  journaliser(String(NOM[i]) + " : butée " + (cote < 0 ? "basse " + String(cfg.mini[i], 0) : "haute " + String(cfg.maxi[i], 0)) + "°");
  sauverConfig();
  return true;
}

void droitIci(int i) {
  float r = constrain(cfg.reglage[i] + cfg.sens[i] * pos[i], -90.0f, 90.0f);
  float p = cfg.sens[i] * (r - cfg.reglage[i]);                                              // décalage vraiment appliqué
  reglageMain(); reglageFin();
  cfg.reglage[i] = r; pos[i] -= p; posGarde[i] = pos[i]; cible[i] = 0;
  cfg.mini[i] = min(roundf(cfg.mini[i] - p), 0.0f); cfg.maxi[i] = max(roundf(cfg.maxi[i] - p), 0.0f);
  activerServo(i); ecrire(i);
  journaliser(String(NOM[i]) + " : droit ici, zéro " + String(r, 1));
  sauverConfig();
}

void reglageBoucle() {
  if (reglageI < 0 || millis() - reglageMs < REGLAGE_FIN_MS) return;
  int i = reglageI; reglageFin();
  if (actif[i]) aller(i, cible[i]);
}
