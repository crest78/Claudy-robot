// Essai sur PC du passage automatique sur la 5G de l'iPhone : le vrai tel5g.h et le vrai code Wi-Fi du cerveau, dans une
// fausse maison (box, base, iPhone, appli). La base y est imitée : appelée, elle éteint son Wi-Fi et suit le cerveau ; 5G
// finie, elle le rallume. Son vrai programme (telecommande_web.h), le vrai iPhone et la radio ne sont pas dedans.
//   cd firmware/cerveau_test_web
//   sed -n '/^void pairEspnow(wifi_interface_t ifx);/,/^void loop() {/p' cerveau_test_web.ino | sed '$d' > /tmp/wifi5g.h
//   mkdir -p /tmp/faux; touch /tmp/faux/esp_sntp.h; g++ -w -std=c++17 -pthread -I/tmp -I/tmp/faux -I. test/test_5g_auto.cpp -o /tmp/test_5g && /tmp/test_5g
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <functional>
#include <map>
#include <string>
#include <vector>
using std::max; using std::min;
struct String : std::string {
  String() {} String(const char* s) : std::string(s) {} String(const std::string& s) : std::string(s) {}
  String(int v) : std::string(std::to_string(v)) {} String(uint32_t v) : std::string(std::to_string(v)) {}
  void replace(const char* a, const char* b) { size_t p = 0, n = strlen(a), m = strlen(b); while ((p = find(a, p)) != npos) { std::string::replace(p, n, b); p += m; } }
  void trim() { while (size() && isspace((unsigned char)back())) pop_back(); while (size() && isspace((unsigned char)front())) erase(0, 1); }
  void toLowerCase() { for (char& c : *this) c = tolower(c); }
  bool equalsIgnoreCase(const String& o) const { return *this == o; }
};
String operator+(const String& a, const String& b) { return String((const std::string&)a + (const std::string&)b); }
String operator+(const String& a, const char* b) { return String((const std::string&)a + b); }
String operator+(const char* a, const String& b) { return String(a + (const std::string&)b); }
struct IPAddress {
  uint32_t v = 0; IPAddress(int a, int b, int c, int d) : v((uint32_t)a << 24 | b << 16 | c << 8 | d) {}
  bool operator==(const IPAddress& o) const { return v == o.v; } operator uint32_t() const { return v; }
  String toString() const { char t[20]; sprintf(t, "%d.%d.%d.%d", v >> 24, v >> 16 & 255, v >> 8 & 255, v & 255); return t; }
};
uint32_t horloge = 0; uint32_t millis() { return horloge; }
void pas(uint32_t ms) { horloge += ms; }
void delay(uint32_t ms) { pas(ms); }

