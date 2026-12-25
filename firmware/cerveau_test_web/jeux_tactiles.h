// =====================================================================
//  Claudy : JEUX TACTILES, la part du cerveau (24 déc.)
//
//  L'œil gauche arbitre et dessine avec l'œil droit et la bouche (firmware/commun/jeux_regles.h, jeux_dessin.h).
//  Ici : les bruits du jeu, et surtout les MOTEURS BLOQUÉS tant que le jeu est ouvert, parce que des petits
//  doigts sont sur le visage : cou, tête et bras tiennent leur position (rampe()), la party et la démo
//  s'arrêtent, la caméra se tait. 4 s après la fin, le cou reprend son suivi s'il était allumé.
//
//    /jeu?n=1 souris   n=2 couleurs   n=3 ballons   n=255 menu   n=0 arrêter        /jeu  état
//  Sans téléphone : un doigt posé sur chaque œil pendant 1,2 s.
// =====================================================================
#pragma once

namespace jeux {
const uint32_t DEGAGE_MS = 4000;             // le jeu est fermé : le temps d'enlever les doigts, avant que le cou puisse rebouger
bool on = false, suiviAvant = false;
uint32_t vuMs = 0, fermeMs = 0, ordreMs = 0;
int sonVu = -1;
volatile bool nouveau = false;
ClaudyJeuEtat recu = {}, etat = {};
ClaudyJeuOrdre ordre = {CLAUDY_JEU_MAGIC, CLAUDY_JEU_VERSION, JEU_MSG_ORDRE, 0, 0};
int ordreReste = 0;

void commander(uint8_t jeu) {                // envoyé 5 fois (un message peut se perdre), l'œil n'en compte qu'un
  ordre.numero = ordre.numero ? ordre.numero + 1 : (uint8_t)esp_random();
  ordre.jeu = jeu; ordreReste = 5; ordreMs = 0;
}

void melodie(std::initializer_list<std::array<uint16_t, 2>> notes) { son::stop(); for (auto& n : notes) son::note(n[0], n[1]); }
void bruiter(uint8_t s) {
  led::evenement(s);                         // les LED de tout le corps réagissent aussi
  switch (s) {
    case SJ_MENU:      melodie({{523, 90}, {659, 90}, {784, 90}, {1047, 160}}); break;
    case SJ_BIP:       melodie({{659, 130}}); break;
    case SJ_PARTEZ:    melodie({{1047, 260}}); break;
    case SJ_APPARAIT:  melodie({{587, 45}, {880, 55}}); break;
    case SJ_ATTRAPE:   if (!bruit::jouer("hihi")) melodie({{784, 70}, {1047, 110}}); break;
    case SJ_CADEAU:    melodie({{784, 70}, {988, 70}, {1175, 70}, {1568, 180}}); break;
    case SJ_RATE:      melodie({{494, 80}, {392, 130}}); break;
    case SJ_NOTE0:     melodie({{523, 260}}); break;          // étoile bleue : do
    case SJ_NOTE1:     melodie({{659, 260}}); break;          // cœur rouge : mi
    case SJ_NOTE2:     melodie({{784, 260}}); break;          // soleil : sol
    case SJ_FAUX:      if (!bruit::jouer("oups")) melodie({{440, 160}, {370, 260}}); break;
    case SJ_BRAVO:     melodie({{784, 80}, {988, 80}, {1175, 80}, {1568, 200}}); break;
    case SJ_BULLE:     melodie({{700, 18}, {1000, 18}, {1500, 24}}); break;
    case SJ_PALIER:    if (!bruit::jouer("wouhou")) melodie({{784, 80}, {1047, 80}, {1319, 180}}); break;
    case SJ_FIN:       if (!bruit::jouer("bravo")) melodie({{784, 120}, {1047, 240}}); break;
    case SJ_RECORD:    if (!bruit::jouer("tadaa")) melodie({{784, 120}, {1047, 120}, {1319, 300}}); break;
    case SJ_AU_REVOIR: melodie({{784, 90}, {587, 90}, {523, 160}}); break;
  }
}

void debut() {
  suiviAvant = partyEnCours() ? party::suiviAvant : presetJoue >= 0 ? suiviAvantPreset : radarSuivi;
  on = true;                                 // d'abord : plus aucun moteur ne bouge
  partyStop(false);
  demoPas = -1; presetJoue = -1; radarSuivi = false; reglageFin(); baseStop();
  journaliser("🎮 un enfant joue : cou, tête et bras bloqués");
}
void fin() {
  on = false; radarSuivi = suiviAvant;
  journaliser("jeu fini");
}

void boucle() {
  uint32_t t = millis();
  if (ordreReste && espnowOk && t - ordreMs >= 40) { ordreReste--; ordreMs = t; esp_now_send(DIFFUSION, (const uint8_t*)&ordre, sizeof ordre); }
  if (nouveau) {
    memcpy(&etat, &recu, sizeof etat); nouveau = false;
    if (etat.ouvert) { vuMs = t; fermeMs = 0; if (!on) { debut(); sonVu = -1; } }
    if (on && etat.sonSeq != sonVu) { sonVu = etat.sonSeq; bruiter(etat.son); }
    if (!etat.ouvert && on && !fermeMs) fermeMs = t | 1;
  }
  if (on && !fermeMs && t - vuMs > 2500) { etat.ouvert = 0; fermeMs = t | 1; }        // l'œil s'est tu (éteint, mise à jour)
  if (on && fermeMs && (int32_t)(t - fermeMs) >= (int32_t)DEGAGE_MS) { fermeMs = 0; fin(); }
}

void routes() {
  serveur.on("/jeu", [] {
    if (serveur.hasArg("n")) commander((uint8_t)arg("n", 0));
    String s = String("{\"ouvert\":") + (on && etat.ouvert ? "true" : "false") + ",\"jeu\":" + String(on ? etat.jeu : 0) + ",\"phase\":" + String(etat.phase);
    s += ",\"score\":" + String(etat.score) + ",\"record\":" + String(max(etat.score, etat.record)) + "}";
    serveur.sendHeader("Access-Control-Allow-Origin", "*"); serveur.send(200, "application/json", s);
  });
}
}  // namespace jeux

bool jeuEnCours() { return jeux::on; }
void jeuSansSuivi() { jeux::suiviAvant = false; }   // STOP ou relâché pendant le jeu : le cou ne repart pas tout seul après
void jeuRecu(const uint8_t* d, int n) {      // réception ESP-NOW (tâche Wi-Fi) : juste copier
  if (n != (int)sizeof(ClaudyJeuEtat) || d[1] != CLAUDY_JEU_VERSION || d[2] != JEU_MSG_ETAT || jeux::nouveau) return;
  memcpy(&jeux::recu, d, sizeof jeux::recu); jeux::nouveau = true;
}
