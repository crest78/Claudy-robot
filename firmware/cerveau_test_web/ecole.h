// =====================================================================
//  ecole.h — l'écolage dans le cerveau (31 déc.) : calcul dans src/ecolage.h, ici l'heure, la mémoire et la page.
//
//    GET /ecolage            -> ce qu'il a appris (JSON : visites, heures, jours, plan)
//    GET /ecolage?on=1|0     -> il apprend, ou s'arrête et garde ce qu'il sait
//    GET /ecolage?neuf=1     -> nouvel endroit : il oublie tout
//    GET /ecolage?bouge=1    -> Claudy a changé de place (l'appli l'envoie quand on conduit)
//    &q=0..10079             -> l'heure de l'iPhone (minutes depuis dimanche 0 h) : le cerveau n'a pas toujours Internet
// =====================================================================
#pragma once
#include <esp_sntp.h>

namespace tel { uint32_t heure(); extern volatile bool aLHeure; }

namespace ecole {
ecolage::Ecolage e;
int32_t quandBase = -1; uint32_t quandMs = 0;   // heure donnée par l'iPhone, et quand il l'a donnée

int minuteSemaine() {                          // -1 = heure inconnue
  if (quandBase >= 0) return (quandBase + (millis() - quandMs) / 60000) % 10080;
  time_t t = tel::heure();
  if (!t) return -1;
  struct tm l; localtime_r(&t, &l);
  return l.tm_wday * 1440 + l.tm_hour * 60 + l.tm_min;
}
int quand() { int q = minuteSemaine(); return q < 0 ? -1 : q / 60; }

void gens() {                                  // après chaque trame du radar
  if (!e.apprend()) return;
  uint32_t ms = millis(); int q = quand();
  for (int i = 0; i < pisteur::NP; i++) if (piste.valable(i, ms) && piste.p[i].radarMs && ms - piste.p[i].radarMs < 200) {
    const pisteur::Piste& p = piste.p[i];
    e.personne(p.id, p.srcX, p.srcY, q, ms);   // place vue par le radar, sans correction : le même repère que les meubles
    if (p.visage) e.visage(p.srcX, p.srcY);
  }
}

void garder() { if (prefs.putBytes("ecolage", &e.m, sizeof e.m) != sizeof e.m) journaliser("écolage : la mémoire de la carte est pleine, rien n'est gardé"); e.change = false; }

String json() {
  String s; s.reserve(2200);
  uint32_t visites = 0, minutes = 0, h[24] = {}, hm[24] = {}, j[7] = {}, jm[7] = {};
  for (int a = 0; a < 7; a++) for (int b = 0; b < 24; b++) {
    uint32_t v = e.m.visites[a][b], m = e.m.minutes[a][b];
    visites += v; minutes += m; h[b] += v; hm[b] += m; j[a] += v; jm[a] += m;
  }
  auto liste = [&](const char* nom, const uint32_t* t, int n) { s += ",\""; s += nom; s += "\":["; for (int k = 0; k < n; k++) { if (k) s += ','; s += t[k]; } s += ']'; };
  s = "{\"on\":"; s += e.m.on ? "true" : "false";
  s += ",\"bouge\":"; s += e.m.bouge ? "true" : "false";
  s += ",\"heure\":" + String(minuteSemaine());
  s += ",\"visites\":" + String(visites) + ",\"recents\":" + String(e.total) + ",\"minutes\":" + String(minutes) + ",\"meubles\":" + String(e.meubles());
  liste("h", h, 24); liste("hm", hm, 24); liste("j", j, 7); liste("jm", jm, 7);
  // plan : une lettre par carré, de gauche à droite puis du plus près au plus loin. '#' meuble, '.' rien, 'a' à 'z' de plus en plus de passages
  s += ",\"nx\":" + String(ecolage::NX) + ",\"ny\":" + String(ecolage::NY) + ",\"plan\":\"";
  int haut = 1; for (uint8_t p : e.m.passe) haut = max(haut, (int)p);
  for (int k = 0; k < ecolage::N; k++) s += e.meuble(k) ? '#' : e.m.passe[k] ? (char)('a' + 25 * e.m.passe[k] / haut) : '.';
  s += "\"}";
  return s;
}

void route() {
  if (serveur.hasArg("q")) { quandBase = constrain(serveur.arg("q").toInt(), 0, 10079); quandMs = millis(); }
  if (serveur.hasArg("neuf")) { e.nouveau(); journaliser("écolage : nouvel endroit, il repart de zéro"); garder(); }
  if (serveur.hasArg("bouge") && !e.m.bouge) { e.bouge(); if (e.change) { journaliser("écolage : Claudy a changé de place, le plan ne sert plus"); garder(); } }
  if (serveur.hasArg("on")) { e.allumer(serveur.arg("on") == "1"); journaliser(e.m.on ? "écolage : il apprend la pièce" : "écolage : fini, il garde ce qu'il sait"); garder(); }
  serveur.sendHeader("Access-Control-Allow-Origin", "*"); serveur.sendHeader("Cache-Control", "no-store");
  serveur.send(200, "application/json", json());
}

void demarrer() {
  ecolage::Memoire m;
  if (prefs.getBytesLength("ecolage") == sizeof m && prefs.getBytes("ecolage", &m, sizeof m) == sizeof m && m.version == 1) e.m = m;
  if (e.m.on) journaliser(e.m.bouge ? "écolage : en attente, Claudy a changé de place" : "écolage : il continue d'apprendre la pièce");
  serveur.on("/ecolage", route);
}

void boucle() {
  static uint32_t tMin = 0, tGarde = 0; static bool heureDemandee = false;
  if (millis() - tMin >= 60000) { tMin = millis(); if (millis() - radarTrameMs < 3000) e.minute(quand()); }
  if (e.change && millis() - tGarde > 900000) { tGarde = millis(); garder(); }        // au plus 4 fois par heure : la mémoire s'use
  if (surBox && !heureDemandee && e.m.on) {      // sur la box : l'heure par Internet
    heureDemandee = true;
    sntp_set_time_sync_notification_cb([](struct timeval*) { tel::aLHeure = true; });
    configTime(3600, 3600, "pool.ntp.org");
  }
}
}  // namespace ecole