// ---- la maison ----
const char *BOX = "Matt", *TEL = "iPhone de matt", *ROBOT_NOM = "Claudy robot", *ROBOT_MDP = "x", *AP_NOM = ROBOT_NOM, *AP_MDP = "x";
bool boxLa = false, boxDitNon = false, telLa = false, telDitNon = false, baseLa = false;
int canalTel = 6, boxRssi = -50;
struct Vu { String nom; int rssi, canal; String mac; };
enum { WL_DISCONNECTED = 6, WL_CONNECTED = 3 };
enum wifi_mode_t { WIFI_STA = 1, WIFI_AP_STA = 3 }; enum wifi_interface_t { WIFI_IF_STA, WIFI_IF_AP };
#define WIFI_SCAN_RUNNING -1
#define WIFI_SCAN_FAILED -2
enum WiFiEvent_t { ARDUINO_EVENT_WIFI_AP_STACONNECTED, ARDUINO_EVENT_WIFI_AP_STAIPASSIGNED, ARDUINO_EVENT_WIFI_AP_STADISCONNECTED };
struct WiFiEventInfo_t { struct { uint8_t mac[6]; } wifi_ap_staconnected, wifi_ap_stadisconnected; };
struct {
  int etat = -2; uint32_t fin = 0; std::vector<Vu> r; int tours = 0;
  String sur, vers; uint32_t tVers = 0; IPAddress ip{0, 0, 0, 0};
  std::function<void(WiFiEvent_t, WiFiEventInfo_t)> ev;
  bool present(const String& n) { return n == BOX ? boxLa && !boxDitNon : n == TEL ? telLa && !telDitNon : baseLa; }
  int scanNetworks(bool async, bool, bool, int ms, int c, const char* nom = nullptr) {
    if (etat == -1 && horloge < fin) { printf("RATÉ deux recherches en même temps\n"); exit(1); }
    r.clear(); std::string n = nom ? nom : "";
    auto voir = [&](bool la, const char* s, int f, int k, const char* m) { if (la && (!c || c == k) && (!nom || n == s)) r.push_back({s, f, k, m}); };
    voir(boxLa, BOX, boxRssi, 1, "b"); voir(telLa, TEL, -45, canalTel, "t"); voir(baseLa, ROBOT_NOM, -40, 11, "base"); voir(true, "Voisin", -80, 6, "v");
    if (c == 13) tours++;
    etat = -1; fin = horloge + 130; if (async) return -1;
    pas(c ? 150 : 2000); return etat = r.size();
  }
  int scanComplete() { if (etat == -1 && horloge >= fin) etat = r.size(); return etat; }
  void scanDelete() { etat = -2; r.clear(); }
  String SSID(int k) { return r[k].nom; } int RSSI(int k) { return r[k].rssi; } int channel(int k) { return r[k].canal; } String BSSIDstr(int k) { return r[k].mac; }
  String softAPmacAddress() { return "moi"; }
  int RSSI() { return sur == BOX ? boxRssi : -45; } int channel() { return 11; }
  void begin(const char* n, const char*, int = 0) { sur = ""; vers = n; tVers = horloge; }
  int status() { if (vers.size() && horloge - tVers > 2000 && present(vers)) { sur = vers; vers = ""; } if (sur.size() && !present(sur)) sur = ""; return sur.size() ? WL_CONNECTED : WL_DISCONNECTED; }
  void disconnect(bool, bool) { sur = vers = ""; }
  IPAddress gatewayIP() { return IPAddress(172, 20, 10, 1); } IPAddress localIP() { return sur == TEL ? IPAddress(172, 20, 10, 13) : IPAddress(192, 168, 100, 164); }
  template <class... A> void config(A...) {} void setAutoReconnect(bool) {} void mode(int) {} void softAPdisconnect(bool) {}
  template <class F> void onEvent(F f) { ev = f; }
} WiFi;
struct {
  std::map<std::string, String> s; std::map<std::string, bool> b;
  String getString(const char* k, const String& d) { return s.count(k) ? s[k] : d; } void putString(const char* k, const String& v) { s[k] = v; }
  bool getBool(const char* k, bool d) { return b.count(k) ? b[k] : d; } void putBool(const char* k, bool v) { b[k] = v; }
  bool isKey(const char* k) { return s.count(k); } void remove(const char* k) { s.erase(k); }
} prefs;
struct { std::map<std::string, String> a; bool hasArg(const char* k) { return a.count(k); } String arg(const char* k) { return a.count(k) ? a[k] : String(); }
  void sendHeader(const char*, const char*) {} void send(int, const char*, const String&) {} void handleClient() {} } serveur;
