// =====================================================================
//  tel5g.h — Internet par le partage de connexion de l'iPhone, loin de la box (24 déc., demande de matt)
//
//  Seul le cerveau entre sur l'iPhone. « Claudy robot » reste allumé à côté (même canal que l'iPhone, l'ESP32 n'a
//  qu'une radio), donc corps, caméra, yeux et bouche ne changent rien : les yeux et la bouche suivent la balise.
//  Un iPhone ne laisse pas ses invités se parler entre eux : les cartes ne pouvaient pas toutes aller dessus.
//  src/relais.h fait le pont :
//    192.168.100.164:8443 -> Gemini (la caméra)         172.20.10.13:8081 -> page de la caméra (l'iPhone)
//                                                       172.20.10.13:8082 -> base roulante (27 déc., demande de matt)
//
//  Avec la base (27 déc.) : d'habitude « Claudy robot » est à elle. En partant, on lui dit de nous suivre (ESP-NOW,
//  claudy_box.h) : elle redémarre et entre sur le nôtre, en 192.168.100.121. Le message raté, ou la base allumée après
//  nous, elle nous trouve toute seule. Le voyage fini (/tel : etat 0), elle reprend son Wi-Fi et tout redevient normal.
//
//  Tout seul (24 déc., demande de matt), ou par le bouton de l'appli (/tel?go=1). Ordre : la box, l'iPhone,
//  sinon « Claudy robot » (celui de la base si elle est là). On n'y va que si l'iPhone enregistré est vu, que la box ne l'est pas, et que personne ne se
//  sert de l'appli ni ne joue. Un iPhone n'annonce son partage que sur l'écran « Partage de connexion » ou environ
//  90 s après l'avoir allumé : on cherche donc plus souvent quand un téléphone vient de quitter « Claudy robot ».
//  Le bouton force : même sur la box (25 déc., demande de matt), et la box ne le reprend pas tant qu'on n'est pas revenu.
//  iPhone pas trouvé en 3 min, partage coupé, « Revenir » ou rallumage : la box reprend. La caméra suit en 2 min environ.
//  Partage coupé : retour à la box ou à « Claudy robot ». « Revenir » (/tel?go=0) l'empêche jusqu'au prochain allumage.
//  L'iPhone qui partage ouvre http://172.20.10.13 ; tout autre appareil reste sur « Claudy robot », adresse habituelle.
// =====================================================================
#pragma once
#include "src/relais.h"
#include <esp_sntp.h>

