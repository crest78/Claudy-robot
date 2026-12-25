// =====================================================================
//  Claudy : MODE MISE À JOUR, la part du cerveau (demande de matt, 25 déc.)
//
//  « Quand tu fais la mise à jour via PC, il ne réagit pas, il ne fait plus rien. » Règles et durées : claudy_pause.h.
//  Pendant ce temps : cou, tête et bras tiennent leur position, plus de suivi, de son, d'animation ni de recherche de
//  Wi-Fi, LED en bleu fixe, écrans « MISE À JOUR ». La caméra se tait (/etat dit « party », comme pour les jeux).
//  STOP et « relâcher » marchent toujours. À la fin, tout reprend comme avant, suivi compris.
//
//    /maj/mode                état : {"on":true,"carte":"bouche","pct":43,"reste_s":38}
//    /maj/mode?on=1&s=300     pause demandée (10 min au plus) : à faire avant une suite d'envois
//    /maj/mode?on=0           fin tout de suite (un envoi encore en cours la remet)
//  Entre aussi tout seul : /maj/reveil, carte qui annonce qu'elle reçoit, programme reçu par le cerveau lui-même.
// =====================================================================
#pragma once

namespace majmode {
ClaudyPauseMeneur meneur;
bool on = false;                             // ce que fait vraiment Claudy en ce moment
uint32_t envoiMs = 0;
volatile bool nouveau = false;
ClaudyPauseMsg recu = {};

void dire(uint8_t phase) {
  if (!espnowOk) return;
  ClaudyPauseMsg m = {CLAUDY_PAUSE_MAGIC, CLAUDY_PAUSE_VERSION, CLAUDY_PAUSE_MENEUR, phase, meneur.carte, meneur.pct, {0, 0}};
  esp_now_send(DIFFUSION, (const uint8_t*)&m, sizeof m);
}
void lumiere() {                             // bleu doux, une seule fois : plus rien ne bouge
  fill_solid(led::leds, led::MAX, CRGB::Black);
  fill_solid(led::leds, min<int>(led::r.z[0].n, led::MAX), CRGB(0, 40, 160));
  FastLED.setBrightness(min<uint8_t>(led::r.lum, 60)); FastLED.show();
}
void entrer() {
  if (on) return;
  on = true; envoiMs = 0;
  son::stop();
  party::arreter(true);
  if (presetJoue >= 0) { finPreset(); radarSuivi = suiviAvantPreset; }
  demoPas = -1; reglageFin(); baseStop();
  lumiere();
  journaliser("mode mise à jour : je ne bouge plus");
}
void sortir() {
  on = false;
  for (int i = 0; i < 3; i++) { dire(PAUSE_FIN); delay(5); }
  led::change = true;
  bougeMs[0] = bougeMs[2] = bougeMs[3] = millis();
  journaliser("mise à jour finie : je reprends");
}
// Dans loop(), avant tout le reste. true : Claudy est en pause, rien d'autre ne doit tourner.
bool boucle() {
  uint32_t t = millis();
  if (nouveau) { ClaudyPauseMsg m; memcpy(&m, &recu, sizeof m); nouveau = false; meneur.carteParle(t, m.phase, m.carte, m.pct); }
  bool veut = meneur.tic(t);
  if (veut && !on) entrer();
  if (!veut && on) sortir();
  if (!on) return false;
  if (!envoiMs || (int32_t)(t - envoiMs) >= 1000) { envoiMs = t | 1; dire(meneur.phase); }
  led::envoyerCorps();
  return true;
}
// Le cerveau reçoit son propre programme : loop() est arrêtée dans le serveur web, on le dit d'ici
void moiMeme(uint8_t etat, int pct) {
  meneur.carteParle(millis(), etat == MAJ_ECRAN_OK ? PAUSE_OK : etat == MAJ_ECRAN_ERREUR ? PAUSE_RATE : PAUSE_RECOIT, MAJ_CERVEAU, (int8_t)pct);
  if (meneur.actif) entrer();
}

String json() {
  uint32_t t = millis();
  return String("{\"on\":") + (meneur.actif ? "true" : "false") + ",\"carte\":\"" + (meneur.actif && meneur.carte < MAJ_NB_CARTES ? claudyNomCarteMaj(meneur.carte) : "") +
         "\",\"pct\":" + String((int)meneur.pct) + ",\"reste_s\":" + String(meneur.resteMs(t) / 1000) + "}";
}

// Ce qui ferait bouger, parler ou changer de visage est refusé pendant la pause. Les états, les réglages et les
// envois de fichiers passent. (/cmd : seulement STOP et relâcher, voir pageCommande)
struct Portier : RequestHandler {
  bool canHandle(HTTPMethod m, String u) override {
    if (!meneur.actif || m != HTTP_GET) return false;
    for (const char* r : {"/humeur", "/anim", "/style", "/cligne", "/demo", "/regard", "/feu", "/scene", "/texte", "/panlum", "/j", "/figure", "/neons",
                          "/party", "/alea", "/jeu", "/son", "/micro", "/led", "/bruit", "/bruit/replique", "/bruit/pcm"}) if (u == r) return true;
    return false;
  }
  bool handle(WebServer& s, HTTPMethod, String) override {
    s.sendHeader("Access-Control-Allow-Origin", "*");
    s.send(409, "application/json", "{\"ok\":false,\"erreur\":\"mise à jour en cours : Claudy est en pause\"}");
    return true;
  }
};

void routes() {                              // avant toutes les autres : le premier qui répond gagne
  serveur.addHandler(new Portier);
  claudyMajEcran = moiMeme;
  claudyMajAuReveil = [](uint8_t carte) { meneur.reveil(millis(), carte); entrer(); };
  serveur.on("/maj/mode", HTTP_GET, [] {
    if (serveur.hasArg("on")) {
      if (arg("on") > 0) { meneur.demander(millis(), (uint32_t)constrain(arg("s", 300), 10, 600) * 1000); entrer(); }
      else meneur.arreter();
    }
    claudyMajCors(serveur); serveur.send(200, "application/json", json());
  });
}
}  // namespace majmode

// Appelés par le reste du programme, écrit plus haut
bool majEnPause() { return majmode::meneur.actif; }
String majModeJson() { return majmode::json(); }
void majModeRecu(const uint8_t* d) {         // réception ESP-NOW (tâche Wi-Fi) : juste copier
  if (majmode::nouveau || ((const ClaudyPauseMsg*)d)->source == CLAUDY_PAUSE_MENEUR) return;
  memcpy(&majmode::recu, d, sizeof majmode::recu); majmode::nouveau = true;
}