struct { void println(const char*) {} } Serial;
#define CLAUDY_BOX_FORTE -76
#define CLAUDY_ROBOT_FORTE -82
#define CLAUDY_ROBOT_CANAL 11
#define CLAUDY_SUIVRE_MAGIC 0xDB
enum { SUIVRE_CERVEAU = 1, SUIVRE_TEL_PARTI, SUIVRE_BASE_OCCUPEE }; struct ClaudySuivreMsg { uint8_t magic, version, quoi; };
int appels = 0; void esp_now_send(const uint8_t*, const uint8_t* d, int) { if (d[2] == SUIVRE_CERVEAU) appels++; }
const int AP_CANAL = 11, ESP_OK = 0;
const IPAddress SANS_IP(0, 0, 0, 0), ROBOT_IP(192, 168, 100, 164), ROBOT_PASSERELLE(192, 168, 100, 1), ROBOT_MASQUE(255, 255, 255, 0);
bool surRobot = false, surBox = false, espnowOk = true; int boxForce = -127; uint32_t essaiSansBox = 0; String ipMaison;
bool parle = false;
void journaliser(const String& s) { if (parle) printf("   %6.1f s  %s\n", horloge / 1000.0, s.c_str()); }
typedef int BaseType_t; const int pdPASS = 1; template <class... A> int xTaskCreatePinnedToCore(A...) { return pdPASS; }
void sntp_set_time_sync_notification_cb(void (*)(struct timeval*)) {}
void configTime(int, int, const char*) {}
const int EXPR_CONTENT = 0; void claudyEnvoyerHumeur(int) {} std::string bouche; void claudyEnvoyerTexte(const char* t) { bouche = t; }
int esp_now_init() { return 0; } void esp_now_deinit() {} void esp_now_register_recv_cb(int) {} const int recuEspnow = 0;
const uint8_t DIFFUSION[6] = {}; struct esp_now_peer_info_t { uint8_t peer_addr[6]; int channel; wifi_interface_t ifidx; };
bool esp_now_is_peer_exist(const uint8_t*) { return false; } void esp_now_del_peer(const uint8_t*) {} void esp_now_add_peer(esp_now_peer_info_t*) {}
void demarrerSecours(int) {}
bool claudyBoxForte(const String&, int*) { pas(boxLa ? 2000 : 4000); return boxLa && boxRssi >= CLAUDY_BOX_FORTE; }
bool claudyBoxPerdue(bool sur) { static uint32_t t = 0; if (!sur || WiFi.status() == WL_CONNECTED) { t = horloge; return false; } return horloge - t > 30000; }
namespace son { bool joue = false; }
bool party = false, jeu = false, teteLente = false, actif[4] = {}; float pos[4] = {}, cible[4] = {}; int demoPas = -1, presetJoue = -1;
bool partyEnCours() { return party; } bool jeuEnCours() { return jeu; } bool suiviLibre() { return true; }
uint32_t derniereDemande = 0;
void quitterRobot(const char* raison = "");
bool auCalme(uint32_t silence = 60000);
bool maj = false; bool majEnPause() { return maj; }
#include "tel5g.h"
#include "wifi5g.h"