namespace tel {
enum : uint8_t { ARRET, CHERCHE, ESSAI, RELIE };
const uint32_t CHERCHE_MS = 180000, PERDU_MS = 30000, ENTRETIEN_MS = 40000;   // iPhone : invité muet 90 s = débranché
const int FORCE_MIN = -80;               // dBm : en dessous, l'iPhone est trop loin
const IPAddress IP_IPHONE(172, 20, 10, 1), IP_FIXE(172, 20, 10, 13), MASQUE_IPHONE(255, 255, 255, 240);   // même réseau sur tous les iPhone

uint8_t etat = ARRET;
String nom, mdp, vuNom, msg;
int canal = 0, essais = 0;
bool attendScan = false, manuel = false;
volatile bool annonce = false;
uint32_t t = 0, debut = 0, vuOk = 0, redire = 0;
bool arrivee = false;                    // vient d'entrer sur l'iPhone
volatile bool actif = false, internet = false, fixe = false, veutDhcp = false;
relais::Etat ponts;

// ---- tout seul ----
bool force = false;                      // demandé au bouton : la box ne compte plus
bool seul = true, pause = false;         // réglage gardé ; « Revenir » = pause jusqu'au prochain allumage
String box;
uint32_t boxRefus = 0;                   // la box a refusé la dernière fois : elle ne bloque plus l'iPhone pendant 1 h
uint32_t attendre = 0, delaiRefus = 30000;   // l'iPhone a refusé : on insiste de moins en moins
volatile uint32_t departTel = 0, baseServie = 0;         // un téléphone vient de quitter « Claudy robot » : il allume peut-être son partage
enum : uint8_t { RIEN, ECOUTE, TOUR, TOUR_BOX };
uint8_t scan = RIEN;                     // à qui est la recherche en cours

// Le nom de l'iPhone est tapé à la main : apostrophe courbe, espace insécable et majuscules ne comptent pas
String simple(const String& s) {
  String r = s;
  r.replace("\u2019", "'"); r.replace("\u2018", "'"); r.replace("\u00a0", " "); r.replace("\u202f", " ");
  r.trim(); r.toLowerCase();
  return r;
}
void charger() {
  nom = prefs.getString("telNom", ""); mdp = prefs.getString("telMdp", "");
  vuNom = prefs.getString("telVu", nom); seul = prefs.getBool("telSeul", true); box = prefs.getString("ssid", "");
}
bool occupe() { return etat != ARRET; }
volatile bool aLHeure = false;           // donnée par Internet depuis l'allumage ; avant, l'horloge peut dire 2035 (vu le 27 déc.)
uint32_t heure() { time_t h = time(nullptr); return aLHeure && h > 1700000000 ? (uint32_t)h : 0; }

// Google répond-il ? Attend au plus 5 s, et trouver son adresse peut durer autant : dans une tâche à part, sinon le relais
// ne passait plus les ordres du joystick à la base pendant ce temps (27 déc.). Son adresse sert ensuite au relais.
volatile uint32_t adrGemini = 0;
bool essaiInternet() {
  bool attend = false;
  int s = relais::connecter("generativelanguage.googleapis.com", 443, attend, &adrGemini);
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
void tacheInternet(void*) {
  uint32_t tEssai = 0;
  int rates = 0;
  for (;; delay(100)) {
    if (!actif) { internet = false; tEssai = 0; rates = 0; continue; }
    if (!internet && !veutDhcp && (!tEssai || millis() - tEssai > 5000)) {
      const bool ok = essaiInternet();
      if (!actif) continue;
      internet = ok;
      tEssai = millis();
      if (internet) rates = 0;
      else if (++rates == 2 && fixe && !annonce) veutDhcp = true;    // l'iPhone n'aime pas notre adresse fixe : on garde la sienne
    } else if (internet && millis() - tEssai > ENTRETIEN_MS) {     // un petit bonjour : l'iPhone débranche un invité muet
      bool ok = essaiInternet();
      tEssai = millis();
      if (ok) rates = 0; else if (++rates >= 3) { internet = false; rates = 0; }
    }
  }
}
void tache(void*) {
  relais::vider(ponts);
  bool ouvert = false;
  for (;;) {
    if (!actif) {
      if (ouvert) relais::fermer(ponts);
      ouvert = false;
      delay(100); continue;
    }
    if (!ouvert) {
      ponts.p[0] = {"generativelanguage.googleapis.com", 443, 8443, (uint32_t)ROBOT_IP, -1, &adrGemini};
      ponts.p[1] = {"192.168.100.201", 80, 8081, 0, -1};
      ponts.p[relais::BASE] = {"192.168.100.121", 80, 8082, 0, -1};
      bool bien = true;
      for (relais::Porte& p : ponts.p) bien &= relais::ouvrir(p);
      ouvert = true;
      if (!bien) Serial.println("relais : une porte ne s'ouvre pas");
    }
    relais::tour(ponts, millis(), 50);
  }
}

void finir(const char* raison) {         // retour à la vie normale : « Claudy robot » sur le canal 11, box permise
  etat = ARRET; actif = false; msg = raison; scan = RIEN; force = false;
  quitterRobot(raison);
}
// À dire avant de quitter le Wi-Fi qu'on partage avec elle (le sien ou la box)
void appelerBase() {
  ClaudySuivreMsg m = {CLAUDY_SUIVRE_MAGIC, 1, SUIVRE_CERVEAU};
  if (espnowOk) for (int i = 0; i < 8; i++) { esp_now_send(DIFFUSION, (const uint8_t*)&m, sizeof m); delay(15); }
}
void recuSuivre(uint8_t quoi) {          // de la base (tâche Wi-Fi : on ne fait que noter)
  if (quoi == SUIVRE_TEL_PARTI) departTel = millis() | 1;
  else if (quoi == SUIVRE_BASE_OCCUPEE) baseServie = millis() | 1;
}
// "" = c'est parti, sinon pourquoi pas
const char* demarrer() {
  if (!nom.length()) return "Enregistre d'abord le nom et le mot de passe de ton iPhone.";
  if (majEnPause()) return "Une mise à jour est en cours : attends qu'elle soit finie.";
  pause = false; scan = RIEN; force = true;
  if (!occupe()) { etat = CHERCHE; canal = 0; attendScan = false; essais = 0; t = 0; debut = millis(); annonce = false; manuel = true; msg = "Je cherche ton iPhone…"; }
  return "";
}

void entrer(const String& n, int c, int force) {
  journaliser("iPhone trouvé (canal " + String(c) + ", " + String(force) + " dBm) : j'y vais");
  if (n != vuNom || !prefs.isKey("telVu")) prefs.putString("telVu", n);
  vuNom = n;
  WiFi.setAutoReconnect(false);
  WiFi.config(SANS_IP, SANS_IP, SANS_IP);
  WiFi.begin(vuNom.c_str(), mdp.c_str(), c);
  annonce = false; etat = ESSAI; t = millis();
}

// Les téléphones prennent une adresse en entrant ; nos cartes ont la leur : c'est à ça qu'on les distingue.
void guetterTelephones() {
  WiFi.onEvent([](WiFiEvent_t ev, WiFiEventInfo_t i) {
    static uint8_t dernier[6], tels[4][6]; static int k = 0;
    if (ev == ARDUINO_EVENT_WIFI_AP_STACONNECTED) memcpy(dernier, i.wifi_ap_staconnected.mac, 6);
    else if (ev == ARDUINO_EVENT_WIFI_AP_STAIPASSIGNED) {
      for (auto& m : tels) if (!memcmp(m, dernier, 6)) return;
      memcpy(tels[k], dernier, 6); k = (k + 1) % 4;
    } else if (ev == ARDUINO_EVENT_WIFI_AP_STADISCONNECTED)
      for (auto& m : tels) if (!memcmp(m, i.wifi_ap_stadisconnected.mac, 6)) departTel = millis() | 1;
  });
}
bool boxVaut() { return box.length() && !essaiSansBox && !force && !(boxRefus && (int32_t)(millis() - boxRefus) < 3600000); }

// Loin de la box, sur « Claudy robot » (le nôtre ou celui de la base) : l'iPhone est-il là ? true = la recherche en cours est à nous.
// Toutes les 5 s on n'écoute que le canal de « Claudy robot » (rien n'est coupé). Tous les canaux, un par un : dès qu'il
// y est entendu, toutes les 15 s pendant 100 s après le départ d'un téléphone, 15 s après
// l'allumage, sinon toutes les 2 min.
bool baseSertie() { return surRobot && baseServie && millis() - baseServie < 8000; }     // on conduit, ou l'appli est ouverte chez elle
bool veille() {
  static uint32_t tEcoute = 0, tTour = 0, tScan = 0;
  static bool entendu = false, boxVue = false;
  static int c = 0, mieux = -127, canalVu = 0;
  static String vu;
  int n = WiFi.scanComplete();
  if (scan == RIEN) {
    if (n != WIFI_SCAN_FAILED || !seul || pause || majEnPause() || !nom.length() || !auCalme(8000) || baseSertie()) return false;
    if (attendre && (int32_t)(millis() - attendre) < 0) return false;
    uint32_t dep = departTel;
    if (dep && (int32_t)(millis() - dep) > 100000) departTel = dep = 0;
    if (entendu || millis() - tTour > (dep || !tTour ? 15000 : 120000)) {
      entendu = boxVue = false; mieux = -127; c = 1; scan = TOUR; tScan = tTour = millis();
      WiFi.scanNetworks(true, false, false, 120, c);
      return true;
    }
    if (millis() - tEcoute < 5000) return false;
    tEcoute = tScan = millis(); scan = ECOUTE;
    WiFi.scanNetworks(true, true, false, 120, AP_CANAL, vuNom.c_str());      // appelé par son nom, au cas où il se cache
    return true;
  }
  if (n == WIFI_SCAN_RUNNING || millis() - tScan < 350) return true;
  for (int k = 0; k < n; k++) {
    if (WiFi.SSID(k) == box && WiFi.RSSI(k) >= CLAUDY_BOX_FORTE) boxVue = true;
    if (simple(WiFi.SSID(k)) == simple(nom) && WiFi.RSSI(k) >= FORCE_MIN) {
      if (scan == ECOUTE) entendu = true;
      else if (WiFi.RSSI(k) > mieux) { mieux = WiFi.RSSI(k); vu = WiFi.SSID(k); canalVu = WiFi.channel(k); }
    }
  }
  if (n >= 0) WiFi.scanDelete();
  if (scan == TOUR && c < 13 && auCalme(8000) && !baseSertie()) { tScan = millis(); WiFi.scanNetworks(true, false, false, 120, ++c); return true; }
  bool fini = scan == TOUR && c >= 13;
  scan = RIEN;
  if (!fini || mieux == -127 || !seul || pause) return false;
  if (boxVue && boxVaut()) { attendre = (millis() + 60000) | 1; return false; }      // la box d'abord : chercherRobot s'en charge
  if (!auCalme(8000) || baseSertie()) return false;
  essais = 0; manuel = force = false; debut = millis(); msg = "Je passe sur ton iPhone…";
  if (surRobot) { etat = ESSAI; appelerBase(); quitterRobot("iPhone trouvé : la base va me suivre"); }      // « occupé » : pas de détour par la box
  entrer(vu, canalVu, mieux);
  return true;
}

// Sur l'iPhone : la box revient (regardée toutes les 5 min, si rien ne se passe) ? On rentre. La base, elle, nous suit.
void guetterRetour() {
  static uint32_t tBox = 0, tScan = 0;
  static int c = 0;
  if (arrivee) { arrivee = false; tBox = millis(); }
  int n = WiFi.scanComplete();
  if (scan == RIEN) {
    if (n != WIFI_SCAN_FAILED) { if (n >= 0) WiFi.scanDelete(); return; }
    if (seul && millis() - tBox > 300000 && boxVaut() && !ponts.enCours && auCalme(60000)) {
      tScan = millis(); scan = TOUR_BOX; c = 1;
      WiFi.scanNetworks(true, false, false, 120, c, box.c_str());
    }
    return;
  }
  if (n == WIFI_SCAN_RUNNING || millis() - tScan < 350) return;
  bool vue = false;
  for (int k = 0; k < n; k++) if (WiFi.SSID(k) == box && WiFi.RSSI(k) >= CLAUDY_BOX_FORTE) vue = true;
  if (n >= 0) WiFi.scanDelete();
  tBox = millis();
  if (!vue && c < 13 && auCalme(60000)) { tScan = millis(); WiFi.scanNetworks(true, false, false, 120, ++c, box.c_str()); return; }
  scan = RIEN;
  if (vue) finir("la box est là : je quitte ton iPhone");
}

void chercher() {                        // un canal à la fois : « Claudy robot » reste joignable pendant ce temps
  int n = WiFi.scanComplete();
  if (n == WIFI_SCAN_RUNNING || millis() - t < 350) return;
  if (attendScan && n > 0) {
    int mieux = -127, c = 0; String vu;
    for (int k = 0; k < n; k++) if (simple(WiFi.SSID(k)) == simple(nom) && WiFi.RSSI(k) > mieux) { mieux = WiFi.RSSI(k); vu = WiFi.SSID(k); c = WiFi.channel(k); }
    if (c) {
      WiFi.scanDelete(); attendScan = false;
      entrer(vu, c, mieux); return;
    }
  }
  if (n >= 0) WiFi.scanDelete();
  t = millis();
  if (millis() - debut > CHERCHE_MS) { claudyEnvoyerTexte("Pas de 5G"); finir("iPhone pas trouvé : retour au Wi-Fi normal"); return; }
  canal = canal >= 13 ? 1 : canal + 1;
  attendScan = true;
  WiFi.scanNetworks(true, false, false, 120, canal);
}

void direOk() { claudyEnvoyerTexte(fixe ? "5G OK !" : ("5G " + WiFi.localIP().toString()).c_str()); }     // adresse imprévue : il l'affiche
void boucle() {
  if (etat == ARRET) return;              // veille() est appelée par chercherRobot, qui partage la recherche de Wi-Fi
  bool co = WiFi.status() == WL_CONNECTED;
  if (etat == CHERCHE) { chercher(); return; }
  if (etat == ESSAI) {
    if (co) {
      fixe = WiFi.gatewayIP() == IP_IPHONE;
      if (fixe) WiFi.config(IP_FIXE, IP_IPHONE, MASQUE_IPHONE, IP_IPHONE);      // toujours la même adresse pour le raccourci
      sntp_set_time_sync_notification_cb([](struct timeval*) { aLHeure = true; });
      configTime(3600, 3600, "pool.ntp.org");                                   // heure belge, donnée aussi à la caméra
      etat = RELIE; essais = 0; vuOk = millis(); arrivee = true; delaiRefus = 30000; attendre = 0; veutDhcp = false; actif = true;
      static bool relayeur = false, essayeur = false;
      if (!relayeur) relayeur = xTaskCreatePinnedToCore(tache, "relais", 6144, nullptr, 1, nullptr, 0) == pdPASS;
      if (!essayeur) essayeur = xTaskCreatePinnedToCore(tacheInternet, "internet", 5120, nullptr, 1, nullptr, 0) == pdPASS;
      msg = "Sur ton iPhone, je vérifie Internet…";
      journaliser("sur l'iPhone : http://" + WiFi.localIP().toString() + " (canal " + String(WiFi.channel()) + ")");
    } else if (millis() - t > 15000) {
      if (!manuel) {                                                            // tout seul : on réessaiera plus tard
        quitterRobot("l'iPhone n'a pas répondu");                               // encore « occupé » : pas de détour par la box
        etat = ARRET; msg = "Ton iPhone n'a pas répondu, je réessaierai.";
        attendre = (millis() + delaiRefus) | 1; delaiRefus = min<uint32_t>(delaiRefus * 2, 3600000);
        return;
      }
      if (++essais >= 3) { finir("ton iPhone refuse : mot de passe ?"); return; }
      quitterRobot("l'iPhone n'a pas répondu, je réessaie");                    // remet « Claudy robot » sur le canal 11
      etat = CHERCHE; attendScan = false; t = millis();
    }
    return;
  }
  // RELIE
  if (veutDhcp) { fixe = false; WiFi.config(SANS_IP, SANS_IP, SANS_IP); veutDhcp = false; }
  if (internet && !annonce) {
    annonce = true; msg = "✅ Internet par ton iPhone";
    journaliser("Internet par l'iPhone : http://" + WiFi.localIP().toString());
    claudyEnvoyerHumeur(EXPR_CONTENT);
    direOk(); redire = (millis() + 8000) | 1;      // la bouche cherche peut-être encore notre nouveau canal
  }
  if (redire && (int32_t)(millis() - redire) >= 0) { redire = 0; direOk(); }
  if (co) { vuOk = t = millis(); guetterRetour(); return; }
  if (millis() - vuOk > PERDU_MS) {
    scan = RIEN;
    if (force || (seul && !pause)) { departTel = millis() | 1; finir("partage de l'iPhone coupé"); return; }      // s'il revient, veille() le verra
    actif = false;
    quitterRobot("partage de l'iPhone coupé : retour sur « Claudy robot »");
    etat = CHERCHE; attendScan = annonce = false; essais = 0; t = debut = millis(); msg = "Partage coupé, je le cherche encore 3 min…";
  } else if (millis() - t > 8000) { t = millis(); WiFi.begin(vuNom.c_str(), mdp.c_str()); }
}

String json() {
  auto prop = [](String s) { s.replace("\\", "/"); s.replace("\"", "'"); return s; };
  String s = "{\"etat\":" + String(etat) + ",\"internet\":"; s += etat == RELIE && internet ? "true" : "false";
  s += ",\"nom\":\"" + prop(nom) + "\",\"ip\":\"" + (etat == RELIE ? WiFi.localIP().toString() : String("")) + "\"";
  s += ",\"seul\":"; s += seul ? "true" : "false";
  s += ",\"pause\":"; s += pause ? "true" : "false";
  s += ",\"ko\":" + String(ponts.octets / 1024);           // 5G passée par la caméra depuis l'allumage
  return s + ",\"relais\":" + String(ponts.faits) + ",\"rates\":" + String(ponts.rates) + ",\"msg\":\"" + prop(msg) + "\"}";
}
// /tel : où on en est ; ?seul=1 / ?seul=0 : y aller tout seul ou non ; ?nom=&mdp= : enregistrer (nom vide = oublier) ; ?go=1 / ?go=0. Le mot de passe ne ressort jamais.
void route() {
  serveur.sendHeader("Access-Control-Allow-Origin", "*");
  bool arreter = serveur.arg("go") == "0" && occupe();
  if (serveur.hasArg("seul")) { seul = serveur.arg("seul") == "1"; pause = false; attendre = 0; prefs.putBool("telSeul", seul); }
  if (serveur.hasArg("nom")) {
    nom = serveur.arg("nom"); nom.trim(); mdp = serveur.arg("mdp");
    prefs.putString("telNom", nom); prefs.putString("telMdp", mdp); prefs.remove("telVu");
    vuNom = nom; attendre = 0; delaiRefus = 30000;
    msg = nom.length() ? "iPhone enregistré" : "iPhone oublié";
    arreter = occupe();
  }
  bool quitterBox = false;
  if (serveur.arg("go") == "1") { const char* non = demarrer(); if (*non) msg = non; else quitterBox = surBox || surRobot; }
  serveur.send(200, "application/json", json());
  if (quitterBox) { delay(200); appelerBase(); quitterRobot("5G forcée : je pars, la base me suit"); }       // « occupé » : il ne la reprend pas
  if (arreter) { delay(200); finir("retour au Wi-Fi normal"); pause = !surBox; }      // loin de la box, il ne doit pas y retourner aussitôt
}
}  // namespace tel
