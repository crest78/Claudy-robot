// =====================================================================
//  tel5g.h — Internet par le partage de connexion de l'iPhone, loin de la box (24 déc., demande de matt)
//
//  Seul le cerveau entre sur l'iPhone. « Claudy robot » reste allumé à côté (même canal que l'iPhone, l'ESP32 n'a
//  qu'une radio), donc corps, caméra, yeux et bouche ne changent rien : les yeux et la bouche suivent la balise.
//  Un iPhone ne laisse pas ses invités se parler entre eux : les cartes ne pouvaient pas toutes aller dessus.
//  src/relais.h fait le pont :
//    192.168.100.164:8443 -> Gemini (la caméra)         172.20.10.13:8081 -> page de la caméra (l'iPhone)
//
//  Jamais tout seul : seulement après /tel?go=1 (bouton de l'appli), pour ne pas quitter « Claudy robot » par surprise.
//  iPhone pas trouvé en 3 min, ou partage coupé : retour à « Claudy robot » normal. Rallumer Claudy annule tout.
//  L'iPhone qui partage ouvre http://172.20.10.13 ; tout autre appareil reste sur « Claudy robot », adresse habituelle.
// =====================================================================
#pragma once
#include "src/relais.h"

namespace tel {
enum : uint8_t { ARRET, CHERCHE, ESSAI, RELIE };
const uint32_t CHERCHE_MS = 180000, PERDU_MS = 30000;
const IPAddress IP_IPHONE(172, 20, 10, 1), IP_FIXE(172, 20, 10, 13), MASQUE_IPHONE(255, 255, 255, 240);   // même réseau sur tous les iPhone

uint8_t etat = ARRET;
String nom, mdp, vuNom, msg;
int canal = 0, essais = 0;
bool attendScan = false, annonce = false;
uint32_t t = 0, debut = 0, vuOk = 0;
volatile bool actif = false, internet = false, fixe = false, veutDhcp = false;
relais::Etat ponts;

// Le nom de l'iPhone est tapé à la main : apostrophe courbe, espace insécable et majuscules ne comptent pas
String simple(const String& s) {
  String r = s;
  r.replace("\u2019", "'"); r.replace("\u2018", "'"); r.replace("\u00a0", " "); r.replace("\u202f", " ");
  r.trim(); r.toLowerCase();
  return r;
}
void charger() { nom = prefs.getString("telNom", ""); mdp = prefs.getString("telMdp", ""); }
bool occupe() { return etat != ARRET; }
uint32_t heure() { time_t h = time(nullptr); return h > 1700000000 ? (uint32_t)h : 0; }

// Google répond-il ? (attend au plus 5 s, dans la tâche du relais : l'appli et les servos n'attendent pas)
bool essaiInternet() {
  bool attend = false;
  int s = relais::connecter("generativelanguage.googleapis.com", 443, attend);
  if (s < 0) return false;
  bool ok = !attend;
  if (attend) {
    fd_set w; FD_ZERO(&w); FD_SET(s, &w);
    struct timeval tv = {5, 0};
    int err = 1; socklen_t l = sizeof err;
    ok = select(s + 1, nullptr, &w, nullptr, &tv) > 0 && getsockopt(s, SOL_SOCKET, SO_ERROR, &err, &l) == 0 && err == 0;
  }
  close(s);
  return ok;
}
void tache(void*) {
  relais::vider(ponts);
  uint32_t tEssai = 0;
  int rates = 0;
  bool ouvert = false;
  for (;;) {
    if (!actif) {
      if (ouvert) relais::fermer(ponts);
      ouvert = internet = false; tEssai = 0; rates = 0;
      delay(100); continue;
    }
    if (!ouvert) {
      ponts.p[0] = {"generativelanguage.googleapis.com", 443, 8443, (uint32_t)ROBOT_IP, -1};
      ponts.p[1] = {"192.168.100.201", 80, 8081, 0, -1};
      bool a = relais::ouvrir(ponts.p[0]), b = relais::ouvrir(ponts.p[1]);
      ouvert = true;
      if (!a || !b) Serial.println("relais : une porte ne s'ouvre pas");
    }
    if (!internet && !veutDhcp && (!tEssai || millis() - tEssai > 5000)) {
      internet = essaiInternet();
      tEssai = millis();
      if (!internet && ++rates == 2 && fixe) veutDhcp = true;    // l'iPhone n'aime pas notre adresse fixe : on garde la sienne
    }
    relais::tour(ponts, millis(), 50);
  }
}

void finir(const char* raison) {         // retour à la vie normale : « Claudy robot » sur le canal 11, box permise
  etat = ARRET; actif = false; msg = raison;
  quitterRobot(raison);
}
// "" = c'est parti, sinon pourquoi pas
const char* demarrer() {
  if (!nom.length()) return "Enregistre d'abord le nom et le mot de passe de ton iPhone.";
  if (surBox) return "Il est sur la box : il a déjà Internet.";
  if (surRobot) return "Pas avec la base allumée : éteins-la, puis réessaie dans 30 s.";
  if (!occupe()) { etat = CHERCHE; canal = 0; attendScan = false; essais = 0; t = 0; debut = millis(); annonce = false; msg = "Je cherche ton iPhone…"; }
  return "";
}

void chercher() {                        // un canal à la fois : « Claudy robot » reste joignable pendant ce temps
  int n = WiFi.scanComplete();
  if (n == WIFI_SCAN_RUNNING || millis() - t < 350) return;
  if (attendScan && n > 0) {
    int mieux = -127, c = 0;
    for (int k = 0; k < n; k++) if (simple(WiFi.SSID(k)) == simple(nom) && WiFi.RSSI(k) > mieux) { mieux = WiFi.RSSI(k); vuNom = WiFi.SSID(k); c = WiFi.channel(k); }
    if (c) {
      WiFi.scanDelete(); attendScan = false;
      journaliser("iPhone trouvé (canal " + String(c) + ", " + String(mieux) + " dBm) : j'y vais");
      WiFi.setAutoReconnect(false);
      WiFi.config(INADDR_NONE, INADDR_NONE, INADDR_NONE);
      WiFi.begin(vuNom.c_str(), mdp.c_str(), c);
      etat = ESSAI; t = millis(); return;
    }
  }
  if (n >= 0) WiFi.scanDelete();
  t = millis();
  if (millis() - debut > CHERCHE_MS) { finir("iPhone pas trouvé : je reste sur « Claudy robot »"); return; }
  canal = canal >= 13 ? 1 : canal + 1;
  attendScan = true;
  WiFi.scanNetworks(true, false, false, 120, canal);
}

void boucle() {
  if (etat == ARRET) return;
  bool co = WiFi.status() == WL_CONNECTED;
  if (etat == CHERCHE) { chercher(); return; }
  if (etat == ESSAI) {
    if (co) {
      fixe = WiFi.gatewayIP() == IP_IPHONE;
      if (fixe) WiFi.config(IP_FIXE, IP_IPHONE, MASQUE_IPHONE, IP_IPHONE);      // toujours la même adresse pour le raccourci
      configTime(3600, 3600, "pool.ntp.org");                                   // heure belge, donnée aussi à la caméra
      etat = RELIE; essais = 0; vuOk = millis(); veutDhcp = false; actif = true;
      static bool lancee = false;
      if (!lancee) lancee = xTaskCreatePinnedToCore(tache, "relais", 6144, nullptr, 1, nullptr, 0) == pdPASS;
      msg = "Sur ton iPhone, je vérifie Internet…";
      journaliser("sur l'iPhone : http://" + WiFi.localIP().toString() + " (canal " + String(WiFi.channel()) + ")");
    } else if (millis() - t > 15000) {
      if (++essais >= 3) { finir("ton iPhone refuse : mot de passe ?"); return; }
      quitterRobot("l'iPhone n'a pas répondu, je réessaie");                    // remet « Claudy robot » sur le canal 11
      etat = CHERCHE; attendScan = false; t = millis();
    }
    return;
  }
  // RELIE
  if (veutDhcp) { fixe = false; WiFi.config(INADDR_NONE, INADDR_NONE, INADDR_NONE); veutDhcp = false; }
  if (internet && !annonce) {
    annonce = true; msg = "✅ Internet par ton iPhone";
    journaliser("Internet par l'iPhone : http://" + WiFi.localIP().toString());
    claudyEnvoyerHumeur(EXPR_CONTENT);
    claudyEnvoyerTexte(fixe ? "5G OK !" : ("5G " + WiFi.localIP().toString()).c_str());     // adresse imprévue : il l'affiche
  }
  if (co) { vuOk = t = millis(); return; }
  if (millis() - vuOk > PERDU_MS) {
    actif = false;
    quitterRobot("partage de l'iPhone coupé : retour sur « Claudy robot »");
    etat = CHERCHE; attendScan = annonce = false; essais = 0; t = debut = millis(); msg = "Partage coupé, je le cherche encore 3 min…";
  } else if (millis() - t > 8000) { t = millis(); WiFi.begin(vuNom.c_str(), mdp.c_str()); }
}

String json() {
  auto prop = [](String s) { s.replace("\\", "/"); s.replace("\"", "'"); return s; };
  String s = "{\"etat\":" + String(etat) + ",\"internet\":"; s += etat == RELIE && internet ? "true" : "false";
  s += ",\"nom\":\"" + prop(nom) + "\",\"ip\":\"" + (etat == RELIE ? WiFi.localIP().toString() : String("")) + "\"";
  return s + ",\"relais\":" + String(ponts.faits) + ",\"rates\":" + String(ponts.rates) + ",\"msg\":\"" + prop(msg) + "\"}";
}
// /tel : où on en est ; ?nom=&mdp= : enregistrer (nom vide = oublier) ; ?go=1 / ?go=0. Le mot de passe ne ressort jamais.
void route() {
  serveur.sendHeader("Access-Control-Allow-Origin", "*");
  bool arreter = serveur.arg("go") == "0" && occupe();
  if (serveur.hasArg("nom")) {
    nom = serveur.arg("nom"); nom.trim(); mdp = serveur.arg("mdp");
    prefs.putString("telNom", nom); prefs.putString("telMdp", mdp);
    msg = nom.length() ? "iPhone enregistré" : "iPhone oublié";
    arreter = occupe();
  }
  if (serveur.arg("go") == "1") { const char* non = demarrer(); if (*non) msg = non; }
  serveur.send(200, "application/json", json());
  if (arreter) { delay(200); finir("retour sur « Claudy robot »"); }
}
}  // namespace tel