int rates = 0;
void verifier(bool ok, const char* quoi) { printf("%s %s\n", ok ? "OK  " : "RATÉ", quoi); if (!ok) rates++; }
bool sur5G() { return tel::etat == tel::RELIE; }
bool appli = false;
bool base = false, baseSuit = false; uint32_t tBase = 0;      // base : le courant est mis ; baseSuit : chez le cerveau
void faireBase() {
  if (!base) { baseLa = baseSuit = false; appels = 0; tBase = 0; return; }
  if (appels && !baseSuit) { appels = 0; baseLa = false; baseSuit = true; tBase = horloge; }                      // elle redémarre et suit
  if (baseSuit) { if (tel::occupe()) tBase = horloge; else if (horloge - tBase > 14000) baseSuit = false; }      // etat 0 deux fois, puis redémarrage
  if (!baseSuit) { if (!baseLa && tel::occupe()) baseSuit = true; else baseLa = true; }                            // à l'allumage elle nous trouve en 5G
}
// fait tourner le cerveau jusqu'à ce que « fini » ; rend les secondes, ou -1
template <class F> float tourner(uint32_t s, F fini) {
  uint32_t d = horloge;
  while (horloge - d < s * 1000) {
    pas(20); if (appli) derniereDemande = horloge;
    faireBase(); chercherRobot(); surveillerRobot(); surveillerBox(); tel::boucle();
    if (tel::actif) tel::internet = true; else tel::internet = false;
    if (fini()) return (horloge - d) / 1000.0f;
  }
  return -1;
}
auto jamais = [] { return false; };
void telephone(bool arrive) {
  WiFiEventInfo_t i; memset(&i, 7, sizeof i);
  if (arrive) { WiFi.ev(ARDUINO_EVENT_WIFI_AP_STACONNECTED, i); WiFi.ev(ARDUINO_EVENT_WIFI_AP_STAIPASSIGNED, i); } else WiFi.ev(ARDUINO_EVENT_WIFI_AP_STADISCONNECTED, i);
}
void carte() { WiFiEventInfo_t i; memset(&i, 9, sizeof i); WiFi.ev(ARDUINO_EVENT_WIFI_AP_STACONNECTED, i); WiFi.ev(ARDUINO_EVENT_WIFI_AP_STADISCONNECTED, i); }
int main(int c, char**) {
  parle = c > 1;
  prefs.s = {{"ssid", BOX}, {"mdp", "x"}, {"telNom", "iPhone de Matt "}, {"telMdp", "x"}};
  tel::charger(); tel::guetterTelephones(); demarrerSecours(11);
  float s; char l[160];
  auto dire = [&](const char* q) { snprintf(l, sizeof l, "%s : %.0f s", q, s); return l; };

  telLa = true; canalTel = 11; s = tourner(120, sur5G); verifier(s > 0 && s < 30, dire("allumé loin de la box, partage visible (canal 11)"));
  s = tourner(20, [] { return bouche == "5G OK !"; }); verifier(s >= 0, "la bouche dit « 5G OK ! »");
  s = tourner(1200, [] { return !sur5G(); }); verifier(s < 0, "il y reste 20 min");
  telLa = false; s = tourner(60, [] { return !tel::occupe(); }); verifier(s > 0 && s < 45, dire("partage coupé : retour à « Claudy robot »"));
  s = tourner(600, [] { return tel::occupe(); }); verifier(s < 0, "partage caché : il reste sur « Claudy robot » 10 min");
  canalTel = 6; telephone(true); telLa = true; telephone(false);
  s = tourner(90, sur5G); verifier(s > 0 && s < 40, dire("le téléphone quitte « Claudy robot » et partage (autre canal)"));

  boxLa = true; appli = true; s = tourner(900, [] { return !sur5G(); }); verifier(s < 0, "box revenue, appli ouverte en 5G : il ne coupe pas (15 min)");
  appli = false; s = tourner(600, [] { return surBox; }); verifier(s > 0 && s < 400, dire("appli fermée : il rentre sur la box"));
  s = tourner(1800, [] { return !surBox; }); verifier(s < 0, "box et partage visibles : il reste sur la box 30 min");
  telLa = true; boxLa = false; s = tourner(300, sur5G); verifier(s > 0 && s < 200, dire("box coupée : il passe en 5G"));

  // avec la base (27 déc.)
  base = true; s = tourner(600, [] { return !sur5G(); }); verifier(s < 0 && baseSuit, "base allumée pendant la 5G : elle le suit, il y reste");
  telLa = false; s = tourner(120, [] { return surRobot; }); verifier(s > 0 && s < 80, dire("partage coupé : la base refait son Wi-Fi, il la rejoint"));
  s = tourner(600, [] { return tel::occupe(); }); verifier(s < 0, "avec la base, partage caché : il ne bouge pas");
  telLa = true; appli = true; s = tourner(300, [] { return tel::occupe(); }); verifier(s < 0, "avec la base, appli ouverte : il ne coupe pas");
  appli = false; s = tourner(300, [] { tel::recuSuivre(SUIVRE_BASE_OCCUPEE); return tel::occupe(); }); verifier(s < 0, "appli ouverte chez la base, ou on conduit : il ne coupe pas");
  s = tourner(200, sur5G); verifier(s > 0 && s < 160 && baseSuit, dire("tout est calme : 5G tout seul, avec la base"));
  telLa = false; tourner(120, jamais); verifier(surRobot, "revenu chez la base");
  tel::attendre = 0; tel::recuSuivre(SUIVRE_TEL_PARTI); telLa = true; s = tourner(90, sur5G); verifier(s > 0 && s < 30, dire("la base voit le téléphone partir : il y va vite"));
  telDitNon = true; telLa = false; tourner(120, jamais); telLa = true; tel::attendre = 0; tel::recuSuivre(SUIVRE_TEL_PARTI);
  s = tourner(60, [] { return tel::occupe(); }); s = tourner(120, [] { return surRobot; }); verifier(s > 0, dire("l'iPhone refuse : il retrouve la base")); telDitNon = false;
  tel::attendre = millis() + 3600000; serveur.a = {{"go", "1"}}; tel::route(); serveur.a.clear(); verifier(!surRobot && tel::occupe(), "« Forcer la 5G » avec la base : il part tout de suite");
  s = tourner(60, sur5G); verifier(s > 0 && baseSuit, dire("forcé avec la base : 5G"));
  serveur.a = {{"go", "0"}}; tel::route(); serveur.a.clear(); s = tourner(90, [] { return surRobot; }); verifier(s > 0, dire("« Revenir » : de nouveau chez la base"));
  serveur.a = {{"seul", "1"}}; tel::route(); serveur.a.clear();
  base = false; telLa = false; tourner(60, jamais);

  telLa = true; appli = true; s = tourner(600, [] { return tel::occupe(); }); verifier(s < 0, "appli ouverte sur « Claudy robot » : il ne coupe pas");
  appli = false; jeu = true; s = tourner(600, [] { return tel::occupe(); }); verifier(s < 0, "un enfant joue : il ne bouge pas");
  jeu = false; party = true; s = tourner(300, [] { return tel::occupe(); }); verifier(s < 0, "party : il ne bouge pas");
  party = false; s = tourner(180, sur5G); verifier(s > 0, dire("tout est calme : il y va"));

  serveur.a = {{"go", "0"}}; tel::route(); serveur.a.clear();
  s = tourner(900, [] { return tel::occupe(); }); verifier(s < 0, "« Revenir » : il n'y retourne pas tout seul");
  serveur.a = {{"go", "1"}}; tel::route(); serveur.a.clear(); s = tourner(60, sur5G); verifier(s > 0, dire("bouton « Forcer la 5G »"));
  serveur.a = {{"seul", "0"}}; tel::route(); serveur.a.clear(); telLa = false; tourner(300, jamais); telLa = true;
  s = tourner(600, [] { return tel::occupe(); }); verifier(s < 0, "« Tout seul : non » : il n'y va plus");
  serveur.a = {{"seul", "1"}}; tel::route(); serveur.a.clear(); telDitNon = true;
  static int essais; static bool av; essais = 0; av = false;
  tourner(3600, [] { bool o = tel::etat == tel::ESSAI; if (o && !av) essais++; av = o; return false; });
  snprintf(l, sizeof l, "mauvais mot de passe : %d essais en 1 h", essais); verifier(essais >= 3 && essais <= 9, l);
  serveur.a = {{"nom", TEL}, {"mdp", "bon"}}; telDitNon = false; tel::route(); serveur.a.clear();
  s = tourner(180, sur5G); verifier(s > 0, dire("mot de passe corrigé"));

  telLa = false; tourner(120, jamais); boxLa = boxDitNon = true; telLa = true;
  s = tourner(400, sur5G); verifier(s > 0, dire("la box refuse : il prend l'iPhone"));
  boxDitNon = false; boxLa = false; telLa = false; tourner(400, jamais);
  WiFi.tours = 0; for (int i = 0; i < 60; i++) { carte(); tourner(10, jamais); }
  snprintf(l, sizeof l, "caméra qui se reconnecte sans arrêt : %d tours des canaux en 10 min (box comprise)", WiFi.tours); verifier(WiFi.tours <= 11, l);
  boxLa = telLa = true; boxRssi = -85; tel::attendre = 0; s = tourner(300, sur5G); verifier(s > 0, dire("box trop faible : il prend l'iPhone"));

  // forcer, la box juste à côté (25 déc.)
  auto demander = [](const char* k, const char* v) { serveur.a = {{k, v}}; tel::route(); serveur.a.clear(); };
  telLa = false; boxRssi = -50; appli = false; s = tourner(900, [] { return surBox; }); verifier(s >= 0, "de retour sur la box");
  maj = true; demander("go", "1"); verifier(surBox && !tel::occupe(), "mise à jour en cours : il refuse"); maj = false;
  demander("go", "1"); verifier(!surBox, "« Forcer » : il quitte la box tout de suite");
  tourner(60, jamais); telLa = true; s = tourner(120, sur5G); verifier(s > 0, dire("partage ouvert 1 min plus tard : 5G"));
  s = tourner(3600, [] { return !sur5G(); }); verifier(s < 0, "box à côté, appli fermée : il reste en 5G 1 h");
  demander("go", "0"); verifier(surBox, "« Revenir » : il est sur la box");
  s = tourner(1800, [] { return !surBox; }); verifier(s < 0, "il y reste, partage visible");
  demander("go", "1"); s = tourner(60, sur5G); verifier(s > 0, "forcé une 2e fois");
  telLa = false; s = tourner(120, [] { return surBox; }); verifier(s > 0, dire("partage coupé : retour sur la box"));
  demander("go", "1"); s = tourner(400, [] { return surBox; }); verifier(s > 170 && s < 200, dire("iPhone jamais trouvé : retour sur la box"));
  telLa = telDitNon = true; demander("go", "1"); s = tourner(400, [] { return surBox; }); verifier(s > 0, dire("mauvais mot de passe : retour sur la box")); telDitNon = false;
  boxLa = false; s = tourner(400, sur5G); verifier(s > 0, "box coupée ensuite : il y va encore tout seul");
  boxLa = true; s = tourner(600, [] { return surBox; }); verifier(s > 0, "et rentre tout seul (pas forcé)");
  puts(rates ? "RATÉ" : "TOUT EST BON");
  return rates;
}
